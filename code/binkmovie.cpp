/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "binkmovie.h"

#include "_keyboar.h"
#include "_rect.h"
#include "_surface.h"
#include "_xmouse.h"
#include "audio/audioengine.h"
#include "audio/audiomovieclock.h"
#include "audio/audiostream.h"
#include "autotest.h"
#include "bink/binkaudio.h"
#include "bink/binkfile.h"
#include "bink/binkrgb.h"
#include "bink/binkvideo.h"
#include "ccfile.h"
#include "data.h"
#include "dbgprint.h"
#include "dsurface.h"
#include "fnv.h"
#include "globals.h"
#include "goptions.h"
#include "gscreen.h"
#include "monotonic.h"
#include "movies.h"
#include "movieskip.h"
#include "radar.h"
#include "scenario.h"
#include "sdl/sdlwindow.h"
#include "surface.h"
#include "ui/uiscript.h"
#include "video.h"
#include "win.h"

#include <algorithm>
#include <chrono>
#include <optional>
#include <string>
#include <thread>
#include <vector>

namespace
{

// How long a stop waits for the mixer to let go of the movie's stream.
constexpr int STOP_WAIT_MS = 250;

// The clock the picture follows counts in milliseconds.
constexpr unsigned CLOCK_RATE = 1000;

bool Playing = false;


// Decodes a movie's sound track into an engine stream. Fill runs on the feeder thread once the
// stream is attached, and on the caller's thread before.
class BinkAudioProducerClass : public AudioStreamProducerClass
{
	public:
		bool Open(BinkFileClass const & file, int track) { return(Decoder.Open(file, track)); }
		unsigned Rate(void) const { return(Decoder.Rate()); }
		unsigned Channels(void) const { return(Decoder.Channels()); }

		bool Fill(AudioStreamClass & stream) override
		{
			unsigned const channels = Decoder.Channels();
			while (true) {
				if (Used < Pending.size()) {
					unsigned const frames = (unsigned)((Pending.size() - Used) / channels);
					unsigned const written = stream.Ring.Write(Pending.data() + Used, frames);
					Used += (std::size_t)written * channels;
					if (written < frames) {
						return(true);
					}
				}
				Pending.clear();
				Used = 0;
				if (!Decoder.Decode_Next_Packet(Pending)) {
					return(false);
				}
			}
		}

		void Close(void) override {}
		unsigned Min_Ring_Frames(void) const override { return(1); }

	private:
		BinkAudioDecoderClass Decoder;
		std::vector<std::int16_t> Pending;
		std::size_t Used = 0;
};


// The movie's sound through the engine's mixer, and the clock the picture follows: the sound heard
// so far, or the wall clock for a movie without sound or while its sound has run out.
class MovieSoundClass
{
	public:
		~MovieSoundClass(void) { Stop(); }

		// Starts the sound track. Returns false, leaving the movie silent, when there is nothing to play.
		bool Start(BinkFileClass const & file, char const * name)
		{
			WallStart = Monotonic_Milliseconds();
			if (!AudioEngine.Is_Available() || file.Audio_Track_Count() == 0) {
				return(false);
			}
			if (!Producer.Open(file, 0)) {
				DebugString("BINK %s: the sound track cannot be decoded\n", name);
				return(false);
			}
			// The Movies slider and the master level apply in the mixer, so a movie at level zero, as in a
			// scripted test, still follows its silent sound track.
			DebugString("BINK %s: sound %u Hz, %u channels, movie level %.2f\n", name, Producer.Rate(), Producer.Channels(),
				AudioEngine.Master_Gain() * AudioEngine.Group_Gain(AUDIO_GROUP_MOVIE));
			Slot = AudioEngine.Acquire_Stream_Slot(&Stream);
			if (Slot < 0) {
				DebugString("BINK %s: no free stream for the sound track\n", name);
				return(false);
			}
			unsigned const rate = Producer.Rate();
			if (!Stream->Init(rate / 2, Producer.Channels(), rate)) {
				Release();
				return(false);
			}
			Stream->Reset();
			unsigned const latency = (unsigned)((std::uint64_t)AudioEngine.Device_Latency_Frames() * rate / AUDIO_MIX_RATE);
			Clock.Reset(rate, 0, latency, CLOCK_RATE);
			Producer.Fill(*Stream);
			if (!AudioEngine.Feeder_Ref().Attach((unsigned)Slot, Stream, &Producer)) {
				Release();
				return(false);
			}
			Attached = true;
			Handle = AudioEngine.Events().Start_Stream(Stream, AUDIO_GROUP_MOVIE, 1.0f, 0.0f);
			if (Handle.Is_Null()) {
				Stop();
				return(false);
			}
			return(true);
		}

		void Stop(void)
		{
			if (Attached) {
				AudioEngine.Feeder_Ref().Detach((unsigned)Slot);
				Attached = false;
			}
			if (!Handle.Is_Null()) {
				AudioEngine.Events().Stop(Handle);
				if (!AudioEngine.Wait_Finished(Handle, STOP_WAIT_MS)) {
					DebugString("BINK movie voice did not stop in time\n");
				}
				Handle.Clear();
			}
			Release();
		}

		void Pause(void)
		{
			if (Paused) {
				return;
			}
			Paused = true;
			PauseStart = Monotonic_Milliseconds();
			if (!Handle.Is_Null()) {
				AudioEngine.Events().Pause(Handle);
				Clock.Pause();
			}
		}

		void Resume(void)
		{
			if (!Paused) {
				return;
			}
			Paused = false;
			PausedFor += Monotonic_Milliseconds() - PauseStart;
			if (!Handle.Is_Null()) {
				Clock.Resume((unsigned long)Wall());
				AudioEngine.Events().Resume(Handle);
			}
		}

		// Milliseconds of the movie played.
		std::int64_t Now(void)
		{
			if (Handle.Is_Null()) {
				return(Wall() - PausedFor);
			}
			return((std::int64_t)Clock.Ticks(Stream->Frames_Consumed(), 0, (unsigned long)Wall()));
		}

	private:
		std::int64_t Wall(void) const { return(Monotonic_Milliseconds() - WallStart); }

		void Release(void)
		{
			if (Slot >= 0) {
				AudioEngine.Release_Stream_Slot(Slot);
				Slot = -1;
				Stream = nullptr;
			}
		}

		BinkAudioProducerClass Producer;
		AudioMovieClockClass Clock;
		AudioStreamClass * Stream = nullptr;
		AudioHandle Handle;
		int Slot = -1;
		bool Attached = false;
		bool Paused = false;
		std::int64_t WallStart = 0;
		std::int64_t PauseStart = 0;
		std::int64_t PausedFor = 0;
};


// Reads the whole movie into data, logging when the file is there but cannot be read in full.
bool Load_Movie_Data(char const * name, std::vector<unsigned char> & data)
{
	CCFileClass file(name);
	if (!file.Is_Available()) {
		return(false);
	}
	if (!Read_File_Bytes(file, data)) {
		DebugString("BINK %s: could not read the whole movie\n", name);
		return(false);
	}
	return(true);
}


BinkPixelFormatType Pixel_Format(Surface const & surface)
{
	if (surface.Bytes_Per_Pixel() == 4) {
		return(BINK_PIXELS_XRGB8888);
	}
	return((DSurface::Get_Primary_Color_Mode() == COLORMODE_555) ? BINK_PIXELS_555 : BINK_PIXELS_565);
}


// A hash of the visible part of the Y, U and V planes, which tests compare with the hash of the same frame
// decoded elsewhere.
std::uint32_t Picture_Hash(BinkFileClass const & file, BinkVideoDecoderClass const & video)
{
	std::uint32_t hash = FNV_BASIS;
	for (int plane = BINK_PLANE_Y; plane <= BINK_PLANE_V; plane++) {
		int const shift = plane == BINK_PLANE_Y ? 0 : 1;
		int const width = (file.Width() + shift) >> shift;
		int const height = (file.Height() + shift) >> shift;
		for (int row = 0; row < height; row++) {
			hash = Fnv_Add_Bytes(hash, video.Plane((BinkPlaneType)plane) + (std::ptrdiff_t)row * video.Stride((BinkPlaneType)plane), width);
		}
	}
	return(hash);
}


std::int64_t Frame_Time(BinkFileClass const & file, int frame)
{
	return((std::int64_t)frame * CLOCK_RATE * file.Rate_Denominator() / file.Rate_Numerator());
}


// Decodes and shows frames on time until the movie ends or the player skips it, pausing while the game
// is out of focus (unless the player or a mod keeps movies playing, Keep_Movies_Playing_In_Background). A frame that is already late when the next one is due is decoded but not shown.
void Play_Frames(char const * name, BinkFileClass const & file, BinkVideoDecoderClass & video, MovieSoundClass & sound, Surface * draw, Rect const & area, Rect const & source)
{
	BinkPixelFormatType const format = Pixel_Format(*draw);
	int const frames = file.Frame_Count();
	int frame = 0;
	bool paused = false;
	while (frame < frames) {
		Main_Window_Pump_Events();
		if (MovieSkip::Idle() || UIScript_Fullscreen_Tick()) {
			break;
		}

		if (!GameInFocus && !Keep_Movies_Playing_In_Background()) {
			if (!paused) {
				paused = true;
				DebugString("BINK %s: paused out of focus\n", name);
			}
			sound.Pause();
			std::this_thread::sleep_for(std::chrono::milliseconds(33));
			continue;
		}
		paused = false;
		sound.Resume();

		std::int64_t const now = sound.Now();
		if (now < Frame_Time(file, frame)) {
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
			continue;
		}

		if (!video.Decode_Next_Frame()) {
			DebugString("BINK frame %d could not be decoded\n", frame);
		}
		frame++;
		if (frame < frames && now >= Frame_Time(file, frame)) {
			continue;
		}

		{
			SurfaceLock const lock(*draw);
			if (lock.Is_Valid()) {
				Bink_Copy_Picture(video, file.Width(), file.Height(), lock.As<void>(), draw->Stride(), format);
			}
		}
		VisibleSurface->Blit_From(area, *draw, source);
		MovieSkip::Draw_Overlay(*VisibleSurface, area);
		Video_Present_If_Dirty();
	}

	if (frame < frames) {
		DebugString("BINK %s: skipped\n", name);
	} else {
		DebugString("BINK %s: ended after %d frames, picture hash %08x\n", name, frames, Picture_Hash(file, video));
	}
}

}


bool Bink_Is_Playing(void)
{
	return(Playing);
}


/// <summary>
/// Plays a Bink (.BIK) movie from the game's files, returning when it ends or the player skips it.
/// The movie is shown the way the VQA movies are: centered, or stretched to the screen when movie
/// stretching is on. A movie larger than the screen is cropped to its middle unless it is stretched.
/// Its sound plays through the engine's mixer in the Movies group, and the picture keeps time with it.
/// </summary>
/// <returns>false when nothing could be played: the movie is missing or is not a Bink 1 movie.</returns>
bool Bink_Play(char const * name)
{
	if (Playing) {
		return(false);
	}

	std::vector<unsigned char> data;
	if (!Load_Movie_Data(name, data)) {
		return(false);
	}

	BinkFileClass file;
	if (!file.Open(std::move(data))) {
		DebugString("BINK %s: not a movie we can play (%s)\n", name, file.Error().c_str());
		return(false);
	}
	int const width = file.Width();
	int const height = file.Height();
	DebugString("BINK %s: %dx%d, %d frames at %u/%u\n", name, width, height, file.Frame_Count(), file.Rate_Numerator(), file.Rate_Denominator());

	BinkVideoDecoderClass video;
	video.Open(file);

	HiddenSurface->Fill(0);
	Update_Visible_Surface(HiddenSurface);

	// A movie that fits the hidden surface is drawn into it. A larger one, such as an 800x600 movie at
	// 640x480, is drawn into a surface of its own size.
	Surface * draw = HiddenSurface;
	std::optional<DSurface> frame;
	if (width > draw->Get_Width() || height > draw->Get_Height()) {
		frame.emplace(width, height);
		draw = &*frame;
	}

	// Without stretching, a movie that fits the screen is centred and a larger one is cropped to its middle.
	// The source and the area then have the same size, and both lie inside their surfaces.
	int const shown_width = std::min(width, VisibleRect.Width);
	int const shown_height = std::min(height, VisibleRect.Height);
	Rect source((width - shown_width) / 2, (height - shown_height) / 2, shown_width, shown_height);
	Rect area((VisibleRect.Width - shown_width) / 2, (VisibleRect.Height - shown_height) / 2, shown_width, shown_height);
	if (DSurface::AllowStretchBlits && Options.StretchMovies) {
		double const scale = std::min((double)VisibleRect.Width / width, (double)VisibleRect.Height / height);
		area.Width = (int)(width * scale);
		area.Height = (int)(height * scale);
		area.X = (VisibleRect.Width - area.Width) / 2;
		area.Y = (VisibleRect.Height - area.Height) / 2;
		source = Rect(0, 0, width, height);
		DebugString("Stretching movie %dx%d -> %dx%d\n", width, height, area.Width, area.Height);
	}

	Playing = true;
	Hide_Mouse();
	Keyboard->Clear();

	{
		MovieSoundClass sound;
		sound.Start(file, name);
		Play_Frames(name, file, video, sound, draw, area, source);
	}

	Playing = false;
	Show_Mouse();
	Keyboard->Clear();
	return(true);
}


struct BinkIngameMovieClass::StateType
{
	std::string Name;
	BinkFileClass File;
	BinkVideoDecoderClass Video;
	MovieSoundClass Sound;
	std::unique_ptr<DSurface> Picture;
	int Frame = 0;
	bool Started = false;
	bool Paused = false;

	// The movie's time in a scripted test, which follows the game's frames.
	std::int64_t TestTime = 0;
	std::int64_t TestClock = 0;

	std::int64_t Now(void);
};


// A scripted test runs faster than the clock, so its movies count game frames, and one frame of the movie for
// each draw while the movie holds the game.
std::int64_t BinkIngameMovieClass::StateType::Now(void)
{
	if (!AutoTest_Active()) {
		return(Sound.Now());
	}
	std::int64_t const clock = RadarClockClass().Milliseconds();
	if (Game_Hold_Is_On()) {
		TestTime = std::max(TestTime, Frame_Time(File, Frame));
	} else {
		TestTime += clock - TestClock;
	}
	TestClock = clock;
	return(TestTime);
}


BinkIngameMovieClass::BinkIngameMovieClass(void) = default;
BinkIngameMovieClass::~BinkIngameMovieClass(void) = default;


bool BinkIngameMovieClass::Open(char const * name)
{
	State.reset();
	std::vector<unsigned char> data;
	if (!Load_Movie_Data(name, data)) {
		return(false);
	}
	std::unique_ptr<StateType> state = std::make_unique<StateType>();
	state->Name = name;
	if (!state->File.Open(std::move(data)) || !state->Video.Open(state->File)) {
		DebugString("BINK %s: not a movie we can play (%s)\n", name, state->File.Error().c_str());
		return(false);
	}
	State = std::move(state);
	return(true);
}


bool BinkIngameMovieClass::Advance(bool & finished)
{
	finished = State == nullptr;
	if (finished || State->Paused || !GameInFocus) {
		return(false);
	}

	StateType & movie = *State;
	int const frames = movie.File.Frame_Count();
	if (!movie.Started) {
		movie.Started = true;
		movie.TestClock = RadarClockClass().Milliseconds();
		movie.Picture = std::make_unique<DSurface>(movie.File.Width(), movie.File.Height());
		DebugString("BINK %s: plays in the radar from game frame %d, %dx%d, %d frames\n", movie.Name.c_str(), ::Frame, movie.File.Width(), movie.File.Height(), frames);
		movie.Sound.Start(movie.File, movie.Name.c_str());
	}

	std::int64_t const now = movie.Now();
	bool decoded = false;
	while (movie.Frame < frames && now >= Frame_Time(movie.File, movie.Frame)) {
		if (!movie.Video.Decode_Next_Frame()) {
			DebugString("BINK frame %d could not be decoded\n", movie.Frame);
		}
		movie.Frame++;
		decoded = true;
	}
	if (decoded) {
		SurfaceLock const lock(*movie.Picture);
		if (lock.Is_Valid()) {
			Bink_Copy_Picture(movie.Video, movie.File.Width(), movie.File.Height(), lock.As<void>(), movie.Picture->Stride(), Pixel_Format(*movie.Picture));
		}
	}

	finished = movie.Frame >= frames && now >= Frame_Time(movie.File, frames);
	if (finished) {
		DebugString("BINK %s: ended in the radar at game frame %d after %d frames, picture hash %08x\n", movie.Name.c_str(), ::Frame, frames, Picture_Hash(movie.File, movie.Video));
	}
	return(decoded);
}


void BinkIngameMovieClass::Draw(Surface & surface, Rect const & area) const
{
	if (State != nullptr && State->Picture != nullptr && State->Frame > 0) {
		surface.Blit_From(area, *State->Picture, State->Picture->Get_Rect());
	}
}


void BinkIngameMovieClass::Pause(void)
{
	if (State != nullptr) {
		State->Paused = true;
		if (State->Started) {
			State->Sound.Pause();
		}
	}
}


void BinkIngameMovieClass::Resume(void)
{
	if (State != nullptr) {
		State->Paused = false;
		if (State->Started) {
			State->Sound.Resume();
		}
	}
}


bool BinkIngameMovieClass::Is_Paused(void) const
{
	return(State != nullptr && State->Paused);
}


int BinkIngameMovieClass::Width(void) const
{
	return(State != nullptr ? State->File.Width() : 0);
}


int BinkIngameMovieClass::Height(void) const
{
	return(State != nullptr ? State->File.Height() : 0);
}
