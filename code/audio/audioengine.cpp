/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "audio/audioengine.h"

#include "audio/audiodecode.h"
#include "audio/audiodevice.h"
#include "audio/audiotrace.h"
#include "audio/samplebagset.h"
#include "_rand.h"
#include "ccfile.h"
#include "data.h"
#include "dbgprint.h"
#include "random.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <iterator>
#include <set>
#include <string>
#include <thread>

namespace {

// How long Stop_All_Streams waits for the voices to let go of their rings.
int const STREAM_STOP_WAIT_MS = 250;

// Dropped commands are reported at most this often.
unsigned const DROP_REPORT_MS = 1000;

// A stated length over a day means a damaged file.
double const MAX_STREAM_SECONDS = 86400.0;

// A recording renders at most this many game frames at once, so a frame counter
// that jumps, as when a saved game loads, does not render minutes of audio.
int const MAX_CAPTURE_FRAME_STEP = 60;

// A recording's clock starts on a multiple of the game timer's 16 ms tick, so the announcer's timers, which
// count those ticks of this clock, run out on the same frames every run.
unsigned const CAPTURE_CLOCK_ALIGN_MS = 16;

// The start of a music stream is enough to find it in a recording.
float const STREAM_DUMP_SECONDS = 120.0f;


// A byte source over the game's file layer, so a stream reads loose files and
// archive members alike, a block at a time.
class CCFileByteSourceClass : public AudioByteSourceClass
{
	public:
		explicit CCFileByteSourceClass(char const * filename) :
			File(filename),
			Cursor(0),
			Length(0),
			Opened(false)
		{
			if (File.Is_Available() && File.Open(FileClass::READ)) {
				Opened = true;
				int size = File.Size();
				Length = size > 0 ? (size_t)size : 0;
			}
		}

		~CCFileByteSourceClass(void)
		{
			if (Opened) {
				File.Close();
			}
		}

		bool Is_Open(void) const { return(Opened); }

		size_t Read(void * buffer, size_t bytes) override
		{
			if (!Opened || bytes == 0) {
				return(0);
			}
			int got = File.Read(buffer, (int)bytes);
			if (got < 0) {
				got = 0;
			}
			Cursor += (size_t)got;
			return((size_t)got);
		}

		bool Seek(size_t position) override
		{
			if (!Opened || position > Length) {
				return(false);
			}
			if (File.Seek((int)position, SEEK_SET) != (int)position) {
				return(false);
			}
			Cursor = position;
			return(true);
		}

		size_t Position(void) const override { return(Cursor); }
		size_t Size(void) const override { return(Length); }

	private:
		CCFileClass File;
		size_t Cursor;
		size_t Length;
		bool Opened;
};


// A file of the game's file layer as a byte source read in large blocks, or null when it cannot be opened.
std::unique_ptr<AudioByteSourceClass> Open_File_Source(char const * filename)
{
	std::unique_ptr<CCFileByteSourceClass> file(new CCFileByteSourceClass(filename));
	if (!file->Is_Open()) {
		return(nullptr);
	}
	return(std::unique_ptr<AudioByteSourceClass>(new AudioReadAheadSourceClass(std::move(file))));
}


// A byte source over a file read whole into memory.
class MemoryByteSourceClass : public AudioByteSourceClass
{
	public:
		explicit MemoryByteSourceClass(std::vector<uint8_t> && bytes) : Bytes(std::move(bytes)), Cursor(0) {}

		size_t Read(void * buffer, size_t bytes) override
		{
			size_t const count = std::min(bytes, Bytes.size() - Cursor);
			if (count > 0) {
				std::memcpy(buffer, Bytes.data() + Cursor, count);
				Cursor += count;
			}
			return(count);
		}

		bool Seek(size_t position) override
		{
			if (position > Bytes.size()) {
				return(false);
			}
			Cursor = position;
			return(true);
		}

		size_t Position(void) const override { return(Cursor); }
		size_t Size(void) const override { return(Bytes.size()); }

	private:
		std::vector<uint8_t> Bytes;
		size_t Cursor;
};


class CCFileReaderClass : public AudioAssetReaderClass
{
	public:
		bool Read(char const * filename, std::vector<uint8_t> & bytes) override
		{
			CCFileClass file(filename);
			if (!file.Is_Available()) {
				return(Bags.Read_From_Bag(filename, bytes));
			}
			return(Read_File_Bytes(file, bytes));
		}

		bool Has(char const * filename) override
		{
			return(CCFileClass(filename).Is_Available() || Bags.Has(filename));
		}

	private:
		// Samples for WAV names that no loose file of the same name holds.
		SampleBagSetClass Bags;
};


class CacheProviderClass : public AudioClipProviderClass
{
	public:
		CacheProviderClass(AudioSampleCacheClass & cache, AudioAssetReaderClass & reader) : Cache(cache), Reader(reader) {}

		AudioSampleClass * Acquire(AudioEventTypeClass const & type, unsigned sound) override
		{
			if (sound >= type.SoundCount || type.Sounds[sound][0] == '\0') {
				return(nullptr);
			}
			AudioSampleClass * clip = Cache.Acquire_Named(type.Sounds[sound], Reader);
			if (clip == nullptr && Missing.insert(std::string(type.Sounds[sound])).second) {
				DebugString("Audio: sample %s not found\n", type.Sounds[sound]);
			}
			return(clip);
		}

		void Release(AudioSampleClass * clip) override
		{
			Cache.Release(clip);
		}

	private:
		AudioSampleCacheClass & Cache;
		AudioAssetReaderClass & Reader;
		// Names already reported as missing, so each is logged once.
		std::set<std::string> Missing;
};


// Writes the pool's reports to the audio test log, and while a recording runs
// notes each sound started, for the files written beside the recording.
class EngineObserverClass : public AudioTraceObserverClass
{
	public:
		EngineObserverClass(float const * groupgains, AudioWavWriterClass const & capture, std::set<std::string> & sounds) :
			AudioTraceObserverClass(groupgains),
			Capture(capture),
			Sounds(sounds)
		{
		}

		void Report(AudioEventReportClass const & report) override
		{
			AudioTraceObserverClass::Report(report);
			if (Capture.Is_Open() && report.Fate == AudioEventFate::STARTED) {
				for (unsigned i = 0; i < report.SoundCount; i++) {
					Sounds.insert(report.Sounds[i]);
				}
			}
		}

	private:
		AudioWavWriterClass const & Capture;
		std::set<std::string> & Sounds;
};


// The bytes of a stream file: a loose or archived file read a block at a time,
// or a WAV the sample bag holds, read whole.
std::unique_ptr<AudioByteSourceClass> Open_Stream_Source(char const * filename, AudioAssetReaderClass * reader)
{
	std::unique_ptr<AudioByteSourceClass> file = Open_File_Source(filename);
	if (file != nullptr) {
		return(file);
	}
	// A WAV with no file of its own is read whole from the sample bag, where Yuri's Revenge
	// keeps the announcer's lines.
	std::vector<uint8_t> bytes;
	if (reader == nullptr || !reader->Read(filename, bytes)) {
		return(nullptr);
	}
	return(std::unique_ptr<AudioByteSourceClass>(new MemoryByteSourceClass(std::move(bytes))));
}

} // namespace


AudioEngineClass::AudioEngineClass(void)
{
	for (int i = 0; i < AUDIO_GROUP_COUNT; i++) {
		GroupGains[i] = 1.0f;
		Ducks[i] = 1.0f;
	}
}


AudioEngineClass::~AudioEngineClass(void)
{
	End();
}


int AudioEngineClass::Random_Proc(int low, int high, void *)
{
	return(NonCriticalRandomNumber(low, high));
}


unsigned AudioEngineClass::Wall_Ms(void) const
{
	auto elapsed = std::chrono::steady_clock::now() - Epoch;
	return((unsigned)std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count());
}


unsigned AudioEngineClass::Now_Ms(void) const
{
	if (Offline) {
		return(OfflineBase + (unsigned)(Rendered * 1000 / AUDIO_MIX_RATE));
	}
	return(Wall_Ms() + LiveOffset);
}


void AudioEngineClass::Trace_Clock(unsigned & ms, long long & position)
{
	if (AudioEngine.Capture.Is_Open()) {
		ms = (unsigned)(AudioEngine.Rendered * 1000 / AUDIO_MIX_RATE);
		position = (long long)(AudioEngine.Rendered + AudioEngine.Mixer.Output_Delay_Frames());
	} else {
		ms = AudioEngine.Now_Ms();
		position = -1;
	}
}


bool AudioEngineClass::Init(void)
{
	if (Available) {
		return(true);
	}
	Epoch = std::chrono::steady_clock::now();
	LiveOffset = 0;

	if (!Mixer.Init(AUDIO_MIX_RATE, AUDIO_MIX_CHANNELS)) {
		DebugString("Audio: mixer init failed\n");
		return(false);
	}

	Device = Audio_Create_Miniaudio_Device();
	if (Device == nullptr || !Device->Open(AUDIO_MIX_RATE, AUDIO_MIX_CHANNELS, AudioMixerClass::Render_Callback, &Mixer) || !Device->Start()) {
		DebugString("Audio: no output device, sound disabled\n");
		if (Device != nullptr) {
			Device->Close();
			Device.reset();
		}
		Mixer.Shutdown();
		return(false);
	}

	Reader.reset(new CCFileReaderClass());
	Provider.reset(new CacheProviderClass(Cache, *Reader));
	if (!Pool.Init(&Mixer, Provider.get())) {
		DebugString("Audio: event pool init failed\n");
		Device->Stop();
		Device->Close();
		Device.reset();
		Mixer.Shutdown();
		Provider.reset();
		Reader.reset();
		return(false);
	}
	Pool.Set_Random(Random_Proc, nullptr);

	Feeder.Setup(&Mixer, Device.get());
	Feeder.Start();

	LastDropped = Mixer.Dropped_Commands();
	for (int type = 0; type < AudioDropLogClass::TYPES; type++) {
		LastDroppedByType[type] = Mixer.Drop_Log().ByType[type].load(std::memory_order_relaxed);
	}
	LastDropReport = 0;
	Available = true;

	// The option sliders may have been applied before the device existed.
	for (int i = 0; i < AUDIO_GROUP_COUNT; i++) {
		Push_Level(AudioCommandType::GROUP_SET_GAIN, (AudioGroupType)i, GroupGains[i], 0.0f);
		Push_Duck((AudioGroupType)i, 0.0f);
	}
	Mixer.Set_Limiter(ModernMix);
	Apply_Budgets();
	Push_Level(AudioCommandType::MASTER_SET_GAIN, AUDIO_GROUP_SFX, MasterGain, 0.0f);

	Observer.reset(new EngineObserverClass(GroupGains, Capture, CaptureSounds));
	AudioTrace.Set_Clock(Trace_Clock);
	Trace_Changed();

	DebugString("Audio: %s, %u Hz, %u x %u frames\n", Device->Name(), Device->Rate(), Device->Periods(), Device->Period_Frames());
	return(true);
}


void AudioEngineClass::End(void)
{
	if (!Available && Device == nullptr) {
		return;
	}
	Available = false;
	if (Capture.Is_Open()) {
		Capture.Close();
	}
	Offline = false;
	Pool.Set_Observer(nullptr);

	// The device thread reads the pool's sequences and the streams' rings, so
	// rendering stops before either is torn down.
	Feeder.Stop();
	if (Device != nullptr) {
		Device->Stop();
	}
	Pool.Shutdown();
	for (int i = 0; i < AUDIO_MAX_STREAMS; i++) {
		Streams[i].Producer.reset();
		Streams[i].Handle.Clear();
		Streams[i].InUse = false;
		Streams[i].External = false;
	}
	if (Device != nullptr) {
		Device->Close();
		Device.reset();
	}
	Mixer.Shutdown();
	Cache.Flush();
	Provider.reset();
	Reader.reset();
}


AudioHandle AudioEngineClass::Play_Event(AudioEventTypeClass const & type, AudioGroupType group, float volume, float pan, bool noattack)
{
	if (!Available) {
		return(AudioHandle());
	}
	return(Pool.Start(type, group, volume, pan, noattack));
}


AudioHandle AudioEngineClass::Play_Sample(void const * aud, AudioGroupType group, float volume, int priority)
{
	if (!Available || aud == nullptr) {
		return(AudioHandle());
	}
	AudioSampleClass * clip = Cache.Acquire_Blob(aud, 0);
	if (clip == nullptr) {
		return(AudioHandle());
	}
	return(Pool.Start_Sample(clip, group, volume, priority, aud));
}


int AudioEngineClass::Free_Stream_Slot(void) const
{
	for (int i = 0; i < AUDIO_MAX_STREAMS; i++) {
		if (!Streams[i].InUse) {
			return(i);
		}
	}
	return(-1);
}


AudioHandle AudioEngineClass::Open_Stream(char const * filename, AudioGroupType group, float volume, bool loop)
{
	if (!Available || filename == nullptr) {
		return(AudioHandle());
	}
	int slot = Free_Stream_Slot();
	if (slot < 0) {
		DebugString("Audio: no free stream for %s\n", filename);
		if (AudioTrace.Is_On()) {
			AudioTrace.Write("stream", "refused file=%s reason=no-slot", AudioTraceClass::Word(filename).c_str());
		}
		return(AudioHandle());
	}

	std::unique_ptr<AudioByteSourceClass> source = Open_Stream_Source(filename, Reader.get());
	if (source == nullptr) {
		static std::set<std::string> reported;
		if (reported.insert(std::string(filename)).second) {
			DebugString("Audio: %s not found\n", filename);
		}
		if (AudioTrace.Is_On()) {
			AudioTrace.Write("stream", "refused file=%s reason=not-found", AudioTraceClass::Word(filename).c_str());
		}
		return(AudioHandle());
	}
	std::unique_ptr<AudioFileStreamProducerClass> producer(new AudioFileStreamProducerClass());
	if (!producer->Open(std::move(source), loop)) {
		DebugString("Audio: cannot decode %s\n", filename);
		if (AudioTrace.Is_On()) {
			AudioTrace.Write("stream", "refused file=%s reason=cannot-decode", AudioTraceClass::Word(filename).c_str());
		}
		return(AudioHandle());
	}

	StreamSlotClass & s = Streams[slot];
	unsigned frames = (unsigned)((float)producer->Rate() * AUDIO_FILE_STREAM_SECONDS);
	if (frames < producer->Min_Ring_Frames()) {
		frames = producer->Min_Ring_Frames();
	}
	if (!s.Stream.Init(frames, producer->Channels(), producer->Rate())) {
		return(AudioHandle());
	}
	s.Stream.Reset();

	// The producer is still ours here, so the first block is decoded now and
	// playback starts without waiting for a feeder pass.
	producer->Fill(s.Stream);

	if (!Feeder.Attach(slot, &s.Stream, producer.get())) {
		producer->Close();
		return(AudioHandle());
	}
	AudioHandle handle = Pool.Start_Stream(&s.Stream, group, volume, 0.0f);
	if (handle.Is_Null()) {
		Feeder.Detach(slot);
		return(AudioHandle());
	}
	if (AudioTrace.Is_On()) {
		AudioTrace.Write("stream", "open h=%u file=%s group=%s level=%.3f loop=%d rate=%u channels=%u", handle.Raw(),
			AudioTraceClass::Word(filename).c_str(), Audio_Group_Name(group), volume, (int)loop, producer->Rate(), producer->Channels());
	}
	if (Capture.Is_Open()) {
		CaptureStreams.insert(filename);
	}
	s.Producer = std::move(producer);
	s.Handle = handle;
	s.File = filename;
	s.InUse = true;
	return(handle);
}


void AudioEngineClass::Stop_Stream(AudioHandle handle)
{
	if (!Available || handle.Is_Null()) {
		return;
	}
	if (AudioTrace.Is_On()) {
		AudioTrace.Write("stream", "stop h=%u", handle.Raw());
	}
	Pool.Cut(handle, 0);
	for (int i = 0; i < AUDIO_MAX_STREAMS; i++) {
		StreamSlotClass & s = Streams[i];
		if (!s.InUse || s.External || s.Handle != handle) {
			continue;
		}

		// The voice may read the ring a while longer, until focus returns if the
		// mix is paused, so Reap_Streams frees the slot once the event finishes.
		Feeder.Detach((unsigned)i);
		s.Producer.reset();
		// The voice finishes what was read even if the stop never reached it.
		s.Stream.EndOfInput.store(true, std::memory_order_release);
		if (Pool.Is_Finished(handle)) {
			Close_Stream(i);
		}
	}
}


void AudioEngineClass::Set_Stream_Loop(AudioHandle handle, bool loop)
{
	if (!Available || handle.Is_Null()) {
		return;
	}
	for (int i = 0; i < AUDIO_MAX_STREAMS; i++) {
		StreamSlotClass & s = Streams[i];
		if (s.InUse && !s.External && s.Handle == handle && s.Producer != nullptr) {
			s.Producer->Set_Loop(loop);
		}
	}
}


float AudioEngineClass::Stream_Seconds(char const * filename)
{
	if (filename == nullptr || filename[0] == '\0') {
		return(0.0f);
	}
	std::unique_ptr<AudioByteSourceClass> source = Open_File_Source(filename);
	if (source == nullptr) {
		return(0.0f);
	}
	AudioFileStreamProducerClass producer;
	if (!producer.Open(std::move(source), false) || producer.Rate() == 0) {
		return(0.0f);
	}
	uint64_t frames = producer.Length_Frames();
	if (frames == 0) {
		std::unique_ptr<AudioByteSourceClass> tail = Open_File_Source(filename);
		if (tail != nullptr) {
			frames = Audio_Ogg_Length_Frames(*tail);
		}
	}
	double seconds = (double)frames / (double)producer.Rate();
	return(seconds <= MAX_STREAM_SECONDS ? (float)seconds : 0.0f);
}


bool AudioEngineClass::Can_Decode(char const * filename)
{
	if (filename == nullptr || filename[0] == '\0') {
		return(false);
	}
	std::unique_ptr<AudioByteSourceClass> source = Open_File_Source(filename);
	AudioFileStreamProducerClass producer;
	return(source != nullptr && producer.Open(std::move(source), false) && producer.Rate() != 0);
}


bool AudioEngineClass::Find_Named_File(char const * basename, char * filename, size_t size)
{
	if (filename == nullptr || size == 0) {
		return(false);
	}
	filename[0] = '\0';
	if (basename == nullptr || basename[0] == '\0') {
		return(false);
	}
	for (int format = 0; format < AudioSampleCacheClass::FORMAT_COUNT; format++) {
		std::string name(basename);
		name += AudioSampleCacheClass::FORMAT_EXTENSIONS[format];
		if (name.size() >= size) {
			continue;
		}
		std::unique_ptr<AudioByteSourceClass> source = Open_File_Source(name.c_str());
		AudioFileStreamProducerClass producer;
		if (source != nullptr && producer.Open(std::move(source), false)) {
			std::memcpy(filename, name.c_str(), name.size() + 1);
			return(true);
		}
	}
	return(false);
}


void AudioEngineClass::Close_Stream(int slot)
{
	StreamSlotClass & s = Streams[slot];
	Feeder.Detach((unsigned)slot);
	s.Producer.reset();
	s.Handle.Clear();
	s.InUse = false;
}


void AudioEngineClass::Reap_Streams(void)
{
	for (int i = 0; i < AUDIO_MAX_STREAMS; i++) {
		if (Streams[i].InUse && !Streams[i].External && Pool.Is_Finished(Streams[i].Handle)) {
			Close_Stream(i);
		}
	}
}


int AudioEngineClass::Acquire_Stream_Slot(AudioStreamClass ** stream)
{
	if (!Available || stream == nullptr) {
		return(-1);
	}
	int slot = Free_Stream_Slot();
	if (slot < 0) {
		return(-1);
	}
	// The movie's clock is the device playing its sound, so a recording waits for the movie to end.
	if (Offline) {
		Leave_Offline();
		AudioTrace.Write("capture", "pause reason=movie");
	}
	Streams[slot].InUse = true;
	Streams[slot].External = true;
	*stream = &Streams[slot].Stream;
	return(slot);
}


void AudioEngineClass::Release_Stream_Slot(int slot)
{
	if (slot < 0 || slot >= AUDIO_MAX_STREAMS || !Streams[slot].External) {
		return;
	}
	Streams[slot].External = false;
	Streams[slot].InUse = false;
	Streams[slot].Handle.Clear();
	if (Capture.Is_Open() && !Offline) {
		Enter_Offline();
		AudioTrace.Write("capture", "resume");
	}
}


unsigned AudioEngineClass::Device_Latency_Frames(void) const
{
	if (Device == nullptr || Device->Periods() == 0) {
		return(0);
	}
	return(Device->Period_Frames() * (Device->Periods() - 1));
}


bool AudioEngineClass::Wait_Finished(AudioHandle handle, int ms)
{
	if (!Available) {
		return(true);
	}
	unsigned start = Now_Ms();
	for (;;) {
		Pool.Service(Now_Ms());
		if (Pool.Is_Finished(handle)) {
			return(true);
		}
		if (Now_Ms() - start > (unsigned)ms) {
			return(false);
		}
		// Nothing else renders while recording, so the wait renders the mix itself.
		if (Offline) {
			Render_Offline(AUDIO_RENDER_BLOCK_FRAMES);
		} else {
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
		}
	}
}


void AudioEngineClass::Trace_Changed(void)
{
	bool report = Available && Observer != nullptr && (AudioTrace.Is_On() || Capture.Is_Open());
	Pool.Set_Observer(report ? Observer.get() : nullptr);
}


void AudioEngineClass::Render_Offline(unsigned frames)
{
	while (frames > 0) {
		uint64_t const second_end = (uint64_t)(CaptureSecond + 1) * AUDIO_MIX_RATE;
		unsigned count = (unsigned)std::min<uint64_t>({frames, (unsigned)AUDIO_MAX_RENDER_FRAMES, second_end - Rendered});
		Feeder.Service_Streams();
		Mixer.Render(CaptureBuffer.get(), count);
		Capture.Write(CaptureBuffer.get(), count);
		Rendered += count;
		frames -= count;
		if (Rendered >= second_end) {
			AudioMixStatsClass const second = Mixer.Take_Stats();
			CaptureMix.Add(second);
			Trace_Mix("second", second);
			CaptureSecond++;
		}
	}
}


// Writes the levels of the mix to the audio test log: the largest sample of the summed voices and how many samples
// of it pass the soft clip's threshold, the same after the limiter, and the limiter's deepest gain.
void AudioEngineClass::Trace_Mix(char const * label, AudioMixStatsClass const & stats)
{
	if (!AudioTrace.Is_On()) {
		return;
	}
	AudioTrace.Write("mix", "%s n=%u mode=%s voices=%u peak=%.3f over=%u out=%.3f shaped=%u gain=%.3f samples=%u", label, CaptureSecond,
		ModernMix ? "modern" : "classic", stats.MaxVoices, stats.Peak, stats.Over, stats.OutPeak, stats.Shaped, stats.MinGain, stats.Samples);
}


void AudioEngineClass::Enter_Offline(void)
{
	unsigned now = Now_Ms();
	Feeder.Stop_Thread();
	if (Device != nullptr) {
		Device->Stop();
	}
	Offline = true;
	// Levels the device rendered belong to no recorded second.
	Mixer.Take_Stats();
	unsigned const base = now - (unsigned)(Rendered * 1000 / AUDIO_MIX_RATE);
	OfflineBase = base + (CAPTURE_CLOCK_ALIGN_MS - base % CAPTURE_CLOCK_ALIGN_MS) % CAPTURE_CLOCK_ALIGN_MS;
	Push_Level(AudioCommandType::MASTER_SET_GAIN, AUDIO_GROUP_SFX, 1.0f, 0.0f);
}


void AudioEngineClass::Leave_Offline(void)
{
	unsigned now = Now_Ms();
	Offline = false;
	LiveOffset = now - Wall_Ms();
	Push_Level(AudioCommandType::MASTER_SET_GAIN, AUDIO_GROUP_SFX, MasterGain, 0.0f);
	if (Device != nullptr) {
		Device->Start();
	}
	Feeder.Start();
}


bool AudioEngineClass::Start_Capture(std::string const & path, unsigned ticks_num, unsigned ticks_den)
{
	if (!Available || Capture.Is_Open() || ticks_num == 0 || ticks_den == 0) {
		return(false);
	}
	if (CaptureBuffer == nullptr) {
		CaptureBuffer.reset(new (std::nothrow) float[(size_t)AUDIO_MAX_RENDER_FRAMES * AUDIO_MIX_CHANNELS]);
		if (CaptureBuffer == nullptr) {
			return(false);
		}
	}
	if (!Capture.Open(path, Mixer.Rate(), Mixer.Channels())) {
		return(false);
	}
	TicksNum = ticks_num;
	TicksDen = ticks_den;
	Ticks = 0;
	Rendered = 0;
	CaptureSecond = 0;
	CaptureMix = AudioMixStatsClass();
	CaptureSounds.clear();
	CaptureStreams.clear();
	Enter_Offline();
	Trace_Changed();
	AudioTrace.Write("capture", "start rate=%u channels=%u tick=%u/%u", Mixer.Rate(), Mixer.Channels(), ticks_den, ticks_num);
	Pool.Report_Live();
	for (StreamSlotClass const & stream : Streams) {
		if (stream.InUse && !stream.External && !Pool.Is_Finished(stream.Handle)) {
			AudioTrace.Write("stream", "live h=%u file=%s", stream.Handle.Raw(), AudioTraceClass::Word(stream.File.c_str()).c_str());
		}
	}
	return(true);
}


void AudioEngineClass::Stop_Capture(std::string const & soundfolder)
{
	if (!Capture.Is_Open()) {
		return;
	}
	CaptureMix.Add(Mixer.Take_Stats());
	Trace_Mix("total", CaptureMix);
	if (Offline) {
		Leave_Offline();
	}
	AudioTrace.Write("capture", "stop frames=%llu", (unsigned long long)Rendered);
	Capture.Close();
	Trace_Changed();
	if (soundfolder.empty()) {
		return;
	}
	std::error_code error;
	std::filesystem::create_directories(soundfolder, error);
	for (std::string const & sound : CaptureSounds) {
		Dump_Sound(sound.c_str(), soundfolder + sound + ".wav");
	}
	for (std::string const & stream : CaptureStreams) {
		std::string stem = std::filesystem::path(stream).stem().string();
		Dump_Stream(stream.c_str(), soundfolder + stem + ".wav", STREAM_DUMP_SECONDS);
	}
}


void AudioEngineClass::Game_Frame(int frame)
{
	int previous = LastFrame;
	LastFrame = frame;
	if (!Offline) {
		return;
	}
	if (frame > previous) {
		Ticks += (uint64_t)std::min(frame - previous, MAX_CAPTURE_FRAME_STEP);
	}
	uint64_t target = Ticks * AUDIO_MIX_RATE * TicksDen / TicksNum;
	if (Rendered < target) {
		Render_Offline((unsigned)(target - Rendered));
	}
}


bool AudioEngineClass::Has_Sample(char const * basename)
{
	return(Reader == nullptr || basename == nullptr || AudioSampleCacheClass::Is_Available(basename, *Reader));
}


bool AudioEngineClass::Dump_Sound(char const * basename, std::string const & path)
{
	if (!Available || Reader == nullptr || basename == nullptr || basename[0] == '\0') {
		return(false);
	}
	AudioSampleClass * clip = Cache.Acquire_Named(basename, *Reader);
	if (clip == nullptr) {
		return(false);
	}
	bool written = Audio_Write_Wav(path, clip->Data(), clip->Frames, clip->Rate, clip->Channels);
	Cache.Release(clip);
	return(written);
}


bool AudioEngineClass::Dump_Stream(char const * filename, std::string const & path, float maxseconds)
{
	if (filename == nullptr || filename[0] == '\0') {
		return(false);
	}
	std::unique_ptr<AudioByteSourceClass> source = Open_Stream_Source(filename, Reader.get());
	AudioFileStreamProducerClass producer;
	if (source == nullptr || !producer.Open(std::move(source), false) || producer.Rate() == 0) {
		return(false);
	}
	AudioStreamClass stream;
	unsigned frames = std::max(producer.Rate(), producer.Min_Ring_Frames());
	if (!stream.Init(frames, producer.Channels(), producer.Rate())) {
		return(false);
	}
	unsigned const rate = producer.Rate();
	unsigned const channels = producer.Channels();
	uint64_t limit = (uint64_t)(maxseconds * (float)rate);
	std::vector<int16_t> pcm;
	std::vector<int16_t> block((size_t)frames * channels);
	bool more = true;
	while ((more || stream.Ring.Available_Read() > 0) && pcm.size() / channels < limit) {
		more = more && producer.Fill(stream);
		unsigned got = stream.Ring.Read(block.data(), frames);
		pcm.insert(pcm.end(), block.begin(), block.begin() + (size_t)got * channels);
	}
	producer.Close();
	return(Audio_Write_Wav(path, pcm.data(), (unsigned)(pcm.size() / channels), rate, channels));
}


bool AudioEngineClass::Is_Sample_Playing(void const * aud) const
{
	return(Available && Pool.Is_Tag_Playing(aud));
}


void AudioEngineClass::Stop_Sample_Playing(void const * aud)
{
	if (Available) {
		Pool.Stop_Tag(aud);
	}
}


void AudioEngineClass::Set_Sample_Volume(void const * aud, float volume)
{
	if (Available) {
		Pool.Set_Tag_Volume(aud, volume);
	}
}


void AudioEngineClass::Release_Sample(void const * aud)
{
	if (Available) {
		Cache.Invalidate_Blob(aud);
	}
}


void AudioEngineClass::Push_Level(AudioCommandType type, AudioGroupType group, float level, float ramp)
{
	AudioCommand command = {};
	command.Type = type;
	command.Group = (uint8_t)group;
	command.A = level;
	command.B = ramp;
	Mixer.Push(command);
}


void AudioEngineClass::Set_Group_Gain(AudioGroupType group, float gain)
{
	if (group >= AUDIO_GROUP_COUNT) {
		return;
	}
	if (gain < 0.0f) gain = 0.0f;
	if (gain > 1.0f) gain = 1.0f;
	GroupGains[group] = gain;
	if (Available) {
		Push_Level(AudioCommandType::GROUP_SET_GAIN, group, gain, AUDIO_RETARGET_RAMP_SECONDS);
	}
}


float AudioEngineClass::Group_Gain(AudioGroupType group) const
{
	return(group < AUDIO_GROUP_COUNT ? GroupGains[group] : 0.0f);
}


void AudioEngineClass::Set_Duck(AudioGroupType group, float level, int ms)
{
	if (!Available || group >= AUDIO_GROUP_COUNT) {
		return;
	}
	Ducks[group] = std::clamp(level, 0.0f, 1.0f);
	Push_Duck(group, ms > 0 ? (float)ms / 1000.0f : AUDIO_DUCK_RAMP_SECONDS);
}


void AudioEngineClass::Push_Duck(AudioGroupType group, float ramp)
{
	if (!Available) {
		return;
	}
	float const speech = (group == AUDIO_GROUP_SFX && SpeechDucked) ? AUDIO_SPEECH_DUCK_LEVEL : 1.0f;
	Push_Level(AudioCommandType::GROUP_SET_DUCK, group, Ducks[group] * speech, ramp);
}


void AudioEngineClass::Set_Speech_Duck(bool on)
{
	SpeechDuck = on;
	Update_Speech_Duck();
}


void AudioEngineClass::Duck_Under(AudioHandle handle)
{
	if (handle.Is_Null()) {
		return;
	}
	AudioHandle * slot = std::find_if(std::begin(DuckHandles), std::end(DuckHandles), [this](AudioHandle const & held) {
		return(!Pool.Is_Valid(held));
	});
	if (slot == std::end(DuckHandles)) {
		slot = std::begin(DuckHandles);
	}
	*slot = handle;
	Update_Speech_Duck();
}


void AudioEngineClass::Update_Speech_Duck(void)
{
	bool active = false;
	if (Available && SpeechDuck) {
		active = Pool.Is_Group_Playing(AUDIO_GROUP_SPEECH) || std::any_of(std::begin(DuckHandles), std::end(DuckHandles), [this](AudioHandle const & held) {
			return(Pool.Is_Playing(held));
		});
	}
	if (active != SpeechDucked) {
		SpeechDucked = active;
		Push_Duck(AUDIO_GROUP_SFX, active ? AUDIO_SPEECH_DUCK_ATTACK_SECONDS : AUDIO_SPEECH_DUCK_RELEASE_SECONDS);
		if (AudioTrace.Is_On()) {
			AudioTrace.Write("mix", "duck %s", active ? "on" : "off");
		}
	}
}


void AudioEngineClass::Set_Master_Gain(float gain, int ms)
{
	if (gain < 0.0f) gain = 0.0f;
	if (gain > 1.0f) gain = 1.0f;
	MasterGain = gain;
	if (Available) {
		Push_Level(AudioCommandType::MASTER_SET_GAIN, AUDIO_GROUP_SFX, gain, ms > 0 ? (float)ms / 1000.0f : 0.0f);
	}
}


void AudioEngineClass::Set_Channels(int channels)
{
	Channels = channels;
	Apply_Budgets();
}


void AudioEngineClass::Set_Modern_Mix(bool modern)
{
	ModernMix = modern;
	Mixer.Set_Limiter(modern);
	Apply_Budgets();
}


void AudioEngineClass::Apply_Budgets(void)
{
	Pool.Set_Budget(ModernMix ? AUDIO_MODERN_EFFECT_VOICES : Channels);
	Pool.Set_Unit_Voice_Budget(ModernMix ? AUDIO_MODERN_UNIT_VOICES : 0);
}


void AudioEngineClass::Focus_Loss(void)
{
	if (!FocusLost) {
		FocusLost = true;
		FocusRequestMark = Pool.Request_Mark();
	}
	Mixer.Set_Pause_All(true);
}


void AudioEngineClass::Focus_Restore(void)
{
	// What a game that ran on asked for meanwhile is over, and would all be heard at once.
	if (FocusLost) {
		FocusLost = false;
		Pool.Drop_One_Shots_Since(FocusRequestMark);
	}
	Mixer.Set_Pause_All(false);
}


void AudioEngineClass::Stop_All(void)
{
	if (Available) {
		Pool.Stop_All();
	}
}


void AudioEngineClass::Stop_All_Streams(void)
{
	if (!Available) {
		return;
	}
	unsigned start = Now_Ms();
	for (int i = 0; i < AUDIO_MAX_STREAMS; i++) {
		if (Streams[i].InUse && !Streams[i].External) {
			Pool.Stop(Streams[i].Handle);
		}
	}
	for (int i = 0; i < AUDIO_MAX_STREAMS; i++) {
		if (!Streams[i].InUse || Streams[i].External) {
			continue;
		}
		int left = STREAM_STOP_WAIT_MS - (int)(Now_Ms() - start);
		if (!Wait_Finished(Streams[i].Handle, std::max(left, 0))) {
			// A voice that has not let go by now is on a dead device; the ring stays
			// allocated, so closing the file under it is safe.
			DebugString("Audio: stream %d did not stop in time\n", i);
		}
		Close_Stream(i);
	}
}


void AudioEngineClass::Sound_Callback(void)
{
	if (!Available) {
		return;
	}
	unsigned now = Now_Ms();
	Pool.Service(now);
	Reap_Streams();
	Update_Speech_Duck();

	unsigned dropped = Mixer.Dropped_Commands();
	if (dropped != LastDropped && now - LastDropReport >= DROP_REPORT_MS) {
		Report_Drops(dropped);
		LastDropReport = now;
	}
}


// Writes one line for the commands dropped since the last report: the count of each type, then the first of them
// with why it was dropped.
void AudioEngineClass::Report_Drops(unsigned dropped)
{
	static char const * const TYPES[AudioDropLogClass::TYPES] = {"play", "play-stream", "end", "stop", "pause", "resume", "gain",
		"pan", "pitch", "group-gain", "group-duck", "master-gain", "stop-all"};
	static char const * const REASONS[] = {"ring-full", "bad-slot", "not-allocated", "start-failed", "not-live", "reused", "unknown-type"};
	static char const * const STATES[] = {"free", "allocated", "playing", "paused", "stopping", "done"};

	std::string counts;
	for (int type = 0; type < AudioDropLogClass::TYPES; type++) {
		unsigned const count = Mixer.Drop_Log().ByType[type].load(std::memory_order_relaxed);
		if (count != LastDroppedByType[type]) {
			counts += std::string(counts.empty() ? "" : ", ") + TYPES[type] + " " + std::to_string(count - LastDroppedByType[type]);
			LastDroppedByType[type] = count;
		}
	}
	AudioDropLogClass::DropClass first;
	if (Mixer.Drop_Log().Take_First(first)) {
		DebugString("Audio: %u commands dropped (%s); first %s, %s, voice %s\n", dropped - LastDropped, counts.c_str(),
			TYPES[(int)first.Type], REASONS[(int)first.Reason], STATES[(int)first.State]);
	} else {
		DebugString("Audio: %u commands dropped (%s)\n", dropped - LastDropped, counts.c_str());
	}
	LastDropped = dropped;
}


bool AudioHandle::Is_Valid(void) const
{
	return(AudioEngine.Events().Is_Valid(*this));
}


bool AudioHandle::Is_Playing(void) const
{
	return(AudioEngine.Events().Is_Playing(*this));
}


bool AudioHandle::Is_Finished(void) const
{
	return(AudioEngine.Events().Is_Finished(*this));
}


AudioEventTypeClass const * AudioHandle::Type(void) const
{
	return(AudioEngine.Events().Type(*this));
}


void AudioHandle::Retarget(float volume, float pan)
{
	AudioEngine.Events().Retarget(*this, volume, pan);
}


void AudioHandle::Set_Volume(float volume)
{
	AudioEngine.Events().Set_Volume(*this, volume);
}


void AudioHandle::Set_Volume(float volume, int ms)
{
	AudioEngine.Events().Set_Volume(*this, volume, ms);
}


void AudioHandle::Set_Pan(float pan)
{
	AudioEngine.Events().Set_Pan(*this, pan);
}


void AudioHandle::Stop(void)
{
	AudioEngine.Events().Stop(*this);
}


void AudioHandle::End(void)
{
	AudioEngine.Events().End(*this);
}


void AudioHandle::End_Looping(void)
{
	AudioEngine.Events().End_Looping(*this);
}


void AudioHandle::Fade(int ms)
{
	AudioEngine.Events().Fade(*this, ms);
}


void AudioHandle::Cut(int ms)
{
	AudioEngine.Events().Cut(*this, ms);
}


void AudioHandle::Pause(int ms)
{
	AudioEngine.Events().Pause(*this, ms);
}


void AudioHandle::Resume(int ms)
{
	AudioEngine.Events().Resume(*this, ms);
}
