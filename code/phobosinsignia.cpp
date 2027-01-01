/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.

#include "always.h"

#include "phobosinsignia.h"

#include "_mixfile.h"
#include "_rules.h"
#include "ccini.h"
#include "dbgprint.h"
#include "mixfile.h"
#include "rules.h"
#include "savestream.h"
#include "shapeset.h"

#include <algorithm>
#include <cstdio>
#include <iterator>


/// <summary>
/// Reads one set of pictures. The key without a rank sets all three, and a rank's own key then overrides it.
/// </summary>
void InsigniaSet::Read(CCINIClass const & ini, char const * section, std::string const & ending)
{
	static char const * const NAMES[RANKS] = {".Rookie", ".Veteran", ".Elite"};

	std::string const type = ini.Get_String(section, ("InsigniaType" + ending).c_str());
	if (!type.empty()) {
		for (InsigniaTypeEntry const & entry : Rule->PhobosGeneral.InsigniaTypes) {
			if (stricmp(entry.Name.c_str(), type.c_str()) == 0) {
				*this = entry.Pictures;
				return;
			}
		}
		DebugString("Rules: [%s] InsigniaType%s=%s is not listed in [InsigniaTypes]\n", section, ending.c_str(), type.c_str());
	}

	std::string const file_key = "Insignia" + ending;
	std::string const frame_key = "InsigniaFrame" + ending;
	std::string const file = ini.Get_String(section, file_key.c_str());
	if (!file.empty()) {
		std::fill(std::begin(File), std::end(File), file);
	}
	if (ini.Is_Present(section, frame_key.c_str())) {
		std::fill(std::begin(Frame), std::end(Frame), ini.Get_Int(section, frame_key.c_str(), -1));
	}
	sscanf(ini.Get_String(section, ("InsigniaFrames" + ending).c_str()).c_str(), "%d,%d,%d", &Listed[0], &Listed[1], &Listed[2]);
	for (int rank = 0; rank < RANKS; rank++) {
		std::string const own = ini.Get_String(section, (file_key + NAMES[rank]).c_str());
		if (!own.empty()) {
			File[rank] = own;
		}
		Frame[rank] = ini.Get_Int(section, (frame_key + NAMES[rank]).c_str(), Frame[rank]);
	}
}


void InsigniaSet::Load_Shapes(void)
{
	for (int rank = 0; rank < RANKS; rank++) {
		Shapes[rank] = File[rank].empty() ? NULL : (ShapeSet const *)MFCD::Retrieve((File[rank] + ".SHP").c_str());
	}
}


void InsigniaStates::Read(CCINIClass const & ini, char const * section, int weapons, int passengers)
{
	// Few types have such keys, and a type may hold many passengers.
	if ((weapons > 0 || passengers > 0) && !ini.Entry_Names_With_Prefix(section, "Insignia").empty()) {
		Weapons.resize(std::max(weapons, 0));
		for (size_t index = 0; index < Weapons.size(); index++) {
			Weapons[index].Read(ini, section, ".Weapon" + std::to_string(index + 1));
		}
		Passengers.resize(passengers > 0 ? passengers + 1 : 0);
		for (size_t index = 0; index < Passengers.size(); index++) {
			Passengers[index].Read(ini, section, ".Passengers" + std::to_string(index));
		}
	}
	Load_Shapes();
}


void InsigniaStates::Load_Shapes(void)
{
	for (InsigniaSet & set : Weapons) {
		set.Load_Shapes();
	}
	for (InsigniaSet & set : Passengers) {
		set.Load_Shapes();
	}
}


static void Serialize_Sets(SaveStreamClass & stream, std::vector<InsigniaSet> & sets)
{
	int count = (int)sets.size();
	stream.Serialize(count);
	sets.resize(std::clamp(count, 0, 10000));
	for (InsigniaSet & set : sets) {
		stream.Serialize(set.File);
		stream.Serialize(set.Frame);
		stream.Serialize(set.Listed);
	}
}


void InsigniaStates::Serialize(SaveStreamClass & stream)
{
	Serialize_Sets(stream, Passengers);
	Serialize_Sets(stream, Weapons);
}


/// <summary>
/// Picks the picture of a rank: the type's own, over which go the set for its passengers and then the one for its weapon, each
/// where it names something.
/// </summary>
InsigniaPicture Insignia_Picture(InsigniaSet const & own, InsigniaStates const & states, int rank, int passengers, int weapon)
{
	InsigniaPicture picture{own.Shapes[rank], own.Frame[rank]};
	int const * listed = own.Listed;

	auto const add = [&](InsigniaSet const & set) {
		if (set.Shapes[rank] != NULL) {
			picture.Shapes = set.Shapes[rank];
		}
		if (set.Frame[rank] != -1) {
			picture.Frame = set.Frame[rank];
		}
		if (std::any_of(std::begin(set.Listed), std::end(set.Listed), [](int frame) {return(frame != -1);})) {
			listed = set.Listed;
		}
	};
	if (!states.Passengers.empty()) {
		add(states.Passengers[std::clamp<int>(passengers, 0, (int)states.Passengers.size() - 1)]);
	}
	if (weapon >= 0 && weapon < (int)states.Weapons.size()) {
		add(states.Weapons[weapon]);
	}

	if (picture.Frame == -1) {
		picture.Frame = listed[rank];
	}
	// A file without a frame shows its first one, which also gives a rookie an insignia.
	if (picture.Frame < 0 && picture.Shapes != NULL) {
		picture.Frame = 0;
	}
	return(picture);
}
