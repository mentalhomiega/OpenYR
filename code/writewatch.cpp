/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "writewatch.h"

#ifdef _WIN32
#include <windows.h>
#endif

#include <algorithm>
#include <mutex>
#include <unordered_map>


// Resetting a page's watch makes its next write a page fault, which costs far more than the write. A page
// written in enough takes in a row is therefore left unreset and reported as written by every take until the next
// full reset or its release, so a take can report a page that was not written but never misses one.
struct WatchState {
	unsigned Serial = 0;
	// Pages that are no longer reset.
	std::vector<unsigned char> Sticky;
	// For each page, the number of takes in a row up to the previous one that reported and reset it.
	std::vector<unsigned char> Last;
	unsigned Takes = 0;
	// The number of pages set in Sticky.
	std::size_t Steady = 0;
	// The previous take listed a page that turns steady if the next one lists it too.
	bool IsOneDue = false;
};

static std::mutex Watch_Lock;
static std::unordered_map<void const *, WatchState> Watched_Blocks;
static unsigned Watch_Serial = 0;


void * WriteWatch_Alloc(std::size_t size)
{
#ifdef _WIN32
	void * memory = VirtualAlloc(NULL, size, MEM_RESERVE | MEM_COMMIT | MEM_WRITE_WATCH, PAGE_READWRITE);
	if (memory != NULL) {
		std::lock_guard<std::mutex> guard(Watch_Lock);
		Watched_Blocks[memory].Serial = ++Watch_Serial;
		return(memory);
	}
#endif
	return(new char[size]());
}


void WriteWatch_Free(void * memory)
{
	if (memory == NULL) {
		return;
	}
#ifdef _WIN32
	{
		std::lock_guard<std::mutex> guard(Watch_Lock);
		if (Watched_Blocks.erase(memory) != 0) {
			VirtualFree(memory, 0, MEM_RELEASE);
			return;
		}
	}
#endif
	delete [] (char *)memory;
}


unsigned WriteWatch_Serial(void const * memory)
{
	std::lock_guard<std::mutex> guard(Watch_Lock);
	auto const found = Watched_Blocks.find(memory);
	return(found != Watched_Blocks.end() ? found->second.Serial : 0);
}


std::size_t WriteWatch_Steady_Count(void const * memory)
{
	std::lock_guard<std::mutex> guard(Watch_Lock);
	auto const found = Watched_Blocks.find(memory);
	return(found != Watched_Blocks.end() ? found->second.Steady : 0);
}


std::size_t WriteWatch_Page_Size(void)
{
#ifdef _WIN32
	static std::size_t size = 0;
	if (size == 0) {
		SYSTEM_INFO info;
		GetSystemInfo(&info);
		size = info.dwPageSize;
	}
	return(size);
#else
	return(4096);
#endif
}


bool WriteWatch_Take(void const * memory, std::size_t size, std::vector<std::pair<std::size_t, std::size_t>> & runs, bool steady, bool bounded)
{
	runs.clear();
#ifdef _WIN32
	WatchState * state = NULL;
	{
		std::lock_guard<std::mutex> guard(Watch_Lock);
		auto found = Watched_Blocks.find(memory);
		if (found == Watched_Blocks.end()) {
			return(false);
		}
		state = &found->second;
	}
	// The list is kept between calls: a buffer of a large map view has thousands of pages.
	static thread_local std::vector<void *> pages;
	std::size_t const most = size / WriteWatch_Page_Size() + 1;
	if (pages.size() < most) {
		pages.resize(most);
	}
	ULONG_PTR count = most;
	DWORD granularity = 0;
	// A take that resets every page does so in the same call that lists them.
	// So does a bounded take while no page is steady or about to be, which then costs what a plain take does.
	bool const reset_all = !steady || (bounded ? state->Steady == 0 && !state->IsOneDue : ++state->Takes % STICKY_FULL_RESET_EVERY == 0);
	if (GetWriteWatch(reset_all ? WRITE_WATCH_FLAG_RESET : 0, (void *)memory, size, pages.data(), &count, &granularity) != 0) {
		return(false);
	}
	for (ULONG_PTR i = 0; i < count; i++) {
		std::size_t const first = (std::size_t)((char const *)pages[i] - (char const *)memory);
		std::size_t const end = (std::min)(size, first + (std::size_t)granularity);
		if (!runs.empty() && runs.back().second == first) {
			runs.back().second = end;
		} else {
			runs.emplace_back(first, end);
		}
	}

	std::size_t const page_count = (size + granularity - 1) / granularity;
	if (state->Sticky.size() != page_count) {
		state->Sticky.assign(page_count, 0);
		state->Last.assign(page_count, 0);
		state->Steady = 0;
	}
	if (reset_all && !bounded) {
		std::fill(state->Sticky.begin(), state->Sticky.end(), (unsigned char)0);
		std::fill(state->Last.begin(), state->Last.end(), (unsigned char)0);
		state->Steady = 0;
		state->IsOneDue = false;
		return(true);
	}

	// The listed pages that are not steady: the ones listed in enough takes in a row turn steady, the others
	// are reset. The count of a page that is not listed starts again.
	unsigned char const enough = (unsigned char)(bounded ? STEADY_AFTER_BOUNDED : STEADY_AFTER);
	static thread_local std::vector<std::size_t> turning;
	static thread_local std::vector<std::size_t> resetting;
	static thread_local std::vector<unsigned char> listed;
	turning.clear();
	resetting.clear();
	listed.assign(page_count, 0);
	std::size_t reset_runs = 0;
	bool one_due = false;
	for (ULONG_PTR i = 0; i < count; i++) {
		std::size_t const index = (std::size_t)((char const *)pages[i] - (char const *)memory) / granularity;
		if (index >= page_count) {
			continue;
		}
		if (state->Sticky[index]) {
			listed[index] = enough - 1;
			continue;
		}
		listed[index] = (std::min)((unsigned char)(state->Last[index] + 1), (unsigned char)(enough - 1));
		one_due = one_due || listed[index] == enough - 1;
		if (state->Last[index] + 1 >= enough) {
			turning.push_back(index);
			continue;
		}
		if (resetting.empty() || resetting.back() + 1 != index) {
			reset_runs++;
		}
		resetting.push_back(index);
	}
	state->Last.swap(listed);
	state->IsOneDue = one_due;

	if (bounded && (count > page_count / 4 || (!reset_all && reset_runs > STEADY_RESET_RUNS))) {
		// The pages that would have turned steady now, or were steady, can turn steady in the next take.
		if (!reset_all) {
			ResetWriteWatch((void *)memory, size);
			std::fill(state->Sticky.begin(), state->Sticky.end(), (unsigned char)0);
			state->Steady = 0;
		}
		return(true);
	}

	// A page this take has reset cannot turn steady: only a page that stays unreset is listed by every take.
	if (reset_all) {
		return(true);
	}
	for (std::size_t const index : turning) {
		state->Sticky[index] = 1;
	}
	state->Steady += turning.size();
	std::size_t at = 0;
	while (at < resetting.size()) {
		std::size_t end = at + 1;
		while (end < resetting.size() && resetting[end] == resetting[end - 1] + 1) {
			end++;
		}
		ResetWriteWatch((char *)memory + resetting[at] * granularity, (end - at) * granularity);
		at = end;
	}
	return(true);
#else
	(void)memory;
	(void)size;
	return(false);
#endif
}


void WriteWatch_Release(void const * memory, std::size_t first, std::size_t end)
{
#ifdef _WIN32
	std::lock_guard<std::mutex> guard(Watch_Lock);
	auto const found = Watched_Blocks.find(memory);
	if (found == Watched_Blocks.end()) {
		return;
	}
	WatchState & state = found->second;
	std::size_t const page = WriteWatch_Page_Size();
	for (std::size_t index = first / page; index < state.Sticky.size() && index * page < end; index++) {
		if (state.Sticky[index]) {
			state.Sticky[index] = 0;
			state.Last[index] = 0;
			state.Steady--;
			ResetWriteWatch((char *)memory + index * page, page);
		}
	}
#else
	(void)memory;
	(void)first;
	(void)end;
#endif
}
