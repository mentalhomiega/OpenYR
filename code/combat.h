/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2025 Electronic Arts Inc.
 * Copyright 2026 OpenTS contributors
 *
 * Contains material derived from Electronic Arts source code.
 * Modified by OpenTS contributors, 2026.
 * EA's GPLv3 Section 7 additional terms and supplemental warranty
 * disclaimers apply; see LICENSE.md.
 ******************************************************************************/

#pragma once

#include "cellspread.h"
#include "typelist.h"
#include "coord.h"

#include "armor.hh"
#include "land.hh"
#include "mph.hh"

class WarheadTypeClass;
class BulletTypeClass;
class AnimTypeClass;
class HouseClass;
class TechnoClass;
class Coord;
class DirType;
class CellClass;

int Modify_Damage(int damage, WarheadTypeClass const * warhead, ArmorType armor, int distance);
// Returns whether the blast struck an Iron Curtained object at its center, which nullifies it.
// The damage of an area blast, and with Explosion_Damage also everything else the warhead does there. A projectile that has dealt
// with the effects of its warhead calls Blast_Damage.
bool Blast_Damage(Coord const & coord, int strength, TechnoClass * source, WarheadTypeClass const * warhead, bool dochainreaction=true, HouseClass * sourcehouse=NULL, HouseClass const * spare_infantry_of=NULL, BulletTypeClass const * projectile=NULL, bool house_attacks=false);
bool Explosion_Damage(Coord const & coord, int strength, TechnoClass * source, WarheadTypeClass const * warhead, bool dochainreaction=true, HouseClass * sourcehouse=NULL, HouseClass const * spare_infantry_of=NULL, BulletTypeClass const * projectile=NULL, bool house_attacks=false);

// The house an Explosion_Damage blast with house_attacks set counts as its attacker for AffectsAllies and AffectsOwner
// while its damage is dealt out, or NULL.
HouseClass const * Blast_Attacking_House(void);

// The projectile type of the shot whose blast Explosion_Damage is dealing out now, or NULL when the blast has no projectile.
BulletTypeClass const * Exploding_Projectile(void);

// The cells within a radius of up to CELL_SPREAD_MAX, nearest first, as gamemd's CellSpreadTable lists them.
int Cell_Spread_Count(int radius);
Cell Cell_Spread_Offset(int index);

// Whether a burst at the place shows a splash animation rather than one of the AnimList.
bool Is_Splash(WarheadTypeClass const * warhead, LandType land, Coord const & coord);
AnimTypeClass const * Combat_Anim(int damage, WarheadTypeClass const * warhead, LandType land, Coord const & coord, bool critical = false);
void Combat_Lighting(Coord coord, int damage, WarheadTypeClass const * warhead, bool forced=false, int disabled_channels=0);
// Damages one cell that a lightning bolt struck, and throws debris up if the cell changed.
void Strike_Cell_Damage(CellClass & cellptr, Coord const & coord, int damage, WarheadTypeClass const * warhead, HouseClass * owner, bool debris_over_infantry, TypeList<AnimTypeClass const *> const & debris_types, int least, int most);
void Wide_Area_Damage(Coord const & coord, LEPTON radius, int rawdamage, TechnoClass * source, WarheadTypeClass const * warhead);

bool Calculate_Projectile_Pitch(bool high_arc, int speed, int distance, int height, double gravity, DirType & pitch);
bool Calculate_Projectile_Angle(bool high_arc, int speed, int distance, int height, double gravity, double & angle);
bool Is_Projectile_Trajectory_Valid(int speed, int distance, int height, double gravity);

MPHType Calculate_Projectile_Speed(int range, double gravity);
int Get_Explosion_Z(Coord coord);
double Get_Floater_Gravity(void);
