/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "keptcopy.h"

#include <cstdlib>

// The tables are written and the copies compared on the main thread only.
static unsigned _Generation = 1;
static bool _Checked = false;
static int _Unannounced = 0;


static bool Environment_Is_Set(char const * name)
{
	char const * const value = std::getenv(name);
	return(value != NULL && value[0] == '1');
}


static bool Always_Compared(void)
{
	static bool const forced = Environment_Is_Set("OPENYR_TABLE_COMPARE") || Environment_Is_Set("OPENYR_UPLOAD_CHECK");
	return(forced || _Checked);
}


void Kept_Tables_Changed(void)
{
	_Generation++;
}


unsigned Kept_Table_Generation(void)
{
	return(_Generation);
}


bool Kept_Copy_Needs_Compare(unsigned compared)
{
	return(compared != Kept_Table_Generation() || Always_Compared());
}


void Kept_Copy_Set_Check(bool enabled)
{
	_Checked = enabled;
	_Unannounced = 0;
}


bool Kept_Copy_Unannounced(void)
{
	return(_Unannounced++ < 8);
}


int Kept_Copy_Unannounced_Count(void)
{
	return(_Unannounced);
}
