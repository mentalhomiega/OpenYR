/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#if defined(_WIN32)

#include "win.h"

#include <atomic>

// The main thread's message pumps count here. Only beats from the main thread count, so another
// thread pumping messages cannot hide a stalled main thread. Header-only, so that harnesses which
// compile the pump without the rest of the engine still link.
inline DWORD HangWatchMainThread = 0;
inline std::atomic<unsigned int> HangWatchBeats { 0 };
inline std::atomic<unsigned int> HangWatchDialogs { 0 };
inline std::atomic<unsigned int> HangWatchLoads { 0 };
// Set once a crash report has begun. The crashing thread then waits on purpose, and the report pumps no messages.
inline std::atomic<bool> HangWatchCrashing { false };
// The stalls whose report is finished, down to its last log line. A test waits for it, since a busy PC may take many seconds.
inline std::atomic<unsigned int> HangWatchReports { 0 };

inline void Hang_Watchdog_Beat(void)
{
	if (GetCurrentThreadId() == HangWatchMainThread) {
		HangWatchBeats.fetch_add(1, std::memory_order_relaxed);
	}
}


// Adds one to Counter for as long as the object exists.
template<std::atomic<unsigned int> & Counter>
class HangWatchCounterScope
{
	public:
		HangWatchCounterScope(void) { Counter.fetch_add(1, std::memory_order_relaxed); }
		~HangWatchCounterScope(void) { Counter.fetch_sub(1, std::memory_order_relaxed); }
		HangWatchCounterScope(HangWatchCounterScope const &) = delete;
		HangWatchCounterScope & operator=(HangWatchCounterScope const &) = delete;
};


// Holds the watchdog back while the player answers a native dialog, which pumps no messages of
// the engine's own.
using HangWatchDialogScope = HangWatchCounterScope<HangWatchDialogs>;


// Lets a scenario load stall for longer before it is reported, since a load reads the whole
// scenario without pumping messages. The wait for the next beat starts again when the load ends.
class HangWatchLoadScope
{
	public:
		HangWatchLoadScope(void) { HangWatchLoads.fetch_add(1, std::memory_order_relaxed); }
		// The beat comes first, so the end of a long load is a sign of life before the limit falls back to the normal one.
		~HangWatchLoadScope(void) { Hang_Watchdog_Beat(); HangWatchLoads.fetch_sub(1, std::memory_order_relaxed); }
		HangWatchLoadScope(HangWatchLoadScope const &) = delete;
		HangWatchLoadScope & operator=(HangWatchLoadScope const &) = delete;
};


// Keeps the calling thread busy without pumping messages, so the watchdog has a stall to report.
// The autotest's stall steps are the only callers.
inline __declspec(noinline) void Hang_Watchdog_Test_Stall(unsigned int milliseconds)
{
	ULONGLONG const until = GetTickCount64() + milliseconds;
	while (GetTickCount64() < until) {
	}
}

#else

inline void Hang_Watchdog_Beat(void) {}

class HangWatchDialogScope
{
};

class HangWatchLoadScope
{
};

inline void Hang_Watchdog_Test_Stall(unsigned int) {}

#endif

// Starts the watchdog on the calling thread, which must be the main thread. It reads
// [Debug] HangSeconds= from the settings: 0 turns it off, and the default is 5.
void Hang_Watchdog_Start(void);

// Ends the watchdog for the rest of the run. Closing the program pumps no messages, so a slow close would be reported.
// Every way out through exit calls it; a report that is being written is still finished.
void Hang_Watchdog_Stop(void);
