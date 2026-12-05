/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Checks when a kept copy of a drawing table must be compared with its table again (keptcopy.h): not while the
// table generation stands, once after every Kept_Tables_Changed() call, and always while the check is on. Needs no
// game data.

#include "keptcopy.h"

#include <cstdio>
#include <cstdlib>

namespace {

int Failures = 0;


void Check(bool condition, char const * what)
{
	std::printf("%-72s %s\n", what, condition ? "ok" : "FAILED");
	Failures += condition ? 0 : 1;
}

}


int main(void)
{
	// The two variables turn the compare on for the whole run, which would hide what is tested here.
	_putenv_s("OPENYR_TABLE_COMPARE", "");
	_putenv_s("OPENYR_UPLOAD_CHECK", "");

	unsigned copy = Kept_Table_Generation();
	Check(!Kept_Copy_Needs_Compare(copy), "a copy made at the current generation needs no compare");
	Check(!Kept_Copy_Needs_Compare(copy), "asking again changes nothing");

	Kept_Tables_Changed();
	Check(Kept_Table_Generation() != copy, "a change moves the generation");
	Check(Kept_Copy_Needs_Compare(copy), "a copy made before a change needs a compare");
	unsigned const other = Kept_Table_Generation();
	Check(!Kept_Copy_Needs_Compare(other), "a copy made after the change needs none");

	copy = Kept_Table_Generation();
	Check(!Kept_Copy_Needs_Compare(copy), "a copy compared after the change needs no further compare");

	Kept_Tables_Changed();
	Kept_Tables_Changed();
	Check(Kept_Copy_Needs_Compare(copy) && Kept_Copy_Needs_Compare(other), "two changes leave every older copy to compare");

	copy = Kept_Table_Generation();
	Kept_Copy_Set_Check(true);
	Check(Kept_Copy_Needs_Compare(copy), "with the check on, a current copy is compared as well");
	Check(Kept_Copy_Unannounced_Count() == 0, "turning the check on starts the count at zero");
	bool logged = true;
	for (int i = 0; i < 8; i++) {
		logged = Kept_Copy_Unannounced() && logged;
	}
	Check(logged, "the first eight unannounced changes are to be logged");
	Check(!Kept_Copy_Unannounced(), "the ninth is counted only");
	Check(Kept_Copy_Unannounced_Count() == 9, "every unannounced change is counted");

	Kept_Copy_Set_Check(false);
	Check(!Kept_Copy_Needs_Compare(copy), "with the check off, a current copy needs no compare again");
	Check(Kept_Copy_Unannounced_Count() == 0, "turning the check off starts the count at zero");

	std::printf("%d failures\n", Failures);
	return(Failures == 0 ? 0 : 1);
}
