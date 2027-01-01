/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), src/Ext/Building and src/Ext/BuildingType, GPL-3.0-only.

#include "always.h"

#include "phobosbuilding.h"

#include "autotest.h"
#include "building.h"
#include "builtype.h"
#include "ccini.h"
#include "crc.h"
#include "foot.h"
#include "globals.h"
#include "house.h"
#include "phobostarget.h"
#include "rules.h"
#include "savestream.h"
#include "suprkeys.h"
#include "techtype.h"
#include "voc.h"
#include "weapon.h"


namespace {

void Read_Switch(CCINIClass const & ini, char const * section, char const * entry, std::optional<bool> & value)
{
	if (ini.Is_Present(section, entry)) {
		value = ini.Get_Bool(section, entry, value.value_or(false));
	}
}


void Read_Number(CCINIClass const & ini, char const * section, char const * entry, std::optional<int> & value)
{
	if (ini.Is_Present(section, entry)) {
		value = ini.Get_Int(section, entry, value.value_or(0));
	}
}


void Read_Decimal(CCINIClass const & ini, char const * section, char const * entry, std::optional<double> & value)
{
	if (ini.Is_Present(section, entry)) {
		value = ini.Get_Double(section, entry, value.value_or(0.0));
	}
}

}


void PhobosBuildingKeys::Read(CCINIClass const & ini, char const * section)
{
	IsGrindingAllowOwner = ini.Get_Bool(section, "Grinding.AllowOwner", IsGrindingAllowOwner);
	Read_Switch(ini, section, "Grinding.AllowAllies", GrindingAllowAllies);
	SuperKeyParse::Techno_List(ini.Get_String(section, "Grinding.AllowTypes"), GrindingAllowTypes);
	SuperKeyParse::Techno_List(ini.Get_String(section, "Grinding.DisallowTypes"), GrindingDisallowTypes);
	IsGrindingPlayDieSound = ini.Get_Bool(section, "Grinding.PlayDieSound", IsGrindingPlayDieSound);
	GrindingSound = ini.Get_VocType(section, "Grinding.Sound", GrindingSound);
	GrindingWeapon = SuperKeyParse::Weapon_Made(ini.Get_String(section, "Grinding.Weapon"), GrindingWeapon);
	GrindingWeaponCredits = ini.Get_Int(section, "Grinding.Weapon.RequiredCredits", GrindingWeaponCredits);
}


void PhobosBuildingKeys::Read_Art(CCINIClass const & art, char const * section)
{
}


void PhobosBuildingKeys::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(IsGrindingAllowOwner);
	stream.Serialize(GrindingAllowAllies);
	stream.Serialize(GrindingAllowTypes);
	stream.Serialize(GrindingDisallowTypes);
	stream.Serialize(IsGrindingPlayDieSound);
	stream.Serialize(GrindingSound);
	stream.Serialize(GrindingWeapon);
	stream.Serialize(GrindingWeaponCredits);
}


void PhobosBuildingKeys::Compute_CRC(CRCEngine & crc) const
{
	crc(IsGrindingAllowOwner);
	crc(GrindingAllowTypes.Count());
	crc(GrindingDisallowTypes.Count());
	crc(GrindingWeaponCredits);
}


void PhobosBuildingState::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(GrindingCredits);
	stream.Serialize(GrindingShotFrame);
}


bool Grinder_Takes(BuildingClass const & grinder, FootClass const & object)
{
	PhobosBuildingKeys const & keys = grinder.Class->PhobosKeys;
	if (grinder.House == object.House) {
		if (!keys.IsGrindingAllowOwner) {
			return(false);
		}
	} else if (!keys.GrindingAllowAllies.value_or(true) && grinder.House->Is_Ally(object.House)) {
		return(false);
	}
	if (keys.GrindingAllowTypes.Count() > 0 && !keys.GrindingAllowTypes.Is_In_List(object.TClass)) {
		return(false);
	}
	return(!keys.GrindingDisallowTypes.Is_In_List(object.TClass));
}


bool Offers_To_Grind(BuildingClass const & grinder, FootClass const & object)
{
	return((grinder.House == object.House || grinder.Class->PhobosKeys.GrindingAllowAllies.value_or(false)) && Grinder_Takes(grinder, object));
}


bool After_Grinding(BuildingClass & grinder, FootClass const & object, int refund)
{
	PhobosBuildingKeys const & keys = grinder.Class->PhobosKeys;
	if (keys.GrindingWeapon != NULL) {
		PhobosBuildingState & state = grinder.PhobosState;
		state.GrindingCredits += refund;
		if (Frame >= state.GrindingShotFrame + keys.GrindingWeapon->ROF && state.GrindingCredits >= keys.GrindingWeaponCredits) {
			AUTOTEST_LOG("grinding weapon %s of %s after %d credits\n", keys.GrindingWeapon->Name(), grinder.Class->Name(), state.GrindingCredits);
			state.GrindingShotFrame = Frame;
			state.GrindingCredits = 0;
			grinder.Detonate_Weapon_On_Self(const_cast<WeaponTypeClass *>(keys.GrindingWeapon), keys.GrindingWeapon->Attack);
		}
	}
	if (keys.GrindingSound == VOC_NONE) {
		return(false);
	}
	Sound_Effect(keys.GrindingSound, object.Center_Coord());
	return(true);
}
