/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "_mixfile.h"
#include "mixfile.h"

#include <string>

class ShapeSet;

/*
 * A shape fetched by its name when it is first asked for and kept, for artwork no type owns. The archives a mission pack
 * brings may hold another shape of that name, so it is fetched again whenever the archives have changed.
 */
// The shape file with the name, or NULL. It is looked up once until the files the game searches change.
// A shape file beside the archives, as a mod folder holds it, serves when no archive has the name.
ShapeSet const * Named_Shape(std::string const & name);


class KeptShapeClass
{
	public:
		explicit KeptShapeClass(char const * name) : Name(name) {}

		ShapeSet const * Get(void)
		{
			if (!IsFetched || Generation != MFCD::Retrieve_Generation()) {
				Shape = (ShapeSet const *)MFCD::Retrieve(Name);
				Generation = MFCD::Retrieve_Generation();
				IsFetched = true;
			}
			return(Shape);
		}

	private:
		char const * Name;
		ShapeSet const * Shape = NULL;
		unsigned Generation = 0;
		bool IsFetched = false;
};
