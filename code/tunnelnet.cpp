/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "tunnelnet.h"

#include "building.h"
#include "builtype.h"
#include "ccini.h"
#include "globals.h"


void TunnelNetworks::Read(CCINIClass const & ini, std::vector<TunnelTypeStruct> & types)
{
	static char const * const LIST = "TunnelTypes";
	char name[64];
	int const count = ini.Entry_Count(LIST);
	for (int entry = 0; entry < count; entry++) {
		if (ini.Get_String(LIST, ini.Get_Entry(LIST, entry), "", name, sizeof(name)) <= 0) {
			continue;
		}
		int index = Find(types, name);
		if (index < 0) {
			TunnelTypeStruct added;
			added.Name = name;
			types.push_back(added);
			index = (int)types.size() - 1;
		}
		TunnelTypeStruct & type = types[index];
		type.Passengers = ini.Get_Int(name, "Passengers", type.Passengers);
		type.MaxSize = ini.Get_Double(name, "MaxSize", type.MaxSize);
	}
}


bool TunnelNetworks::Has_Other_Entrance(BuildingClass const & entrance)
{
	int const network = entrance.Class->TunnelIndex;
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass const * other = Buildings[index];
		if (other != &entrance && other->House == entrance.House && other->Class->TunnelIndex == network && !other->IsInLimbo && other->Strength > 0) {
			return(true);
		}
	}
	return(false);
}
