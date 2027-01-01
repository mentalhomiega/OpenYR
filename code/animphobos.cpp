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
	if (Visibility.IsInvokerOwner || Visibility.IsHiddenWithCloaked || Visibility.VisibleTo.Flags != PhobosRules::HOUSE_ALL || DamageKeys.IsDealtByInvoker.value_or(false)) {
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
	if (Class == NULL || (!AnimTypeClass::AreInvokersUsed && !Rule->AnimDefault.Combat.IsDealtByInvoker)) {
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


BuildingClass * AnimClass::Owning_Building(void) const
{
	if (IsBuildingAnim) {
		for (int index = 0; index < Buildings.Count(); index++) {
			BuildingClass * building = Buildings[index];
			if (std::find(std::begin(building->Anims), std::end(building->Anims), this) != std::end(building->Anims)) {
				return(building);
			}
		}
	}
	return(NULL);
}


/// <summary>
/// Gives the damage of this animation to its invoker when Damage.DealtByInvoker says so (Phobos): the object that made the
/// animation, else the one it is attached to or the structure it belongs to.
/// </summary>
/// <param name="damage">The damage, multiplied with the firepower of the invoker for Damage.ApplyFirepowerMult.</param>
/// <param name="is_first">Is this the first time in the loop that the animation deals damage? The firepower is taken then and kept.</param>
/// <param name="house">The house the damage is credited to, changed to that of the invoker.</param>
/// <returns>The object that deals the damage, or NULL.</returns>
TechnoClass * AnimClass::Take_Invoker_Damage(int & damage, bool is_first, HouseClass * & house)
{
	AnimDamageKeys const & keys = Class->DamageKeys;
	AnimCombatDefaults const & rules = Rule->AnimDefault.Combat;
	if (!keys.IsDealtByInvoker.value_or(rules.IsDealtByInvoker)) {
		return(NULL);
	}

	TechnoClass * invoker = Invoker;
	if (invoker == NULL) {
		invoker = xObject != NULL ? dynamic_cast<TechnoClass *>(xObject) : Owning_Building();
	}
	if (Invoker_House() != NULL) {
		house = Invoker_House();
	} else if (invoker != NULL) {
		house = invoker->House;
	}
	if (keys.IsFirepowerUsed.value_or(rules.IsFirepowerUsed)) {
		if (is_first && invoker != NULL) {
			FirepowerMultiplier = invoker->Firepower_Multiplier();
		}
		damage = (int)(damage * FirepowerMultiplier);
	}
	AUTOTEST_LOG("animdamage %s by %s of %s damage %d\n", Class->Name(), invoker != NULL ? invoker->TClass->Name() : "nobody", house != NULL ? house->Class->Name() : "nobody", damage);
	return(invoker);
}
