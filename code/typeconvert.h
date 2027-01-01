/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Adapted from Phobos (https://github.com/Phobos-developers/Phobos), src/New/Type/Affiliated/TypeConvertGroup, GPL-3.0-only.

#pragma once

#include <vector>

#include "typelist.h"

class CCINIClass;
class CRCEngine;
class FootClass;
class HouseClass;
class SaveStreamClass;
class TechnoTypeClass;


/*
 * The ConvertN.From, ConvertN.To and ConvertN.AffectsHouse keys: pairs that change infantry, vehicles and aircraft of
 * the listed types into another type of the same kind. A pair that lists no types takes any.
 */
struct TypeConvertRules
{
	struct Pair
	{
		void Serialize(SaveStreamClass & stream);

		TypeList<TechnoTypeClass const *> From;
		TechnoTypeClass const * To = nullptr;
		unsigned Houses = 0;
	};

	bool Is_Set(void) const {return(!Pairs.empty());}

	// Reads the numbered pairs up to the first without a To, and the pair without a number in place of pair 0. A section
	// that sets none keeps the pairs it has. default_houses stands in for an absent AffectsHouse.
	void Read(CCINIClass const & ini, char const * section, unsigned default_houses);

	// Changes the object by the first pair that fits it. Without an owner every house's objects fit.
	void Apply_To(FootClass * object, HouseClass const * owner) const;

	// Changes every object in the game that a pair fits, those inside transports and structures too.
	void Apply_To_All(HouseClass const * owner) const;

	void Serialize(SaveStreamClass & stream);
	void Compute_CRC(CRCEngine & crc) const;

	std::vector<Pair> Pairs;
};


// Changes the object into the type when both are of the same kind. Returns whether it changed.
bool Convert_Foot(FootClass * object, TechnoTypeClass const * to);
