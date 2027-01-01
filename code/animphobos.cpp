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

#include "anim.h"

#include "_map.h"
#include "_rules.h"
#include "_tactica.h"
#include "autotest.h"
#include "building.h"
#include "bullet.h"
#include "ccrand.h"
#include "cell.h"
#include "combat.h"
#include "foot.h"
#include "globals.h"
#include "house.h"
#include "houstype.h"
#include "infantry.h"
#include "mouse.h"
#include "partsys.h"
#include "phobosrules.h"
#include "phobostarget.h"
#include "psystype.h"
#include "rules.h"
#include "scenario.h"
#include "shield.h"
#include "shieldtype.h"
#include "tactical.h"
#include "techtype.h"
#include "unit.h"
#include "voc.h"
#include "warhead.h"
#include "watchview.h"

#include <algorithm>


bool AnimTypeClass::AreInvokersUsed = false;
TechnoClass const * AnimClass::CloakingObject = NULL;


void AnimTypeClass::Note_Invoker_Keys(void)
{
	// The default of Damage.DealtByInvoker stands in the rules, which are read before or after the art, so the key alone is looked at.
	if (Visibility.IsInvokerOwner || Visibility.IsHiddenWithCloaked || Visibility.VisibleTo.Flags != PhobosRules::HOUSE_ALL) {
		AreInvokersUsed = true;
	}
}


/// <summary>
/// Notes the object and the house that made this animation, for the keys that ask for its invoker.
/// </summary>
/// <param name="techno">The object, or NULL.</param>
/// <param name="house">The house; NULL takes that of the object.</param>
/// <remarks>Nothing is noted while no animation type and no rule asks for an invoker.</remarks>
void AnimClass::Set_Invoker(TechnoClass * techno, HouseClass const * house)
{
	if (Class == NULL || (!AnimTypeClass::AreInvokersUsed)) {
		return;
	}
	Set_Ref(this, Invoker, techno);
	if (techno != NULL) {
		techno->IsNamedByAnim = true;
		if (house == NULL) {
			house = techno->House;
		}
	}
	InvokerHouse = house != NULL ? (HousesType)house->HeapID : HOUSE_NONE;
}


void AnimClass::Copy_Invoker(AnimClass const & from)
{
	Set_Invoker(from.Invoker, from.Invoker_House());
}


HouseClass * AnimClass::Invoker_House(void) const
{
	return(InvokerHouse != HOUSE_NONE && InvokerHouse < Houses.Count() ? Houses[InvokerHouse] : NULL);
}


/// <summary>
/// Does the person at the screen see this animation, by VisibleTo and RestrictVisibilityIfCloaked (Phobos)?
/// </summary>
bool AnimClass::Is_Shown_To_View(void) const
{
	AnimVisibilityKeys const & keys = Class->Visibility;
	HouseClass const * const viewer = View_House();
	if (keys.Is_For_All() || viewer == NULL || viewer->IsObserver || Watches_Whole_Map()) {
		return(true);
	}

	TechnoClass const * const techno = xObject != NULL ? dynamic_cast<TechnoClass const *>(xObject) : (IsTechnoTrailer ? Invoker : NULL);
	if (keys.IsHiddenWithCloaked && techno != NULL && (techno->Cloak == CLOAKED || techno->Cloak == CLOAKING)
		&& !techno->House->Is_Ally(viewer) && !Map[techno->Get_Cell()].Is_Sensed(viewer)) {
		return(false);
	}

	HouseClass const * owner = xObject != NULL ? xObject->Owner_HouseClass() : Owner_House();
	if (owner == NULL || keys.IsInvokerOwner) {
		HouseClass const * const invoker = Invoker != NULL ? Invoker->House : Invoker_House();
		if (invoker != NULL) {
			owner = invoker;
		}
	}
	return(owner == NULL || Phobos_House_Allowed(keys.VisibleTo.Flags, viewer, owner));
}


/// <summary>
/// The translucency of the picture in percent: 0, 25, 50 or 75, from the keyframes of the type or its Translucency.Cloaked.
/// </summary>
int AnimClass::Translucency_Percent(AnimTypeClass const & type, int stage, bool on_cloaked)
{
	AnimVisibilityKeys const & keys = type.Visibility;
	Keyframes const * frames = NULL;
	if (on_cloaked && keys.CloakedTranslucency.Is_Set()) {
		frames = &keys.CloakedTranslucency;
	} else if (!keys.Translucency.Frames.empty()) {
		frames = &keys.Translucency;
	}
	if (frames == NULL) {
		return(type.Translucency);
	}
	int const value = frames->Value_At(stage, type.Stages);
	return(frames->IsLinear ? std::clamp(value / 25, 0, 3) * 25 : value);
}


bool AnimClass::Is_On_Cloaked(void) const
{
	if (xObject == NULL || !Class->Visibility.CloakedTranslucency.Is_Set()) {
		return(false);
	}
	TechnoClass const * const techno = dynamic_cast<TechnoClass const *>(xObject);
	return(techno != NULL && (techno->Cloak == CLOAKED || techno->Cloak == CLOAKING));
}
