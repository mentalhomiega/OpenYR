/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/


#include "always.h"

#include "keptshape.h"

#include "ccfile.h"
#include "data.h"

#include <map>


namespace {

// A loose file is read once and stays loaded, since objects and the GPU hold its address.
ShapeSet const * Loose_Shape(std::string const & name)
{
	static std::map<std::string, void const *> loaded;
	auto const [entry, is_new] = loaded.try_emplace(name, nullptr);
	if (is_new) {
		CCFileClass file(name.c_str());
		if (file.Is_Available()) {
			entry->second = Load_Alloc_Data(file);
		}
	}
	return((ShapeSet const *)entry->second);
}

}


ShapeSet const * Named_Shape(std::string const & name)
{
	static std::map<std::string, ShapeSet const *> loaded;
	static unsigned generation = 0;
	if (name.size() < 5) {
		return(NULL);
	}
	if (generation != MFCD::Retrieve_Generation()) {
		generation = MFCD::Retrieve_Generation();
		loaded.clear();
	}
	auto const [entry, is_new] = loaded.try_emplace(name, nullptr);
	if (is_new) {
		entry->second = (ShapeSet const *)MFCD::Retrieve(name.c_str());
		if (entry->second == NULL) {
			entry->second = Loose_Shape(name);
		}
	}
	return(entry->second);
}
