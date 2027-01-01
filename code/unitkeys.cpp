/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.

#include "always.h"

#include "unitkeys.h"

#include "animtype.h"
#include "techtype.h"
#include "weapon.h"


namespace {

// Whether the section has a key that begins with the text.
bool Names_Key(CCINIClass const & ini, char const * section, char const * start)
{
	int const count = ini.Entry_Count(section);
	for (int index = 0; index < count; index++) {
		if (strnicmp(ini.Get_Entry(section, index), start, strlen(start)) == 0) {
			return(true);
		}
	}
	return(false);
}

}


void UnitKeys::Read(CCINIClass const & ini, char const * section, char const * art_section)
{
	KeyTable::Read(Plane, ini, section);
	Pod.IsSet = Pod.IsSet || Names_Key(ini, section, "DropPod.");
	KeyTable::Read(Pod, ini, section);
	KeyTable::Read(Motion, ini, section);
	KeyTable::Read(Deploy, ini, section);
	KeyTable::Read(Armament, ini, section);
	KeyTable::Read(Service, ini, section);
	KeyTable::Read(Teleport, ini, section);
}


void UnitKeys::Compute_CRC(CRCEngine & crc) const
{
	KeyTable::Compute_CRC(Plane, crc);
	KeyTable::Compute_CRC(Pod, crc);
	KeyTable::Compute_CRC(Motion, crc);
	KeyTable::Compute_CRC(Deploy, crc);
	KeyTable::Compute_CRC(Armament, crc);
	KeyTable::Compute_CRC(Service, crc);
	KeyTable::Compute_CRC(Teleport, crc);
}


void UnitDefaults::Read(CCINIClass const & ini)
{
	KeyTable::Read(General, ini, "General");
	KeyTable::Read(Combat, ini, "CombatDamage");
	KeyTable::Read(Visual, ini, "AudioVisual");
	KeyTable::Read(Control, ini, "GlobalControls");
	KeyTable::Read(Jumpjet, ini, "JumpjetControls");
}
