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
 * Write to the debug log every key in the named file that the engine does not read, and every
 * value it cannot parse, using the key catalog inicheck-catalog.tsv beside the executable. The
 * files are read at once and checked on a thread of low priority. Without the catalog, the log
 * says once for each file that it was not checked.
 */
void Check_Rules_File(char const * rulesname, char const * artname = nullptr);
void Check_Map_Rules(char const * mapname, std::string_view maptext, char const * rulesname);

// Returns once every check asked for so far has ended. For tests.
void Wait_For_Checks(void);
