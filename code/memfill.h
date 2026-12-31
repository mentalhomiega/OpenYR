/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

/*
**	A check for values the game reads before it sets them. With the environment variable
**	OPENYR_MEMORY_FILL set to a byte in hexadecimal, such as 00 or CD, every block from operator new
**	starts filled with that byte, and so does the free stack at the start of each frame. Two runs of
**	one game with different bytes must stay the same. scripts/memory_fill.py makes and compares them.
*/

// Fills the stack below the caller with the byte. Does nothing without OPENYR_MEMORY_FILL.
void Memory_Fill_Free_Stack(void);
