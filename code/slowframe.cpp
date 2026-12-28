/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "slowframe.h"

#include "monotonic.h"
#include "packetlog.h"
#include "perfstat.h"
#include "win.h"

#include <cstdint>
#include <intrin.h>


namespace {

// The parts that follow the phases of perfstat.h in the record.
enum SlowFramePart {
	PART_FRAME = PERF_PHASE_COUNT,	// the whole frame, waits included
	PART_CPU,						// processor time the game's thread got
	PART_NETWORK_WAIT,				// waiting for the other players
	PART_SAVE						// saving the game
};

// A frame is recorded when, without its wait for other players, it runs this many milliseconds over the length it was meant to have.
constexpr double SLOW_FRAME_EXCESS = 3.0;

// Shorter parts are left out of the record.
constexpr double SMALLEST_PART = 0.5;

bool IsRecording = false;
double LastEnd = 0.0;
std::uint64_t LastThreadCycles = 0;
std::uint64_t LastCounter = 0;


double Now(void)
{
	return(Monotonic_Nanoseconds() / 1e6);
}


void Add_Part(int part, double milliseconds, int frame)
{
	if (milliseconds >= SMALLEST_PART) {
		Packet_Log_Part(part, static_cast<unsigned int>(milliseconds * 1000.0), frame);
	}
}


void Start_Frame(double now, std::uint64_t cycles, std::uint64_t counter)
{
	LastEnd = now;
	LastThreadCycles = cycles;
	LastCounter = counter;
}

}	// namespace


/// <summary>Starts recording slow frames and names the parts in the packet record, which must be open.</summary>
void Slow_Frame_Start(void)
{
	Perf_Set_User(PERF_USER_PACKETS, true);
	for (int phase = 0; phase < PERF_PHASE_COUNT; phase++) {
		PerfPhaseInfo const & info = Perf_Phase_Info(static_cast<PerfPhase>(phase));
		Packet_Log_Part_Name(phase, info.Parent == PERF_PHASE_COUNT ? -1 : info.Parent,
			Perf_Phase_Domain(static_cast<PerfPhase>(phase)), info.Across, info.Name);
	}
	Packet_Log_Part_Name(PART_FRAME, -1, PERF_DOMAIN_FRAME, false, "frame");
	Packet_Log_Part_Name(PART_CPU, -1, PERF_DOMAIN_FRAME, false, "cpu");
	Packet_Log_Part_Name(PART_NETWORK_WAIT, -1, PERF_DOMAIN_FRAME, false, "netwait");
	Packet_Log_Part_Name(PART_SAVE, -1, PERF_DOMAIN_FRAME, false, "save");
	Packet_Log_Take_Wait();
	LastEnd = 0.0;
	IsRecording = true;
}


void Slow_Frame_Stop(void)
{
	if (IsRecording) {
		IsRecording = false;
		Perf_Set_User(PERF_USER_PACKETS, false);
	}
}


/// <summary>Records the parts of the frame that ends now when it ran over the target without its wait for the other players. Does nothing before Slow_Frame_Start.</summary>
void Slow_Frame_End(int frame, double target, double saving)
{
	if (!IsRecording) {
		return;
	}
	if (!Packet_Log_Is_Open()) {
		Slow_Frame_Stop();
		return;
	}

	ULONG64 cycles = 0;
	QueryThreadCycleTime(GetCurrentThread(), &cycles);
	std::uint64_t const counter = __rdtsc();
	double const now = Now();
	double const waited = Packet_Log_Take_Wait() / 1000.0;
	if (LastEnd == 0.0) {
		Start_Frame(now, cycles, counter);
		return;
	}

	double const length = now - LastEnd;
	if (length - waited > target + SLOW_FRAME_EXCESS) {
		Add_Part(PART_FRAME, length, frame);
		if (counter > LastCounter) {
			Add_Part(PART_CPU, length * static_cast<double>(cycles - LastThreadCycles) / static_cast<double>(counter - LastCounter), frame);
		}
		Add_Part(PART_NETWORK_WAIT, waited, frame);
		Add_Part(PART_SAVE, saving, frame);
		for (int phase = 0; phase < PERF_PHASE_COUNT; phase++) {
			PerfRing<float> const & history = Perf_Phase_History(static_cast<PerfPhase>(phase));
			int const samples = Perf_Newest_Since(Perf_Domain_Times(Perf_Phase_Domain(static_cast<PerfPhase>(phase))), LastEnd);
			double total = 0.0;
			for (int index = 0; index < samples && index < history.Count(); index++) {
				total += history.Newest(index);
			}
			Add_Part(phase, total, frame);
		}
	}
	Start_Frame(now, cycles, counter);
}
