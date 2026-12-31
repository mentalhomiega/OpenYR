/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "hangwatch.h"

#include "ccini.h"
#include "_rules.h"
#include "dbgprint.h"
#include "except.h"
#include "stallcapture.h"
#include "threadlift.h"

#include <algorithm>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#if defined(_WIN32)

namespace {

// How often the watchdog compares the beat counter with the value it saw last.
constexpr DWORD HANG_POLL_MILLISECONDS = 50;

// How long the main thread stands still before the threads of low priority are raised, and how often it is done again for
// threads that have started since.
constexpr ULONGLONG LIFT_AFTER_MILLISECONDS = 150;
constexpr ULONGLONG LIFT_AGAIN_MILLISECONDS = 1000;

constexpr unsigned int HANG_DEFAULT_SECONDS = 5;
constexpr unsigned int HANG_MAX_SECONDS = 3600;

// The longest a scenario load may stall before it is reported.
constexpr ULONGLONG HANG_LOAD_LIMIT_MILLISECONDS = 60000;

constexpr unsigned int HANG_LOCK_WAIT_MILLISECONDS = 2000;

// The logging lock may be held by the stalled thread, so these waits are bounded. The resumed wait
// runs once the thread is running again, when the lock can only be held briefly.
constexpr unsigned int HANG_LOG_WAIT_MILLISECONDS = 1000;
constexpr unsigned int HANG_RESUMED_LOG_WAIT_MILLISECONDS = 60000;

constexpr size_t HANG_REPORT_SIZE = 64 * 1024;

std::atomic<bool> Stopped { false };
ULONGLONG LimitMilliseconds = 0;
HANDLE MainThreadHandle = NULL;
char Report[HANG_REPORT_SIZE];
char DumpStatus[512];
char Header[96];
StallCaptureType Capture;
char Status[512];
char Folder[MAX_PATH];


ULONGLONG File_Time_Ticks(FILETIME const & time)
{
	return(((ULONGLONG)time.dwHighDateTime << 32) | time.dwLowDateTime);
}


/// <summary>
/// Returns the processor time the main thread has used so far, or ULLONG_MAX when it cannot be read.
/// </summary>
ULONGLONG Main_Thread_Cpu_Milliseconds(void)
{
	FILETIME created, exited, kernel, user;
	if (MainThreadHandle == NULL || !GetThreadTimes(MainThreadHandle, &created, &exited, &kernel, &user)) {
		return(ULLONG_MAX);
	}

	return((File_Time_Ticks(kernel) + File_Time_Ticks(user)) / 10000);
}


// The time all processors have spent since the PC started, and the part of it with nothing to run.
struct SystemTimesType
{
	ULONGLONG Total;
	ULONGLONG Idle;
};


SystemTimesType System_Times(void)
{
	FILETIME idle, kernel, user;
	if (!GetSystemTimes(&idle, &kernel, &user)) {
		return(SystemTimesType { 0, 0 });
	}

	// The kernel time includes the idle time.
	return(SystemTimesType { File_Time_Ticks(kernel) + File_Time_Ticks(user), File_Time_Ticks(idle) });
}


/// <summary>
/// Returns how busy all processors were since the given times, in percent, or UINT_MAX when unknown.
/// </summary>
unsigned System_Busy_Percent(SystemTimesType const & since)
{
	SystemTimesType const now = System_Times();
	ULONGLONG const total = now.Total - since.Total;
	ULONGLONG const idle = now.Idle - since.Idle;
	if (since.Total == 0 || now.Total <= since.Total || idle > total) {
		return(UINT_MAX);
	}
	return((unsigned)((total - idle) * 100 / total));
}


/// <summary>
/// Captures every thread of the stalled process, then writes the report and the minidump.
/// </summary>
/// <param name="stalled_milliseconds">How long the main thread has gone without a beat.</param>
/// <param name="cpu_at_beat">The main thread's processor time at its last beat, or ULLONG_MAX when unknown.</param>
/// <param name="system_at_beat">The PC's processor times at that beat.</param>
/// <param name="lifted_threads">How many threads of low priority have been raised for the stall.</param>
/// <remarks>
/// The main thread may be stalled on the process heap lock, so nothing that can allocate runs while a thread
/// is suspended. Each thread is held only while its registers and the top of its stack are copied into static
/// storage. stall.txt is then written with raw addresses, and again with symbols once the symbol handler,
/// which allocates, has run. The log lines wait for the raw stall.txt, because the logger allocates too.
/// </remarks>
void Report_Stall(ULONGLONG stalled_milliseconds, ULONGLONG cpu_at_beat, SystemTimesType const & system_at_beat,
					unsigned lifted_threads)
{
	int const header_length = snprintf(Report, sizeof(Report), "HANG: main thread stuck for %llu s\n",
				stalled_milliseconds / 1000);
	size_t const header = (header_length > 0) ? std::min(size_t(header_length), sizeof(Report) - 1) : 0;

	memcpy(Header, Report, header + 1);

	ULONGLONG busy = ULLONG_MAX;
	ULONGLONG const cpu_now = Main_Thread_Cpu_Milliseconds();
	if (cpu_at_beat != ULLONG_MAX && cpu_now != ULLONG_MAX && cpu_now >= cpu_at_beat) {
		busy = cpu_now - cpu_at_beat;
	}

	unsigned const system_busy = System_Busy_Percent(system_at_beat);

	Exception_Refresh_Module_Table();
	Stall_Open_Threads(&Capture, HangWatchMainThread);
	Capture.BusyPercent = system_busy;
	Capture.LiftedThreads = lifted_threads;
	Stall_Capture_Threads(&Capture);

	bool const captured = Capture.Count > 0 && Capture.Threads[0].Id == HangWatchMainThread && Capture.Threads[0].Captured;
	bool locked = false;
	bool saved = false;
	bool dumped = false;
	bool logged = false;
	DWORD dump_error = 0;

	if (captured) {
		Exception_Describe_Stall(&Capture, busy, stalled_milliseconds, false, Report + header, sizeof(Report) - header);
		Exception_Create_Stall_Folder(Folder, sizeof(Folder));
		saved = Folder[0] != '\0'
					&& Exception_Write_Stall_Report(Folder, Report, "Symbols     : not resolved yet\r\nMinidump    : not written yet\r\n");
	}

	Debug_Log_Block(Header, HANG_LOG_WAIT_MILLISECONDS);

	if (captured) {
		locked = Exception_Stall_Lock(HANG_LOCK_WAIT_MILLISECONDS);
		if (locked) {
			Stall_Read_Thread_Names(&Capture);
			Exception_Describe_Stall(&Capture, busy, stalled_milliseconds, true, Report + header, sizeof(Report) - header);
			if (saved) {
				Exception_Write_Stall_Report(Folder, Report, "Minidump    : being written; this line is replaced when the writer ends\r\n");
			}
			logged = Debug_Log_Block(Report + header, HANG_LOG_WAIT_MILLISECONDS);

			if (saved) {
				dumped = Exception_Write_Stall_Dump(Folder, DumpStatus, sizeof(DumpStatus), &dump_error);
				Exception_Write_Stall_Report(Folder, Report, DumpStatus);
			}
			Exception_Stall_Unlock();
		} else if (saved) {
			Exception_Write_Stall_Report(Folder, Report,
						"Symbols     : not resolved, because the symbol lock stayed busy\r\nMinidump    : not written, for the same reason\r\n");
		}
	}

	Stall_Close_Threads(&Capture);

	if (captured && !logged) {
		Debug_Log_Block(Report + header, HANG_RESUMED_LOG_WAIT_MILLISECONDS);
	}

	if (!captured) {
		snprintf(Status, sizeof(Status), "HANG: the main thread could not be captured, so no report was taken\n");
	} else if (!saved) {
		snprintf(Status, sizeof(Status), "HANG: no folder could be created, so nothing was saved beyond this log\n");
	} else if (!locked) {
		snprintf(Status, sizeof(Status), "HANG: the symbol lock stayed busy, so addresses are raw and no minidump was taken; report %s\\stall.txt\n", Folder);
	} else if (dumped) {
		snprintf(Status, sizeof(Status), "HANG: minidump %s\\minidump.dmp, report %s\\stall.txt\n", Folder, Folder);
	} else {
		snprintf(Status, sizeof(Status), "HANG: no minidump was written (error 0x%08lX); the report is in %s\\stall.txt\n", dump_error, Folder);
	}

	Debug_Log_Block(Status, HANG_RESUMED_LOG_WAIT_MILLISECONDS);
}


/// <summary>
/// Compares the main thread's beats with the last ones seen, raises the threads of low priority while it stands still,
/// and reports a stall once.
/// </summary>
DWORD WINAPI Watch_Thread_Proc(LPVOID)
{
	unsigned int seen = HangWatchBeats.load(std::memory_order_relaxed);
	ULONGLONG changed = GetTickCount64();
	ULONGLONG stall_start = 0;
	ULONGLONG cpu_at_beat = ULLONG_MAX;
	SystemTimesType system_at_beat { 0, 0 };
	ThreadLiftClass lift;
	ULONGLONG lifted = 0;
	bool armed = false;
	bool reported = false;

	// The thread sleeps nearly all the time, and it is needed most when the processors are busy.
	SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);

	for (;;) {
		Sleep(HANG_POLL_MILLISECONDS);
		if (Stopped.load()) {
			return(0);
		}

		unsigned int const beats = HangWatchBeats.load(std::memory_order_relaxed);
		ULONGLONG const now = GetTickCount64();

		if (beats != seen) {
			lift.Restore();
			lifted = 0;
			if (reported) {
				// Rounded, since stall_start is the poll that first saw the last beat, up to one poll late.
				snprintf(Status, sizeof(Status), "HANG: main thread responded again after %llu s\n",
							(now - stall_start + 500) / 1000);
				Debug_Log_Block(Status, HANG_RESUMED_LOG_WAIT_MILLISECONDS);
				reported = false;
			}
			seen = beats;
			changed = now;
			cpu_at_beat = Main_Thread_Cpu_Milliseconds();
			system_at_beat = System_Times();
			armed = true;
			continue;
		}

		// Nothing is timed before the first beat, so start-up is not reported. A native dialog pumps
		// no messages of ours, so the wait starts again when it closes. A crash report parks the
		// main thread on purpose, so it is not a stall either.
		if (!armed || HangWatchDialogs.load(std::memory_order_relaxed) > 0 || HangWatchCrashing.load(std::memory_order_relaxed)) {
			changed = now;
			continue;
		}

		if (now - changed >= LIFT_AFTER_MILLISECONDS && now - lifted >= LIFT_AGAIN_MILLISECONDS) {
			lift.Lift();
			lifted = now;
		}

		ULONGLONG limit = LimitMilliseconds;
		if (HangWatchLoads.load(std::memory_order_relaxed) > 0) {
			limit = std::max(limit, HANG_LOAD_LIMIT_MILLISECONDS);
		}

		if (reported || now - changed < limit || IsDebuggerPresent()) {
			continue;
		}

		stall_start = changed;
		// Naming the addresses takes seconds of processor time, which is not worth more than the game's.
		SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_NORMAL);
		Report_Stall(now - changed, cpu_at_beat, system_at_beat, lift.Count());
		SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
		reported = true;
		HangWatchReports.fetch_add(1);
	}
}

}


void Hang_Watchdog_Start(void)
{
	static bool started = false;
	if (started) {
		return;
	}
	started = true;

	int const seconds = ConfigINI.Get_Int("Debug", "HangSeconds", (int)HANG_DEFAULT_SECONDS);
	if (seconds <= 0) {
		DebugString("Hang watchdog: off (HangSeconds=%d)\n", seconds);
		return;
	}

	LimitMilliseconds = (ULONGLONG)std::min(unsigned int(seconds), HANG_MAX_SECONDS) * 1000;
	HangWatchMainThread = GetCurrentThreadId();
	MainThreadHandle = OpenThread(THREAD_QUERY_LIMITED_INFORMATION, FALSE, HangWatchMainThread);

	HANDLE const thread = CreateThread(NULL, 256 * 1024, Watch_Thread_Proc, NULL, 0, NULL);
	if (thread == NULL) {
		DebugString("Hang watchdog: the watch thread could not start\n");
		return;
	}
	CloseHandle(thread);
	std::atexit(Hang_Watchdog_Stop);

	DebugString("Hang watchdog: reports a main thread with no message pump for %llu s\n", LimitMilliseconds / 1000);
}


void Hang_Watchdog_Stop(void)
{
	Stopped.store(true);
}

#else

void Hang_Watchdog_Start(void)
{
}


void Hang_Watchdog_Stop(void)
{
}

#endif
