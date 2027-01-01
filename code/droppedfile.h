/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <string>

/*
 * The file or folder last dropped on the game window, as a UTF-8 path. A screen that takes files asks for it while it is
 * shown; one that opens later should forget what was dropped before.
 */
void Dropped_File_Set(std::string const & path);

// Gives the path once; empty when nothing was dropped since.
std::string Dropped_File_Take(void);
