/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "capture.h"

#include "advancedai/advancedai.h"

#include "_rules.h"
#include "anim.h"
#include "animtype.h"
#include "armortypes.h"
#include "autotest.h"
#include "building.h"
#include "builtype.h"
#include "ccrand.h"
#include "computerai.h"
#include "foot.h"
#include "gmmath.h"
#include "globals.h"
#include "house.h"
#include "houstype.h"
#include "partsys.h"
#include "phobostarget.h"
#include "phobostechno.h"
#include "psystype.h"
#include "rules.h"
#include "savestream.h"
#include "team.h"
#include "teamtype.h"
#include "dbgprint.h"
#include "debugmode.h"
#include "techno.h"
#include "techtype.h"
#include "unit.h"
#include "unittype.h"
#include "voc.h"
#include "warhead.h"

#include <algorithm>


CaptureManagerClass::CaptureManagerClass(TechnoClass * owner, int maxnodes, bool infinite) :
	Owner(owner),
	MaxControlNodes(maxnodes),
	IsInfinite(infinite)
{
}


static bool Is_Being_Built_Or_Sold(TechnoClass const * techno)
{
	return(techno->CurrentMission == MISSION_DECONSTRUCTION || techno->CurrentMission == MISSION_CONSTRUCTION);
}


/// <summary>
/// Attaches an animation of the given type to the object as its mind control ring. The ring sits at the
/// object's center, raised by the height of a building or by the unit's ring offset. A building's ring
/// also gets a ZAdjust of -1024.
/// </summary>
/// <param name="techno">The object the ring is attached to.</param>
/// <param name="type">The animation type of the ring.</param>
void Attach_Control_Ring(TechnoClass * techno, AnimTypeClass const * type)
{
	Coord coord = techno->Center_Coord();
	bool const building = techno->RTTI == RTTI_BUILDING;
	coord.Z += building ? ((BuildingClass *)techno)->Class->ZHeight * LEVEL_LEPTON_H : techno->TClass->MindControlRingOffset;
	AnimClass * anim = new AnimClass(type, coord);
	if (anim != NULL) {
		anim->Attach_To(techno);
		if (building) {
			anim->ZAdjust = -1024;
		}
	}
}


/// <summary>
/// Can a MindControl.Permanent warhead fired by the firer take the target over (Ares)? The checks of
/// CanCapture apply, except that an object already under mind control, conventional or permanent, can
/// be taken and the firer has no limit. A structure taken for its house by a trigger cannot.
/// </summary>
bool Can_Capture_Permanently(TechnoClass const * firer, TechnoClass const * target)
{
	if (target == NULL || firer == NULL || target->House == firer->House) {
		return(false);
	}
	if (target->Is_Immune_To_Psionics() || (target->RTTI == RTTI_UNIT && target->BunkerLinkedItem != NULL)) {
		return(false);
	}
	if (target->MindControlledByHouse != NULL || target->Is_Iron_Curtained() || Debug_Blocks_Damage(target)) {
		return(false);
	}
	return(!Is_Being_Built_Or_Sold(target));
}


/// <summary>
/// Takes the target over for good for the firer's house, as the psychic dominator does (Ares
/// MindControl.Permanent): a controller holding it lets it go first, with no release sound when silent is set,
/// it shows PermaControlledAnimationType, and a foot unit taken by a computer house hunts. The firer holds no link
/// to it.
/// </summary>
/// <returns>bool; Was the target taken over?</returns>
bool Capture_Permanently(TechnoClass * firer, TechnoClass * target, bool silent)
{
	if (!Can_Capture_Permanently(firer, target)) {
		return(false);
	}
	if (target->MindControlledBy != NULL && target->MindControlledBy->CaptureManager) {
		target->MindControlledBy->CaptureManager->Free_Unit(target, silent);
	}
	if (target->House != firer->House && !target->Set_Owning_House(firer->House, true)) {
		return(false);
	}
	target->IsPermaControlled = true;
	AUTOTEST_LOG("mind control %s taken for good by %s\n", target->TClass->Name(), firer->House->Class->Name());
	if (Rule->PermaControlledAnimationType != NULL) {
		Attach_Control_Ring(target, Rule->PermaControlledAnimationType);
	}
	if (target->Is_Foot() && !firer->House->Is_Human_Player()) {
		target->Assign_Mission(MISSION_HUNT);
	}
	return(true);
}


/// <summary>
/// Can this manager take the target over (CaptureManagerClass::CanCapture, 0x471C90)? Not an
/// object of the firer's own house, an ImmuneToPsionics type, a vehicle linked to a bunker, an
/// object already under mind control or taken for good by the psychic dominator, one under the
/// Iron Curtain, or a structure being built or sold. A manager without room for the target refuses,
/// unless it lets go of its oldest units for the new one: a one-slot manager does, and so does one
/// with MultiMindControl.ReleaseVictim (Phobos).
/// </summary>
bool CaptureManagerClass::Can_Capture(TechnoClass const * target) const
{
	if (target == NULL || Owner == NULL || target->House == Owner->House) {
		return(false);
	}
	if (target->Is_Immune_To_Psionics() || (target->RTTI == RTTI_UNIT && target->BunkerLinkedItem != NULL)) {
		return(false);
	}
	if (target->MindControlledBy != NULL || target->MindControlledByHouse != NULL || target->IsPermaControlled) {
		return(false);
	}
	if (target->Is_Iron_Curtained() || Debug_Blocks_Damage(target)) {
		return(false);
	}
	// Nobody is left in the vehicle whose mind could be taken (Ares).
	if (target->IsDriverKilled) {
		return(false);
	}
	// A full manager may still take the target when it lets go of units to make room (MultiMindControl.ReleaseVictim,
	// Phobos), but not a target that needs more slots than it has.
	if (!PhobosRules::Capture_Allowed(Used_Slots(), Control_Size(target), MaxControlNodes, IsInfinite, Releases_Victims())) {
		return(false);
	}
	return(!Is_Being_Built_Or_Sold(target));
}


/// <summary>
/// The control slots a unit fills in this manager: its MindControlSize, or 1 when the controller's
/// MindControl.IgnoreSize holds (Phobos).
/// </summary>
int CaptureManagerClass::Control_Size(TechnoClass const * unit) const
{
	bool const ignore = Owner == NULL || PhobosRules::Set_Or(Owner->TClass->MindControlIgnoreSize, Rule->IsMindControlIgnoreSize);
	return(ignore ? 1 : std::max(unit->TClass->MindControlSize, 0));
}


// The control slots the units held fill.
int CaptureManagerClass::Used_Slots(void) const
{
	int used = 0;
	for (NodeType const & node : Nodes) {
		used += node.Unit != NULL ? Control_Size(node.Unit) : 1;
	}
	return(used);
}


// Whether a full manager lets go of its oldest units for a new one: a one-slot manager always does, a larger one
// with MultiMindControl.ReleaseVictim (Phobos).
bool CaptureManagerClass::Releases_Victims(void) const
{
	if (MaxControlNodes == 1) {
		return(true);
	}
	return(Owner != NULL && PhobosRules::Set_Or(Owner->TClass->MultiMindControlReleaseVictim, Rule->IsMultiMindControlReleaseVictim));
}


/// <summary>
/// Frees every unit farther from the controller than its type's MindControlRangeLimit, when that is above 0 (Phobos).
/// </summary>
void CaptureManagerClass::Release_Out_Of_Range(void)
{
	if (Owner == NULL || Owner->TClass->MindControlRangeLimit <= 0.0) {
		return;
	}
	int const limit = (int)(Owner->TClass->MindControlRangeLimit * CELL_LEPTON_W);
	for (int index = (int)Nodes.size() - 1; index >= 0; index--) {
		TechnoClass * unit = Nodes[index].Unit;
		if (unit != NULL && Owner->Distance(unit) > limit) {
			Free_Unit(unit);
		}
	}
}


/// <summary>
/// Whether the house sees this controller's links: MindControlLink.VisibleToHouse, or the [General] value, as seen
/// from the controller's owner (Phobos).
/// </summary>
bool CaptureManagerClass::Is_Link_Visible_To(HouseClass const * viewer) const
{
	if (Owner == NULL) {
		return(true);
	}
	int const own = Owner->TClass->MindControlLinkVisibleToHouse;
	return(Phobos_House_Allowed(own >= 0 ? (unsigned)own : Rule->MindControlLinkVisibleToHouse, Owner->House, viewer));
}


/// <summary>
/// Takes the target over for the firer's house (CaptureManagerClass::CaptureUnit, 0x471D40).
/// The owner changes through Set_Owning_House, so no "player entered" trigger is sprung. The unit
/// drops its orders and guards, unless it is a harvester unloading, and shows ControlledAnimationType
/// above it; the link to it shows for MindControlAttackLineFrames.
/// </summary>
/// <returns>bool; Was the target taken over?</returns>
bool CaptureManagerClass::Capture_Unit(TechnoClass * target, WarheadTypeClass const * warhead)
{
	if (!Can_Capture(target)) {
		return(false);
	}
	if (MaxControlNodes == 1) {
		Free_All();
	} else if (!IsInfinite && Releases_Victims()) {
		while (!Nodes.empty() && Used_Slots() + Control_Size(target) > MaxControlNodes) {
			TechnoClass * oldest = Nodes.front().Unit;
			if (oldest == NULL) {
				Nodes.erase(Nodes.begin());
			} else {
				Free_Unit(oldest);
			}
		}
	}

	HouseClass * const original = target->House;
	if (!target->Set_Owning_House(Owner->House, true)) {
		return(false);
	}

	NodeType node;
	node.Unit = target;
	node.OriginalOwner = original;
	node.LinkTimer = Rule->MindControlAttackLineFrames;
	node.Ring = warhead != NULL && warhead->Hold.ControlAnim != NULL ? warhead->Hold.ControlAnim : Rule->ControlledAnimationType;
	AnimTypeClass const * const ring = node.Ring;
	Nodes.push_back(node);
	Referrer_Added(Owner, target);
	Set_Ref(target, target->MindControlledBy, Owner);
	AUTOTEST_LOG("mind control %s taken from %s by %s, link %d frames, ring %s\n", target->TClass->Name(), original != NULL ? original->Class->Name() : "-",
		Owner->House->Class->Name(), (int)Rule->MindControlAttackLineFrames, ring != NULL ? ring->Name() : "none");

	int const spared = warhead != NULL ? warhead->Hold.ThreatDelay.value_or(Rule->WarheadDefault.General.ThreatDelay) : 0;
	target->ControlledThreatFrame = spared > 0 ? Frame + spared : 0;

	if (Owner->House->AdvancedAI != nullptr) {
		Owner->House->AdvancedAI->Remember_Kill(*Owner->TClass, target->TClass->Raw_Cost());
		if (original != NULL) {
			Owner->House->AdvancedAI->Remember_Enemy_Loss(*original, target->TClass->Raw_Cost());
		}
	}

	bool const unloading = target->RTTI == RTTI_UNIT && ((UnitClass *)target)->Class->IsToHarvest && target->CurrentMission == MISSION_UNLOAD;
	if (!unloading && !Is_Being_Built_Or_Sold(target)) {
		target->Assign_Mission(MISSION_GUARD);
	}
	Decide_Unit_Fate(target);

	if (ring != NULL) {
		Attach_Control_Ring(target, ring);
	}
	return(true);
}


/// <summary>
/// Lets the unit go (CaptureManagerClass::FreeUnit, 0x471FF0): its ring goes, it plays its
/// MindClearedSound, or the rules' sound when it names none, unless silent is set, and it returns to the house
/// it was taken from, if that house is still in the game.
/// </summary>
void CaptureManagerClass::Free_Unit(TechnoClass * unit, bool silent)
{
	if (unit == NULL) {
		return;
	}
	for (int index = (int)Nodes.size() - 1; index >= 0; index--) {
		if (Nodes[index].Unit != unit) {
			continue;
		}
		HouseClass * const original = Nodes[index].OriginalOwner;
		AnimTypeClass const * const ring = Nodes[index].Ring;
		unit->ControlledThreatFrame = 0;
		Nodes.erase(Nodes.begin() + index);
		Referrer_Removed(Owner, unit);

		for (int anim = Anims.Count() - 1; anim >= 0; anim--) {
			if (Anims[anim]->xObject == unit && Anims[anim]->Class == ring) {
				Anims[anim]->Delete_Me();
			}
		}
		if (!silent) {
			VocType const sound = unit->TClass->MindClearedSound != VOC_NONE ? unit->TClass->MindClearedSound : Rule->MindClearedSound;
			Sound_Effect(sound, unit->Center_Coord());
		}

		AUTOTEST_LOG("mind control released %s to %s\n", unit->TClass->Name(), original != NULL ? original->Class->Name() : "-");
		if (original != NULL) {
			unit->Set_Owning_House(original, true);
		}
		Decide_Unit_Fate(unit);
		Set_Ref(unit, unit->MindControlledBy, NULL);
	}
}


/// <summary>
/// Holds one object in place of another, which a vehicle and the structure it becomes need. The house that gets the unit back
/// stays the same.
/// </summary>
void CaptureManagerClass::Hand_Over(TechnoClass & from, TechnoClass & to)
{
	for (NodeType & node : Nodes) {
		if (node.Unit == &from) {
			node.Unit = &to;
			Referrer_Removed(Owner, &from);
			Referrer_Added(Owner, &to);
			Set_Ref(&from, from.MindControlledBy, NULL);
			Set_Ref(&to, to.MindControlledBy, Owner);
			AUTOTEST_LOG("mind control of %s goes to %s\n", from.TClass->Name(), to.TClass->Name());
			return;
		}
	}
}


/// <summary>
/// Passes the mind control of an object on to what it deploys into or packs up as, its ring included, as Phobos does. The original
/// game ends the control there and leaves the new object with the controller's house for good, which holds without Ares rules
/// and AllowDeployControlledMCV.
/// </summary>
void Hand_Over_Mind_Control(TechnoClass & from, TechnoClass & to)
{
	if (!Are_Phobos_Rules() && !Rule->PhobosGeneral.IsControlledMCVDeployAllowed) {
		return;
	}
	if (from.MindControlledBy != NULL && from.MindControlledBy->CaptureManager) {
		from.MindControlledBy->CaptureManager->Hand_Over(from, to);
	} else if (from.MindControlledByHouse != NULL) {
		to.MindControlledByHouse = from.MindControlledByHouse;
		from.MindControlledByHouse = NULL;
	} else if (from.IsPermaControlled) {
		to.IsPermaControlled = true;
	} else {
		return;
	}
	if (!to.IsInLimbo) {
		Show_Mind_Control(to);
	}
}


/// <summary>
/// Shows the ring over an object whose mind control came from another one.
/// </summary>
void Show_Mind_Control(TechnoClass & techno)
{
	AnimTypeClass const * const ring = techno.MindControlledBy != NULL ? Rule->ControlledAnimationType
		: techno.IsPermaControlled ? Rule->PermaControlledAnimationType : NULL;
	if (ring != NULL) {
		Attach_Control_Ring(&techno, ring);
	}
}


CaptureManagerClass::NodeType const * CaptureManagerClass::Find_Node(TechnoClass const * unit) const
{
	for (NodeType const & node : Nodes) {
		if (node.Unit == unit) {
			return(&node);
		}
	}
	return(NULL);
}


/// <summary>
/// Returns the house the unit was taken from, as recorded by its node.
/// </summary>
/// <returns>HouseClass *; The original owner, or NULL when no node holds the unit.</returns>
HouseClass * CaptureManagerClass::Original_Owner_Of(TechnoClass const * unit) const
{
	NodeType const * node = Find_Node(unit);
	return(node != NULL ? node->OriginalOwner : NULL);
}


/// <summary>
/// Changes the house that gets the unit back when it is freed (0x472330).
/// </summary>
/// <returns>bool; Does a node hold the unit?</returns>
bool CaptureManagerClass::Set_Original_Owner(TechnoClass const * unit, HouseClass * house)
{
	for (NodeType & node : Nodes) {
		if (node.Unit == unit) {
			node.OriginalOwner = house;
			return(true);
		}
	}
	return(false);
}


/// <summary>
/// Lets every unit go (CaptureManagerClass::FreeAll, 0x472140).
/// </summary>
void CaptureManagerClass::Free_All(void)
{
	while (!Nodes.empty()) {
		Free_Unit(Nodes.back().Unit);
	}
}


/// <summary>
/// Hurts an InfiniteMindControl firer each time OverloadFrames runs out, by OverloadDamage from the
/// first OverloadCount entry at or above the number held (or the last entry). The hit is an
/// ordinary one, so armor and the Iron Curtain can reduce it or stop it. Each hit throws sparks
/// and, once per overload, plays MasterMindOverloadDeathSound (CaptureManagerClass::HandleOverload,
/// 0x471A50).
/// </summary>
void CaptureManagerClass::Handle_Overload(void)
{
	if (!IsInfinite || Owner == NULL) {
		return;
	}
	if (OverloadPipState > 0) {
		OverloadPipState--;
	}
	if (OverloadDamageDelay > 0) {
		OverloadDamageDelay--;
		return;
	}
	PhobosTechnoKeys const & keys = *Owner->TClass->TechnoKeys;
	TypeList<int> const & counts = keys.OverloadCount.Count() > 0 ? keys.OverloadCount : Rule->OverloadCount;
	TypeList<int> const & delays = keys.OverloadFrames.Count() > 0 ? keys.OverloadFrames : Rule->OverloadFrames;
	TypeList<int> const & damages = keys.OverloadDamage.Count() > 0 ? keys.OverloadDamage : Rule->OverloadDamage;
	if (counts.Count() == 0) {
		return;
	}

	int const held = (int)Nodes.size();
	int step = 0;
	while (step < counts.Count() - 1 && counts[step] < held) {
		step++;
	}
	OverloadDamageDelay = delays.Count() > 0 ? delays[std::min(step, delays.Count() - 1)] : 0;
	int damage = damages.Count() > 0 ? damages[std::min(step, damages.Count() - 1)] : 0;
	if (damage < 1) {
		IsOverloadDeathSoundPlayed = false;
		return;
	}

	OverloadPipState = 10;
	Owner->Take_Damage(damage, 0, Rule->C4Warhead, NULL, false, false);
	Coord const coord = Owner->Center_Coord();
	if (!IsOverloadDeathSoundPlayed) {
		Sound_Effect(keys.OverloadDeathSound != VOC_NONE ? keys.OverloadDeathSound : Rule->MasterMindOverloadDeathSound, coord);
		IsOverloadDeathSoundPlayed = true;
	}
	ParticleSystemTypeClass const * const sparks = keys.OverloadSparks != NULL ? keys.OverloadSparks : Rule->DefaultSparkSystem;
	int const spark_count = keys.OverloadSparkCount.value_or(Rule->TechnoKeys->OverloadSparkCount);
	AUTOTEST_LOG("overload of %s: step %d, damage %d every %d frames, %d of %s\n", Owner->TClass->Name(), step, damage, OverloadDamageDelay, spark_count, sparks != NULL ? sparks->Name() : "none");
	if (sparks != NULL) {
		for (int spark = 0; spark < spark_count; spark++) {
			// Y is drawn before X, as gamemd draws them; replays depend on the random sequence.
			int const dy = Random_Pick(-200, 200);
			int const dx = Random_Pick(-200, 200);
			Coord const at(coord.X + dx, coord.Y + dy, coord.Z + 100);
			new ParticleSystemClass(const_cast<ParticleSystemTypeClass *>(sparks), at);
		}
	}
}


// Is an InfiniteMindControl firer holding more than its weapon's Damage?
void CaptureManagerClass::Set_Limit(int maxnodes, bool infinite)
{
	while (!infinite && Controlled_Count() > maxnodes) {
		Free_Unit(Nodes.back().Unit);
	}
	MaxControlNodes = maxnodes;
	IsInfinite = infinite;
}


bool CaptureManagerClass::Is_Overloading(void) const
{
	return(IsInfinite && (int)Nodes.size() > MaxControlNodes);
}


/// <summary>
/// Whether this manager has no control node left to spend. An infinite manager never runs out
/// (CaptureManagerClass::CannotControlAnyMore, 0x4722A0).
/// </summary>
bool CaptureManagerClass::Cannot_Control_Any_More(void) const
{
	return(!IsInfinite && Used_Slots() >= MaxControlNodes);
}


// Is the link to this unit still showing after its capture?
bool CaptureManagerClass::Is_Link_Shown(int index) const
{
	return(Nodes[index].LinkTimer > 0);
}


/// <summary>
/// Decides what a unit does on changing hands (CaptureManagerClass::DecideUnitFate, 0x4723B0).
/// It leaves its team and lets go of a unit it is warping. A unit now owned by a computer house then rolls against the AICapture
/// weights that fit the controlling house's money and power and the unit's health, or follows
/// the controller's team's MindControlDecision: 1 joins the controller's team, 2 goes to a
/// grinder, 3 goes to a bio reactor, 5 does nothing, and anything else, or a choice that cannot be
/// carried out, hunts. A roll above the sum of the weights does nothing.
/// </summary>
void CaptureManagerClass::Decide_Unit_Fate(TechnoClass * unit) const
{
	if (unit->Is_Foot() && ((FootClass *)unit)->Team != NULL) {
		((FootClass *)unit)->Team->Remove((FootClass *)unit);
	}
	if (unit->TemporalImUsing && unit->TemporalImUsing->Target != nullptr) {
		AUTOTEST_LOG("mind control %s lets go of the warp on %s\n", unit->TClass->Name(), unit->TemporalImUsing->Target->TClass->Name());
		unit->TemporalImUsing->Let_Go();
	}
	if (unit->House->Is_Human_Player() || !unit->Is_Foot()) {
		return;
	}
	if (Owner == NULL) {
		unit->Assign_Mission(MISSION_HUNT);
		return;
	}
	FootClass * foot = (FootClass *)unit;
	HouseClass * house = Owner->House;
	bool const otherhouse = (unit->House != house);

	TypeList<int> const * weights = &Rule->AICaptureNormal;
	if (house->Available_Money() < Rule->AICaptureLowMoneyMark) {
		weights = &Rule->AICaptureLowMoney;
	} else if (house->Power_Fraction() < 1.0) {
		weights = &Rule->AICaptureLowPower;
	} else if ((float)unit->Strength / (float)unit->Techno_Type_Class()->MaxStrength < (float)Rule->AICaptureWoundedMark) {
		weights = &Rule->AICaptureWounded;
	}

	int const roll = Random_Pick(1, 100);
	int decision = 0;
	int sum = 0;
	while (sum < roll) {
		if (decision == 6 || decision == weights->Count()) {
			return;
		}
		sum += (*weights)[decision];
		decision++;
	}
	DebugString("AICapture: rolled %d and chose %d for %s\n", roll, decision, unit->Techno_Type_Class()->Name());

	if (Owner->Is_Foot() && ((FootClass *)Owner)->Team != NULL) {
		int const teamdecision = ((FootClass *)Owner)->Team->Class->MindControlDecision;
		if (teamdecision != 0) {
			decision = teamdecision;
		}
	}

	bool done = false;
	switch (decision) {
		case 1:
			if (!otherhouse && Owner->Is_Foot() && ((FootClass *)Owner)->Team != NULL) {
				done = ((FootClass *)Owner)->Team->Add(foot, true);
				AUTOTEST_LOG("mind control %s joins the team of %s: %d\n", unit->TClass->Name(), Owner->TClass->Name(), (int)done);
			}
			break;
		case 2:
			done = foot->Enter_Grinder();
			break;
		case 3:
			done = foot->Enter_Bio_Reactor();
			break;
		case 5:
			return;
		default:
			break;
	}
	if (!done) {
		unit->Assign_Mission(MISSION_HUNT);
	}
}


void CaptureManagerClass::Detach(AbstractClass const * target)
{
	if (target == Owner) {
		Owner = NULL;
	}
	for (int index = (int)Nodes.size() - 1; index >= 0; index--) {
		if (Nodes[index].Unit == target) {
			Nodes.erase(Nodes.begin() + index);
			Referrer_Removed(Owner, target);
		} else if (Nodes[index].OriginalOwner == target) {
			Nodes[index].OriginalOwner = NULL;
		}
	}
}


void CaptureManagerClass::NodeType::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(Unit);
	stream.Serialize(OriginalOwner);
	stream.Serialize(LinkTimer);
	if (stream.Revision() >= PHOBOS_KEYS_REVISION) {
		stream.Serialize(Ring);
	} else {
		Ring = Rule->ControlledAnimationType;
	}
}


void CaptureManagerClass::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(Owner);
	stream.Serialize(Nodes);
	stream.Serialize(MaxControlNodes);
	stream.Serialize(IsInfinite);
	stream.Serialize(IsOverloadDeathSoundPlayed);
	stream.Serialize(OverloadDamageDelay);
	stream.Serialize(OverloadPipState);
}
