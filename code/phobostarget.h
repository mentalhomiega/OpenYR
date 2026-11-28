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

class AbstractClass;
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

// Whether an affected-target list allows a cell, judged by its land type and whether an object stands on it.
bool Phobos_Cell_Allowed(CellClass const * cell, unsigned allowed, bool explicit_empty);

// Whether an affected-target list allows an object by its kind.
bool Phobos_Techno_Allowed(TechnoClass const * techno, unsigned allowed, bool aircraft_separately = false);

// Whether an affected-house list allows a target house as seen from owner.
bool Phobos_House_Allowed(unsigned flags, HouseClass const * owner, HouseClass const * target);

// Whether a target passes an affected-target and an affected-house list, as Phobos tests a weapon's CanTarget and
// CanTargetHouses: an object in the air is judged without its cell, and any other target by its cell as well.
bool Phobos_Target_Allowed(AbstractClass const * target, HouseClass const * firer_house, unsigned allowed, unsigned houses);
