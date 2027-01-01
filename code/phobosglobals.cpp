/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "phobosglobals.h"

#include "ccini.h"
#include "savestream.h"


void PhobosGlobalKeys::Read(CCINIClass const & ini)
{
	static char const * const GENERAL = "General";

	AISuperWeaponDelay = ini.Get_Int(GENERAL, "AISuperWeaponDelay", AISuperWeaponDelay);
	BunkerStateUpdateDelay = ini.Get_Int(GENERAL, "BunkerStateUpdateDelay", BunkerStateUpdateDelay);
}


void PhobosGlobalKeys::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(AISuperWeaponDelay);
	stream.Serialize(BunkerStateUpdateDelay);
}
