/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/


#pragma once

#include "mapnumbers.h"


/*
 * Every number that the original game, the Ares documentation or the Phobos documentation gives a meaning, written down
 * by hand from those sources and apart from the engine's own tables, so that a number nobody added there shows up. A
 * number the documentation gains belongs here first. One that the engine does not act on has to be called MISSING here as
 * well; a gap that nobody wrote down fails the test.
 */
struct DocumentedType
{
	int First;
	int Last;
	MapNumbers::SupportType Support;
};

using enum MapNumbers::SupportType;

// Yuri's Revenge 1 to 145, Ares to 149 (New / Trigger Actions), then Phobos (AI Scripting and Mapping / Trigger Actions).
inline constexpr DocumentedType DocumentedActions[] = {
	{0, 149, RUNS},
	{500, 506, RUNS},
	{510, 513, RUNS},
	{600, 600, RUNS},
	{606, 611, RUNS},
	{800, 802, MISSING},
};

// Yuri's Revenge 1 to 61, Ares to 88 (New / Trigger Events), then Phobos (AI Scripting and Mapping / Trigger Events).
inline constexpr DocumentedType DocumentedEvents[] = {
	{0, 88, RUNS},
	{500, 535, RUNS},
	{600, 602, RUNS},
	{604, 606, RUNS},
};

// Yuri's Revenge 0 to 64, Ares to 70 (New / Script Actions), then Phobos (AI Scripting and Mapping / Script Actions).
inline constexpr DocumentedType DocumentedScriptLines[] = {
	{0, 70, RUNS},
	{10000, 10017, RUNS},
	{10050, 10061, RUNS},
	{10100, 10104, RUNS},
	{12000, 12002, RUNS},
	{14000, 14004, RUNS},
	{16000, 16005, RUNS},
	{18000, 18071, RUNS},
};
