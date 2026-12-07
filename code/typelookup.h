/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

// Finds a type by the name the engine hard-codes for it, such as the FIRE3 animation. Rules files
// may lack such a type, and the type classes' From_Name then returns the NONE value, -1.

// Writes the debug log line for a name the rules do not define. Each name is reported once.
void Report_Missing_Type(char const * name);

// The entry of `types` that TypeClass::From_Name finds for `name`, or nullptr, after one log line,
// when the rules define no such type. A caller skips the effect or object the type would make.
template<class TypeClass, class List>
[[nodiscard]] TypeClass * Find_Type(List const & types, char const * name)
{
	int const index = (int)TypeClass::From_Name(name);
	if (index >= 0 && index < types.Count()) {
		return(types[index]);
	}
	Report_Missing_Type(name);
	return(nullptr);
}
