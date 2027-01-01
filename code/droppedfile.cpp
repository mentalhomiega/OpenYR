/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "droppedfile.h"

#include <utility>


static std::string Dropped;


void Dropped_File_Set(std::string const & path)
{
	Dropped = path;
}


std::string Dropped_File_Take(void)
{
	return(std::exchange(Dropped, std::string()));
}
