/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.

// The attack-move keys (Phobos): AttackMove.Aggressive, .UpdateTarget, .Follow and its two sub-keys, .IgnoreWeaponCheck and
// the AI and player attack-move targeting delays, which FootClass::Do_MISSION_ATTACK_MOVE calls, and the attack-move of an
// aircraft with ExtendedAircraftMissions.

#include "always.h"

#include "aircraft.h"
#include "airctype.h"
#include "foot.h"

#include "_rules.h"
#include "capture.h"
#include "ccrand.h"
#include "globals.h"
#include "house.h"
#include "phobosrules.h"
#include "rules.h"
#include "techtype.h"
#include "weapon.h"


/// <summary>
/// Whether this object is on an attack-move order: the order is its mission, queued or current, or the mission an
/// override suspended, as an aircraft's attack during its attack-move does.
/// </summary>
bool TechnoClass::Is_Attack_Moving(void) const
{
	MissionType const mission = MissionQueue != MISSION_NONE ? MissionQueue : CurrentMission;
	return(mission == MISSION_ATTACK_MOVE || SuspendedMission == MISSION_ATTACK_MOVE);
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


/// <summary>
/// Whether this object is unarmed and on an attack-move only because AttackMove.IgnoreWeaponCheck let it take the order.
/// Such an object never scans for targets.
/// </summary>
bool FootClass::Is_Unarmed_Attack_Mover(void) const
{
	return(Rule->IsAttackMoveIgnoreWeaponCheck && !Is_Weapon_Equipped());
}


/// <summary>
/// Whether the attack-move may scan for a target now. With an attack-move targeting delay set, a scan waits for the
/// targeting timer and restarts it at the delay plus 0 to 2 frames; without one, every pass of the mission scans.
/// </summary>
bool FootClass::Attack_Move_Scan_Due(void)
{
	int const delay = Attack_Move_Targeting_Delay();
	if (delay < 0) {
		return(true);
	}
	if (!Targeting_Timer_Finished()) {
		return(false);
	}
	TargetingTimer = delay + Random_Pick(0, 2);
	return(true);
}


/// <summary>
/// AttackMove.UpdateTarget (FootClass::UpdateAttackMove, 0x4DF3A0, with Phobos's hook there): an attack-mover that is firing
/// at an unarmed object other than its ordered target switches to a greater threat within range of another type. The
/// range scan waits for the targeting timer and restarts it at the attack-move targeting delay, or NormalTargetingDelay,
/// plus 0 to 2 frames.
/// </summary>
/// <param name="ordered">The object or cell the attack-move order named, or NULL for an attack-move to a place.</param>
/// <returns>The new target, or NULL to keep the current one.</returns>
AbstractClass * FootClass::Attack_Move_Better_Target(AbstractClass const * ordered)
{
	if (!PhobosRules::Set_Or(TClass->AttackMove.UpdateTarget, Rule->IsAttackMoveUpdateTarget) || TarCom == NULL || TarCom == ordered) {
		return(NULL);
	}
	TechnoClass const * current = TarCom->As_TechnoClass();
	if (current == NULL || current->Is_Weapon_Equipped() || !Targeting_Timer_Finished()) {
		return(NULL);
	}
	WeaponTypeClass const * primary = PrimaryWeapon;
	if (primary == NULL) {
		return(NULL);
	}

	int const delay = Attack_Move_Targeting_Delay();
	TargetingTimer = (delay >= 0 ? delay : Rule->NormalTargetingDelay) + Random_Pick(0, 2);
	AbstractClass * threat = Greatest_Threat(THREAT_RANGE, Get_Coord(), false);
	TechnoClass * next = threat != NULL ? threat->As_TechnoClass() : NULL;
	if (next == NULL || next->TClass == current->TClass) {
		return(NULL);
	}

	// A NeverUse secondary weapon with more range than the primary marks a melee unit, which keeps its target.
	WeaponTypeClass const * secondary = SecondaryWeapon;
	if (secondary != NULL && secondary->IsNeverUse && secondary->Range > primary->Range) {
		return(NULL);
	}
	return(next);
}


/// <summary>
/// Ends an attack-move order at once. With an ordered object or cell, an armed unit attacks it and an unarmed one moves to it;
/// otherwise the unit moves on to the destination as a plain move, or idles when it has none.
/// </summary>
/// <param name="destination">The place the order sends the unit to, or NULL.</param>
/// <param name="ordered">The object or cell the order named, or NULL.</param>
void FootClass::End_Attack_Move(AbstractClass * destination, AbstractClass * ordered)
{
	ArchiveTarget = NULL;
	if (ordered != NULL) {
		if (Is_Weapon_Equipped()) {
			Assign_Target(ordered);
			Assign_Mission(MISSION_ATTACK);
			Commence();
			return;
		}
		destination = ordered;
	}
	Assign_Target(NULL);
	if (destination == NULL) {
		Enter_Idle_Mode();
		return;
	}
	Assign_Destination(destination);
	Assign_Mission(MISSION_MOVE);
	Commence();
}


/// <summary>
/// AttackMove.Follow (FootClass::UpdateAttackMove, 0x4DF3A0, with Phobos's hook at 0x4DF3A6). A follower, or with
/// AttackMove.Follow.IfMindControlIsFull a mind controller with every slot used, leaves its attack-move order. It guards
/// the attack-moving unit of its owner within its area guard range that is closest to the order's destination or target,
/// as the Ctrl+Alt follow order does. A unit that is itself a follower, or that 6 or more followers took lately, is
/// passed over, and so is one in the air unless AttackMove.Follow.IncludeAir is set. With no such unit, the order ends
/// as End_Attack_Move describes.
/// </summary>
/// <param name="destination">The place the order sends the unit to, or NULL.</param>
/// <param name="ordered">The object or cell the order named, or NULL.</param>
/// <returns>True when the unit left its attack-move.</returns>
bool FootClass::Attack_Move_Follow(AbstractClass * destination, AbstractClass * ordered)
{
	AttackMoveRules const & rules = TClass->AttackMove;
	bool const is_full = rules.IsFollowIfMindControlIsFull && CaptureManager.has_value() && CaptureManager->Cannot_Control_Any_More();
	if (!rules.IsFollow && !is_full) {
		return(false);
	}

	AbstractClass const * goal = destination != NULL ? destination : (ordered != NULL ? ordered : this);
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

	if (leader == NULL) {
		End_Attack_Move(destination, ordered);
		return(true);
	}

	leader->AttackMoveFollowers += RTTI == RTTI_INFANTRY ? 1 : 3;
	Assign_Target(NULL);
	Assign_Destination(leader);
	ArchiveTarget = leader;
	Assign_Mission(MISSION_GUARD_AREA);
	Commence();
	return(true);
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


/// <summary>
/// The attack-move of an aircraft with ExtendedAircraftMissions (Phobos's hooks at 0x6FA68B, 0x4DF3BA, 0x4DF42A and
/// 0x418CD1). The aircraft flies to the place as on a move order and idles there. While it is in the air with ammunition,
/// each time its targeting timer runs out it scans for a target within range, attacks what it finds and keeps that target
/// until the attack ends; it then flies on to the place. An aircraft that rearms at a dock and is out of ammunition goes
/// to rearm. An attack-move that names an object is an attack on it.
/// </summary>
/// <returns>The delay in game frames before this mission should be processed again.</returns>
int AircraftClass::Do_MISSION_ATTACK_MOVE(void)
{
	if (NavCom == NULL && (ArchiveTarget != NULL || TarCom != NULL)) {
		AbstractClass * ordered = ArchiveTarget != NULL ? ArchiveTarget : TarCom;
		ArchiveTarget = NULL;
		Assign_Target(ordered);
		Assign_Mission(MISSION_ATTACK);
		Commence();
		return(1);
	}

	if (Ammo == 0 && Reloads_At_Dock()) {
		Enter_Idle_Mode();
		return(1);
	}

	// The attack suspends the attack-move, and Enter_Idle_Mode or the target's removal restores it with the destination.
	if (Ammo != 0 && In_Air() && Targeting_Timer_Finished() && Target_And_Estimate_Damage(PositionCoord, THREAT_RANGE)) {
		AbstractClass * target = TarCom;
		Assign_Target(NULL);
		Override_Mission(MISSION_ATTACK, target, NULL);
		Status = 0;
		return(1);
	}
	return(Do_MISSION_MOVE());
}
