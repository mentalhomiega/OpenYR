/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "object.h"

#include <cstddef>
#include <xmmintrin.h>

// Asks the processor to load the cache lines of some memory, from a byte offset to the end, ahead of their use.
// These are loads only; the game computes nothing from them.
inline void Prefetch_Lines(void const * memory, std::size_t from, std::size_t size)
{
	for (std::size_t offset = from; offset < size; offset += 64) {
		_mm_prefetch((char const *)memory + offset, _MM_HINT_T0);
	}
}

// The part of an object that Prefetch_Object_Start asks for: what tells its kind and where it is.
inline constexpr std::size_t OBJECT_START_BYTES = sizeof(ObjectClass);

// How many objects ahead a walk that asks little of each object starts their loads.
inline constexpr int WALK_LOADS_AHEAD = 6;

// Starts the load of the first part of an object a walk will reach a few turns later.
inline void Prefetch_Object_Start(ObjectClass const * object)
{
	Prefetch_Lines(object, 0, OBJECT_START_BYTES);
}
