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

#pragma once

#include "audio/audioevent.h"
#include "audio/audiohandle.h"
#include "coord.h"

#include "voc.hh"

#include <optional>
#include <source_location>
#include <string>

class CCINIClass;
class INIClass;
class SaveStreamClass;
class VocClass;

// Pan runs from -100 at the left to 100 at the right.
enum { SOUND_PAN_CENTER = 0 };

void Init_Vocs(CCINIClass const &ini);
void Free_Vocs(void);

// The value vocabulary of SOUND.INI, shared with the speech table.
int Sound_Parse_Priority(char const * text, int fallback);
float Sound_Parse_Volume(char const * text, float fallback);
unsigned Sound_Parse_Type(char const * text, unsigned fallback);
unsigned Sound_Parse_Control(char const * text, unsigned fallback);

// One or two numbers, in milliseconds, or seconds when written with a point.
bool Sound_Parse_Delay(char const * text, int & low, int & high);

// One or two percentages. A single value spans -v..v for a pitch shift and
// -v..0 for a volume shift.
bool Sound_Parse_Shift(char const * text, bool attenuate, int & low, int & high);

// A sound with no place in the world. With a handle, a live event of the same
// sound is re-aimed instead of a second one starting; one of another sound is
// stopped first. The group picks the option slider the sound follows.
// The last argument of this and the calls below is the caller, which Log_Sound_Counts names; leave it out.
AudioHandle Sound_Effect(VocType voc, float volume = 1.0f, int pan = SOUND_PAN_CENTER, AudioHandle * handle = nullptr, AudioGroupType group = AUDIO_GROUP_SFX,
	std::source_location const & from = std::source_location::current());

// A sound at a place in the world, attenuated and panned by where that place
// is on screen, and kept so while it plays.
AudioHandle Sound_Effect(VocType voc, Coord const & coord, AudioHandle * handle = nullptr, AudioGroupType group = AUDIO_GROUP_SFX,
	std::source_location const & from = std::source_location::current());

// A unit or building voice response, with no place or at a place. It follows the
// Unit voices option rather than the sound effects option.
AudioHandle Unit_Voice_Effect(VocType voc, std::source_location const & from = std::source_location::current());
AudioHandle Unit_Voice_Effect(VocType voc, Coord const & coord, std::source_location const & from = std::source_location::current());

// A sound at a place, like the one above, but its level and pan are set once, when it starts,
// and it is not tracked as the view moves. An endless loop plays until its handle ends it.
AudioHandle Sound_Effect_Fixed(VocType voc, Coord const & coord, AudioHandle * handle = nullptr, std::source_location const & from = std::source_location::current());

// Spoken responses; the sound effect option does not scale them.
AudioHandle Voice_Sound_Effect(VocType voc, float volume = 1.0f, std::source_location const & from = std::source_location::current());

// Keeps a placed sound going while its place is in range: re-aims a live one,
// stops one that scrolled away, and starts one that is not playing. With
// start, any sound starts with its attack; without it only an endless loop
// comes back, and without its attack.
AudioHandle Play_If_In_Range(VocType voc, Coord const & coord, AudioHandle * handle, bool start = false, std::source_location const & from = std::source_location::current());

// Asks for the placed sound each tick, as Play_If_In_Range does, except that a sound the mixer refused or cut
// as soon as it started waits RETRY_TICKS before it is asked for again. Keep one per placed sound.
class PlacedSoundRetry
{
	public:
		enum { RETRY_TICKS = 8 };

		AudioHandle Play(VocType voc, Coord const & coord, AudioHandle * handle, bool start = false, std::source_location const & from = std::source_location::current());
		void Reset(void) { *this = PlacedSoundRetry(); }

	private:
		enum { NOT_STARTED = -1000000 };

		int StartFrame = NOT_STARTED;
		int RetryFrame = 0;
};

// Re-aims a sound that follows an object at coord with Play_If_In_Range, and logs the place when
// sound logging is on. An endless loop that has ended starts again without its attack; a one-shot stays ended
// (AudioController::PlayEvent, 0x750D40).
void Follow_Sound(VocType voc, Coord const & coord, AudioHandle * handle, std::source_location const & from = std::source_location::current());

// Starts a placed sound as gamemd's VocClass::PlayAt does: a live sound of another type is
// stopped first, and a live sound of this type is re-aimed rather than doubled.
AudioHandle Start_Placed_Sound(VocType voc, Coord const & coord, AudioHandle * handle, std::source_location const & from = std::source_location::current());

// Does the sound loop until it is stopped?
bool Voc_Never_Ends(VocType voc);

// Is a sound of this type loud enough to hear at the place?
bool Voc_Audible_At(VocType voc, Coord const & coord);

// The level, 0..1, a sound of this type has at the place, and its pan.
float Calculate_Volume_And_Pan(Coord const & coord, AudioEventTypeClass const & type, int & pan);

// Once per game tick.
void Sound_Effect_AI(void);

// Writes the sounds played most since the last such line to the debug log, each with the source line and cell that asked for it
// last. Call it once a frame: it writes every SOUND_COUNT_TICKS frames, or at once with now.
enum { SOUND_COUNT_TICKS = 1800 };
void Log_Sound_Counts(bool now = false);

void Stop_All_Sound_Effects(int fadems = 0);

// Gives the engine the sound mix and the speech duck in force: the sound INI's [General] SoundMix= and
// DuckEffects= when it sets them, otherwise the player's SoundMix and DuckEffects options.
void Apply_Sound_Mix(void);
bool Modern_Sound_Mix_In_Force(void);
bool Speech_Duck_In_Force(void);
// The sound INI sets the mix or the duck, so the player's option does not apply.
bool Sound_Mix_Forced(void);
bool Speech_Duck_Forced(void);

// Sounds fixed at a place on the map, kept while the view scrolls over them.
// A looping one plays whenever its place is in range and travels with a save;
// a one-shot plays once if its place is in range when it is placed.
enum { STATIC_SOUND_TRIGGER = 1 };
void Static_Sound(VocType voc, Coord const & coord, int type);
void Static_Sounds_Stop(Coord const & coord, int mask);
int Static_Sounds_Active(int mask);
void Static_Sounds_Serialize(SaveStreamClass & stream);

VocClass * VocClass_From_Name(char const * name);
char const * Voc_Name(VocType voc);

// The sound list's length; a VocType counts from zero to one less.
int Voc_Count(void);

// The sound list entry's settings, or null for an entry the list does not hold.
AudioEventTypeClass const * Voc_Type_Data(VocType voc);

// While set, every sound effect started is written to the debug log; tests use it.
extern bool LogSoundEffects;

/***************************************************************************
**	Controls what special effects may occur on the sound effect.
*/
enum ContextType {
	IN_NOVAR,			// No variation or alterations allowed.
	IN_VAR				// Infantry variance response modification.
};

class VocClass
{
	public:
		VocClass(const char *filename);
		~VocClass(void);

		bool Fill_In(CCINIClass const &ini);

		// The engine's defaults with the file's [Defaults] section applied over them.
		static void Read_Defaults(INIClass const & ini, AudioEventTypeClass & defaults);

		// [General] Channels=, or the fallback, clamped to what the engine can hold.
		static int Read_Channels(INIClass const & ini, int fallback);

		// [General] SoundMix= and DuckEffects= as written, empty when absent.
		static void Read_Mix_Choices(INIClass const & ini, std::string & mix, std::string & duck);

		// Fills the type from [section], taking every key the section omits from the
		// defaults. Returns false when the section is absent; the type is then the
		// defaults named after the section, with the section name as its one sound.
		static bool Read_Type(INIClass const & ini, char const * section, AudioEventTypeClass const & defaults, AudioEventTypeClass & type);

		bool Can_Play(void) const;
		AudioHandle Play(float vol, int pan = SOUND_PAN_CENTER, bool no_attack = false, AudioGroupType group = AUDIO_GROUP_SFX);
		AudioHandle Play_Voice(float vol);

		// What asked for this sound last; coord is null for a sound with no place.
		void Note_Request(std::source_location const & from, Coord const * coord);
		std::string Last_Request(void) const;

		VocType Voc_Type(void);
		AudioEventTypeClass const & Type_Data(void) const { return(Type); }

		static VocType From_Name(char const * name);
		friend VocClass *VocClass_From_Name(char const * name);
		friend char const * Voc_Name(VocType voc);
		friend void Log_Missing_Samples(void);

		// The [Defaults] section, as read by Init_Vocs.
		static AudioEventTypeClass Defaults;

	private:
		char 				Name[256];			// Digitized voice file name.
		AudioEventTypeClass Type;
		bool				ReportedSilent = false;	// The debug log has said that the sound names no sample.
		std::source_location RequestedFrom;
		std::optional<Cell>	RequestedAt;
};
