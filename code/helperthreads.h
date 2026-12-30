/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <algorithm>
#include <cfenv>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <system_error>
#include <thread>


/// <summary>
/// Threads that wait between the works they help with, so that no work waits for a thread to start. Windows starts no thread
/// while another one loads a DLL, which a graphics driver does in the middle of a game.
/// </summary>
class HelperThreadsClass
{
	public:
		// The threads outlast every static object, and the end of the process ends them, so the object is never freed.
		static HelperThreadsClass & Shared(void)
		{
			static HelperThreadsClass * const shared = new HelperThreadsClass;
			return(*shared);
		}

		// Calls the work on this thread and on up to that many helpers, in the caller's rounding mode, and returns once every
		// call that began has ended. A helper may come late or not at all, so the work must hand out its pieces itself, and a
		// call must return once none is left. While a work is running, another one gets no helpers. The work throws nothing.
		void Run(int helpers, std::function<void()> const & work)
		{
			{
				std::unique_lock<std::mutex> lock(Lock);
				if (helpers <= 0 || Work != nullptr) {
					lock.unlock();
					work();
					return;
				}
				Start_Threads(helpers);
				Work = &work;
				Rounding = std::fegetround();
				Wanted = std::min(helpers, Threads);
			}
			WorkCame.notify_all();
			work();

			std::unique_lock<std::mutex> lock(Lock);
			Wanted = 0;
			WorkEnded.wait(lock, [this]() {return(Busy == 0);});
			Work = nullptr;
		}

	private:
		// The caller holds the lock.
		void Start_Threads(int count)
		{
			try {
				while (Threads < count) {
					std::thread([this]() {Help();}).detach();
					Threads++;
				}
			} catch (std::system_error const &) {
				// The threads there are do the work.
			}
		}

		void Help(void)
		{
			std::unique_lock<std::mutex> lock(Lock);
			for (;;) {
				WorkCame.wait(lock, [this]() {return(Wanted > 0);});
				Wanted--;
				Busy++;
				std::function<void()> const & work = *Work;
				int const rounding = Rounding;
				lock.unlock();

				std::fesetround(rounding);
				work();

				lock.lock();
				Busy--;
				if (Busy == 0) {
					WorkEnded.notify_one();
				}
			}
		}

		std::mutex Lock;
		std::condition_variable WorkCame;
		std::condition_variable WorkEnded;
		std::function<void()> const * Work = nullptr;
		int Rounding = 0;
		int Threads = 0;
		int Wanted = 0;			// Helpers that may still begin the work.
		int Busy = 0;			// Helpers that are at it.
};
