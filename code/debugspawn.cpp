/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "debugconsole.h"
#include "debugspawn.h"

#include <algorithm>


namespace
{

DebugSpawnFilter Filter = DebugSpawnFilter::ALL;
int Owner = 0;
int Count = 1;
int Armed = -1;

}


DebugSpawnFilter Debug_Spawn_Filter(void)
{
	return(Filter);
}


void Debug_Spawn_Set_Filter(int filter)
{
	Filter = (DebugSpawnFilter)std::clamp(filter, 0, (int)DebugSpawnFilter::COUNT - 1);
}


char const * Debug_Spawn_Filter_Label(int filter)
{
	static char const * const labels[] = {"All", "Infantry", "Vehicles", "Aircraft", "Ships", "Buildings"};
	return(labels[std::clamp(filter, 0, (int)DebugSpawnFilter::COUNT - 1)]);
}


int Debug_Spawn_Owner(void)
{
	return(std::clamp(Owner, 0, std::max(0, Debug_Spawn_Owner_Count() - 1)));
}


void Debug_Spawn_Set_Owner(int owner)
{
	Owner = std::clamp(owner, 0, std::max(0, Debug_Spawn_Owner_Count() - 1));
}


int Debug_Spawn_Count(void)
{
	return(Count);
}


void Debug_Spawn_Set_Count(int count)
{
	Count = std::clamp(count, 1, 10);
}


int Debug_Spawn_Armed(void)
{
	return(Armed);
}


void Debug_Spawn_Arm(int entry)
{
	Armed = entry;
}


bool Debug_Spawn_Cancel(void)
{
	bool const was = Armed >= 0;
	Armed = -1;
	if (was) {
		Debug_Console_Say("Placing stopped.");
	}
	return(was);
}


void Debug_Spawn_Reset(void)
{
	Filter = DebugSpawnFilter::ALL;
	Owner = 0;
	Count = 1;
	Armed = -1;
}
