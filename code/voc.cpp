/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2025 Electronic Arts Inc.
 * Copyright 2026 OpenTS contributors
 *
 * Contains material derived from Electronic Arts source code.
 * Modified by OpenTS contributors, 2026.
 * EA's GPLv3 Section 7 additional terms and supplemental warranty
 * disclaimers apply; see LICENSE.md.
 ******************************************************************************/

#include "always.h"

#include "voc.h"

#include "_map.h"
#include "_rect.h"
#include "_tactica.h"
#include "ambient.h"
#include "audio/audioengine.h"
#include "audio/audiotrace.h"
#include "ccini.h"
#include "cell.h"
#include "dbgprint.h"
#include "globals.h"
#include "goptions.h"
#include "house.h"
#include "map.h"
#include "replay.h"
#include "savestream.h"
#include "shellmap.h"
#include "tactical.h"
#include "uicontrol.h"
#include "vector.h"
#include "watchview.h"

#include "strutil.h"
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <set>
#include <string>
#include <utility>
#include <vector>


DynamicVectorClass<VocClass *> Vocs;

AudioEventTypeClass VocClass::Defaults;

namespace {

int const DEFAULT_CHANNELS = 16;
int const PIXELS_PER_CELL = 48;
float const SILENT_LEVEL = 0.05f;
int const POSITIONAL_MAX = 64;
size_t const SOUND_COUNTS_LOGGED = 10;

// The sound INI's [General] SoundMix= and DuckEffects=: 1 or 0 force the modern mix and the duck on or off.
int SoundMixForce = FORCE_NONE;
int DuckEffectsForce = FORCE_NONE;

// Placed sounds still playing, re-aimed each tick as the view moves.
struct PositionalSound {
	AudioHandle Handle;
	Coord Position;
	float Level;
	int Pan;
};

PositionalSound _positional[POSITIONAL_MAX];

// A map can write any number for a sound, below VOC_NONE too.
static bool Is_Known_Voc(VocType voc)
{
	return(voc >= VOC_FIRST && voc < Vocs.Count());
}


int const STATIC_SOUND_MAX = 200;

struct StaticSoundItem {
	AudioHandle Handle;
	Coord Position;
	VocType Voc = VOC_NONE;
	int Type = 0;
	PlacedSoundRetry Retry;
};

StaticSoundItem _statics[STATIC_SOUND_MAX];


void Free_Static(StaticSoundItem & item)
{
	if (item.Handle.Is_Valid()) {
		item.Handle.Stop();
	}
	item.Handle.Clear();
	item.Voc = VOC_NONE;
	item.Type = 0;
	item.Retry.Reset();
}


void Static_Sounds_AI(void)
{
	for (int i = 0; i < STATIC_SOUND_MAX; i++) {
		StaticSoundItem & item = _statics[i];
		if (item.Voc == VOC_NONE) {
			continue;
		}
		item.Retry.Play(item.Voc, item.Position, &item.Handle);
		if (!item.Handle.Is_Valid() && item.Voc < Vocs.Count() && !Vocs[item.Voc]->Type_Data().Never_Ends()) {
			Free_Static(item);
		}
	}
}


// The sound effect option is the group's gain, not a factor on each play.
float Effect_Level(float volume)
{
	return(std::min(volume, 1.0f));
}


float Pan_Level(int pan)
{
	return((float)std::clamp(pan, -100, 100) / 100.0f);
}


void Track_Positional(AudioHandle handle, Coord const & coord, float level, int pan)
{
	if (handle.Is_Null()) {
		return;
	}
	int slot = -1;
	for (int i = 0; i < POSITIONAL_MAX; i++) {
		if (_positional[i].Handle == handle) {
			slot = i;
			break;
		}
		if (slot < 0 && !_positional[i].Handle.Is_Valid()) {
			slot = i;
		}
	}
	if (slot >= 0) {
		_positional[slot].Handle = handle;
		_positional[slot].Position = coord;
		_positional[slot].Level = level;
		_positional[slot].Pan = pan;
	}
}

} // namespace


/// <summary>
/// Creates a sound effect for the sample name specified.
/// The new sound adds itself to the master sound list and starts out as a copy of the
/// defaults, with the name as its one sample. Its own section is read when the rules are.
/// </summary>
/// <param name="filename">The root name of the sound sample, without any extension.</param>
VocClass::VocClass(const char *filename)
{
	strcpy(Name, filename);

	Vocs.Add(this);

	Type = Defaults;
	strncpy(Type.Name, Name, sizeof(Type.Name) - 1);
	Type.Name[sizeof(Type.Name) - 1] = '\0';
	strncpy(Type.Sounds[0], Name, sizeof(Type.Sounds[0]) - 1);
	Type.Sounds[0][sizeof(Type.Sounds[0]) - 1] = '\0';
	Type.SoundCount = 1;
}


/// <summary>
/// Removes this sound effect from the master sound list.
/// </summary>
VocClass::~VocClass(void)
{
	Vocs.Delete(this);
}


/// <summary>
/// Fetches this sound effect's settings from the rules.
/// Every key the sound's own section omits comes from the defaults.
/// </summary>
/// <param name="ini">The rules database to fetch the settings from.</param>
/// <returns>bool; Did the sound have a section of its own?</returns>
bool VocClass::Fill_In(CCINIClass const &ini)
{
	return(Read_Type(ini, Name, Defaults, Type));
}


/// <summary>
/// Plays this sound effect at the volume and pan specified, in the group's mix.
/// The group's option slider scales the sound, so it falls silent when that slider is at zero.
/// </summary>
/// <param name="vol">The volume to play at, where 1.0 is this sound's own full volume.</param>
/// <param name="pan">The pan, from -100 at the left to 100 at the right.</param>
/// <param name="no_attack">Skips the attack samples, for a loop coming back into range.</param>
/// <param name="group">The mix to play in, which sets the option slider that applies.</param>
/// <returns>The handle of the playing sound, or a null handle if none was played.</returns>
AudioHandle VocClass::Play(float vol, int pan, bool no_attack, AudioGroupType group)
{
	if (AudioEngine.Group_Gain(group) > 0.0f && vol > 0.0 && Can_Play() && AudioEngine.Is_Available()) {
		return(AudioEngine.Play_Event(Type, group, Effect_Level(vol), Pan_Level(pan), no_attack));
	}
	if (AudioTrace.Is_On()) {
		char const * reason = AudioEngine.Group_Gain(group) <= 0.0f ? "volume-zero" : (vol <= 0.0 ? "level-zero" : "cannot-play");
		AudioTrace.Write("sfx", "dropped name=%s group=%s reason=%s", Name, Audio_Group_Name(group), reason);
	}
	// A sound that names no sample never plays, so the debug log says so once for each.
	if (!Debug_Quiet && Type.SoundCount == 0 && !ReportedSilent) {
		ReportedSilent = true;
		DebugString("Sound: %s not played: it names no sample\n", Name);
	}
	return(AudioHandle());
}


/// <summary>
/// Plays this sound effect as a voice, at the volume specified.
/// The caller has already worked out the final volume and the sound effect option
/// setting does not apply.
/// </summary>
/// <param name="vol">The volume to play at, where 1.0 is this sound's own full volume.</param>
/// <returns>The handle of the playing sound, or a null handle if none was played.</returns>
AudioHandle VocClass::Play_Voice(float vol)
{
	if (vol > 0.0 && Can_Play() && AudioEngine.Is_Available()) {
		return(AudioEngine.Play_Event(Type, AUDIO_GROUP_SYSTEM, std::min(vol, 1.0f), 0.0f));
	}
	return(AudioHandle());
}


bool LogSoundEffects = false;


// Plays the sound without a log line. The caller has checked voc and the shellmap scope.
static AudioHandle Play_Effect(VocType voc, float volume, int pan, AudioHandle * handle, AudioGroupType group)
{
	VocClass & sound = *Vocs[voc];

	if (handle != nullptr && handle->Is_Valid()) {
		if (handle->Type() == &sound.Type_Data()) {
			handle->Retarget(Effect_Level(volume), Pan_Level(pan));
			return(*handle);
		}
		handle->Stop();
	}

	AudioHandle played = sound.Play(volume, pan, false, group);
	if (handle != nullptr) {
		*handle = played;
	}
	return(played);
}


AudioHandle Sound_Effect(VocType voc, float volume, int pan, AudioHandle * handle, AudioGroupType group, std::source_location const & from)
{
	if (!Is_Known_Voc(voc)) {
		return(AudioHandle());
	}
	// The menu battle plays silently; menu clicks are played outside its scope.
	if (Shellmap_In_Scope()) {
		return(AudioHandle());
	}
	if (LogSoundEffects) {
		DebugString("Sound: %s\n", Voc_Name(voc));
	}
	if (AudioTrace.Is_On()) {
		AudioTrace.Write("sfx", "request name=%s group=%s level=%.3f pan=%d", Voc_Name(voc), Audio_Group_Name(group), Effect_Level(volume), pan);
	}
	Vocs[voc]->Note_Request(from, nullptr);
	return(Play_Effect(voc, volume, pan, handle, group));
}


// At zero the reply is not started, so the sound log shows nothing for it.
static bool Unit_Voice_Audible(void)
{
	return(AudioEngine.Group_Gain(AUDIO_GROUP_UNIT_VOICE) > 0.0f);
}


AudioHandle Unit_Voice_Effect(VocType voc, std::source_location const & from)
{
	if (!Unit_Voice_Audible()) {
		return(AudioHandle());
	}
	AudioHandle const played = Sound_Effect(voc, 1.0f, SOUND_PAN_CENTER, nullptr, AUDIO_GROUP_UNIT_VOICE, from);
	AudioEngine.Duck_Under(played);
	return(played);
}


AudioHandle Voice_Sound_Effect(VocType voc, float volume, std::source_location const & from)
{
	if (Is_Known_Voc(voc)) {
		Vocs[voc]->Note_Request(from, nullptr);
		return(Vocs[voc]->Play_Voice(volume));
	}
	return(AudioHandle());
}


float Calculate_Volume_And_Pan(Coord const & coord, AudioEventTypeClass const & type, int & pan)
{
	pan = SOUND_PAN_CENTER;
	if (TacticalMap == nullptr) {
		return(1.0f);
	}

	if (type.Type & (SOUND_TYPE_SHROUD | SOUND_TYPE_HIDDEN)) {
		Cell cell = coord.As_Cell();
		bool seen = false;
		if (Map.Is_Valid(cell)) {
			CellClass const & place = Map[cell];
			seen = View_Has_Mapped(place) || View_Sees_Cell(place);
		}
		if ((type.Type & SOUND_TYPE_SHROUD) && !seen) {
			return(0.0f);
		}
		if ((type.Type & SOUND_TYPE_HIDDEN) && seen) {
			return(0.0f);
		}
	}

	Point2D pixel;
	TacticalMap->Coord_To_Pixel(coord, pixel);
	int width = TacticalRect.Width;
	int height = TacticalRect.Height;
	if (width <= 0 || height <= 0) {
		return(1.0f);
	}

	int dx;
	int dy;
	if (type.Type & SOUND_TYPE_LOCAL) {
		dx = std::abs(pixel.X - width / 2);
		dy = std::abs(pixel.Y - height / 2);
	} else {
		dx = std::max({-pixel.X, pixel.X - width, 0});
		dy = std::max({-pixel.Y, pixel.Y - height, 0});
	}
	// The view is wider than it is tall, so vertical distance counts double.
	dy *= 2;

	int range = std::max(type.Range, 1) * PIXELS_PER_CELL;
	float volume = 1.0f - (float)std::max(dx, dy) / (float)range;
	if (type.Type & SOUND_TYPE_GLOBAL) {
		volume = std::max(volume, type.MinVolume);
	}
	if (volume < SILENT_LEVEL) {
		return(0.0f);
	}

	pan = std::clamp((pixel.X - width / 2) * 100 / (width / 2), -100, 100);
	return(Shellmap_Silent() || Replay_Is_Catching_Up() ? 0.0f : std::min(volume, 1.0f));
}


// Returns true when volume is zero, after stopping and clearing a valid handle.
static bool Stop_If_Silent(float volume, AudioHandle * handle)
{
	if (volume <= 0.0f) {
		if (handle != nullptr && handle->Is_Valid()) {
			handle->Stop();
			handle->Clear();
		}
		return(true);
	}
	return(false);
}


AudioHandle Sound_Effect(VocType voc, Coord const & coord, AudioHandle * handle, AudioGroupType group, std::source_location const & from)
{
	if (!Is_Known_Voc(voc)) {
		return(AudioHandle());
	}
	if (LogSoundEffects) {
		DebugString("Sound: %s at %d,%d\n", Voc_Name(voc), coord.As_Cell().X, coord.As_Cell().Y);
	}
	VocClass & sound = *Vocs[voc];

	int pan;
	float volume = Calculate_Volume_And_Pan(coord, sound.Type_Data(), pan);
	if (AudioTrace.Is_On()) {
		AudioTrace.Write("sfx", "%s name=%s group=%s cell=%d,%d level=%.3f pan=%d range=%d", volume > 0.0f ? "request" : "silent", Voc_Name(voc),
			Audio_Group_Name(group), coord.As_Cell().X, coord.As_Cell().Y, volume, pan, sound.Type_Data().Range);
	}
	if (Stop_If_Silent(volume, handle)) {
		return(AudioHandle());
	}

	// Same shellmap silence as the logging overload, without its second log line.
	AudioHandle played;
	if (!Shellmap_In_Scope()) {
		sound.Note_Request(from, &coord);
		played = Play_Effect(voc, volume, pan, handle, group);
	}
	Track_Positional(played, coord, volume, pan);
	return(played);
}


AudioHandle Unit_Voice_Effect(VocType voc, Coord const & coord, std::source_location const & from)
{
	if (voc != VOC_NONE) {
		Cell const cell = coord.As_Cell();
		DebugString("Voice: %s at %d,%d\n", Voc_Name(voc), cell.X, cell.Y);
	}
	if (!Unit_Voice_Audible()) {
		return(AudioHandle());
	}
	return(Sound_Effect(voc, coord, nullptr, AUDIO_GROUP_UNIT_VOICE, from));
}


// Not tracked: an endless loop keeps playing when the view moves away from its place.
AudioHandle Sound_Effect_Fixed(VocType voc, Coord const & coord, AudioHandle * handle, std::source_location const & from)
{
	if (!Is_Known_Voc(voc)) {
		return(AudioHandle());
	}
	int pan;
	float volume = Calculate_Volume_And_Pan(coord, Vocs[voc]->Type_Data(), pan);
	if (Stop_If_Silent(volume, handle)) {
		return(AudioHandle());
	}
	return(Sound_Effect(voc, volume, pan, handle, AUDIO_GROUP_SFX, from));
}


bool Voc_Never_Ends(VocType voc)
{
	return(Is_Known_Voc(voc) && Vocs[voc]->Type_Data().Never_Ends());
}


bool Voc_Audible_At(VocType voc, Coord const & coord)
{
	if (!Is_Known_Voc(voc)) {
		return(false);
	}
	int pan;
	return(Calculate_Volume_And_Pan(coord, Vocs[voc]->Type_Data(), pan) > 0.0f);
}


void Follow_Sound(VocType voc, Coord const & coord, AudioHandle * handle, std::source_location const & from)
{
	if (LogSoundEffects) {
		DebugString("Sound follows: %s at %d,%d\n", Voc_Name(voc), coord.As_Cell().X, coord.As_Cell().Y);
	}
	Play_If_In_Range(voc, coord, handle, false, from);
}


AudioHandle Play_If_In_Range(VocType voc, Coord const & coord, AudioHandle * handle, bool start, std::source_location const & from)
{
	if (handle == nullptr || !Is_Known_Voc(voc)) {
		return(AudioHandle());
	}
	VocClass & sound = *Vocs[voc];

	int pan;
	float volume = Calculate_Volume_And_Pan(coord, sound.Type_Data(), pan);

	if (handle->Is_Valid()) {
		if (volume <= 0.0f) {
			handle->Stop();
			handle->Clear();
			return(AudioHandle());
		}
		handle->Retarget(Effect_Level(volume), Pan_Level(pan));
		return(*handle);
	}

	// A one-shot that has ended stays ended; an endless loop comes back
	// without its attack once its place is in range again.
	handle->Clear();
	if (volume <= 0.0f || !(start || sound.Type_Data().Never_Ends())) {
		return(AudioHandle());
	}
	if (AudioTrace.Is_On()) {
		AudioTrace.Write("sfx", "place name=%s cell=%d,%d level=%.3f pan=%d range=%d attack=%d", Voc_Name(voc), coord.As_Cell().X, coord.As_Cell().Y,
			volume, pan, sound.Type_Data().Range, (int)start);
	}
	sound.Note_Request(from, &coord);
	*handle = sound.Play(volume, pan, !start);
	return(*handle);
}


AudioHandle PlacedSoundRetry::Play(VocType voc, Coord const & coord, AudioHandle * handle, bool start, std::source_location const & from)
{
	if (handle == nullptr) {
		return(AudioHandle());
	}
	bool const live = handle->Is_Valid();
	if (!live) {
		if (Frame < RetryFrame) {
			return(AudioHandle());
		}
		// A refusal or a cut for lack of voices shows a tick after the request.
		if (Frame - StartFrame <= 1) {
			StartFrame = NOT_STARTED;
			RetryFrame = Frame + RETRY_TICKS;
			return(AudioHandle());
		}
	}
	Play_If_In_Range(voc, coord, handle, start, from);
	if (handle->Is_Valid()) {
		StartFrame = live ? StartFrame : Frame;
	} else if (Voc_Audible_At(voc, coord)) {
		RetryFrame = Frame + RETRY_TICKS;
	}
	return(*handle);
}


AudioHandle Start_Placed_Sound(VocType voc, Coord const & coord, AudioHandle * handle, std::source_location const & from)
{
	if (handle != nullptr && Is_Known_Voc(voc) && handle->Is_Valid() && handle->Type() != &Vocs[voc]->Type_Data()) {
		handle->Stop();
		handle->Clear();
	}
	return(Play_If_In_Range(voc, coord, handle, true, from));
}


void Static_Sound(VocType voc, Coord const & coord, int type)
{
	if (!Is_Known_Voc(voc)) {
		return;
	}
	for (int i = 0; i < STATIC_SOUND_MAX; i++) {
		StaticSoundItem & item = _statics[i];
		if (item.Voc == VOC_NONE) {
			item.Voc = voc;
			item.Position = coord;
			item.Type = type;
			item.Handle.Clear();
			item.Retry.Reset();
			Play_If_In_Range(voc, coord, &item.Handle, true);
			if (!item.Handle.Is_Valid() && !Vocs[voc]->Type_Data().Never_Ends()) {
				Free_Static(item);
			}
			return;
		}
	}
}


void Static_Sounds_Stop(Coord const & coord, int mask)
{
	Cell cell = coord.As_Cell();
	for (int i = 0; i < STATIC_SOUND_MAX; i++) {
		StaticSoundItem & item = _statics[i];
		if (item.Voc != VOC_NONE && (item.Type & mask) != 0 && item.Position.As_Cell() == cell) {
			Free_Static(item);
		}
	}
}


/// <summary>
/// Counts the static sounds of the kinds the mask names that are still playing or waiting to.
/// </summary>
int Static_Sounds_Active(int mask)
{
	int count = 0;
	for (int i = 0; i < STATIC_SOUND_MAX; i++) {
		if (_statics[i].Voc != VOC_NONE && (_statics[i].Type & mask) != 0) {
			count++;
		}
	}
	return(count);
}


// Only looping items travel: a one-shot is over by the time a save matters.
void Static_Sounds_Serialize(SaveStreamClass & stream)
{
	int count = 0;
	if (stream.Is_Saving()) {
		for (int i = 0; i < STATIC_SOUND_MAX; i++) {
			if (_statics[i].Voc != VOC_NONE && _statics[i].Voc < Vocs.Count() && Vocs[_statics[i].Voc]->Type_Data().Never_Ends()) {
				count++;
			}
		}
	} else {
		for (int i = 0; i < STATIC_SOUND_MAX; i++) {
			Free_Static(_statics[i]);
		}
	}
	stream.Serialize(count);
	if (count < 0 || count > STATIC_SOUND_MAX) {
		stream.Fail();
		return;
	}

	int written = 0;
	for (int i = 0; i < STATIC_SOUND_MAX && written < count; i++) {
		StaticSoundItem & item = _statics[i];
		if (stream.Is_Saving() && (item.Voc == VOC_NONE || item.Voc >= Vocs.Count() || !Vocs[item.Voc]->Type_Data().Never_Ends())) {
			continue;
		}
		int voc = item.Voc;
		stream.Serialize(voc);
		stream.Serialize(item.Position.X);
		stream.Serialize(item.Position.Y);
		stream.Serialize(item.Position.Z);
		stream.Serialize(item.Type);
		if (stream.Is_Loading()) {
			item.Voc = (VocType)voc;
			item.Handle.Clear();
			item.Retry.Reset();
		}
		written++;
	}
}


void Log_Sound_Counts(bool now)
{
	static int last_frame;
	if (!now && Frame >= last_frame && Frame - last_frame < SOUND_COUNT_TICKS) {
		return;
	}
	int const since = last_frame;
	last_frame = Frame;

	std::vector<std::pair<int, VocClass const *>> counts;
	for (int i = 0; i < Vocs.Count(); i++) {
		int const count = Vocs[i]->Type_Data().Take_Start_Count();
		if (count > 0 && Vocs[i]->Type_Data().Volume > 0.0f) {
			counts.emplace_back(count, Vocs[i]);
		}
	}
	// A frame behind the last one is a new or loaded game, so its counts span two games.
	if (Debug_Quiet || counts.empty() || Frame < since) {
		return;
	}
	std::stable_sort(counts.begin(), counts.end(), [](auto const & a, auto const & b) { return(a.first > b.first); });

	// A count asked for by a report or a load names every sound, in lines of SOUND_COUNTS_LOGGED, so one missing from it did not play.
	size_t const logged = now ? counts.size() : std::min(counts.size(), SOUND_COUNTS_LOGGED);
	for (size_t first = 0; first < logged; first += SOUND_COUNTS_LOGGED) {
		std::string line;
		for (size_t i = first; i < std::min(logged, first + SOUND_COUNTS_LOGGED); i++) {
			VocClass const & sound = *counts[i].second;
			line += std::string(i > first ? ", " : "") + sound.Type_Data().Name + " " + std::to_string(counts[i].first) + " (" + sound.Last_Request() + ")";
		}
		DebugString("Sounds: played from frame %d to %d: %s\n", since, Frame, line.c_str());
	}
}


void Sound_Effect_AI(void)
{
	Log_Sound_Counts();
	if (Shellmap_Silent()) {
		return;
	}
	Static_Sounds_AI();
	AmbientSounds.AI();

	for (int i = 0; i < POSITIONAL_MAX; i++) {
		PositionalSound & entry = _positional[i];
		if (entry.Handle.Is_Null()) {
			continue;
		}
		AudioEventTypeClass const * type = entry.Handle.Type();
		if (type == nullptr) {
			entry.Handle.Clear();
			continue;
		}
		int pan;
		float volume = Calculate_Volume_And_Pan(entry.Position, *type, pan);
		if (volume <= 0.0f) {
			entry.Handle.Stop();
			entry.Handle.Clear();
			continue;
		}
		if (std::fabs(volume - entry.Level) > 0.01f || pan != entry.Pan) {
			entry.Handle.Retarget(Effect_Level(volume), Pan_Level(pan));
			entry.Level = volume;
			entry.Pan = pan;
		}
	}
}


void Stop_All_Sound_Effects(int fadems)
{
	for (int i = 0; i < POSITIONAL_MAX; i++) {
		_positional[i].Handle.Clear();
	}
	for (int i = 0; i < STATIC_SOUND_MAX; i++) {
		Free_Static(_statics[i]);
	}
	AmbientSounds.Clear();
	if (AudioEngine.Is_Available()) {
		AudioEngine.Events().Stop_Group(AUDIO_GROUP_SFX, fadems);
		AudioEngine.Events().Stop_Group(AUDIO_GROUP_UNIT_VOICE, fadems);
	}
}


bool Modern_Sound_Mix_In_Force(void)
{
	return(SoundMixForce != FORCE_NONE ? SoundMixForce != 0 : Options.SoundMix == SOUND_MIX_MODERN);
}


bool Speech_Duck_In_Force(void)
{
	return(DuckEffectsForce != FORCE_NONE ? DuckEffectsForce != 0 : Options.DuckEffects);
}


bool Sound_Mix_Forced(void)
{
	return(SoundMixForce != FORCE_NONE);
}


bool Speech_Duck_Forced(void)
{
	return(DuckEffectsForce != FORCE_NONE);
}


void Apply_Sound_Mix(void)
{
	AudioEngine.Set_Modern_Mix(Modern_Sound_Mix_In_Force());
	AudioEngine.Set_Speech_Duck(Speech_Duck_In_Force());
}


// Names each sample of the sound list that no archive has in the debug log, as Phobos does for the makers of a mod.
void Log_Missing_Samples(void)
{
	std::set<std::string> names;
	for (int index = 0; index < Vocs.Count(); index++) {
		AudioEventTypeClass const & type = Vocs[index]->Type;
		for (unsigned sound = 0; sound < type.SoundCount; sound++) {
			if (type.Sounds[sound][0] != '\0' && names.insert(Upper(type.Sounds[sound])).second && !AudioEngine.Has_Sample(type.Sounds[sound])) {
				DebugString("Audio: sample %s of sound %s is missing\n", type.Sounds[sound], type.Name);
			}
		}
	}
}


/// <summary>
/// Creates the master sound effect list from the rules.
/// This routine reads the channel budget and the defaults, then fetches every sound named
/// in the sound list section, creating a sound effect for any that does not exist yet, and
/// lets each one fill itself in from its own section.
/// </summary>
/// <param name="ini">The rules database to fetch the sound list from.</param>
void Init_Vocs(CCINIClass const &ini)
{
	char const * const SECTION = "SoundList";

	AudioEngine.Set_Channels(VocClass::Read_Channels(ini, DEFAULT_CHANNELS));
	VocClass::Read_Defaults(ini, VocClass::Defaults);

	std::string mix;
	std::string duck;
	VocClass::Read_Mix_Choices(ini, mix, duck);
	SoundMixForce = (_stricmp(mix.c_str(), "Modern") == 0) ? 1 : (_stricmp(mix.c_str(), "Classic") == 0) ? 0 : FORCE_NONE;
	DuckEffectsForce = Force_Choice(duck);
	Apply_Sound_Mix();

	if (ini.Is_Present(SECTION)) {
		int count = ini.Entry_Count(SECTION);
		for (int i = 0; i < count; i++) {
			char name[32];
			if (ini.Get_String(SECTION, ini.Get_Entry(SECTION, i), "", name, sizeof(name)) != 0) {

				VocClass *voc = NULL;
				VocType type = VocClass::From_Name(name);
				if (type == VOC_NONE) {
					voc = new VocClass(name);
				} else {
					voc = Vocs[type];
				}
				voc->Fill_In(ini);
			}
		}
	}
	Log_Missing_Samples();
}


/// <summary>
/// Destroys every sound effect in the master sound list.
/// This routine is used when shutting the game down or before the sound list is rebuilt
/// from a fresh set of rules.
/// </summary>
void Free_Vocs(void)
{
	Stop_All_Sound_Effects();
	while (Vocs.Count() > 0) {
		VocClass *voc = Vocs[0];
		delete voc;
	}
}


/***********************************************************************************************
 * Voc_From_Name -- Fetch VocType from ASCII name specified.                                   *
 *                                                                                             *
 *    This will find the corresponding VocType from the ASCII string specified. It does this   *
 *    by finding a root filename that matches the string.                                      *
 *                                                                                             *
 * INPUT:   name  -- Pointer to the ASCII string that will be converted into a VocType.        *
 *                                                                                             *
 * OUTPUT:  Returns with the VocType that matches the string specified. If no match could be   *
 *          found, then VOC_NONE is returned.                                                  *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/06/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
VocType VocClass::From_Name(char const * name)
{
	if (name == NULL) return(VOC_NONE);

	for (VocType voc = VOC_FIRST; voc < Vocs.Count(); voc = VocType(voc + 1)) {
		if (stricmp(name, Vocs[voc]->Name) == 0) {
			return(voc);
		}
	}

	return(VOC_NONE);
}


/// <summary>
/// Fetches the sound effect that matches the ASCII name specified.
/// This routine is used when reading sound assignments out of the rules, where a sound is
/// named by the root of its filename. The placeholder "none" name is recognized as meaning
/// no sound at all.
/// </summary>
/// <param name="name">Pointer to the ASCII name of the sound effect to find.</param>
/// <returns>Returns with a pointer to the matching sound effect. Otherwise, NULL is
/// returned.</returns>
VocClass * VocClass_From_Name(char const * name)
{
	if (name == NULL) return(NULL);

	if (!strcmpi(name, "<none>")) return(NULL);

	for (VocType voc = VOC_FIRST; voc < Vocs.Count(); voc = VocType(voc + 1)) {
		if (stricmp(name, Vocs[voc]->Name) == 0) {
			return(Vocs[voc]);
		}
	}

	return(NULL);
}


/***********************************************************************************************
 * Voc_Name -- Fetches the name for the sound effect.                                          *
 *                                                                                             *
 *    This routine returns the descriptive name of the sound effect. Currently, this is just   *
 *    the root of the file name.                                                               *
 *                                                                                             *
 * INPUT:   voc   -- The VocType that the corresponding name is requested.                     *
 *                                                                                             *
 * OUTPUT:  Returns with a pointer to the text string the represents the sound effect.         *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/06/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
char const * Voc_Name(VocType voc)
{
	if (Is_Known_Voc(voc)) {
		return(Vocs[voc]->Name);
	}
	return("<none>");
}


int Voc_Count(void)
{
	return(Vocs.Count());
}


AudioEventTypeClass const * Voc_Type_Data(VocType voc)
{
	return(Is_Known_Voc(voc) ? &Vocs[voc]->Type_Data() : nullptr);
}


void VocClass::Note_Request(std::source_location const & from, Coord const * coord)
{
	RequestedFrom = from;
	RequestedAt = coord != nullptr ? std::optional<Cell>(coord->As_Cell()) : std::nullopt;
}


std::string VocClass::Last_Request(void) const
{
	std::string text = std::filesystem::path(RequestedFrom.file_name()).filename().string() + ":" + std::to_string(RequestedFrom.line());
	if (RequestedAt) {
		text += " at " + std::to_string(RequestedAt->X) + "," + std::to_string(RequestedAt->Y);
	}
	return(text);
}


/// <summary>
/// Fetches the sound effect number of this sound.
/// This is the inverse of the master sound list lookup -- it recovers the VocType that the
/// rest of the game uses to refer to this sound.
/// </summary>
/// <returns>Returns with the VocType of this sound, or VOC_NONE if it is not
/// registered.</returns>
VocType VocClass::Voc_Type(void)
{
	for (int index = 0; index < Vocs.Count(); index++) {
		if (Vocs[index] == this) {
			return(VocType)(index);
		}
	}
	return(VOC_NONE);
}


/// <summary>
/// Checks whether this sound effect may be played at all.
/// A sound is playable while the game was not started quiet and it names at least one
/// sample; whether that sample exists is found out when it is first played.
/// </summary>
/// <returns>bool; Can this sound be played?</returns>
bool VocClass::Can_Play(void) const
{
	return(!Debug_Quiet && Type.SoundCount > 0);
}
