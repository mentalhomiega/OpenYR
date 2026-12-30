/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <cstddef>
#include <utility>
#include <vector>


// The number of takes between the full resets of a steady block (see WriteWatch_Take).
inline constexpr unsigned STICKY_FULL_RESET_EVERY = 32;

// The number of takes in a row that must list a page before it turns steady: in a plain steady block, and in a
// bounded one, where a moving picture writes a page for a few takes and each steady page is sent once more.
inline constexpr unsigned STEADY_AFTER = 2;
inline constexpr unsigned STEADY_AFTER_BOUNDED = 16;

// The most runs of pages a bounded steady take resets one by one.
inline constexpr std::size_t STEADY_RESET_RUNS = 64;

// Allocates size bytes, all zero, whose written pages WriteWatch_Take can list. Free it with WriteWatch_Free.
void * WriteWatch_Alloc(std::size_t size);

void WriteWatch_Free(void * memory);

// A number that differs for every block WriteWatch_Alloc made, including one made where a freed block was; 0 for
// memory it did not make.
unsigned WriteWatch_Serial(void const * memory);

// Fills runs with the byte ranges, relative to memory, of the pages written since the last call
// (all of them on the first call) and starts listing anew. False means writes to the block are not
// listed on this system, and every byte must be treated as written.
// With steady set, a page written in two takes in a row is reported by every take until a full reset
// that happens every STICKY_FULL_RESET_EVERY takes, whether or not it is written again, and its writes stop costing a page fault.
// Set it for a block that many of the same pages are written in every frame.
// With bounded set as well, a page turns steady after STEADY_AFTER_BOUNDED takes in a row and stays so until
// WriteWatch_Release, with no full reset every so many takes. A take that lists more than a quarter of the block's
// pages, or that would reset more than STEADY_RESET_RUNS runs of pages one by one, resets every page at once and
// turns none steady. While no page is steady or one take short of it, a bounded take costs what a plain one does.
// Set it for a block that a scroll writes across and whose reader releases the pages it reads.
bool WriteWatch_Take(void const * memory, std::size_t size, std::vector<std::pair<std::size_t, std::size_t>> & runs, bool steady = false, bool bounded = false);

// Ends the steady state of the pages that hold bytes first to end of memory, so a take lists them only when they
// are written again. Call it once the values of those pages have been read whole.
void WriteWatch_Release(void const * memory, std::size_t first, std::size_t end);

// The number of pages of the block that are steady now. For the upload check and tests.
std::size_t WriteWatch_Steady_Count(void const * memory);

// The size in bytes of the pages WriteWatch_Take lists.
std::size_t WriteWatch_Page_Size(void);
