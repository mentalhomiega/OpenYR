/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "threadlift.h"

#if defined(_WIN32)

#include <tlhelp32.h>


bool ThreadLiftClass::Is_Lifted(DWORD id) const
{
	for (unsigned index = 0; index < Lifted; index++) {
		if (Threads[index].Id == id) {
			return(true);
		}
	}
	return(false);
}


void ThreadLiftClass::Lift(void)
{
	HANDLE const snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
	if (snapshot == INVALID_HANDLE_VALUE) {
		return;
	}

	DWORD const process = GetCurrentProcessId();
	THREADENTRY32 entry = {};
	entry.dwSize = sizeof(entry);

	for (BOOL more = Thread32First(snapshot, &entry); more && Lifted < MAX_THREADS; more = Thread32Next(snapshot, &entry)) {
		if (entry.th32OwnerProcessID != process || Is_Lifted(entry.th32ThreadID)) {
			continue;
		}

		HANDLE const handle = OpenThread(THREAD_QUERY_INFORMATION | THREAD_SET_INFORMATION, FALSE, entry.th32ThreadID);
		if (handle == NULL) {
			continue;
		}

		// GetThreadPriority reports a failure as a value above every priority.
		int const priority = GetThreadPriority(handle);
		if (priority < THREAD_PRIORITY_NORMAL && SetThreadPriority(handle, THREAD_PRIORITY_NORMAL)) {
			Threads[Lifted++] = { entry.th32ThreadID, handle, priority };
		} else {
			CloseHandle(handle);
		}
	}

	CloseHandle(snapshot);
}


void ThreadLiftClass::Restore(void)
{
	for (unsigned index = 0; index < Lifted; index++) {
		LiftedThreadType const & thread = Threads[index];
		if (GetThreadPriority(thread.Handle) == THREAD_PRIORITY_NORMAL) {
			SetThreadPriority(thread.Handle, thread.Priority);
		}
		CloseHandle(thread.Handle);
	}
	Lifted = 0;
}

#endif
