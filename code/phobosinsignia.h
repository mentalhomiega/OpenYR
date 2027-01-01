/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.

#pragma once

#include <string>
#include <vector>

class CCINIClass;
class SaveStreamClass;
class ShapeSet;


/*
 * The pictures that stand for the three ranks of an object, rookie, veteran and elite: the Insignia keys of Ares and Phobos.
 */
struct InsigniaSet
{
	static constexpr int RANKS = 3;

	// The shape file of each rank without its extension, or empty for the stock picture, and its loaded shapes.
	std::string File[RANKS];
	ShapeSet const * Shapes[RANKS] = {};

	// The frame of each rank from InsigniaFrame and from the InsigniaFrames list, or -1. The list counts where the first has none.
	int Frame[RANKS] = {-1, -1, -1};
	int Listed[RANKS] = {-1, -1, -1};

	// Reads the keys whose names carry the ending, such as Insignia.Weapon2 and Insignia.Weapon2.Elite, and InsigniaType with it,
	// which takes the place of the whole set. A key that is missing keeps its value.
	void Read(CCINIClass const & ini, char const * section, std::string const & ending);
	void Load_Shapes(void);
};


/*
 * The sets that take the place of a type's own while it carries so many passengers, or while its gunner uses a certain weapon.
 */
struct InsigniaStates
{
	std::vector<InsigniaSet> Passengers;	// By the number of passengers, or by their size with Passengers.BySize.
	std::vector<InsigniaSet> Weapons;		// By the weapon slot.

	// The weapons count for a Gunner type alone, which gives its number of them, and 0 otherwise.
	void Read(CCINIClass const & ini, char const * section, int weapons, int passengers);
	void Load_Shapes(void);
	void Serialize(SaveStreamClass & stream);
};


// The picture of a rank. Without shapes it is one of the stock pips, and a frame of -1 is the one the stock game would show.
struct InsigniaPicture
{
	ShapeSet const * Shapes = nullptr;
	int Frame = -1;
};
InsigniaPicture Insignia_Picture(InsigniaSet const & own, InsigniaStates const & states, int rank, int passengers, int weapon);

// An entry of [InsigniaTypes].
struct InsigniaTypeEntry
{
	std::string Name;
	InsigniaSet Pictures;
};
