/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.

// The attack-move as gamemd runs it, a mega mission over the Move and Attack missions (FootClass, 0x4DF0E0 to 0x4DF4B0), with the
// Phobos attack-move keys: AttackMove.Aggressive, .UpdateTarget, .Follow and its two sub-keys, .IgnoreWeaponCheck, the AI and
// player attack-move targeting delays, and the attack-move of an aircraft with ExtendedAircraftMissions.

#include "always.h"

#include "aircraft.h"
#include "airctype.h"
#include "foot.h"

#include "_rules.h"
#include "capture.h"
#include "globals.h"
#include "house.h"
#include "phobosrules.h"
#include "rules.h"
#include "techtype.h"
#include "weapon.h"


/// <summary>
/// Whether this object is on an attack-move order (FootClass::MegaMissionIsAttackMove, 0x4DF310). A structure never is.
/// </summary>
bool TechnoClass::Is_Attack_Moving(void) const
{
	return(Is_Foot() && static_cast<FootClass const *>(this)->MegaMission == MISSION_ATTACK_MOVE);
}


/// <summary>
/// Whether this object may pick an enemy structure that cannot fight back as its target now: it is attack-moving and its
/// AttackMove.Aggressive, or the [General] one, is set (TechnoClass::CanAutoTargetObject, 0x6F85AB).
/// </summary>
bool TechnoClass::Is_Attack_Move_Aggressive(void) const
{
	return(PhobosRules::Set_Or(TClass->AttackMove.Aggressive, Rule->IsAttackMoveAggressive) && Is_Attack_Moving());
}


/// <summary>
/// The frames between this object's target scans on an attack-move: the type's PlayerAttackMoveTargetingDelay for a human
/// owner and AIAttackMoveTargetingDelay for a computer one, or the [General] value of the same name.
/// </summary>
/// <returns>The delay, or -1 when neither the type nor [General] sets it.</returns>
int TechnoClass::Attack_Move_Targeting_Delay(void) const
{
	AttackMoveRules const & rules = TClass->AttackMove;
	if (House->Is_Human_Player()) {
		return(rules.PlayerTargetingDelay >= 0 ? rules.PlayerTargetingDelay : Rule->PlayerAttackMoveTargetingDelay);
	}
	return(rules.AITargetingDelay >= 0 ? rules.AITargetingDelay : Rule->AIAttackMoveTargetingDelay);
}


// Queues the mission and starts it at once when the object is ready to, as gamemd's MissionClass::QueueMission (0x5B35E0)
// does with its start flag set.
static void Start_Mission(FootClass * foot, MissionType mission)
{
	foot->Assign_Mission(mission);
	if (foot->Ready_To_Commence()) {
		foot->Commence();
	}
}


// Whether the object is an aircraft whose attack-move ExtendedAircraftMissions (Phobos) runs.
static bool Is_Extended_Aircraft(FootClass const * foot)
{
	return(foot->RTTI == RTTI_AIRCRAFT && static_cast<AircraftClass const *>(foot)->Class->Extended_Missions());
}


/// <summary>
/// Takes an order event's mission and returns the mission this object starts (FootClass::RespondMegaEventMission, 0x4DF0E0).
/// An attack-move becomes the mega mission, and the object starts a Move to the order's destination or, with only a target,
/// an Attack on it. An object that cannot attack-move gets a plain Attack or Move. Any other order ends an attack-move.
/// </summary>
MissionType FootClass::Respond_Mega_Mission(MissionType mission, AbstractClass * target, AbstractClass * destination)
{
	if (mission != MISSION_ATTACK_MOVE) {
		Clear_Mega_Mission();
		return(mission);
	}
	if (!Can_Attack_Move()) {
		return(target != NULL ? MISSION_ATTACK : MISSION_MOVE);
	}
	IsAttackMoveTargetTaken = false;
	MegaMission = MISSION_ATTACK_MOVE;
	if (destination != NULL) {
		Set_Ref(this, MegaDestination, destination);
		return(MISSION_MOVE);
	}
	if (target != NULL) {
		Set_Ref(this, MegaTarget, target);
		return(MISSION_ATTACK);
	}
	Clear_Mega_Mission();
	return(MISSION_ATTACK_MOVE);
}


bool FootClass::Has_Mega_Mission(void) const
{
	return(MegaMission != MISSION_NONE);
}


/// <summary>
/// Ends the attack-move order and forgets its target and destination (FootClass::ClearMegaMissionData, 0x4DF1A0). The
/// object's own mission, target and destination stay as they are.
/// </summary>
void FootClass::Clear_Mega_Mission(void)
{
	MegaMission = MISSION_NONE;
	Set_Ref(this, MegaDestination, (AbstractClass *)NULL);
	Set_Ref(this, MegaTarget, NULL);
	IsAttackMoveTargetTaken = false;
}


/// <summary>
/// Sends the object on with its attack-move: a Move to the order's destination, or an Attack on the order's target
/// (FootClass::ContinueMegaMission, 0x4DF320).
/// </summary>
/// <returns>True when the order goes on; false when it had neither, which ends it.</returns>
bool FootClass::Continue_Mega_Mission(void)
{
	IsAttackMoveTargetTaken = false;
	if (MegaDestination != NULL) {
		Start_Mission(this, MISSION_MOVE);
		Assign_Destination(MegaDestination);
		return(true);
	}
	if (MegaTarget != NULL) {
		Start_Mission(this, MISSION_ATTACK);
		Assign_Target(MegaTarget);
		return(true);
	}
	Clear_Mega_Mission();
	return(false);
}


/// <summary>
/// Called as the object goes idle (FootClass::RefreshMegaMission, 0x4DF4B0). An attack-mover that has finished with a threat it
/// took on the way, or that is on Guard, goes on with its order; one that has finished its Move or its Attack on the ordered
/// target ends the order.
/// </summary>
/// <returns>True when the order goes on, so the object is not idle.</returns>
bool FootClass::Refresh_Mega_Mission(void)
{
	if (MegaMission != MISSION_ATTACK_MOVE) {
		return(false);
	}
	if (!IsAttackMoveTargetTaken && Get_Mission() != MISSION_GUARD) {
		Clear_Mega_Mission();
		return(false);
	}
	IsAttackMoveTargetTaken = false;
	return(Continue_Mega_Mission());
}


/// <summary>
/// Whether the target is close enough for an attack-move to keep it: within reach of a NeverUse second weapon, which marks the
/// scan range of a melee unit, or else of the weapon this object would fire at it (TechnoClass::InAuxiliarySearchRange,
/// 0x6F78D0). A missing target never is.
/// </summary>
bool FootClass::In_Auxiliary_Search_Range(AbstractClass * target) const
{
	if (target == NULL) {
		return(false);
	}
	WeaponTypeClass const * secondary = Get_Class_Weapon_Data(1)->Weapon;
	if (secondary != NULL && secondary->IsNeverUse) {
		return(Is_Close_Enough(target, 1));
	}
	return(Is_Close_Enough_With_Selected_Weapon(target));
}


/// <summary>
/// The attack-move's target scan, which TechnoClass::AI runs each time the targeting timer has run out (FootClass::UpdateAttackMove,
/// 0x4DF3A0). A threat within range starts an Attack on it, kept while it stays in reach; idle mode then sends the object on with
/// its order. On an attack-move at a target the object attacks that target while it is in reach and turns on a threat in range
/// first otherwise. An aircraft with ExtendedAircraftMissions (Phobos) keeps any target it took, and one on an attack-move at a
/// target never scans.
/// </summary>
void FootClass::Update_Attack_Move(void)
{
	if (Attack_Move_Drops_Target()) {
		Set_Ref(this, TarCom, NULL);
		IsAttackMoveTargetTaken = false;
	}
	if (Attack_Move_Follow()) {
		return;
	}

	// gamemd writes TarCom here directly, without the side effects of Assign_Target.
	bool const holds = Is_Extended_Aircraft(this);
	if (MegaDestination == NULL) {
		if (holds || (MegaTarget != NULL && In_Auxiliary_Search_Range(MegaTarget))) {
			return;
		}
		if (IsAttackMoveTargetTaken && In_Auxiliary_Search_Range(TarCom)) {
			return;
		}
		Set_Ref(this, TarCom, NULL);
		if (!Target_And_Estimate_Damage(PositionCoord, THREAT_RANGE)) {
			Set_Ref(this, TarCom, MegaTarget);
			return;
		}
	} else {
		if (IsAttackMoveTargetTaken) {
			if (holds || In_Auxiliary_Search_Range(TarCom)) {
				return;
			}
			Set_Ref(this, TarCom, NULL);
		}
		if (!Target_And_Estimate_Damage(PositionCoord, THREAT_RANGE)) {
			return;
		}
	}
	Start_Mission(this, MISSION_ATTACK);
	IsAttackMoveTargetTaken = true;
}


/// <summary>
/// AttackMove.UpdateTarget (Phobos's hook at 0x4DF3A0): whether an attack-mover firing at an unarmed object other than its ordered
/// target drops it for the scan to pick again, because a greater threat of another type is within range.
/// </summary>
bool FootClass::Attack_Move_Drops_Target(void)
{
	if (!PhobosRules::Set_Or(TClass->AttackMove.UpdateTarget, Rule->IsAttackMoveUpdateTarget) || TarCom == NULL || TarCom == MegaTarget) {
		return(false);
	}
	TechnoClass const * current = TarCom->As_TechnoClass();
	if (current == NULL || current->Is_Weapon_Equipped() || !Targeting_Timer_Finished()) {
		return(false);
	}
	WeaponTypeClass const * primary = PrimaryWeapon;
	if (primary == NULL) {
		return(false);
	}
	AbstractClass * threat = Greatest_Threat(THREAT_RANGE, PositionCoord, false);
	TechnoClass const * next = threat != NULL ? threat->As_TechnoClass() : NULL;
	if (next == NULL || next->TClass == current->TClass) {
		return(false);
	}

	// A NeverUse secondary weapon with more range than the primary marks a melee unit, which keeps its target.
	WeaponTypeClass const * secondary = SecondaryWeapon;
	return(secondary == NULL || !secondary->IsNeverUse || secondary->Range <= primary->Range);
}


/// <summary>
/// AttackMove.Follow (Phobos's hook at 0x4DF3A6). A follower, or with AttackMove.Follow.IfMindControlIsFull a mind controller with
/// every slot used, leaves its attack-move order. It guards the attack-moving unit of its owner within its area guard range that
/// is closest to the order's destination or target, as the Ctrl+Alt follow order does. A unit that is itself a follower, or that 6
/// or more followers took lately, is passed over, and so is one in the air unless AttackMove.Follow.IncludeAir is set. With no
/// such unit, the object keeps its mission with the order's target or destination as its destination.
/// </summary>
/// <returns>True when the object left its attack-move.</returns>
bool FootClass::Attack_Move_Follow(void)
{
	AttackMoveRules const & rules = TClass->AttackMove;
	bool const is_full = rules.IsFollowIfMindControlIsFull && CaptureManager.has_value() && CaptureManager->Cannot_Control_Any_More();
	if (!rules.IsFollow && !is_full) {
		return(false);
	}

	AbstractClass const * goal = MegaDestination != NULL ? MegaDestination : (MegaTarget != NULL ? MegaTarget : this);
	Coord const goal_coord = goal->Center_Coord();
	Coord const here = Get_Coord();
	long long const range = Threat_Range(2);
	FootClass * leader = NULL;
	int leader_distance = 65536;

	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (techno == this || !techno->Is_Foot() || techno->House != House || !techno->IsActive || techno->IsInLimbo || !techno->Is_Attack_Moving()) {
			continue;
		}
		FootClass * foot = static_cast<FootClass *>(techno);

		// Phobos takes airborne units from the aircraft tracker, counting an aircraft at half its distance.
		long long distance = foot->Get_Coord().Distance_Squared(here);
		if (foot->In_Air()) {
			if (!rules.IsFollowIncludeAir) {
				continue;
			}
			if (foot->RTTI == RTTI_AIRCRAFT) {
				distance /= 4;
			}
		}
		if (distance > range * range || foot->AttackMoveFollowers >= 6 || foot->TClass->AttackMove.IsFollow) {
			continue;
		}

		int const to_goal = foot->Get_Coord().Gamemd_Distance_To(goal_coord);
		if (to_goal < leader_distance) {
			leader = foot;
			leader_distance = to_goal;
		}
	}

	if (leader != NULL) {
		leader->AttackMoveFollowers += RTTI == RTTI_INFANTRY ? 1 : 3;
		Assign_Destination(leader);
		ArchiveTarget = leader;
		Start_Mission(this, MISSION_GUARD_AREA);
	} else {
		Assign_Destination(MegaTarget != NULL ? MegaTarget : MegaDestination);
	}
	Clear_Mega_Mission();
	return(true);
}


/// <summary>
/// Whether an approach ends as soon as the target is in range: the type's ApproachTarget.StopWhenInRange, or the [General] one.
/// </summary>
bool FootClass::Approach_Stops_When_In_Range(void) const
{
	return(PhobosRules::Set_Or(TClass->AttackMove.ApproachStopWhenInRange, Rule->IsApproachTargetStopWhenInRange));
}


/// <summary>
/// The end of FootClass::Approach_Target for ApproachTarget.StopWhenInRange (Phobos's hook at 0x4D5A34): a moving object whose
/// target is already in range drops its destination and stops, where stock lets it finish the leg it is on.
/// </summary>
void FootClass::Approach_Target_Stop_When_In_Range(bool in_range)
{
	if (in_range && IsActive && !IsInLimbo && Approach_Stops_When_In_Range() && Locomotion->Is_Really_Moving_Now()) {
		Locomotion->Stop_Moving();
		Set_Ref(this, NavCom, NULL);
		Set_Ref(this, SuspendedNavCom, NULL);
	}
}


/// <summary>
/// A threat scan by an aircraft. One with ExtendedAircraftMissions that has ammunition and is neither in a team nor a loaner
/// also looks for the kinds of target its weapons can attack, so its scans on an attack-move, an area guard or a patrol find
/// ground targets (Phobos's AircraftClass::GreatestThreat, vtable 0x7E2668). Any other aircraft scans as the foot class does.
/// </summary>
AbstractClass * AircraftClass::Greatest_Threat(ThreatType threat, Coord const & coord, bool onlyenemy) const
{
	if (Class->Extended_Missions() && Team == NULL && Ammo != 0 && !IsALoaner) {
		if (PrimaryWeapon != NULL) {
			threat = ThreatType(threat | PrimaryWeapon->Allowed_Threats());
		}
		if (SecondaryWeapon != NULL) {
			threat = ThreatType(threat | SecondaryWeapon->Allowed_Threats());
		}
	}
	return(BASECLASS::Greatest_Threat(threat, coord, onlyenemy));
}
