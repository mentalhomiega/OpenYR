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

class HouseClass;
class TechnoClass;
class WarheadTypeClass;


// Sets off the KillWeapon keys of the warhead that destroyed the victim and kills the passengers it traps. The source can be null,
// and the house is the one the hit counts for without it.
void Apply_Kill_Effects(WarheadTypeClass const * warhead, TechnoClass * victim, TechnoClass * source, HouseClass * house);
