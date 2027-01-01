/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), src/Ext/Infantry and src/Ext/InfantryType, GPL-3.0-only.

#include "always.h"

#include "phobosinfantry.h"

#include "_rules.h"
#include "ccini.h"
#include "globals.h"
#include "phobosobject.h"
#include "infantry.h"
#include "infatype.h"
#include "goptions.h"
#include "optionalkeys.h"
#include "phobostechno.h"
#include "rules.h"

#include <algorithm>
#include <cstdio>
#include <string>


void Read_Infantry_Art(InfantryTypeClass & type)
{
	char const * const section = type.Graphic_Name();
	PhobosTechnoKeys & keys = *type.TechnoKeys;
	OptionalKeys::Read(ArtINI, section, "PronePrimaryFireFLH", keys.PronePrimaryFLH);
	OptionalKeys::Read(ArtINI, section, "ProneSecondaryFireFLH", keys.ProneSecondaryFLH);
	OptionalKeys::Read(ArtINI, section, "DeployedPrimaryFireFLH", keys.DeployedPrimaryFLH);
	OptionalKeys::Read(ArtINI, section, "DeployedSecondaryFireFLH", keys.DeployedSecondaryFLH);

	std::string const sequence = ArtINI.Get_String(section, "Sequence", "");
	keys.SequenceRates.Read(ArtINI, sequence.empty() ? section : sequence.c_str(), "", "Rate", "Normalized");
}


StanceMounting Stance_Mounting(InfantryClass const & soldier, int which)
{
	StanceMounting mounting;
	bool const is_deployed = soldier.Is_Deployed();
	if (which < 0 || (!is_deployed && !soldier.IsProne)) {
		return(mounting);
	}
	mounting.HasStance = true;

	PhobosTechnoKeys const & keys = *soldier.Class->TechnoKeys;
	BurstMountings const & bursts = is_deployed ? keys.DeployedBurstFLH : keys.ProneBurstFLH;
	if (TPoint3D<int> const * const shot = bursts.Shot(which, soldier.Veterancy.Is_Elite(), soldier.BurstIndex)) {
		mounting.Place = *shot;
		mounting.IsForShot = true;
	} else if (which == 0) {
		mounting.Place = is_deployed ? keys.DeployedPrimaryFLH : keys.PronePrimaryFLH;
	} else if (which == 1) {
		mounting.Place = is_deployed ? keys.DeployedSecondaryFLH : keys.ProneSecondaryFLH;
	}
	return(mounting);
}


int Sequence_Rate(InfantryTypeClass const & type, DoType sequence, int rate, bool follows_speed)
{
	SequenceRateKeys const & of_type = type.TechnoKeys->SequenceRates;
	SequenceRateKeys const & of_rules = Rule->TechnoKeys->SequenceRates;
	rate = of_type.Rate(sequence, of_rules.Rate(sequence, rate));
	return(of_type.Follows_Speed(sequence, of_rules.Follows_Speed(sequence, follows_speed)) ? Options.Normalize_Delay(rate) : rate);
}


void SequenceRateKeys::Read(CCINIClass const & ini, char const * section, char const * prefix, char const * rate_suffix, char const * speed_suffix)
{
	char key[64];
	for (int index = 0; index < DO_COUNT; index++) {
		char const * const name = InfantryTypeClass::Sequence_Name((DoType)index);
		std::snprintf(key, sizeof(key), "%s%s%s", prefix, name, rate_suffix);
		if (ini.Is_Present(section, key)) {
			Rates.resize(DO_COUNT, -1);
			Rates[index] = ini.Get_Int(section, key, Rates[index]);
		}
		std::snprintf(key, sizeof(key), "%s%s%s", prefix, name, speed_suffix);
		if (ini.Is_Present(section, key)) {
			SpeedFlags.resize(DO_COUNT, -1);
			SpeedFlags[index] = ini.Get_Bool(section, key, SpeedFlags[index] > 0);
		}
	}
}
