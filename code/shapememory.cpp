/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "shapememory.h"

#include <atomic>
#include <cstdint>
#include <map>
#include <mutex>

namespace {

struct RangeType
{
	std::uintptr_t End;
	unsigned Serial;
};

// Archives are cached and freed on loader threads as well as the main thread.
std::mutex Guard;
std::map<std::uintptr_t, RangeType> Ranges;
unsigned NextSerial = 1;
std::atomic<unsigned> Generation{1};

}


void Shape_Memory_Register(void const * begin, std::size_t size)
{
	if (begin == NULL || size == 0) {
		return;
	}
	std::uintptr_t const start = (std::uintptr_t)begin;
	std::uintptr_t const end = start + size;
	std::lock_guard<std::mutex> lock(Guard);

	// A range still registered over this memory was freed without a retire; its frames must not pass for the new ones.
	auto found = Ranges.upper_bound(start);
	if (found != Ranges.begin()) {
		--found;
	}
	while (found != Ranges.end() && found->first < end) {
		if (found->second.End > start) {
			found = Ranges.erase(found);
			Generation++;
		} else {
			++found;
		}
	}
	Ranges[start] = { end, NextSerial++ };
}


void Shape_Memory_Retire(void const * begin)
{
	std::lock_guard<std::mutex> lock(Guard);
	if (Ranges.erase((std::uintptr_t)begin) != 0) {
		Generation++;
	}
}


unsigned Shape_Memory_Serial(void const * address)
{
	std::uintptr_t const at = (std::uintptr_t)address;
	std::lock_guard<std::mutex> lock(Guard);
	auto found = Ranges.upper_bound(at);
	if (found == Ranges.begin()) {
		return(0);
	}
	--found;
	return(at < found->second.End ? found->second.Serial : 0);
}


unsigned Shape_Memory_Generation(void)
{
	return(Generation.load());
}
