/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "phobosrules.h"

#include <span>
#include <vector>

class AbstractClass;
class BulletTypeClass;
class CCINIClass;
class CellClass;
class HouseClass;
class TechnoClass;

// Reads a Phobos affected-target list (land, water, empty, infantry, units, buildings, aircraft, all, none), or
// returns fallback when the key is absent or empty. An unknown name is logged and adds nothing.
unsigned Get_Affected_Targets(CCINIClass const & ini, char const * section, char const * entry, unsigned fallback);

// Reads a Phobos affected-house list (owner or self, allies or ally, enemies or enemy, neutral, team, others, all,
// none), or returns fallback when the key is absent or empty. An unknown name is logged and adds nothing.
unsigned Get_Affected_Houses(CCINIClass const & ini, char const * section, char const * entry, unsigned fallback);

// Reads a comma-separated list of the names in the table as flags, or returns fallback when the key is absent or
// empty. An unknown name is logged and adds nothing.
unsigned Get_Phobos_Flags(CCINIClass const & ini, char const * section, char const * entry, unsigned fallback, std::span<PhobosRules::FlagName const> names);

// Reads one of the names in the table, or returns fallback when the key is absent or empty. An unknown name is logged
// and leaves fallback.
unsigned Get_Phobos_Choice(CCINIClass const & ini, char const * section, char const * entry, unsigned fallback, std::span<PhobosRules::FlagName const> names);

// Reads AreaFire.Target (base, self or random) as a PhobosRules::AreaFireTarget, as Get_Phobos_Choice reads its key.
unsigned Get_Area_Fire_Target(CCINIClass const & ini, char const * section, char const * entry, unsigned fallback);

// Read Phobos per-item lists, or return fallback when the key is absent or empty. A percentage list takes 50% or 0.5
// for one half; a switch list holds 1 or 0 for each entry.
std::vector<int> Get_Int_Vector(CCINIClass const & ini, char const * section, char const * entry, std::vector<int> const & fallback);
std::vector<double> Get_Percent_List(CCINIClass const & ini, char const * section, char const * entry, std::vector<double> const & fallback);
std::vector<int> Get_Switch_List(CCINIClass const & ini, char const * section, char const * entry, std::vector<int> const & fallback);

// Reads the weight lists of a family of keys such as SW.Next.RandomWeights and SW.Next.RandomWeights%d, one list for each
// roll.
std::vector<std::vector<int>> Get_Random_Weights(CCINIClass const & ini, char const * section, char const * entry, char const * format, std::vector<std::vector<int>> const & fallback);

// Whether the object moves below the ground, where only a projectile with AU reaches it.
bool Is_Tunneling(AbstractClass const * target);

// Whether the object is in the air and the projectile has AA, or below the ground and the projectile has AU.
bool Is_Shot_At_Layer(BulletTypeClass const & projectile, TechnoClass const & target);

// Whether an affected-target list allows a cell, judged by its land type and whether an object stands on it. A bridge
// over water counts as land unless bridge_is_land is cleared.
bool Phobos_Cell_Allowed(CellClass const * cell, unsigned allowed, bool explicit_empty, bool bridge_is_land = true);

// Whether a cell and every object in it pass an affected-target list, and with an owner also an affected-house list.
bool Phobos_Cell_And_Objects_Allowed(CellClass const * cell, unsigned allowed, unsigned houses, HouseClass const * owner, bool explicit_empty, bool bridge_is_land);

// Whether an affected-target list allows an object by its kind.
bool Phobos_Techno_Allowed(TechnoClass const * techno, unsigned allowed, bool aircraft_separately = false);

// Whether an affected-house list allows a target house as seen from owner.
bool Phobos_House_Allowed(unsigned flags, HouseClass const * owner, HouseClass const * target);

// Whether a target passes an affected-target and an affected-house list, as Phobos tests a weapon's CanTarget and
// CanTargetHouses: an object in the air is judged without its cell, and any other target by its cell as well.
bool Phobos_Target_Allowed(AbstractClass const * target, HouseClass const * firer_house, unsigned allowed, unsigned houses);
