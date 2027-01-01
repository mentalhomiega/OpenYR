/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), src/Ext/Foot/Body.cpp and src/New/Type/Affiliated/TiberiumEaterTypeClass.cpp, GPL-3.0-only.

#pragma once

class FootClass;


// Turns the ore under the object, or in the cells that TiberiumEater.CellN names, into credits. Called on every frame for an
// object with TiberiumEater.TransDelay.
void Ore_Eater_AI(FootClass & eater);
