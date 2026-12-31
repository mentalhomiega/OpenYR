/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Pins that threads of low priority are raised and put back, that this works while the process heap is locked, and that
// it frees a lock whose owner gets no processor. Needs no game data.

#include "threadlift.h"

#include <atomic>
#include <cstdio>

namespace {

int Failures = 0;


void Check(bool condition, char const * what)
{
	std::printf("%-78s %s\n", what, condition ? "ok" : "FAILED");
	if (!condition) {
		Failures++;
	}
}


DWORD WINAPI Wait_For_Event(LPVOID parameter)
{
	WaitForSingleObject((HANDLE)parameter, 60000);
	return(0);
}


void Test_Priorities(void)
{
	HANDLE const release = CreateEvent(NULL, TRUE, FALSE, NULL);
	HANDLE const idle = CreateThread(NULL, 0, Wait_For_Event, release, 0, NULL);
	HANDLE const high = CreateThread(NULL, 0, Wait_For_Event, release, 0, NULL);
	HANDLE const moved = CreateThread(NULL, 0, Wait_For_Event, release, 0, NULL);
	SetThreadPriority(idle, THREAD_PRIORITY_IDLE);
	SetThreadPriority(high, THREAD_PRIORITY_HIGHEST);
	SetThreadPriority(moved, THREAD_PRIORITY_LOWEST);

	ThreadLiftClass lift;
	lift.Lift();
	Check(GetThreadPriority(idle) == THREAD_PRIORITY_NORMAL, "a thread of idle priority is raised to normal");
	Check(GetThreadPriority(high) == THREAD_PRIORITY_HIGHEST, "a thread of high priority is left alone");
	Check(lift.Count() == 2, "both threads of low priority are counted");
	lift.Lift();
	Check(lift.Count() == 2, "a second call raises nothing twice");

	SetThreadPriority(moved, THREAD_PRIORITY_ABOVE_NORMAL);
	lift.Restore();
	Check(GetThreadPriority(idle) == THREAD_PRIORITY_IDLE, "its own priority comes back");
	Check(GetThreadPriority(moved) == THREAD_PRIORITY_ABOVE_NORMAL, "a priority changed in between is kept");
	Check(lift.Count() == 0, "nothing stays raised");

	SetEvent(release);
	HANDLE const threads[] = { idle, high, moved };
	WaitForMultipleObjects(3, threads, TRUE, 10000);
	for (HANDLE const thread : threads) {
		CloseHandle(thread);
	}
	CloseHandle(release);
}


struct LifterType
{
	HANDLE Started = CreateEvent(NULL, TRUE, FALSE, NULL);
	HANDLE Go = CreateEvent(NULL, TRUE, FALSE, NULL);
	HANDLE Done = CreateEvent(NULL, TRUE, FALSE, NULL);
};


DWORD WINAPI Lift_When_Told(LPVOID parameter)
{
	auto * const lifter = (LifterType *)parameter;
	static ThreadLiftClass lift;
	SetEvent(lifter->Started);
	WaitForSingleObject(lifter->Go, 10000);
	lift.Lift();
	lift.Restore();
	SetEvent(lifter->Done);
	return(0);
}


void Test_Heap_Locked(void)
{
	LifterType lifter;
	HANDLE const thread = CreateThread(NULL, 0, Lift_When_Told, &lifter, 0, NULL);
	WaitForSingleObject(lifter.Started, 10000);

	HeapLock(GetProcessHeap());
	SetEvent(lifter.Go);
	DWORD const finished = WaitForSingleObject(lifter.Done, 10000);
	HeapUnlock(GetProcessHeap());
	Check(finished == WAIT_OBJECT_0, "threads are raised and put back while the process heap is locked");

	WaitForSingleObject(thread, 10000);
	CloseHandle(thread);
	CloseHandle(lifter.Started);
	CloseHandle(lifter.Go);
	CloseHandle(lifter.Done);
}


struct ContestType
{
	CRITICAL_SECTION Section;
	HANDLE Held = CreateEvent(NULL, TRUE, FALSE, NULL);
	std::atomic<bool> IsSpinning { false };
	std::atomic<bool> IsOver { false };
};


// Holds the lock until it has had a little processor time after the spinning threads have started.
DWORD WINAPI Hold_Lock(LPVOID parameter)
{
	auto * const contest = (ContestType *)parameter;
	EnterCriticalSection(&contest->Section);
	SetEvent(contest->Held);
	while (!contest->IsSpinning.load()) {
	}
	for (int volatile step = 0; step < 1000000; step = step + 1) {
	}
	LeaveCriticalSection(&contest->Section);
	return(0);
}


DWORD WINAPI Spin(LPVOID parameter)
{
	auto * const contest = (ContestType *)parameter;
	contest->IsSpinning.store(true);
	while (!contest->IsOver.load()) {
	}
	return(0);
}


// Returns how long the caller waits for a lock after its owner, a thread of idle priority that shares its processor with a
// busy thread, is raised. Without raising it the wait took 5.7 to 10.7 seconds in three runs.
ULONGLONG Wait_For_Starved_Owner(void)
{
	ContestType contest;
	InitializeCriticalSection(&contest.Section);

	// Both threads run on the first processor alone, so the busy one keeps the owner of the lock from running.
	HANDLE const holder = CreateThread(NULL, 0, Hold_Lock, &contest, CREATE_SUSPENDED, NULL);
	SetThreadAffinityMask(holder, 1);
	SetThreadPriority(holder, THREAD_PRIORITY_IDLE);
	ResumeThread(holder);
	WaitForSingleObject(contest.Held, 60000);

	HANDLE const spinner = CreateThread(NULL, 0, Spin, &contest, CREATE_SUSPENDED, NULL);
	SetThreadAffinityMask(spinner, 1);
	ResumeThread(spinner);
	while (!contest.IsSpinning.load()) {
		Sleep(1);
	}

	ULONGLONG const start = GetTickCount64();
	ThreadLiftClass lift;
	lift.Lift();
	EnterCriticalSection(&contest.Section);
	ULONGLONG const waited = GetTickCount64() - start;
	LeaveCriticalSection(&contest.Section);
	lift.Restore();

	contest.IsOver.store(true);
	WaitForSingleObject(spinner, 10000);
	WaitForSingleObject(holder, 10000);
	CloseHandle(spinner);
	CloseHandle(holder);
	CloseHandle(contest.Held);
	DeleteCriticalSection(&contest.Section);
	return(waited);
}


void Test_Starved_Owner(void)
{
	ULONGLONG const waited = Wait_For_Starved_Owner();
	std::printf("waited %llu ms for the lock\n", waited);
	Check(waited < 2000, "a lock whose owner gets no processor is free soon after it is raised");
}

}


int main(void)
{
	Test_Priorities();
	Test_Heap_Locked();
	Test_Starved_Owner();

	std::printf("%s\n", Failures == 0 ? "all passed" : "FAILURES");
	return(Failures == 0 ? 0 : 1);
}
