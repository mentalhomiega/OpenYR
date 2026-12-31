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

// Raises the threads of this process that run below normal priority to normal, and puts them back.
//
// The NVIDIA driver compiles shaders on some twenty threads of idle priority, and they use the process heap. While other
// programs keep every processor busy, Windows gives such a thread no time for about five seconds. When it holds the
// heap's lock just then, the main thread waits for the lock all that time. The hang watchdog raises the threads once the
// main thread has stood still for a moment, so the holder runs and lets go of the lock.
class ThreadLiftClass
{
	public:
		ThreadLiftClass(void) = default;
		~ThreadLiftClass(void) { Restore(); }
		ThreadLiftClass(ThreadLiftClass const &) = delete;
		ThreadLiftClass & operator=(ThreadLiftClass const &) = delete;

		// Raises every thread of low priority that is not raised yet. Allocates nothing from the process heap, whose
		// lock may be the one the main thread waits for.
		void Lift(void);

		// Gives every raised thread its own priority again, unless something else has changed it since.
		void Restore(void);

		unsigned Count(void) const { return(Lifted); }

	private:
		static constexpr unsigned MAX_THREADS = 128;

		struct LiftedThreadType
		{
			DWORD Id;
			HANDLE Handle;
			int Priority;
		};

		bool Is_Lifted(DWORD id) const;

		LiftedThreadType Threads[MAX_THREADS] = {};
		unsigned Lifted = 0;
};

#endif
