/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <string_view>

/*
**	Which autotest steps may run in a network game. Every step belongs to one class:
**	VIEW reads or logs this copy's own view, or changes only local presentation and settings;
**	EVENT queues an event every player's copy executes, or sends input a player could give;
**	STATE changes the game on this copy alone, or reads what only another player may see.
*/
enum class AutoTestStepClass {
	VIEW,
	EVENT,
	STATE,
};

// The class of a step, or false when the step is in no list.
bool AutoTest_Step_Class(std::string_view command, AutoTestStepClass & step_class);

// Is the step refused? In a network game a STATE step, or a step in no list, runs only when every
// player runs the harness. Outside a network game nothing is refused.
bool AutoTest_Step_Refused(std::string_view command, bool network_game, bool peers_run_harness);
