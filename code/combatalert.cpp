/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.

// The CombatAlert keys (Phobos): a radar event and a voice line when the local player's units are hit.

#include "always.h"

#include "techno.h"

#include "_rules.h"
#include "autotest.h"
#include "building.h"
#include "builtype.h"
#include "globals.h"
#include "house.h"
#include "revent.h"
#include "rules.h"
#include "_rect.h"
#include "_tactica.h"
#include "dbgprint.h"
#include "tactical.h"
#include "techtype.h"
#include "vox.h"
#include "voc.h"
#include "warhead.h"


/// <summary>
/// Raises a combat alert for the local player when this object takes a hit: a radar event at the object and, with
/// CombatAlert.MakeAVoice, the first of its feedback voices, else the first of its attack voices, else an EVA line. No alert
/// comes while the house's interval runs, from a hit by an ally with CombatAlert.SuppressIfAllyDamage, from a warhead that
/// suppresses it, from an object whose type turns it off, from a structure with CombatAlert.IgnoreBuilding unless it is a
/// vehicle-structure, or from an object on the screen with CombatAlert.SuppressIfInScreen.
/// </summary>
void TechnoClass::Raise_Combat_Alert(WarheadTypeClass const * warhead, TechnoClass const * source, HouseClass const * sourcehouse)
{
	HouseClass const * const attacker = source != NULL ? source->House : sourcehouse;
	if (House != PlayerPtr || (Rule->IsCombatAlertSuppressIfAllyDamage && attacker != NULL && House->Is_Ally(attacker))) {
		return;
	}
	if (!House->CombatAlertTimer.Is_Expired()) {
		return;
	}
	bool const suppressed = warhead != NULL && (warhead->CombatAlertSuppress != -1 ? warhead->CombatAlertSuppress == 1 : !warhead->IsMalicious || warhead->Keys.IsNonprovocative);
	if (suppressed) {
		return;
	}

	TechnoTypeClass const * const type = TClass;
	bool const enabled = type->CombatAlert != -1 ? type->CombatAlert == 1
		: (Rule->CombatAlertDefault != -1 ? Rule->CombatAlertDefault == 1 : !type->IsInsignificant && !type->IsSpawned);
	if (!enabled || IsInLimbo) {
		return;
	}

	if (Rule->IsCombatAlertIgnoreBuilding && RTTI == RTTI_BUILDING) {
		bool const alerts = type->CombatAlertNotBuilding != -1 ? type->CombatAlertNotBuilding == 1 : ((BuildingTypeClass const *)type)->Is_Single_Cell_Vehicle();
		if (!alerts) {
			return;
		}
	}

	Coord const coord = Center_Coord();
	if (Rule->IsCombatAlertSuppressIfInScreen) {
		Point2D const pixel = TacticalMap->Coord_To_Pixel_Absolute(coord) - Point2D(TacticalMap->TacPixelX, TacticalMap->TacPixelY);
		if (pixel.X >= 0 && pixel.Y >= 0 && pixel.X <= TacticalRect.Width && pixel.Y <= TacticalRect.Height) {
			return;
		}
	}

	House->CombatAlertTimer.Begin(Rule->CombatAlertInterval);
	Submit_Radar_Event(RADAREVENT_COMBAT, coord.As_Cell());
	AUTOTEST_LOG("combat alert %s at %d,%d\n", type->Name(), coord.As_Cell().X, coord.As_Cell().Y);

	if (!Rule->IsCombatAlertMakeAVoice) {
		return;
	}
	if ((type->CombatAlertUseFeedbackVoice != -1 ? type->CombatAlertUseFeedbackVoice == 1 : Rule->IsCombatAlertUseFeedbackVoice) && type->VoiceFeedback.Count() > 0) {
		Sound_Effect((VocType)type->VoiceFeedback[0]);
	} else if ((type->CombatAlertUseAttackVoice != -1 ? type->CombatAlertUseAttackVoice == 1 : Rule->IsCombatAlertUseAttackVoice) && type->VoiceAttack.Count() > 0) {
		Sound_Effect((VocType)type->VoiceAttack[0]);
	} else if (type->CombatAlertUseEVA != -1 ? type->CombatAlertUseEVA == 1 : Rule->IsCombatAlertUseEVA) {
		Speak_Eva(type->CombatAlertEVA.empty() ? "EVA_UnitsInCombat" : type->CombatAlertEVA.c_str());
	}
}
