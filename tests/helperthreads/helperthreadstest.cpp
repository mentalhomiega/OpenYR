/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Work shared with helper threads must not wait for a thread that cannot start. Windows starts no thread while another one
// loads a DLL, which a graphics driver does in the middle of a game, so the test holds the lock of the loader meanwhile.
//
// Needs no game data.

#include "rowbands.h"
#include "saveparts.h"

#include <windows.h>

#include <atomic>
#include <chrono>
#include <cstdio>
#include <thread>
#include <vector>


namespace {

int Failures = 0;

// The longest the loader is held. Work that waits for a thread to start takes that long.
constexpr int HELD_MILLISECONDS = 3000;


void Check(bool passed, char const * what)
{
	std::printf("%s: %s\n", passed ? "passed" : "FAILED", what);
	if (!passed) {
		Failures++;
	}
}


// Holds the lock of the loader on a thread of its own, from the end of the constructor to the destructor.
class LoaderHoldClass
{
	public:
		LoaderHoldClass(void) :
			Thread([this]() {Hold();})
		{
			while (!IsTried) {
				std::this_thread::yield();
			}
		}

		~LoaderHoldClass(void)
		{
			IsOver = true;
			Thread.join();
		}

		bool Was_Held(void) const {return(IsHeld);}

	private:
		void Hold(void)
		{
			typedef LONG (NTAPI * LockType)(ULONG flags, ULONG * disposition, ULONG_PTR * cookie);
			typedef LONG (NTAPI * UnlockType)(ULONG flags, ULONG_PTR cookie);
			HMODULE const ntdll = GetModuleHandleA("ntdll.dll");
			LockType const lock = (LockType)GetProcAddress(ntdll, "LdrLockLoaderLock");
			UnlockType const unlock = (UnlockType)GetProcAddress(ntdll, "LdrUnlockLoaderLock");
			ULONG_PTR cookie = 0;
			IsHeld = lock != NULL && unlock != NULL && lock(0, NULL, &cookie) >= 0;
			IsTried = true;
			if (IsHeld) {
				for (int held = 0; held < HELD_MILLISECONDS && !IsOver; held += 10) {
					std::this_thread::sleep_for(std::chrono::milliseconds(10));
				}
				unlock(0, cookie);
			}
		}

		std::atomic<bool> IsHeld = false;
		std::atomic<bool> IsTried = false;
		std::atomic<bool> IsOver = false;
		std::thread Thread;
};


template<typename Work>
int Milliseconds_Of(Work const & work)
{
	auto const start = std::chrono::steady_clock::now();
	work();
	return((int)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count());
}


int Draw_Rows(int rows)
{
	std::atomic<int> drawn = 0;
	Draw_In_Row_Bands(rows, [&](int first, int last) {drawn += last - first;});
	return(drawn);
}


bool Collect_Parts(void)
{
	SavePartsClass parts;
	std::atomic<int> collected = 0;
	for (int index = 0; index < 20; index++) {
		parts.Add([&collected](SavePartClass &, PointerIDTable &) {
			collected++;
			return(true);
		});
	}
	return(parts.Collect(4) && collected == 20);
}


void Check_While_Loading(char const * when)
{
	std::printf("%s\n", when);
	{
		LoaderHoldClass const hold;
		int rows = 0;
		Check(Milliseconds_Of([&]() {rows = Draw_Rows(1080);}) < HELD_MILLISECONDS / 2, "the rows are drawn without waiting for the loader");
		Check(hold.Was_Held() && rows == 1080, "every row is drawn once");
	}
	{
		LoaderHoldClass const hold;
		bool collected = false;
		Check(Milliseconds_Of([&]() {collected = Collect_Parts();}) < HELD_MILLISECONDS / 2, "a save is collected without waiting for the loader");
		Check(hold.Was_Held() && collected, "every part is collected");
	}
}

}


int main(void)
{
	Check_While_Loading("Before any helper has started");

	bool whole = true;
	for (int turn = 0; turn < 2000; turn++) {
		whole = Draw_Rows(1 + turn % 300) == 1 + turn % 300 && whole;
	}
	Check(whole, "every row is drawn once, turn after turn");

	std::atomic<int> inner = 0;
	std::atomic<int> calls = 0;
	HelperThreadsClass::Shared().Run(3, [&]() {
		calls++;
		inner += Draw_Rows(100);
	});
	Check(calls >= 1 && calls <= 4 && inner == calls * 100, "a work inside another one is done without helpers");

	Check_While_Loading("After they have");

	std::printf("%d failure(s)\n", Failures);
	return(Failures == 0 ? 0 : 1);
}
