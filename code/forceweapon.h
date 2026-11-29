/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <vector>

class AbstractClass;
class TechnoClass;


// The ForceWeapon.* and ForceAAWeapon.* keys of a techno type (Phobos): weapon numbers an object uses against some
// targets in place of its usual choice. -1 forces nothing.
struct ForceWeaponRules
{
	int NavalDecloaked = -1;
	int Cloaked = -1;
	int Disguised = -1;
	int UnderEMP = -1;
	std::vector<int> InRange;
	// In cells; an entry of 0 or less keeps the weapon's own range.
	std::vector<double> InRangeOverrides;
	// 1 or 0 when set, -1 for the [General] value.
	int InRangeTechnoOnly = -1;
	int InRangeApplyRangeModifiers = -1;
	std::vector<int> AAInRange;
	std::vector<double> AAInRangeOverrides;
	int AAInRangeApplyRangeModifiers = -1;
	int Buildings = -1;
	int Defenses = -1;
	int Infantry = -1;
	int NavalUnits = -1;
	int Units = -1;
	int Aircraft = -1;
	int AAInfantry = -1;
	int AAUnits = -1;
	int AAAircraft = -1;

	bool Is_Set(void) const
	{
		return(NavalDecloaked >= 0 || Cloaked >= 0 || Disguised >= 0 || UnderEMP >= 0 || !InRange.empty() || !AAInRange.empty()
			|| Buildings >= 0 || Defenses >= 0 || Infantry >= 0 || NavalUnits >= 0 || Units >= 0 || Aircraft >= 0
			|| AAInfantry >= 0 || AAUnits >= 0 || AAAircraft >= 0);
	}

	template<class STREAM>
	void Serialize(STREAM & stream)
	{
		stream.Serialize(NavalDecloaked);
		stream.Serialize(Cloaked);
		stream.Serialize(Disguised);
		stream.Serialize(UnderEMP);
		stream.Serialize(InRange);
		stream.Serialize(InRangeOverrides);
		stream.Serialize(InRangeTechnoOnly);
		stream.Serialize(InRangeApplyRangeModifiers);
		stream.Serialize(AAInRange);
		stream.Serialize(AAInRangeOverrides);
		stream.Serialize(AAInRangeApplyRangeModifiers);
		stream.Serialize(Buildings);
		stream.Serialize(Defenses);
		stream.Serialize(Infantry);
		stream.Serialize(NavalUnits);
		stream.Serialize(Units);
		stream.Serialize(Aircraft);
		stream.Serialize(AAInfantry);
		stream.Serialize(AAUnits);
		stream.Serialize(AAAircraft);
	}
};


int Forced_Weapon(TechnoClass const * techno, AbstractClass * target);
