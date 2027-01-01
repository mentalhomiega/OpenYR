/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The engine the game talks to: owns the device, mixer, feeder, sample cache
// and event pool, hands out streams, and answers the handle methods. Every
// member runs on the game thread.

#pragma once

#include "audio/audiodefs.hh"
#include "audio/audioevent.h"
#include "audio/audiohandle.h"
#include "audio/audiomixer.h"
#include "audio/audiosample.h"
#include "audio/audiostream.h"
#include "audio/audiowav.h"

#include <chrono>
#include <cstdint>
#include <memory>
#include <set>
#include <string>

class AudioDeviceClass;


class AudioEngineClass
{
	public:
		AudioEngineClass(void);
		~AudioEngineClass(void);

		AudioEngineClass(AudioEngineClass const &) = delete;
		AudioEngineClass & operator=(AudioEngineClass const &) = delete;

		// Opens the output device and starts the threads. Without a device every
		// other member is a no-op and Is_Available stays false. Both are idempotent
		// and End is safe from an emergency exit.
		bool Init(void);
		void End(void);
		bool Is_Available(void) const { return(Available); }

		AudioHandle Play_Event(AudioEventTypeClass const & type, AudioGroupType group, float volume, float pan, bool noattack = false);

		// An AUD in memory; its header supplies the size. The data is decoded into
		// the cache, so the caller may free it once the call returns.
		AudioHandle Play_Sample(void const * aud, AudioGroupType group, float volume, int priority = 255);

		// Plays a file through the game's file layer without loading it whole.
		AudioHandle Open_Stream(char const * filename, AudioGroupType group, float volume, bool loop);

		// Stops a stream and returns once its file is closed, so the archive it
		// came from may be released afterwards. Stops one already fading out as well.
		void Stop_Stream(AudioHandle handle);

		// Whether a stream starts over at its file's end. Switching it on after the
		// stream read to the end does not bring the stream back.
		void Set_Stream_Loop(AudioHandle handle, bool loop);

		// Seconds a file would play, or zero when it is missing, states no length,
		// or states more than a day.
		static float Stream_Seconds(char const * filename);

		// Whether the file opens and states a format the decoders handle. A file that
		// cannot be read, is empty, or is not audio gives false.
		static bool Can_Decode(char const * filename);

		// Finds the file for an extensionless sound name, trying extensions in the
		// sample cache's order and skipping files that do not decode. Returns false,
		// with the name emptied, when none is found.
		// Is there a file for the sample? True while there is no audio at all, when nobody can tell.
		bool Has_Sample(char const * basename);

		static bool Find_Named_File(char const * basename, char * filename, size_t size);

		// Screens that own their sample data address it by pointer.
		bool Is_Sample_Playing(void const * aud) const;
		void Stop_Sample_Playing(void const * aud);
		void Set_Sample_Volume(void const * aud, float volume);
		void Release_Sample(void const * aud);

		void Set_Group_Gain(AudioGroupType group, float gain);
		float Group_Gain(AudioGroupType group) const;
		void Set_Duck(AudioGroupType group, float level, int ms);
		void Set_Master_Gain(float gain, int ms = 0);
		float Master_Gain(void) const { return(MasterGain); }
		void Set_Channels(int channels);

		// The modern mix limits the master bus instead of only shaping its peaks, and gives effects and unit
		// voices budgets of their own, AUDIO_MODERN_EFFECT_VOICES and AUDIO_MODERN_UNIT_VOICES. The classic mix
		// shares the [General] Channels= budget between both and soft-clips the sum.
		void Set_Modern_Mix(bool modern);
		bool Modern_Mix(void) const { return(ModernMix); }

		// On, sound effects are lowered while an announcer line or a unit voice given to Duck_Under plays.
		void Set_Speech_Duck(bool on);
		void Duck_Under(AudioHandle handle);

		// Pauses the mix in place, all but the movie group, and resumes it.
		void Focus_Loss(void);
		void Focus_Restore(void);

		void Stop_All(void);

		// Stops every stream and returns once their files are closed, so the
		// archives they read from may be freed afterwards.
		void Stop_All_Streams(void);

		// Once per game tick.
		void Sound_Callback(void);

		AudioEventPoolClass & Events(void) { return(Pool); }
		AudioEventPoolClass const & Events(void) const { return(Pool); }
		AudioSampleCacheClass & Samples(void) { return(Cache); }
		AudioMixerClass & Mixer_Ref(void) { return(Mixer); }
		AudioFeederClass & Feeder_Ref(void) { return(Feeder); }
		unsigned Now_Ms(void) const;

		// A stream slot for a producer the caller drives itself, such as the
		// movie sink. The caller attaches to the feeder, starts the stream
		// event, and gives the slot back once the event is finished.
		int Acquire_Stream_Slot(AudioStreamClass ** stream);
		void Release_Stream_Slot(int slot);

		// Frames of output the device holds beyond what the mixer has rendered.
		unsigned Device_Latency_Frames(void) const;

		// Services the pool until the event has let go of its voice, or ms pass.
		bool Wait_Finished(AudioHandle handle, int ms);

		// Call after turning the audio test log on or off, so the event pool reports to it.
		void Trace_Changed(void);

		// Records the mix into a 16-bit WAV at the mix rate. While recording, the game
		// thread renders the mix instead of the device: each game frame renders the
		// audio of ticks_den / ticks_num seconds, so the recording and the audio clock
		// follow the game frames and nothing reaches the speakers. The master level is
		// lifted to full for the recording only. A movie pauses the recording.
		bool Start_Capture(std::string const & path, unsigned ticks_num, unsigned ticks_den);

		// Ends the recording and writes every sound and stream it played, decoded, to
		// the folder given, so the analysis needs no game files.
		void Stop_Capture(std::string const & soundfolder);
		bool Is_Capturing(void) const { return(Capture.Is_Open()); }

		// Once per pass of the game's callback, with the game frame.
		void Game_Frame(int frame);

		// Writes a sound as the event pool decodes it, or a stream file decoded from
		// its start for at most maxseconds. False when the file is not found.
		bool Dump_Sound(char const * basename, std::string const & path);
		bool Dump_Stream(char const * filename, std::string const & path, float maxseconds);

	private:
		struct StreamSlotClass {
			AudioStreamClass Stream;
			std::unique_ptr<AudioFileStreamProducerClass> Producer;
			AudioHandle Handle;
			std::string File;
			bool InUse = false;
			bool External = false;
		};

		static int Random_Proc(int low, int high, void * context);
		static void Trace_Clock(unsigned & ms, long long & position);
		int Free_Stream_Slot(void) const;
		void Reap_Streams(void);
		void Report_Drops(unsigned dropped);
		void Close_Stream(int slot);
		void Push_Level(AudioCommandType type, AudioGroupType group, float level, float ramp);
		void Apply_Budgets(void);
		void Update_Speech_Duck(void);
		void Push_Duck(AudioGroupType group, float ramp);
		void Trace_Mix(char const * label, AudioMixStatsClass const & stats);
		unsigned Wall_Ms(void) const;
		void Render_Offline(unsigned frames);
		void Enter_Offline(void);
		void Leave_Offline(void);

		std::unique_ptr<AudioDeviceClass> Device;
		AudioMixerClass Mixer;
		AudioFeederClass Feeder;
		AudioSampleCacheClass Cache;
		AudioEventPoolClass Pool;
		std::unique_ptr<AudioAssetReaderClass> Reader;
		std::unique_ptr<AudioClipProviderClass> Provider;
		StreamSlotClass Streams[AUDIO_MAX_STREAMS];
		float GroupGains[AUDIO_GROUP_COUNT];
		float MasterGain = 1.0f;
		int Channels = 16;
		bool ModernMix = false;

		// A group's duck is the duck Set_Duck gives it times the speech duck, which only effects get.
		float Ducks[AUDIO_GROUP_COUNT];
		bool SpeechDuck = false;
		bool SpeechDucked = false;
		AudioHandle DuckHandles[4];
		std::chrono::steady_clock::time_point Epoch;
		unsigned LastDropped = 0;
		unsigned LastDroppedByType[AudioDropLogClass::TYPES] = {};
		unsigned LastDropReport = 0;
		bool Available = false;

		// The mix is paused for a window out of focus, and the pool's request mark from when that began.
		bool FocusLost = false;
		unsigned FocusRequestMark = 0;

		std::unique_ptr<AudioEventObserverClass> Observer;

		// The recording. While Offline the clock is OfflineBase plus the audio
		// rendered; otherwise it is the wall clock plus LiveOffset, so it never
		// steps back when the recording starts, pauses or ends.
		AudioWavWriterClass Capture;
		std::unique_ptr<float[]> CaptureBuffer;
		bool Offline = false;
		unsigned OfflineBase = 0;
		unsigned LiveOffset = 0;
		uint64_t Rendered = 0;
		uint64_t Ticks = 0;
		unsigned TicksNum = 1;
		unsigned TicksDen = 1;
		int LastFrame = 0;
		AudioMixStatsClass CaptureMix;
		unsigned CaptureSecond = 0;
		std::set<std::string> CaptureSounds;
		std::set<std::string> CaptureStreams;
};

extern AudioEngineClass AudioEngine;
