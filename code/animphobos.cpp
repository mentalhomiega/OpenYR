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


bool AnimFireKeys::Is_Set(void) const
{
	return(IsOnCellSpots.has_value() || RefusedLands.Value != LANDS_DEFAULT || IsAttached.has_value()
		|| SmallCount.has_value() || SmallAnims.Count() > 0 || !SmallChances.empty() || !SmallDistances.empty()
		|| LargeCount.has_value() || LargeAnims.Count() > 0 || !LargeChances.empty() || !LargeDistances.empty());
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


/// <summary>
/// Ends the flight of a bouncing piece or a meteor in the way of Phobos, for a type with one of its keys for that.
/// </summary>
/// <param name="is_wet">Did it come down on water?</param>
/// <returns>Returns false when the type has none of those keys; nothing is done then.</returns>
bool AnimClass::Impact_By_Keys(bool is_wet)
{
	AnimImpactKeys const & keys = Class->Impact;
	Coord const where = Bounce.Get_Bounce_Coord();

	if (!is_wet || keys.IsExplodingOnWater) {
		if (!keys.IsExplodingOnWater && !keys.IsWarheadDetonated) {
			return(false);
		}
		AUTOTEST_LOG("impact %s explodes wet %d warhead %s\n", Class->Name(), is_wet, Class->Warhead != NULL ? Class->Warhead->Name() : "-");
		if (Class->Warhead != NULL) {
			if (keys.IsWarheadDetonated) {
				Detonate_Warhead_At(where, NULL, Class->Warhead, (int)Class->Damage, NULL, NULL, true, Class->Warhead->IsBright);
			} else {
				Explosion_Damage(where, (int)Class->Damage, NULL, Class->Warhead, true, Damage_House());
				Combat_Lighting(where, (int)Class->Damage, Class->Warhead);
			}
		}
		if (Class->ExpireAnim != NULL) {
			new AnimClass(Class->ExpireAnim, where, 0, 1, ShapeFlags_Type(SHAPE_CENTER|SHAPE_WIN_REL|SHAPE_ZGRAD), -30);
		}
		if (Class->ExpireSound != VOC_NONE) {
			Sound_Effect(Class->ExpireSound, Center_Coord());
		}
		return(true);
	}

	TypeList<AnimTypeClass const *> const & splashes = keys.Splashes;
	if (keys.Wakes.Count() == 0 && splashes.Count() == 0 && !keys.IsSplashRandom) {
		return(false);
	}
	AnimTypeClass const * wake = Class->IsMeteor ? NULL : Rule->Wake;
	if (keys.Wakes.Count() > 0) {
		wake = keys.Wakes[Random_Pick(0, keys.Wakes.Count() - 1)];
	}
	if (wake != NULL) {
		new AnimClass(wake, PositionCoord);
	}
	int const count = splashes.Count() > 0 ? splashes.Count() : Rule->SplashList.Count();
	AnimTypeClass const * splash = NULL;
	if (count > 0) {
		int const index = keys.IsSplashRandom ? Random_Pick(0, count - 1) : (Class->IsMeteor ? count - 1 : 0);
		splash = splashes.Count() > 0 ? splashes[index] : Rule->SplashList[index];
	}
	if (splash != NULL) {
		new AnimClass(splash, PositionCoord + Coord(0, 0, 3));
	}
	AUTOTEST_LOG("impact %s wake %s splash %s\n", Class->Name(), wake != NULL ? wake->Name() : "-", splash != NULL ? splash->Name() : "-");
	return(true);
}


/// <summary>
/// Lights the fires of one size that this animation leaves.
/// </summary>
/// <param name="fallback">The fire for an empty list.</param>
/// <param name="first">The chance and the distance in leptons of the first fire without lists of their own.</param>
/// <param name="rest">The same of the fires after it.</param>
void AnimClass::Light_Fires(int count, TypeList<AnimTypeClass const *> const & fires, AnimTypeClass const * fallback, std::vector<double> const & chances,
	std::vector<double> const & distances, std::pair<double, int> first, std::pair<double, int> rest)
{
	AnimFireKeys const & keys = Class->Fires;
	bool const attached = keys.IsAttached.value_or(Class->IsScorcher) && xObject != NULL;
	Coord const centre = Center_Coord();

	for (int index = 0; index < count; index++) {
		std::pair<double, int> const & own = index == 0 ? first : rest;
		double const chance = PhobosRules::List_Entry<double>(chances, index, own.first);
		if (chance < Random_Double(0.0, 1.0)) {
			continue;
		}
		AnimTypeClass const * const type = fires.Count() > 0 ? fires[Random_Pick(0, fires.Count() - 1)] : fallback;
		if (type == NULL) {
			continue;
		}
		int const distance = distances.empty() ? own.second : (int)(PhobosRules::List_Entry<double>(distances, index, 0.0) * CELL_LEPTON_W);
		Coord where = centre;
		if (distance > 0) {
			where = Coord_Scatter(centre, distance);
			if (keys.IsOnCellSpots.value_or(true)) {
				where = Map.Closest_Free_Spot(where, true);
			}
		}
		AnimClass * const fire = new AnimClass(type, where, 0, Random_Pick(1, 2));
		fire->OwnerHouse = OwnerHouse;
		fire->Copy_Invoker(*this);
		if (attached) {
			fire->Attach_To(xObject);
		}
		AUTOTEST_LOG("fire %s of %s at %d,%d attached %d\n", type->Name(), Class->Name(), where.X, where.Y, attached);
	}
}


/// <summary>
/// Lights the fires of a Flamer or Scorch animation that has one of the fire keys of Phobos.
/// </summary>
void AnimClass::Light_Fires(void)
{
	AnimFireKeys const & keys = Class->Fires;
	unsigned refused = keys.RefusedLands.Value;
	if ((refused & AnimFireKeys::LANDS_DEFAULT) != 0) {
		refused = Class->IsScorcher ? (1u << LAND_WATER | 1u << LAND_ROCK | 1u << LAND_ICE | 1u << LAND_BEACH) : 0;
	}
	LandType const land = Map[Center_Coord()].Land_Type();
	if (land >= LAND_FIRST && (refused & 1u << land) != 0) {
		return;
	}
	int const count = keys.SmallCount.value_or(Class->IsFlameThrower ? 2 : 1);
	if (Class->IsFlameThrower) {
		Light_Fires(count, keys.SmallAnims, Rule->SmallFire, keys.SmallChances, keys.SmallDistances, {0.5, 64}, {1.0, 160});
		Light_Fires(keys.LargeCount.value_or(1), keys.LargeAnims, Rule->LargeFire, keys.LargeChances, keys.LargeDistances, {0.5, 112}, {0.5, 112});
	} else if (Class->IsScorcher) {
		Light_Fires(count, keys.SmallAnims, Rule->SmallFire, keys.SmallChances, keys.SmallDistances, {1.0, 0}, {1.0, 0});
	}
}


/// <summary>
/// The pixels that the draw offset keys of Phobos move the picture by. With a bracket key the place is taken from the selection
/// bracket of the object the animation is attached to.
/// </summary>
Point2D AnimClass::Offset_By_Keys(void) const
{
	AnimPlaceKeys const & keys = Class->Place;
	Point2D offset(keys.XOffset, 0);
	TechnoClass const * const techno = keys.IsXFromBracket || keys.IsYFromBracket ? dynamic_cast<TechnoClass const *>(xObject) : NULL;
	if (techno == NULL) {
		return(offset);
	}

	// The object's place on the screen as seen from this animation.
	Point2D const at = TacticalMap->Coord_To_Pixel_Absolute(techno->Center_Coord()) - TacticalMap->Coord_To_Pixel_Absolute(Render_Coord());
	auto const moves = [](int side, bool inverted) {return(inverted ? side < 0 : side >= 0);};

	if (techno->RTTI == RTTI_BUILDING) {
		Point3D const size = techno->TClass->Lepton_Dimensions();
		int const width = size.X / CELL_LEPTON_W;
		int const bar = (size.Y / CELL_LEPTON_W) * 7 + (size.Y / CELL_LEPTON_W) / 2;
		Point2D const corner = TacticalMap->Coord_To_Pixel_Absolute(Coord(-size.X / 2, size.Y / 2, size.Z));
		if (keys.IsYFromBracket && moves(static_cast<BuildingClass const *>(techno)->Class->ZHeight, keys.IsYInverted)) {
			offset.Y = at.Y + corner.Y + 4 - 2 * bar + keys.YAdjustBuildings.value_or(keys.YAdjust);
		}
		if (keys.IsXFromBracket) {
			int const shift = (int)(ISO_TILE_PIXEL_W * (width / 2.0)) * (keys.IsXInverted ? -1 : 1);
			offset.X = at.X + corner.X + 3 + 4 * bar + shift + keys.XAdjustBuildings.value_or(keys.XAdjust);
		}
	} else {
		bool const soldier = techno->RTTI == RTTI_INFANTRY;
		int const length = soldier ? 8 : 17;
		int const delta = techno->TClass->PixelSelectionBracketDelta;
		if (keys.IsYFromBracket && moves(-delta, keys.IsYInverted)) {
			offset.Y = at.Y - 28 + soldier + delta + keys.YAdjust;
		}
		if (keys.IsXFromBracket) {
			offset.X = at.X - length + soldier + 1 + (keys.IsXInverted ? 0 : 2 * length) + keys.XAdjust;
		}
	}

	if (keys.IsYFromBracket && techno->Shield.Is_Bar_Shown()) {
		int const delta = techno->Shield.Type()->BracketDelta;
		if (moves(-delta, keys.IsYInverted)) {
			offset.Y += delta - 3;
		}
	}
	return(offset);
}


/// <summary>
/// Gives the animation the particle system its type names with AttachedSystem (Phobos), in place of that of another type.
/// </summary>
void AnimClass::Update_Attached_System(void)
{
	if (AttachedSystem != NULL && AttachedSystem->Class != Class->AttachedSystem) {
		Delete_Attached_System();
	}
	if (AttachedSystem == NULL && Class->AttachedSystem != NULL) {
		Set_Ref(this, AttachedSystem, new ParticleSystemClass(Class->AttachedSystem, Center_Coord(), &Map[Center_Coord()], this, COORD_NONE));
		AttachedSystem->IsNamedByAnim = true;
		AUTOTEST_LOG("attached system %s on %s\n", Class->AttachedSystem->Name(), Class->Name());
	}
}


void AnimClass::Delete_Attached_System(void)
{
	if (AttachedSystem != NULL) {
		// The system goes when its source does, after its last particle.
		AttachedSystem->Detach(this);
		Set_Ref(this, AttachedSystem, NULL);
	}
}
