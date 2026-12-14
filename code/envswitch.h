/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <cstdlib>


// Whether the environment variable is set to a value that starts with 1, as the OPENYR_*_CHECK switches are.
inline bool Environment_Is_Set(char const * name)
{
	char const * const value = std::getenv(name);
	return(value != NULL && value[0] == '1');
}
