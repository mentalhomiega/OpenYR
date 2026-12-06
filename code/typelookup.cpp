/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "typelookup.h"

#include <set>
#include <string>

#include "dbgprint.h"

void Report_Missing_Type(char const * name)
{
	static std::set<std::string> reported;
	std::string const key = name != nullptr ? name : "";
	if (reported.insert(key).second) {
		DebugString("The rules define no type named '%s'; what uses it is skipped.\n", key.c_str());
	}
}
