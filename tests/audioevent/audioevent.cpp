/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Drives the event pool over a mixer rendered by hand and checks the sequences
// it builds, its state machine, the two ways an event ends, per-type limits,
// the effects budget and its stealing order, queued and delayed starts, the
// clock clamp, handles going stale, and that every pinned clip comes back.
// Needs no game data.

#include "audio/audioevent.h"
#include "audio/audiolevel.h"
#include "audio/audiomixer.h"
#include "audio/audiosample.h"
#include "audio/audiostream.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace {

int Failures = 0;
int Checked = 0;

unsigned const RATE = 48000;
unsigned const CLIP_FRAMES = 4800;   // 100 ms


void Check(bool condition, char const * what)
{
	Checked++;
	if (!condition) {
		Failures++;
		std::printf("FAIL: %s\n", what);
	}
}


bool Near(float value, float expect, float tolerance)
{
	return(std::fabs(value - expect) <= tolerance);
}


// Hands out clips by type name and sound index and counts the pins.
class ProviderClass : public AudioClipProviderClass
{
	public:
		ProviderClass(void) : Acquired(0), Released(0) {}

		AudioSampleClass * Add(char const * type, unsigned sound, float value = 0.0f)
		{
			std::unique_ptr<AudioSampleClass> clip(new AudioSampleClass());
			clip->Rate = RATE;
			clip->Channels = 1;
			clip->Frames = CLIP_FRAMES;
			clip->Pcm.reset(new int16_t[CLIP_FRAMES]);
			for (unsigned i = 0; i < CLIP_FRAMES; i++) {
				clip->Pcm[i] = (int16_t)(value * 32767.0f);
			}
			AudioSampleClass * raw = clip.get();
			Owned.push_back(std::move(clip));
			std::vector<AudioSampleClass *> & list = Table[type];
			if (list.size() <= sound) {
				list.resize(sound + 1, nullptr);
			}
			list[sound] = raw;
			return(raw);
		}

		AudioSampleClass * Clip(char const * type, unsigned sound) const
		{
			auto it = Table.find(type);
			if (it == Table.end() || sound >= it->second.size()) {
				return(nullptr);
			}
			return(it->second[sound]);
		}

		AudioSampleClass * Acquire(AudioEventTypeClass const & type, unsigned sound) override
		{
			AudioSampleClass * clip = Clip(type.Name, sound);
			if (clip != nullptr) {
				clip->PinCount++;
				Acquired++;
			}
			return(clip);
		}

		void Release(AudioSampleClass * clip) override
		{
			clip->PinCount--;
			Released++;
		}

		// Pins a clip the way the cache would for a raw play.
		AudioSampleClass * Pin(AudioSampleClass * clip)
		{
			clip->PinCount++;
			Acquired++;
			return(clip);
		}

		bool Balanced(void) const { return(Acquired == Released); }

		int Acquired;
		int Released;

	private:
		std::vector<std::unique_ptr<AudioSampleClass>> Owned;
		std::map<std::string, std::vector<AudioSampleClass *>> Table;
};


int Fixed_Random(int low, int high, void * context)
{
	return(*(int *)context ? high : low);
}


// A pool over a mixer whose output the test renders and keeps.
class RigClass
{
	public:
		RigClass(void) : Now(0), RandomHigh(0)
		{
			Ready = Mixer.Init(RATE, 2) && Pool.Init(&Mixer, &Provider);
			Pool.Set_Random(Fixed_Random, &RandomHigh);
			Pool.Service(Now);
		}

		~RigClass(void)
		{
			Pool.Shutdown();
			Mixer.Shutdown();
		}

		// Registers a type with `count` sounds and clips for each.
		AudioEventTypeClass & Type(char const * name, unsigned count, unsigned control = SOUND_CONTROL_NONE, int attack = 0, int decay = 0, float value = 0.0f)
		{
			std::unique_ptr<AudioEventTypeClass> type(new AudioEventTypeClass());
			std::strncpy(type->Name, name, sizeof(type->Name) - 1);
			type->SoundCount = count;
			for (unsigned i = 0; i < count; i++) {
				std::snprintf(type->Sounds[i], sizeof(type->Sounds[i]), "%s%u", name, i);
				Provider.Add(name, i, value);
			}
			type->Control = control;
			type->AttackCount = attack;
			type->DecayCount = decay;
			type->Limit = 0;
			type->Priority = 50;
			Types.push_back(std::move(type));
			return(*Types.back());
		}

		AudioSampleClass * Clip(char const * type, unsigned sound) const { return(Provider.Clip(type, sound)); }

		// Renders the mixer for `ms` and then services the pool at the new time.
		void Tick(unsigned ms)
		{
			Run(ms * (RATE / 1000));
			Now += ms;
			Pool.Service(Now);
		}

		void Run(unsigned frames)
		{
			while (frames > 0) {
				unsigned block = frames < 480 ? frames : 480;
				float buffer[480 * 2];
				Mixer.Render(buffer, block);
				Output.insert(Output.end(), buffer, buffer + block * 2);
				frames -= block;
			}
		}

		float Last_Sample(void) const { return(Output.empty() ? 0.0f : Output[Output.size() - 2]); }

		bool Ready;
		ProviderClass Provider;
		AudioMixerClass Mixer;
		AudioEventPoolClass Pool;
		unsigned Now;
		int RandomHigh;
		std::vector<float> Output;
		std::vector<std::unique_ptr<AudioEventTypeClass>> Types;
};


bool Sequence_Is(AudioSequenceClass const & sequence, std::vector<AudioSampleClass const *> const & clips, unsigned loopstart, unsigned loopend, int cycles)
{
	bool same = sequence.Count == clips.size() && sequence.LoopStart == loopstart && sequence.LoopEnd == loopend && sequence.Cycles == cycles;
	for (unsigned i = 0; same && i < clips.size(); i++) {
		same = sequence.Clips[i] == clips[i];
	}
	if (!same) {
		std::printf("  sequence: count %u loop %u..%u cycles %d, expected count %u loop %u..%u cycles %d\n",
			sequence.Count, sequence.LoopStart, sequence.LoopEnd, sequence.Cycles, (unsigned)clips.size(), loopstart, loopend, cycles);
	}
	return(same);
}


void Test_One_Shot(void)
{
	RigClass rig;
	Check(rig.Ready, "rig ready");

	AudioEventTypeClass & type = rig.Type("SHOT", 1);
	AudioHandle handle = rig.Pool.Start(type, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	Check(!handle.Is_Null(), "one-shot starts");
	Check(rig.Pool.Is_Valid(handle), "handle valid");
	Check(rig.Pool.Is_Playing(handle), "playing before any render");
	Check(rig.Pool.State(handle) == AUDIO_EVENT_PLAYING, "state playing");
	Check(rig.Pool.Type(handle) == &type, "type reported");
	Check(rig.Pool.Live_Count() == 1 && rig.Pool.Live_Count(type) == 1 && type.LiveCount == 1, "live counts");
	Check(rig.Pool.Effects_In_Use() == 1, "one effect in use");

	AudioSequenceClass sequence;
	Check(rig.Pool.Get_Sequence(handle, sequence), "sequence readable");
	Check(Sequence_Is(sequence, { rig.Clip("SHOT", 0) }, 0, 1, 1), "one-shot sequence");
	Check(rig.Provider.Acquired == 1, "one clip pinned");

	rig.Tick(50);
	Check(rig.Pool.Is_Playing(handle), "still playing mid-clip");
	rig.Tick(100);
	Check(!rig.Pool.Is_Valid(handle), "gone after the clip");
	Check(rig.Pool.Live_Count() == 0 && type.LiveCount == 0, "counts back to zero");
	Check(rig.Pool.Effects_In_Use() == 0, "no effect in use");
	Check(rig.Provider.Balanced(), "pins released");
	Check(rig.Mixer.Voice_State(0) == AudioVoiceState::FREE, "voice freed");

	AudioHandle none = rig.Pool.Start(rig.Type("EMPTY", 0), AUDIO_GROUP_SFX, 1.0f, 0.0f);
	Check(none.Is_Null(), "a type without sounds refuses");
}


void Test_Attack_Body_Decay(void)
{
	RigClass rig;
	unsigned flags = SOUND_CONTROL_ATTACK | SOUND_CONTROL_DECAY;

	AudioEventTypeClass & plain = rig.Type("ABD", 5, flags, 1, 1);
	AudioHandle handle = rig.Pool.Start(plain, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	AudioSequenceClass sequence;
	rig.Pool.Get_Sequence(handle, sequence);
	Check(Sequence_Is(sequence, { rig.Clip("ABD", 0), rig.Clip("ABD", 1), rig.Clip("ABD", 4) }, 1, 2, 1), "attack, first body, decay");
	Check(plain.Body_Start() == 1 && plain.Body_Count() == 3, "body range");

	rig.RandomHigh = 1;
	AudioEventTypeClass & random = rig.Type("RND", 5, flags | SOUND_CONTROL_RANDOM, 1, 1);
	handle = rig.Pool.Start(random, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	rig.Pool.Get_Sequence(handle, sequence);
	Check(Sequence_Is(sequence, { rig.Clip("RND", 0), rig.Clip("RND", 3), rig.Clip("RND", 4) }, 1, 2, 1), "random picks the last body sound");
	rig.RandomHigh = 0;

	AudioEventTypeClass & all = rig.Type("ALL", 5, flags | SOUND_CONTROL_ALL, 1, 1);
	handle = rig.Pool.Start(all, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	rig.Pool.Get_Sequence(handle, sequence);
	Check(Sequence_Is(sequence, { rig.Clip("ALL", 0), rig.Clip("ALL", 1), rig.Clip("ALL", 2), rig.Clip("ALL", 3), rig.Clip("ALL", 4) }, 1, 4, 1), "all plays the whole body in order");

	AudioEventTypeClass & sequential = rig.Type("SEQ", 3, SOUND_CONTROL_SEQUENTIAL);
	for (unsigned i = 0; i < 4; i++) {
		handle = rig.Pool.Start(sequential, AUDIO_GROUP_SFX, 1.0f, 0.0f);
		rig.Pool.Get_Sequence(handle, sequence);
		Check(Sequence_Is(sequence, { rig.Clip("SEQ", i % 3) }, 0, 1, 1), "sequential steps through the body");
	}

	AudioEventTypeClass & noattack = rig.Type("NOATK", 5, flags, 1, 1);
	handle = rig.Pool.Start(noattack, AUDIO_GROUP_SFX, 1.0f, 0.0f, true);
	rig.Pool.Get_Sequence(handle, sequence);
	Check(Sequence_Is(sequence, { rig.Clip("NOATK", 1), rig.Clip("NOATK", 4) }, 0, 1, 1), "no-attack start skips the attack");

	// Too few sounds to spare an attack and a decay: the whole list is the body.
	AudioEventTypeClass & tight = rig.Type("TIGHT", 2, flags, 1, 1);
	handle = rig.Pool.Start(tight, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	rig.Pool.Get_Sequence(handle, sequence);
	Check(Sequence_Is(sequence, { rig.Clip("TIGHT", 0) }, 0, 1, 1), "two sounds with attack and decay play as a body");
}


void Test_Loops(void)
{
	RigClass rig;
	AudioSequenceClass sequence;

	AudioEventTypeClass & twice = rig.Type("TWICE", 1, SOUND_CONTROL_LOOP);
	twice.Loop = 2;
	AudioHandle handle = rig.Pool.Start(twice, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	rig.Pool.Get_Sequence(handle, sequence);
	Check(sequence.Cycles == 2, "loop count becomes cycles");
	rig.Tick(150);
	Check(rig.Pool.Is_Playing(handle), "second cycle still playing");
	rig.Tick(100);
	Check(!rig.Pool.Is_Valid(handle), "two cycles then done");

	AudioEventTypeClass & forever = rig.Type("EVER", 1, SOUND_CONTROL_LOOP);
	handle = rig.Pool.Start(forever, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	rig.Pool.Get_Sequence(handle, sequence);
	Check(sequence.Cycles == -1 && forever.Never_Ends(), "endless loop");
	for (int i = 0; i < 10; i++) {
		rig.Tick(100);
	}
	Check(rig.Pool.Is_Playing(handle), "endless loop keeps playing");
	rig.Pool.End_Looping(handle);
	rig.Tick(30);
	Check(rig.Pool.Is_Playing(handle), "cycle finishes after end-looping");
	rig.Tick(200);
	Check(!rig.Pool.Is_Valid(handle), "done after the cycle");

	AudioEventTypeClass & oneshot = rig.Type("ONCE", 1);
	handle = rig.Pool.Start(oneshot, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	rig.Pool.End_Looping(handle);
	Check(rig.Pool.Is_Playing(handle), "end-looping is a no-op on a one-shot");
	Check(rig.Provider.Acquired == rig.Provider.Released + 1, "only the live event holds a pin");
}


void Test_Stop_And_End(void)
{
	RigClass rig;
	unsigned flags = SOUND_CONTROL_ATTACK | SOUND_CONTROL_DECAY | SOUND_CONTROL_LOOP;

	AudioEventTypeClass & type = rig.Type("SE", 3, flags, 1, 1);
	AudioHandle stop = rig.Pool.Start(type, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	rig.Tick(150);
	rig.Pool.Stop(stop);
	Check(!rig.Pool.Is_Playing(stop) && !rig.Pool.Is_Valid(stop), "stop is immediate to the caller");
	Check(rig.Pool.Live_Count() == 0, "stopped event is not live");
	rig.Tick(20);
	Check(rig.Mixer.Voice_State(0) == AudioVoiceState::FREE, "stopped voice freed within the ramp");
	Check(rig.Provider.Balanced(), "stop releases the pins");

	AudioHandle end = rig.Pool.Start(type, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	rig.Tick(150);
	rig.Pool.End(end);
	Check(rig.Pool.Is_Playing(end), "end keeps the event alive for the decay");
	rig.Tick(100);
	Check(rig.Pool.Is_Playing(end), "still fading");
	rig.Tick(300);
	Check(!rig.Pool.Is_Valid(end), "decay played after the fade");
	Check(rig.Provider.Balanced(), "end releases the pins");

	AudioHandle fade = rig.Pool.Start(type, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	rig.Pool.Fade(fade, 500);
	Check(!rig.Pool.Is_Valid(fade), "fade ends the event for the caller");
	Check(!rig.Pool.Is_Finished(fade), "a fading event is not finished");
	rig.Tick(200);
	Check(rig.Mixer.Voice_State(0) != AudioVoiceState::FREE, "fading voice still busy");
	Check(!rig.Pool.Is_Finished(fade), "still not finished while the voice fades");
	rig.Tick(400);
	Check(rig.Mixer.Voice_State(0) == AudioVoiceState::FREE, "fade done");
	Check(rig.Pool.Is_Finished(fade), "finished once the fade is over");

	AudioHandle unknown = AudioHandle::Make(5, 77);
	rig.Pool.Stop(unknown);
	rig.Pool.End(unknown);
	rig.Pool.Retarget(unknown, 0.5f, 0.0f);
	Check(!rig.Pool.Is_Valid(unknown) && rig.Pool.State(unknown) == AUDIO_EVENT_DONE, "operations on a stale handle are no-ops");
}


void Test_Delays(void)
{
	RigClass rig;
	AudioSequenceClass sequence;

	AudioEventTypeClass & pre = rig.Type("PRE", 1, SOUND_CONTROL_PREDELAY);
	pre.DelayMin = 100;
	pre.DelayMax = 100;
	AudioHandle handle = rig.Pool.Start(pre, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	Check(rig.Pool.Is_Playing(handle) && rig.Pool.State(handle) == AUDIO_EVENT_PENDING, "predelay waits");
	Check(rig.Pool.Effects_In_Use() == 0, "a pending event holds no voice");
	rig.Tick(50);
	Check(rig.Pool.State(handle) == AUDIO_EVENT_PENDING, "still waiting at 50 ms");
	rig.Tick(50);
	Check(rig.Pool.State(handle) == AUDIO_EVENT_PLAYING, "starts at 100 ms");

	AudioEventTypeClass & cycles = rig.Type("CYC", 3, SOUND_CONTROL_LOOP | SOUND_CONTROL_ATTACK | SOUND_CONTROL_DECAY, 1, 1);
	cycles.Loop = 3;
	cycles.DelayMin = 100;
	cycles.DelayMax = 100;
	handle = rig.Pool.Start(cycles, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	rig.Pool.Get_Sequence(handle, sequence);
	Check(Sequence_Is(sequence, { rig.Clip("CYC", 0), rig.Clip("CYC", 1) }, 1, 2, 1), "first delayed cycle: attack and body");
	rig.Tick(210);
	Check(rig.Pool.State(handle) == AUDIO_EVENT_GAP, "gap after the first cycle");
	rig.Tick(50);
	Check(rig.Pool.State(handle) == AUDIO_EVENT_GAP, "gap lasts the delay");
	rig.Tick(50);
	Check(rig.Pool.State(handle) == AUDIO_EVENT_PLAYING, "second cycle starts after the delay");
	rig.Pool.Get_Sequence(handle, sequence);
	Check(Sequence_Is(sequence, { rig.Clip("CYC", 1) }, 0, 1, 1), "middle cycle: body only");
	rig.Tick(110);
	Check(rig.Pool.State(handle) == AUDIO_EVENT_GAP, "second gap");
	rig.Tick(100);
	rig.Pool.Get_Sequence(handle, sequence);
	Check(Sequence_Is(sequence, { rig.Clip("CYC", 1), rig.Clip("CYC", 4 - 2) }, 0, 1, 1), "last cycle: body and decay");
	rig.Tick(210);
	Check(!rig.Pool.Is_Valid(handle), "delayed loop done after three cycles");
	Check(rig.Provider.Balanced(), "delayed loop released every pin");

	AudioEventTypeClass & ended = rig.Type("ENDGAP", 3, SOUND_CONTROL_LOOP | SOUND_CONTROL_ATTACK | SOUND_CONTROL_DECAY, 1, 1);
	ended.DelayMin = 500;
	ended.DelayMax = 500;
	handle = rig.Pool.Start(ended, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	rig.Tick(210);
	Check(rig.Pool.State(handle) == AUDIO_EVENT_GAP, "endless delayed loop rests in the gap");
	rig.Pool.End(handle);
	rig.Tick(10);
	Check(rig.Pool.State(handle) == AUDIO_EVENT_PLAYING, "end during the gap plays the decay at once");
	rig.Pool.Get_Sequence(handle, sequence);
	Check(Sequence_Is(sequence, { rig.Clip("ENDGAP", 2) }, 0, 0, 1), "decay alone");
	rig.Tick(110);
	Check(!rig.Pool.Is_Valid(handle), "decay finished the event");

	handle = rig.Pool.Start(ended, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	rig.Tick(150);
	rig.Pool.End(handle);
	rig.Tick(300);
	Check(rig.Pool.State(handle) == AUDIO_EVENT_PLAYING, "end mid-cycle of a delayed loop still owes the decay");
	rig.Pool.Get_Sequence(handle, sequence);
	Check(Sequence_Is(sequence, { rig.Clip("ENDGAP", 2) }, 0, 0, 1), "decay after the fade");
	rig.Tick(110);
	Check(!rig.Pool.Is_Valid(handle) && rig.Provider.Balanced(), "done and balanced");

	AudioEventTypeClass & stopped = rig.Type("STOPGAP", 1, SOUND_CONTROL_LOOP);
	stopped.DelayMin = 500;
	stopped.DelayMax = 500;
	handle = rig.Pool.Start(stopped, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	rig.Tick(110);
	Check(rig.Pool.State(handle) == AUDIO_EVENT_GAP, "in the gap");
	rig.Pool.Stop(handle);
	Check(!rig.Pool.Is_Valid(handle) && rig.Pool.Live_Count() == 0, "stop during the gap ends at once");
}


void Test_Clock_Clamp(void)
{
	RigClass rig;
	AudioEventTypeClass & pre = rig.Type("CLAMP", 1, SOUND_CONTROL_PREDELAY);
	pre.DelayMin = 1000;
	pre.DelayMax = 1000;
	AudioHandle handle = rig.Pool.Start(pre, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	rig.Now += 5000;
	rig.Pool.Service(rig.Now);
	Check(rig.Pool.State(handle) == AUDIO_EVENT_PENDING, "a five second stall does not fire the delay");
	rig.Tick(250);
	rig.Tick(250);
	Check(rig.Pool.State(handle) == AUDIO_EVENT_PENDING, "delay still running after the clamped ticks");
	rig.Tick(250);
	Check(rig.Pool.State(handle) == AUDIO_EVENT_PLAYING, "delay fires once the clamped clock catches up");
}


// Whether the handle's event is playing now.
static bool Playing(RigClass & rig, AudioHandle handle)
{
	return(rig.Pool.State(handle) == AUDIO_EVENT_PLAYING);
}


void Test_Limit(void)
{
	RigClass rig;

	AudioEventTypeClass & type = rig.Type("LIM", 1);
	type.Limit = 2;
	AudioHandle loud = rig.Pool.Start(type, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	AudioHandle quiet = rig.Pool.Start(type, AUDIO_GROUP_SFX, 0.5f, 0.0f);
	AudioHandle mid = rig.Pool.Start(type, AUDIO_GROUP_SFX, 0.8f, 0.0f);
	Check(!Playing(rig, loud), "a limited type's request waits for the next service");
	rig.Tick(1);
	Check(Playing(rig, mid), "third start admitted");
	Check(!rig.Pool.Is_Valid(quiet), "quietest evicted");
	Check(Playing(rig, loud) && Playing(rig, mid), "louder two remain");
	Check(rig.Pool.Live_Count(type) == 2 && type.LiveCount == 2, "limit holds");
	AudioHandle softer = rig.Pool.Start(type, AUDIO_GROUP_SFX, 0.3f, 0.0f);
	rig.Tick(1);
	Check(!rig.Pool.Is_Valid(softer), "a quieter newcomer is refused");
	Check(rig.Pool.Live_Count(type) == 2 && type.LiveCount == 2, "refusal leaves the count");

	AudioEventTypeClass & single = rig.Type("ONE", 1);
	single.Limit = 1;
	AudioHandle first = rig.Pool.Start(single, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	rig.Tick(1);
	AudioHandle second = rig.Pool.Start(single, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	rig.Tick(1);
	Check(!rig.Pool.Is_Valid(second) && Playing(rig, first), "equal volume: a newcomer is refused by a copy from an earlier service");
	rig.Pool.Stop(first);
	rig.Tick(1);
	first = rig.Pool.Start(single, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	second = rig.Pool.Start(single, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	rig.Tick(1);
	Check(!rig.Pool.Is_Valid(first) && Playing(rig, second), "equal volume: the later of two requests in one service wins");
	rig.Pool.Stop(second);
	rig.Tick(1);
	second = rig.Pool.Start(single, AUDIO_GROUP_SFX, 0.95f, 0.0f);
	rig.Tick(1);
	AudioHandle near = rig.Pool.Start(single, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	rig.Tick(1);
	Check(!rig.Pool.Is_Valid(near) && Playing(rig, second), "within a tenth of the type's volume counts as equal");
	near = second;
	rig.Pool.Stop(near);
	rig.Tick(1);

	AudioEventTypeClass & interrupt = rig.Type("INT", 1, SOUND_CONTROL_INTERRUPT);
	interrupt.Limit = 1;
	first = rig.Pool.Start(interrupt, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	rig.Tick(1);
	second = rig.Pool.Start(interrupt, AUDIO_GROUP_SFX, 0.92f, 0.0f);
	rig.Tick(1);
	Check(!rig.Pool.Is_Valid(first) && Playing(rig, second), "interrupt: an equal newcomer replaces a copy from an earlier service");
	AudioHandle third = rig.Pool.Start(interrupt, AUDIO_GROUP_SFX, 0.92f, 0.0f);
	AudioHandle fourth = rig.Pool.Start(interrupt, AUDIO_GROUP_SFX, 0.92f, 0.0f);
	rig.Tick(1);
	Check(!rig.Pool.Is_Valid(fourth) && !rig.Pool.Is_Valid(second) && Playing(rig, third), "interrupt: the first of two equal requests in one service wins");
	fourth = rig.Pool.Start(interrupt, AUDIO_GROUP_SFX, 0.8f, 0.0f);
	rig.Tick(1);
	Check(!rig.Pool.Is_Valid(fourth) && Playing(rig, third), "interrupt: a newcomer quieter by more than a tenth is refused");

	// A burst like Explosion14 (Limit 5, INTERRUPT): ten equal requests in one service keep five, and a later single request
	// replaces one copy, so the live count never passes the Limit.
	AudioEventTypeClass & burst = rig.Type("BURST", 1, SOUND_CONTROL_INTERRUPT);
	burst.Limit = 5;
	AudioHandle volley[10];
	for (int i = 0; i < 10; i++) {
		volley[i] = rig.Pool.Start(burst, AUDIO_GROUP_SFX, 0.8f, 0.0f);
	}
	rig.Tick(1);
	int kept = 0;
	for (int i = 0; i < 10; i++) {
		kept += rig.Pool.Is_Valid(volley[i]) ? 1 : 0;
	}
	Check(kept == 5 && rig.Pool.Live_Count(burst) == 5, "interrupt burst: ten requests in one service leave five copies");
	AudioHandle latecomer = rig.Pool.Start(burst, AUDIO_GROUP_SFX, 0.8f, 0.0f);
	rig.Tick(1);
	Check(Playing(rig, latecomer) && rig.Pool.Live_Count(burst) == 5, "interrupt burst: a later request replaces one copy");
	rig.Pool.Stop_All();
	rig.Tick(1);

	AudioEventTypeClass & unlimited = rig.Type("ANY", 1);
	unlimited.Limit = 0;
	for (int i = 0; i < 6; i++) {
		AudioHandle any = rig.Pool.Start(unlimited, AUDIO_GROUP_SFX, 1.0f, 0.0f);
		Check(!any.Is_Null() && Playing(rig, any), "unlimited type starts at once");
	}

	AudioEventTypeClass & queued = rig.Type("QUE", 1, SOUND_CONTROL_QUEUE);
	queued.Limit = 1;
	first = rig.Pool.Start(queued, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	rig.Tick(1);
	second = rig.Pool.Start(queued, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	rig.Tick(1);
	Check(!second.Is_Null() && rig.Pool.State(second) == AUDIO_EVENT_PENDING, "queue parks the newcomer");
	rig.Tick(50);
	Check(rig.Pool.State(second) == AUDIO_EVENT_PENDING && Playing(rig, first), "parked while the first plays");
	rig.Tick(60);
	Check(!rig.Pool.Is_Valid(first) && rig.Pool.State(second) == AUDIO_EVENT_PLAYING, "queued event starts when the slot frees");
	third = rig.Pool.Start(queued, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	rig.Tick(1);
	rig.Pool.Stop(second);
	for (int i = 0; i < 25; i++) {
		rig.Tick(100);
	}
	Check(!rig.Pool.Is_Valid(third), "a queued event that waited out its turn was dropped or finished");
}


void Test_Budget(void)
{
	RigClass rig;
	rig.Pool.Set_Budget(2);
	Check(rig.Pool.Budget() == 2, "budget set");

	AudioEventTypeClass & low = rig.Type("LOW", 1);
	low.Priority = 10;
	AudioEventTypeClass & high = rig.Type("HIGH", 1);
	high.Priority = 50;
	AudioEventTypeClass & lowest = rig.Type("LOWEST", 1);
	lowest.Priority = 5;

	AudioHandle a = rig.Pool.Start(low, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	AudioHandle b = rig.Pool.Start(low, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	Check(rig.Pool.Effects_In_Use() == 2, "budget full");
	AudioHandle c = rig.Pool.Start(high, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	Check(!c.Is_Null(), "higher priority steals");
	Check(!rig.Pool.Is_Playing(a) && rig.Pool.Is_Playing(b), "the older of two equals is stolen");
	Check(rig.Pool.Effects_In_Use() == 2, "stolen voice leaves the budget at once");

	AudioHandle d = rig.Pool.Start(lowest, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	Check(d.Is_Null(), "lower priority is refused when the budget is full");

	AudioHandle e = rig.Pool.Start(high, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	Check(!e.Is_Null() && !rig.Pool.Is_Playing(b) && rig.Pool.Is_Playing(c), "lowest priority is the victim, not the oldest");

	AudioHandle f = rig.Pool.Start(high, AUDIO_GROUP_SFX, 0.5f, 0.0f);
	Check(f.Is_Null(), "same priority, quieter: refused");
	AudioHandle g = rig.Pool.Start(high, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	Check(g.Is_Null(), "same priority, same volume: refused");

	rig.Pool.Retarget(c, 0.5f, 0.0f);
	AudioHandle h = rig.Pool.Start(high, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	Check(!h.Is_Null() && !rig.Pool.Is_Playing(c) && rig.Pool.Is_Playing(e), "same priority: the one quieter by ten percent is stolen");

	AudioStreamClass stream;
	stream.Init(4800, 1, RATE);
	AudioHandle music = rig.Pool.Start_Stream(&stream, AUDIO_GROUP_MUSIC, 1.0f, 0.0f);
	Check(!music.Is_Null() && rig.Pool.Effects_In_Use() == 2, "a stream is outside the budget");
	AudioHandle speech = rig.Pool.Start_Stream(&stream, AUDIO_GROUP_SPEECH, 1.0f, 0.0f);
	Check(!speech.Is_Null(), "streams start while the effects budget is full");
	rig.Pool.Stop(music);
	rig.Pool.Stop(speech);

	rig.Tick(20);
	Check(rig.Pool.Effects_In_Use() == 2 && rig.Pool.Live_Count() == 2, "after the ramps only the two winners remain");
	rig.Tick(200);
	Check(rig.Pool.Live_Count() == 0 && rig.Provider.Balanced(), "all done and balanced");
}


void Test_Levels(void)
{
	RigClass rig;

	AudioEventTypeClass & type = rig.Type("LVL", 1, SOUND_CONTROL_LOOP, 0, 0, 0.5f);
	AudioHandle handle = rig.Pool.Start(type, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	rig.Tick(20);
	Check(Near(rig.Last_Sample(), 0.5f, 0.01f), "full level passes the clip through");

	rig.Pool.Set_Volume(handle, 0.5f);
	rig.Tick(100);
	Check(Near(rig.Last_Sample(), 0.5f * Audio_Perceptual_Gain(0.5f), 0.01f), "set volume goes through the loudness curve");

	rig.Pool.Retarget(handle, 1.0f, -1.0f);
	rig.Tick(100);
	Check(Near(rig.Output[rig.Output.size() - 2], 0.5f, 0.01f) && Near(rig.Output[rig.Output.size() - 1], 0.0f, 0.01f), "hard left pan");
	rig.Pool.Stop(handle);
	rig.Tick(20);

	AudioEventTypeClass & half = rig.Type("HALF", 1, SOUND_CONTROL_LOOP, 0, 0, 0.5f);
	half.Volume = 0.5f;
	handle = rig.Pool.Start(half, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	rig.Tick(20);
	Check(Near(rig.Last_Sample(), 0.5f * Audio_Perceptual_Gain(0.5f), 0.01f), "type volume scales the level");
	rig.Pool.Stop(handle);
	rig.Tick(20);

	AudioEventTypeClass & shifted = rig.Type("VSH", 1, SOUND_CONTROL_LOOP, 0, 0, 0.5f);
	shifted.VShiftMin = -50;
	shifted.VShiftMax = -50;
	handle = rig.Pool.Start(shifted, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	rig.Tick(20);
	Check(Near(rig.Last_Sample(), 0.5f * Audio_Perceptual_Gain(0.5f), 0.01f), "volume shift attenuates once per event");
	rig.Pool.Stop(handle);
	rig.Tick(20);

	AudioEventTypeClass & pitched = rig.Type("FSH", 1, SOUND_CONTROL_NONE, 0, 0, 0.0f);
	pitched.FShiftMin = 100;
	pitched.FShiftMax = 100;
	handle = rig.Pool.Start(pitched, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	rig.Tick(60);
	Check(!rig.Pool.Is_Valid(handle), "double pitch halves the play time");

	AudioEventTypeClass & paused = rig.Type("PAUSE", 1, SOUND_CONTROL_NONE);
	handle = rig.Pool.Start(paused, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	rig.Pool.Pause(handle);
	rig.Tick(300);
	Check(rig.Pool.Is_Playing(handle), "paused event does not advance");
	rig.Pool.Resume(handle);
	rig.Tick(120);
	Check(!rig.Pool.Is_Valid(handle), "resumed event finishes");
}


void Test_Samples_And_Handles(void)
{
	RigClass rig;

	AudioSampleClass * clip = rig.Provider.Add("RAW", 0, 0.25f);
	int tag = 0;
	AudioHandle raw = rig.Pool.Start_Sample(rig.Provider.Pin(clip), AUDIO_GROUP_SYSTEM, 1.0f, 255, &tag);
	Check(!raw.Is_Null() && rig.Pool.Type(raw) == nullptr, "raw play has no type");
	Check(rig.Pool.Is_Tag_Playing(&tag), "tag found");
	Check(rig.Pool.Effects_In_Use() == 1, "system group counts toward the budget");
	rig.Tick(20);
	Check(Near(rig.Last_Sample(), 0.25f, 0.01f), "raw clip plays at its level");
	rig.Pool.Stop_Tag(&tag);
	Check(!rig.Pool.Is_Tag_Playing(&tag) && !rig.Pool.Is_Valid(raw), "stop by tag");
	rig.Tick(20);
	Check(rig.Provider.Balanced(), "raw pin returned");

	AudioEventTypeClass & type = rig.Type("REUSE", 1);
	AudioHandle first = rig.Pool.Start(type, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	unsigned index = first.Index();
	rig.Tick(120);
	Check(!rig.Pool.Is_Valid(first), "first event done");
	AudioHandle again;
	for (int i = 0; i < AUDIO_MAX_EVENTS && (again.Is_Null() || again.Index() != index); i++) {
		again = rig.Pool.Start(type, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	}
	Check(again.Index() == index && again.Generation() != first.Generation(), "slot reused with a new generation");
	Check(!rig.Pool.Is_Valid(first) && rig.Pool.Is_Valid(again), "stale handle stays invalid after reuse");

	rig.Pool.Stop_Group(AUDIO_GROUP_SFX, 0);
	Check(rig.Pool.Live_Count() == 0, "stop group empties the group");
	rig.Tick(20);

	AudioEventTypeClass & missing = rig.Type("GAP", 3);
	rig.Provider.Add("GAP", 0)->Frames = 0;
	AudioHandle skipped = rig.Pool.Start(missing, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	AudioSequenceClass sequence;
	rig.Pool.Get_Sequence(skipped, sequence);
	Check(sequence.Count == 1 && sequence.Clips[0] == rig.Clip("GAP", 0), "an unplayable clip is still handed to the mixer, which skips it");
	rig.Tick(20);
	Check(!rig.Pool.Is_Valid(skipped) && rig.Provider.Balanced(), "the mixer refused it and the pool cleaned up");

	AudioEventTypeClass & none = rig.Type("NONE", 2);
	std::strcpy(none.Name, "OTHER");
	AudioHandle refused = rig.Pool.Start(none, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	Check(refused.Is_Null() && none.LiveCount == 0, "a type whose clips are all missing refuses cleanly");

	AudioEventTypeClass & live = rig.Type("LIVE", 1, SOUND_CONTROL_LOOP);
	rig.Pool.Start(live, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	rig.Pool.Start(live, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	Check(rig.Pool.Live_Count() == 2, "two loops live");
	rig.Pool.Stop_All();
	Check(rig.Pool.Live_Count() == 0 && live.LiveCount == 0, "stop all");
	rig.Tick(20);
	Check(rig.Provider.Balanced(), "everything released");
}


// A start between two service calls must not take the voice of an event whose
// clip has ended but which has not been serviced yet.
void Test_Voice_Ownership(void)
{
	RigClass rig;
	AudioEventTypeClass & type = rig.Type("OWN", 1);
	AudioHandle first = rig.Pool.Start(type, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	rig.Run(120 * (RATE / 1000));
	Check(rig.Mixer.Voice_State(0) == AudioVoiceState::DONE, "first voice done but not yet serviced");
	Check(rig.Pool.Is_Playing(first), "first event not yet reaped");

	AudioHandle second = rig.Pool.Start(type, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	Check(!second.Is_Null(), "second start admitted");
	Check(!rig.Pool.Is_Valid(first), "starting another event reaps the finished one");
	rig.Tick(50);
	Check(rig.Pool.Is_Playing(second), "second event keeps its voice through the next service");
	Check(rig.Pool.Effects_In_Use() == 1 && rig.Pool.Live_Count() == 1, "one live event");
	rig.Tick(100);
	Check(!rig.Pool.Is_Valid(second) && rig.Provider.Balanced(), "second event finishes on its own");

	// The same with the finished voice belonging to an event of another type.
	AudioEventTypeClass & other = rig.Type("OWN2", 1, SOUND_CONTROL_LOOP);
	first = rig.Pool.Start(type, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	rig.Run(120 * (RATE / 1000));
	second = rig.Pool.Start(other, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	for (int i = 0; i < 10; i++) {
		rig.Tick(100);
	}
	Check(rig.Pool.Is_Playing(second) && rig.Pool.Effects_In_Use() == 1, "a loop started over a finished voice keeps playing");
}


void Test_Stream_Controls(void)
{
	RigClass rig;
	AudioStreamClass stream;
	Check(stream.Init(RATE * 4, 1, RATE), "stream ring of four seconds");
	std::vector<int16_t> constant((size_t)RATE * 4, (int16_t)(0.5f * 32767.0f));
	stream.Ring.Write(constant.data(), (unsigned)constant.size());

	// A fade in: start silent, then ramp the volume up.
	AudioHandle handle = rig.Pool.Start_Stream(&stream, AUDIO_GROUP_MUSIC, 0.0f, 0.0f);
	Check(!handle.Is_Null(), "a silent stream starts");
	rig.Pool.Set_Volume(handle, 1.0f, 200);
	rig.Tick(100);
	float middle = std::fabs(rig.Last_Sample());
	rig.Tick(150);
	float full = std::fabs(rig.Last_Sample());
	Check(middle > 0.01f && middle < full, "the volume rises over the requested time");
	Check(full > 0.45f, "the volume reaches the requested level");

	rig.Pool.Pause(handle, 50);
	rig.Tick(100);
	Check(rig.Last_Sample() == 0.0f, "a paused stream is silent");
	Check(rig.Pool.Is_Playing(handle) && !rig.Pool.Is_Finished(handle), "a paused stream keeps its event");
	rig.Pool.Resume(handle, 50);
	rig.Tick(100);
	Check(std::fabs(rig.Last_Sample()) > 0.45f, "a resumed stream plays at its level again");

	// A long fade out can be cut short, but not lengthened.
	rig.Pool.Fade(handle, 1000);
	rig.Tick(100);
	Check(!rig.Pool.Is_Valid(handle) && !rig.Pool.Is_Finished(handle), "a fading stream is not finished");
	rig.Pool.Cut(handle, 20);
	rig.Tick(50);
	Check(rig.Pool.Is_Finished(handle), "a cut fade finishes early");

	AudioHandle kept = rig.Pool.Start_Stream(&stream, AUDIO_GROUP_MUSIC, 1.0f, 0.0f);
	rig.Pool.Fade(kept, 20);
	rig.Pool.Cut(kept, 1000);
	rig.Tick(50);
	Check(rig.Pool.Is_Finished(kept), "a cut never lengthens a fade");

	// Stopping a paused stream ends it at once.
	AudioHandle paused = rig.Pool.Start_Stream(&stream, AUDIO_GROUP_MUSIC, 1.0f, 0.0f);
	rig.Pool.Pause(paused);
	rig.Tick(10);
	rig.Pool.Stop(paused);
	rig.Tick(10);
	Check(rig.Pool.Is_Finished(paused), "a stopped paused stream is finished");

	// A stop during a slow fade in ends with the stop's own ramp.
	AudioHandle rising = rig.Pool.Start_Stream(&stream, AUDIO_GROUP_MUSIC, 0.0f, 0.0f);
	rig.Pool.Set_Volume(rising, 1.0f, 2000);
	rig.Tick(100);
	rig.Pool.Stop(rising);
	rig.Tick(20);
	Check(rig.Pool.Is_Finished(rising), "a stop during a fade in finishes at once");
}


void Test_Crossfade_Commands(void)
{
	RigClass rig;
	AudioStreamClass one;
	AudioStreamClass two;
	one.Init(RATE * 4, 1, RATE);
	two.Init(RATE * 4, 1, RATE);
	std::vector<int16_t> constant((size_t)RATE * 4, (int16_t)(0.5f * 32767.0f));
	one.Ring.Write(constant.data(), (unsigned)constant.size());
	two.Ring.Write(constant.data(), (unsigned)constant.size());

	AudioHandle old = rig.Pool.Start_Stream(&one, AUDIO_GROUP_MUSIC, 1.0f, 0.0f);
	rig.Tick(100);
	unsigned dropped = rig.Mixer.Dropped_Commands();
	rig.Pool.Fade(old, 3000);
	rig.Tick(16);
	AudioHandle next = rig.Pool.Start_Stream(&two, AUDIO_GROUP_MUSIC, 0.0f, 0.0f);
	rig.Pool.Set_Volume(next, 0.5f, 3000);
	for (int i = 0; i < 300; i++) {
		rig.Tick(16);
	}
	Check(rig.Mixer.Dropped_Commands() == dropped, "a crossfade drops no commands");
	for (int i = 0; i < 100; i++) {
		rig.Tick(16);
	}
	Check(rig.Pool.Is_Finished(old), "a stream faded out finishes");
	rig.Pool.Fade(next, 1500);
	for (int i = 0; i < 120; i++) {
		rig.Tick(16);
	}
	Check(rig.Pool.Is_Finished(next), "a stream faded while its volume rose finishes");
}


void Test_Stress_With_Music(void)
{
	RigClass rig;
	rig.Pool.Set_Budget(4);
	rig.RandomHigh = 0;

	AudioEventTypeClass * types[] = {
		&rig.Type("S1", 1),
		&rig.Type("S2", 2, SOUND_CONTROL_RANDOM),
		&rig.Type("S3", 3, SOUND_CONTROL_LOOP | SOUND_CONTROL_ATTACK | SOUND_CONTROL_DECAY, 1, 1),
		&rig.Type("S4", 1, SOUND_CONTROL_LOOP),
		&rig.Type("S5", 1, SOUND_CONTROL_QUEUE),
		&rig.Type("S6", 1, SOUND_CONTROL_PREDELAY),
		&rig.Type("S7", 2, SOUND_CONTROL_LOOP | SOUND_CONTROL_INTERRUPT),
	};
	types[1]->Limit = 2;
	types[3]->Loop = 3;
	types[3]->DelayMin = 30;
	types[3]->DelayMax = 80;
	types[4]->Limit = 1;
	types[5]->DelayMin = 20;
	types[5]->DelayMax = 60;
	types[6]->Limit = 1;
	for (int t = 0; t < 7; t++) {
		types[t]->Priority = 10 + t * 10;
	}

	AudioStreamClass rings[3];
	std::vector<int16_t> constant((size_t)RATE * 8, (int16_t)(0.5f * 32767.0f));
	for (AudioStreamClass & ring : rings) {
		ring.Init(RATE * 8, 1, RATE);
		ring.Ring.Write(constant.data(), (unsigned)constant.size());
	}

	unsigned seed = 12345u;
	auto next = [&seed](unsigned range) {
		seed = seed * 1103515245u + 12345u;
		return((seed >> 16) % range);
	};

	std::vector<AudioHandle> handles;
	int music = 0;
	AudioHandle current = rig.Pool.Start_Stream(&rings[0], AUDIO_GROUP_MUSIC, 1.0f, 0.0f);
	AudioHandle fading;
	unsigned fadedat = 0;
	bool fadeok = true;
	unsigned dropped = rig.Mixer.Dropped_Commands();

	for (int tick = 0; tick < 3000; tick++) {
		for (unsigned n = next(4); n > 0; n--) {
			AudioHandle h = rig.Pool.Start(*types[next(7)], AUDIO_GROUP_SFX, 0.2f + 0.1f * (float)next(8), 0.0f);
			if (!h.Is_Null()) {
				handles.push_back(h);
			}
		}
		for (AudioHandle h : handles) {
			rig.Pool.Retarget(h, 0.2f + 0.1f * (float)next(8), (float)next(3) - 1.0f);
		}
		if (!handles.empty() && next(5) == 0) {
			AudioHandle h = handles[next((unsigned)handles.size())];
			switch (next(3)) {
				case 0: rig.Pool.Stop(h); break;
				case 1: rig.Pool.End(h); break;
				default: rig.Pool.Fade(h, 50 + (int)next(500)); break;
			}
		}
		if (handles.size() > 200) {
			handles.erase(handles.begin(), handles.begin() + 100);
		}

		// A song change every two seconds: the old one fades over 1.5 s, the next waits for it.
		if (tick % 125 == 0 && tick > 0 && fading.Is_Null()) {
			rig.Pool.Fade(current, 1500);
			fading = current;
			fadedat = rig.Now;
			current.Clear();
		}
		if (!fading.Is_Null() && rig.Pool.Is_Finished(fading)) {
			if (rig.Now - fadedat > 1700) {
				fadeok = false;
			}
			fading.Clear();
			music = (music + 1) % 3;
			rings[music].Ring.Write(constant.data(), rings[music].Ring.Available_Write());
			current = rig.Pool.Start_Stream(&rings[music], AUDIO_GROUP_MUSIC, 1.0f, 0.0f);
		} else if (!fading.Is_Null() && rig.Now - fadedat > 1700) {
			fadeok = false;
		}
		rig.Tick(16);
	}

	Check(fadeok, "under load, a faded song finishes within its fade");
	Check(rig.Mixer.Dropped_Commands() == dropped, "under load, no command reaches a voice its event no longer owns");
}


void Test_Unchanged_Retargets(void)
{
	RigClass rig;
	AudioEventTypeClass & loop = rig.Type("AMB", 1, SOUND_CONTROL_LOOP);
	AudioHandle hum = rig.Pool.Start(loop, AUDIO_GROUP_SFX, 0.5f, 0.25f);
	rig.Tick(16);

	// Placed sounds are re-aimed on every update, many times between two renders.
	unsigned dropped = rig.Mixer.Dropped_Commands();
	for (int i = 0; i < AUDIO_COMMAND_QUEUE_SIZE * 4; i++) {
		rig.Pool.Retarget(hum, 0.5f, 0.25f);
		rig.Pool.Set_Volume(hum, 0.5f);
		rig.Pool.Set_Pan(hum, 0.25f);
	}
	rig.Pool.Fade(hum, 100);
	for (int i = 0; i < 20; i++) {
		rig.Tick(16);
	}
	Check(rig.Mixer.Dropped_Commands() == dropped, "unchanged re-aims send no commands");
	Check(rig.Pool.Is_Finished(hum), "a stop after many unchanged re-aims still arrives");
}


void Test_Lost_Changes(void)
{
	RigClass rig;
	AudioEventTypeClass & loop = rig.Type("DRONE", 1, SOUND_CONTROL_LOOP, 0, 0, 0.5f);
	AudioHandle drone = rig.Pool.Start(loop, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	rig.Tick(20);
	float full = rig.Last_Sample();
	Check(full > 0.4f, "the drone plays at full level");

	// A change refused because the ring is full is sent again when it is repeated.
	AudioCommand filler = {};
	filler.Type = AudioCommandType::SET_PITCH;
	filler.Slot = AUDIO_MAX_VOICES - 1;
	while (rig.Mixer.Push(filler)) {
	}
	rig.Pool.Set_Volume(drone, 0.25f);
	rig.Tick(20);
	rig.Pool.Set_Volume(drone, 0.25f);
	rig.Tick(100);
	Check(Near(rig.Last_Sample(), 0.5f * Audio_Perceptual_Gain(0.25f), 0.01f), "a volume change the ring refused is sent when repeated");

	while (rig.Mixer.Push(filler)) {
	}
	rig.Pool.Set_Pan(drone, -1.0f);
	rig.Tick(20);
	rig.Pool.Set_Pan(drone, -1.0f);
	rig.Tick(100);
	Check(Near(rig.Output[rig.Output.size() - 1], 0.0f, 0.01f), "a pan change the ring refused is sent when repeated");

	// A change with its own time replaces a slower one to the same volume.
	rig.Pool.Set_Volume(drone, 1.0f, 5000);
	rig.Tick(20);
	rig.Pool.Set_Volume(drone, 1.0f, 0);
	rig.Tick(20);
	Check(Near(rig.Last_Sample(), 0.5f, 0.01f), "an immediate change is not held to an earlier slow one");
}


// A game that ran on without being heard asks for sounds all the while. Only the loops among them are still wanted
// when it is heard again.
void Test_Drop_Requests(void)
{
	RigClass rig;
	unsigned const mark = rig.Pool.Request_Mark();
	AudioHandle const loop = rig.Pool.Start(rig.Type("engine", 1, SOUND_CONTROL_LOOP), AUDIO_GROUP_SFX, 1.0f, 0.0f);

	std::vector<AudioHandle> stale;
	for (int type = 0; type < 10; type++) {
		std::string const name = "stale" + std::to_string(type);
		AudioEventTypeClass & shot = rig.Type(name.c_str(), 1);
		shot.Limit = (type & 1) != 0 ? 5 : 0;
		for (int copy = 0; copy < 5; copy++) {
			stale.push_back(rig.Pool.Start(shot, (type & 2) != 0 ? AUDIO_GROUP_UNIT_VOICE : AUDIO_GROUP_SFX, 1.0f, 0.0f));
		}
	}

	rig.Pool.Drop_One_Shots_Since(mark);
	rig.Tick(60000);
	bool gone = true;
	for (AudioHandle const & handle : stale) {
		gone = gone && !rig.Pool.Is_Valid(handle);
	}
	Check(gone, "no shot or unit reply asked for since the mark is heard");
	Check(rig.Pool.Is_Playing(loop), "a loop asked for since the mark plays");
}


// Every sound of a group pauses and goes on together, for a movie in the middle of a mission.
void Test_Pause_Group(void)
{
	RigClass rig;
	AudioHandle const loop = rig.Pool.Start(rig.Type("engine", 1, SOUND_CONTROL_LOOP, 0, 0, 0.5f), AUDIO_GROUP_SFX, 1.0f, 0.0f);
	rig.Tick(50);
	Check(rig.Last_Sample() != 0.0f, "the loop is heard");
	rig.Pool.Pause_Group(AUDIO_GROUP_SFX, 0);
	rig.Tick(50);
	Check(rig.Last_Sample() == 0.0f && rig.Pool.Is_Playing(loop), "a paused group is silent and keeps its place");
	rig.Pool.Resume_Group(AUDIO_GROUP_SFX, 0);
	rig.Tick(50);
	Check(rig.Last_Sample() != 0.0f, "a resumed group is heard again");
}


void Test_Shutdown_Releases(void)
{
	ProviderClass provider;
	AudioMixerClass mixer;
	AudioEventTypeClass type;
	std::strcpy(type.Name, "SD");
	type.SoundCount = 1;
	type.Control = SOUND_CONTROL_LOOP;
	provider.Add("SD", 0);
	{
		AudioEventPoolClass pool;
		Check(mixer.Init(RATE, 2) && pool.Init(&mixer, &provider), "pool ready");
		Check(!pool.Init(&mixer, &provider), "second init refused");
		AudioHandle handle = pool.Start(type, AUDIO_GROUP_SFX, 1.0f, 0.0f);
		Check(pool.Is_Playing(handle), "playing before shutdown");
		pool.Shutdown();
		Check(provider.Balanced() && type.LiveCount == 0, "shutdown releases pins and counts");
		Check(!pool.Is_Valid(handle), "handles die with the pool");
	}
	mixer.Shutdown();
}

} // namespace


// A unit voice shares the effect budget with sound effects: it takes a slot and a higher-priority effect steals it.
void Test_Unit_Voice_Budget(void)
{
	RigClass rig;
	rig.Pool.Set_Budget(1);

	AudioEventTypeClass & reply = rig.Type("REPLY", 1);
	reply.Priority = 10;
	AudioEventTypeClass & effect = rig.Type("BOOM", 1);
	effect.Priority = 50;

	AudioHandle voice = rig.Pool.Start(reply, AUDIO_GROUP_UNIT_VOICE, 1.0f, 0.0f);
	Check(!voice.Is_Null() && rig.Pool.Effects_In_Use() == 1, "a unit voice counts against the effect budget");

	AudioHandle boom = rig.Pool.Start(effect, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	Check(!boom.Is_Null() && !rig.Pool.Is_Playing(voice) && rig.Pool.Is_Playing(boom), "a higher-priority effect steals a unit voice");

	rig.Tick(200);
	Check(rig.Pool.Live_Count() == 0 && rig.Provider.Balanced(), "unit voice test is done and balanced");
}


// With a unit voice budget of their own, unit voices and effects never take each other's voices: a full effect budget
// leaves a unit voice its place, a higher-priority effect does not steal it, and only another unit voice can.
void Test_Separate_Unit_Voice_Budget(void)
{
	RigClass rig;
	rig.Pool.Set_Budget(2);
	rig.Pool.Set_Unit_Voice_Budget(1);
	Check(rig.Pool.Unit_Voice_Budget() == 1, "unit voice budget set");

	AudioEventTypeClass & reply = rig.Type("REPLY", 1);
	reply.Priority = 10;
	AudioEventTypeClass & effect = rig.Type("BOOM", 1);
	effect.Priority = 50;
	AudioEventTypeClass & cry = rig.Type("CRY", 1);
	cry.Priority = 50;
	AudioEventTypeClass & big = rig.Type("BIG", 1);
	big.Priority = 100;

	AudioHandle first = rig.Pool.Start(effect, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	AudioHandle second = rig.Pool.Start(effect, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	AudioHandle voice = rig.Pool.Start(reply, AUDIO_GROUP_UNIT_VOICE, 1.0f, 0.0f);
	Check(!first.Is_Null() && !second.Is_Null() && !voice.Is_Null(), "a unit voice plays with the effect budget full");

	AudioHandle third = rig.Pool.Start(big, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	Check(!third.Is_Null() && rig.Pool.Is_Playing(voice) && !rig.Pool.Is_Playing(first), "a stronger effect takes an effect's place, not the unit voice's");

	AudioHandle louder = rig.Pool.Start(cry, AUDIO_GROUP_UNIT_VOICE, 1.0f, 0.0f);
	Check(!louder.Is_Null() && !rig.Pool.Is_Playing(voice) && rig.Pool.Is_Playing(second) && rig.Pool.Is_Playing(third), "a stronger unit voice takes the weaker one's place");

	rig.Pool.Set_Unit_Voice_Budget(0);
	AudioHandle shared = rig.Pool.Start(effect, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	Check(shared.Is_Null() && rig.Pool.Effects_In_Use() == 3, "with no budget of their own unit voices count against the effect budget again");

	rig.Tick(200);
	Check(rig.Pool.Live_Count() == 0 && rig.Provider.Balanced(), "separate budget test is done and balanced");
}


// Keeps every report the pool makes.
class RecorderClass : public AudioEventObserverClass
{
	public:
		void Report(AudioEventReportClass const & report) override
		{
			Fates.push_back(report.Fate);
			Handles.push_back(report.Handle);
			Bys.push_back(report.By);
			Sounds.push_back(report.SoundCount > 0 ? report.Sounds[0] : "");
		}

		std::vector<AudioEventFate> Fates;
		std::vector<AudioHandle> Handles;
		std::vector<AudioHandle> Bys;
		std::vector<std::string> Sounds;
};


// gamemd ranks a request at the next service and ends the copies past the Limit before they start; a sound that waits
// on PREDELAY takes part in the ranking from the moment it is asked for.
void Test_Limit_Timing(void)
{
	RigClass rig;
	RecorderClass recorder;
	rig.Pool.Set_Observer(&recorder);

	AudioEventTypeClass & type = rig.Type("TIM", 1);
	type.Limit = 1;
	AudioHandle quiet = rig.Pool.Start(type, AUDIO_GROUP_SFX, 0.5f, 0.0f);
	AudioHandle loud = rig.Pool.Start(type, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	Check(recorder.Fates.empty(), "timing: nothing starts or is cut before the service");
	rig.Tick(1);
	Check(recorder.Fates.size() == 2, "timing: one refusal and one start");
	if (recorder.Fates.size() == 2) {
		Check(recorder.Fates[0] == AudioEventFate::REFUSED_LIMIT && recorder.Handles[0] == quiet && recorder.Bys[0] == loud, "timing: the quieter copy is refused before it starts");
		Check(recorder.Fates[1] == AudioEventFate::STARTED && recorder.Handles[1] == loud, "timing: the louder copy starts");
	}

	AudioEventTypeClass & pre = rig.Type("PRE", 1, SOUND_CONTROL_PREDELAY);
	pre.Limit = 1;
	pre.DelayMin = 500;
	pre.DelayMax = 500;
	AudioHandle waiting = rig.Pool.Start(pre, AUDIO_GROUP_SFX, 0.5f, 0.0f);
	AudioHandle later = rig.Pool.Start(pre, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	rig.Tick(1);
	Check(!rig.Pool.Is_Valid(waiting) && rig.Pool.State(later) == AUDIO_EVENT_PENDING, "timing: a waiting PREDELAY copy is ranked when asked for");
	rig.Tick(250);
	rig.Tick(260);
	Check(rig.Pool.State(later) == AUDIO_EVENT_PLAYING && rig.Pool.Live_Count(pre) == 1, "timing: the surviving PREDELAY copy plays when its delay ends");
}


void Test_Observer(void)
{
	RigClass rig;
	RecorderClass recorder;

	AudioEventTypeClass & type = rig.Type("OBS", 2, SOUND_CONTROL_RANDOM);
	type.Limit = 1;
	AudioHandle unseen = rig.Pool.Start(type, AUDIO_GROUP_SFX, 0.5f, 0.0f);
	Check(!unseen.Is_Null(), "observer: a start before the observer");
	rig.Pool.Stop(unseen);
	rig.Tick(10);

	rig.Pool.Set_Observer(&recorder);
	AudioHandle quiet = rig.Pool.Start(type, AUDIO_GROUP_SFX, 0.5f, 0.0f);
	AudioHandle loud = rig.Pool.Start(type, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	AudioHandle refused = rig.Pool.Start(type, AUDIO_GROUP_SFX, 0.2f, 0.0f);
	rig.Tick(1);
	Check(!rig.Pool.Is_Valid(refused), "observer: the quieter third is refused");
	Check(recorder.Fates.size() == 3, "observer: two refusals and a start reported");
	if (recorder.Fates.size() == 3) {
		Check(recorder.Fates[0] == AudioEventFate::REFUSED_LIMIT && recorder.Handles[0] == quiet && recorder.Bys[0] == loud, "observer: the refusal names the event that took its place");
		Check(recorder.Fates[1] == AudioEventFate::REFUSED_LIMIT && recorder.Handles[1] == refused, "observer: the refusal gives the limit as its reason");
		Check(recorder.Fates[2] == AudioEventFate::STARTED && recorder.Handles[2] == loud, "observer: the louder start");
		Check(recorder.Sounds[2] == "OBS0", "observer: the start names the sound picked");
	}

	for (int i = 0; i < 4; i++) {
		rig.Tick(50);
	}
	Check(recorder.Fates.back() == AudioEventFate::FINISHED && recorder.Handles.back() == loud, "observer: a sound that plays out is reported finished");

	AudioHandle live = rig.Pool.Start(type, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	size_t before = recorder.Fates.size();
	rig.Pool.Report_Live();
	Check(recorder.Fates.size() == before + 1 && recorder.Fates.back() == AudioEventFate::LIVE && recorder.Handles.back() == live, "observer: the live event is listed");
	rig.Pool.Stop(live);
	Check(recorder.Fates.back() == AudioEventFate::STOPPED, "observer: a stop is reported");

	rig.Pool.Set_Observer(nullptr);
	before = recorder.Fates.size();
	rig.Pool.Start(type, AUDIO_GROUP_SFX, 1.0f, 0.0f);
	Check(recorder.Fates.size() == before, "observer: nothing is reported once it is removed");
}


int main(void)
{
	Test_One_Shot();
	Test_Attack_Body_Decay();
	Test_Loops();
	Test_Stop_And_End();
	Test_Delays();
	Test_Clock_Clamp();
	Test_Limit();
	Test_Limit_Timing();
	Test_Budget();
	Test_Unit_Voice_Budget();
	Test_Separate_Unit_Voice_Budget();
	Test_Levels();
	Test_Samples_And_Handles();
	Test_Voice_Ownership();
	Test_Stream_Controls();
	Test_Crossfade_Commands();
	Test_Stress_With_Music();
	Test_Unchanged_Retargets();
	Test_Lost_Changes();
	Test_Drop_Requests();
	Test_Pause_Group();
	Test_Shutdown_Releases();
	Test_Observer();

	std::printf("%d checks, %d failures\n", Checked, Failures);
	return(Failures == 0 ? 0 : 1);
}
