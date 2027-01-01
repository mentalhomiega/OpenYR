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

class AbstractClass;
class TechnoClass;
class WeaponTypeClass;


/*
 * How what the firer and its target are doing changes the reach of a weapon (ExtraRange.* and KeepRange).
 */
struct FiringReach
{
	// Leptons to add to the weapon's Range.
	int Extra = 0;
	// Takes the place of the weapon's MinimumRange unless it is zero.
	int Minimum = 0;
};

FiringReach Firing_Reach(TechnoClass const & firer, AbstractClass const * target, WeaponTypeClass const & weapon);
