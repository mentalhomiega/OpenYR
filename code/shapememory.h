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

// Memory that holds shape files and is not written between Shape_Memory_Register and Shape_Memory_Retire. The GPU
// map pass keeps the decoded frames of such memory without comparing them with their source (docs/GPU_MAP.md, Kept
// copies); a frame in memory that is not registered is compared once per pass. The owner must retire a range before
// it frees or writes the memory.
void Shape_Memory_Register(void const * begin, std::size_t size);

// Retires the range registered at begin. Does nothing when none is.
void Shape_Memory_Retire(void const * begin);

// The serial of the registered range that holds address, or 0. Every Shape_Memory_Register call gives a new serial.
unsigned Shape_Memory_Serial(void const * address);

// Counts the ranges retired so far. A serial fetched at one generation stays valid while the generation stands.
unsigned Shape_Memory_Generation(void);
