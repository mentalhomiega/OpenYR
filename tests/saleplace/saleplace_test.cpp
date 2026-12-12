/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Checks which foundation cell each passenger of a sold Bio Reactor goes to. The passengers up to the number of
// cells go one to a cell in list order, as gamemd does, and the ones past the end start the list again.

#include <cstdio>

#include "saleplace.h"

namespace
{

int failures = 0;

void Expect(char const * what, int actual, int wanted)
{
	if (actual != wanted) {
		std::printf("FAIL %s: got %d, wanted %d\n", what, actual, wanted);
		failures++;
	}
}

}

int main()
{
	// A Bio Reactor's foundation is 2 by 2, so four cells.
	for (int passenger = 0; passenger < 4; passenger++) {
		Expect("passenger within the cells goes to the cell of its number", Sale_Passenger_Cell_Index(passenger, 4), passenger);
	}

	// A fifth and later passenger starts the list again.
	Expect("fifth passenger wraps to the first cell", Sale_Passenger_Cell_Index(4, 4), 0);
	Expect("sixth passenger wraps to the second cell", Sale_Passenger_Cell_Index(5, 4), 1);
	Expect("ninth passenger wraps again", Sale_Passenger_Cell_Index(8, 4), 0);
	Expect("a far passenger stays inside the list", Sale_Passenger_Cell_Index(1000003, 4), 3);

	// A structure of one cell takes every passenger there.
	Expect("one cell takes the first passenger", Sale_Passenger_Cell_Index(0, 1), 0);
	Expect("one cell takes the later passenger", Sale_Passenger_Cell_Index(7, 1), 0);

	// No cells, or a passenger number below zero, names no cell.
	Expect("no cells names none", Sale_Passenger_Cell_Index(0, 0), -1);
	Expect("negative cells name none", Sale_Passenger_Cell_Index(0, -3), -1);
	Expect("a negative passenger names none", Sale_Passenger_Cell_Index(-1, 4), -1);

	if (failures == 0) {
		std::printf("saleplace: all checks passed\n");
	}
	return(failures == 0 ? 0 : 1);
}
