/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

/// <summary>
/// Names the foundation cell the nth passenger of a sold Bio Reactor (or any InfantryAbsorb or UnitAbsorb
/// structure) is set down on. gamemd's BuildingClass::Mission_Selling (0x449C30) steps one entry along the
/// foundation list for each passenger without counting them against it. The first passengers, up to the number
/// of cells, therefore go to cells 0, 1, 2 and so on, and that is what this returns for them.
/// A passenger past the last cell makes gamemd read the list's end marker (0x7FFF, 0x7FFF), an offset far off the
/// map, and past that whatever follows the list in memory, so what gamemd does with those passengers is not
/// defined. Here the list starts again, so every passenger comes out around the building.
/// </summary>
/// <param name="passenger">The place of the passenger among those leaving, from 0.</param>
/// <param name="cells">How many foundation cells the structure has.</param>
/// <returns>int; The index of the foundation cell, or -1 when the structure has no cells.</returns>
inline int Sale_Passenger_Cell_Index(int passenger, int cells)
{
	if (cells <= 0 || passenger < 0) {
		return(-1);
	}
	return(passenger % cells);
}
