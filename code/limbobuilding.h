/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Adapted from Phobos (https://github.com/Phobos-developers/Phobos), src/Ext/SWType/FireSuperWeapon.cpp, GPL-3.0-only.

#pragma once

#include <climits>

class BuildingClass;
class BuildingTypeClass;
class HouseClass;


/*
 * The structures LimboDelivery gives a house. Such a structure never stands on the map: it stays in limbo, so nothing
 * can see, target or reach it, and BuildingClass::IsLimboDelivered makes it count for its owner's power, radar, tech
 * tree, prices, ore bonus and superweapons. Only LimboKill, AutoDeath or the end of its house removes it.
 */

// Gives the house a structure of the type with the number that LimboKill.IDs knows it by. Gives nothing when the type's
// BuildLimit is reached.
void Limbo_Deliver(BuildingTypeClass const & type, HouseClass & house, int id);

// Removes up to most of the house's structures with this number, oldest first. Returns how many went.
int Limbo_Kill(HouseClass & house, int id, int most = INT_MAX);

// Removes every structure of the house that is not on the map.
void Limbo_Kill_All(HouseClass & house);

// Removes one such structure from the game.
void Remove_Limbo_Delivered(BuildingClass & building);
