/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "tracker.h"
#include "always.h"

#include "spawnman.h"

#include "_kamikaze.h"
#include "_map.h"
#include "_rules.h"
#include "aircraft.h"
#include "airctype.h"
#include "anim.h"
#include "animtype.h"
#include "autotest.h"
#include "cell.h"
#include "dbgprint.h"
#include "draw.hh"
#include "foot.h"
#include "globals.h"
#include "house.h"
#include "inline.h"
#include "map.h"
#include "phobosobject.h"
#include "phobosrules.h"
#include "phobostechno.h"
#include "rules.h"
#include "savestream.h"
#include "techno.h"
#include "techtype.h"
#include "weapon.h"

#include <cmath>


bool SpawnManagerClass::NodeType::Is_Timer_Expired(void) const
{
	return(Timer.Is_Expired());
}


void SpawnManagerClass::NodeType::Start_Timer(int frames)
{
	Timer.Begin(frames);
}


void SpawnManagerClass::NodeType::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(Unit);
	stream.Serialize(Status);
	stream.Serialize(Timer.Start);
	stream.Serialize(Timer.Length);
	stream.Serialize(IsMissile);
}


/// <summary>
/// Creates a manager holding count spawns of the type, all docked and ready to launch.
/// </summary>
SpawnManagerClass::SpawnManagerClass(TechnoClass * owner, AircraftTypeClass * type, int count, int regenrate, int reloadrate) :
	Owner(owner),
	SpawnType(type),
	RegenRate(regenrate),
	ReloadRate(reloadrate)
{
	Nodes.resize(std::max(count, 0));
	PhobosTechnoKeys const & keys = *Owner->TClass->TechnoKeys;
	int index = 0;
	for (NodeType & node : Nodes) {
		// InitialSpawnsNumber (Phobos) leaves the other places to be filled after the regeneration delay.
		if (keys.InitialSpawns && index >= *keys.InitialSpawns) {
			node.Start_Timer(RegenRate);
		} else {
			Set_Ref(Owner, node.Unit, Create_Spawn(node, index < keys.SpawnQueue.Count() ? keys.SpawnQueue[index] : SpawnType));
			node.Status = node.Unit != NULL ? NODE_IDLE : NODE_DEAD;
			node.Start_Timer(0);
		}
		index++;
	}
	NextUpdateFrame = Frame + 20;
}


AircraftTypeClass const * SpawnManagerClass::Next_Spawn_Type(void) const
{
	TypeList<AircraftTypeClass const *> queue = Owner->TClass->TechnoKeys->SpawnQueue;
	if (queue.Count() == 0) {
		return(SpawnType);
	}
	for (NodeType const & node : Nodes) {
		if (node.Unit != NULL) {
			queue.Delete(node.Unit->Class);
		}
	}
	return(queue.Count() > 0 ? queue[0] : SpawnType);
}


AircraftClass * SpawnManagerClass::Create_Spawn(NodeType & node, AircraftTypeClass const * type) const
{
	if (type == NULL || Owner == NULL) {
		return(NULL);
	}
	AircraftClass * unit = (AircraftClass *)type->Create_One_Of(Owner->House);
	if (unit == NULL) {
		return(NULL);
	}
	Set_Ref(unit, unit->SpawnOwner, Owner);
	node.IsMissile = Rule->Rocket_Of(SpawnType) != NULL;
	return(unit);
}


/// <summary>
/// Queues the target for the spawns; the AI pass makes it the current target. A NULL target
/// cancels a queued one (SpawnManagerClass::SetTarget, 0x6B7B90).
/// </summary>
void SpawnManagerClass::Set_Target(AbstractClass * target)
{
	if (target != Target) {
		Set_Ref(Owner, NewTarget, target);
	}
}


bool SpawnManagerClass::Is_Only_Reloading(void) const
{
	return(Status == STATUS_COOLDOWN && std::none_of(Nodes.begin(), Nodes.end(), [](NodeType const & node) {
		return(node.Status == NODE_TAKEOFF || node.Status == NODE_RETURNING);
	}));
}


/// <summary>
/// Counts the spawns that have not been destroyed. A docked, launched or rearming spawn counts;
/// a lost one does not until it is replaced.
/// </summary>
int SpawnManagerClass::Alive_Count(void) const
{
	int count = 0;
	for (NodeType const & node : Nodes) {
		if (node.Status != NODE_DEAD) {
			count++;
		}
	}
	return(count);
}


int SpawnManagerClass::Regen_Time_Left(int place) const
{
	int shortest = -1;
	for (size_t index = 0; index < Nodes.size(); index++) {
		NodeType const & node = Nodes[index];
		int const left = std::max(node.Timer.Start + node.Timer.Length - Frame, 0);
		if ((int)index + 1 == place) {
			return(left);
		}
		if (node.Status == NODE_DEAD && (shortest < 0 || left < shortest)) {
			shortest = left;
		}
	}
	return(shortest);
}


int SpawnManagerClass::Docked_Count(void) const
{
	int count = 0;
	for (NodeType const & node : Nodes) {
		if (node.Status == NODE_IDLE || node.Status == NODE_RELOADING) {
			count++;
		}
	}
	return(count);
}


/// <summary>
/// Counts the missiles still leaving the owner: each one on its pad (NODE_TAKEOFF), and each one launched and out of limbo (NODE_PREPARING).
/// The owner's Drive move waits while this is nonzero when MissileLaunchHoldsMove is set (gamemd SpawnManagerClass::CountLaunchingSpawns, 0x6B7D80).
/// </summary>
int SpawnManagerClass::Launching_Count(void) const
{
	int count = 0;
	for (NodeType const & node : Nodes) {
		if (node.Status == NODE_TAKEOFF || (node.Status == NODE_PREPARING && node.Unit != NULL && !node.Unit->IsInLimbo && node.Unit->Class->IsMissileSpawn)) {
			count++;
		}
	}
	return(count);
}


/// <summary>
/// Forgets a target or a spawn that is leaving the game (SpawnManagerClass::UnlinkPointer, 0x6B7C60).
/// A lost spawn is replaced after the regeneration delay. Losing the target resets the spawns, so a
/// missile still on the pad goes to the kamikaze list.
/// A living aircraft that is only limboed, as one docking is, keeps its node.
/// </summary>
void SpawnManagerClass::Detach(AbstractClass const * target)
{
	// A scenario being cleared only drops the links; there is nothing left to send to the kamikaze list or to regenerate.
	if (ObjectTeardown::Is_Active()) {
		if (target == Target) {
			Set_Ref(Owner, Target, NULL);
		}
		if (target == NewTarget) {
			Set_Ref(Owner, NewTarget, NULL);
		}
		for (NodeType & node : Nodes) {
			if ((AbstractClass const *)node.Unit == target) {
				Set_Ref(Owner, node.Unit, NULL);
			}
		}
		return;
	}
	if (target == Target) {
		Set_Ref(Owner, Target, NULL);
		if (NewTarget == NULL) {
			Reset_Target();
		}
		return;
	}
	if (target == NewTarget) {
		Set_Ref(Owner, NewTarget, NULL);
		return;
	}

	for (int index = (int)Nodes.size() - 1; index >= 0; index--) {
		NodeType & node = Nodes[index];
		if (node.Unit == NULL || (AbstractClass const *)node.Unit != target) {
			continue;
		}
		if (node.Unit->Strength > 0 && !node.Unit->IsKamikaze && !node.IsMissile) {
			return;
		}
		Lose_Node(node);
		return;
	}

	if (target == (AbstractClass const *)Owner) {
		Kill_Nodes();
		Reset_Target();
	}
}


/// <summary>
/// Forgets a spawn that is deleted while it still has strength, which Detach keeps because a docking
/// spawn is limboed the same way. The spawn is replaced after the regeneration delay.
/// </summary>
void SpawnManagerClass::Spawn_Deleted(AircraftClass const * unit)
{
	for (NodeType & node : Nodes) {
		if (node.Unit == unit) {
			Lose_Node(node);
			return;
		}
	}
}


void SpawnManagerClass::Lose_Node(NodeType & node)
{
	Set_Ref(Owner, node.Unit, NULL);
	node.Status = NODE_DEAD;
	node.Start_Timer(RegenRate);
}


void SpawnManagerClass::Release_To_Kamikaze(AircraftClass * unit)
{
	Kamikaze.Add(unit, Target);
	Kamikaze.Restart_Timer(2);
}


/// <summary>
/// Stops the spawns' attack. A missile still on the pad is released to the kamikaze list, which
/// flies it at the target's cell, or at the cell in front of it when there is no target. The
/// spawner forgets its target and goes idle (SpawnManagerClass::ResetTarget, 0x6B7BB0).
/// </summary>
void SpawnManagerClass::Reset_Target(void)
{
	for (NodeType & node : Nodes) {
		if (node.Status != NODE_PREPARING || node.Unit == NULL || !node.Unit->Class->IsMissileSpawn) {
			continue;
		}
		Release_To_Kamikaze(node.Unit);
		Detach(node.Unit);
	}
	Status = STATUS_IDLE;
	Set_Ref(Owner, NewTarget, NULL);
	Set_Ref(Owner, Target, NULL);
}


void SpawnManagerClass::Send_Home(AircraftClass * unit) const
{
	unit->Assign_Target(NULL);
	unit->Assign_Destination(Owner);
	unit->Assign_Mission(MISSION_MOVE);
}


/// <summary>
/// Takes a docked spawn out of the owner at its firing point. A missile is given its target
/// at once and waits to take off; an aircraft hovers beside the owner until every spawn is out.
/// </summary>
void SpawnManagerClass::Launch(NodeType & node, int index)
{
	AircraftClass * unit = node.Unit;
	WeaponTypeClass const * first = Owner->Get_Primary_Weapon();

	// A missile spawn of a burst weapon sets the owner's burst index to the spawn's index parity, so the
	// mounting and the second spawn offset follow that barrel (SpawnManagerClass::Update, 0x6B7230).
	bool const sets_burst = node.IsMissile && first != NULL && first->Burst > 1;
	if (sets_burst) {
		Owner->BurstIndex = index & 1;
	}

	// Slot 0 is used when its weapon is a spawner weapon, and slot 1 otherwise. The second spawn offset
	// is added to that mounting only while the burst index is not zero.
	int const which = (first != NULL && first->IsSpawner) ? 0 : 1;
	TPoint3D<int> base(0, 0, 0);
	if (Owner->BurstIndex != 0) {
		base = Owner->TClass->SecondSpawnOffset;
	}
	Coord coord = Owner->Turret_Coord(which, base);
	coord.Z += 10;

	// The CMisl spawn launches 40 leptons back on each axis (SpawnManagerClass::Update, 0x84009C and 0x8400A0).
	if (SpawnType == Rule->CMisl.Type) {
		coord.X -= 40;
		coord.Y -= 40;
	}

	Coord const center = Owner->Center_Coord();
	AUTOTEST_LOG("spawnlaunch %s from %s index %d offset %d,%d,%d at %d,%d,%d from center %d,%d,%d\n", unit->Class->Name(), Owner->TClass->Name(), index,
		base.X, base.Y, base.Z, coord.X, coord.Y, coord.Z, coord.X - center.X, coord.Y - center.Y, coord.Z - center.Z);
	PhobosTechnoKeys const & keys = *Owner->TClass->TechnoKeys;
	bool const by_turret = Owner->Is_Turret_Equipped() && keys.SpawnerUsesTurretFacing.value_or(Rule->TechnoKeys->IsSpawnerUsingTurretFacing);
	bool const placed = unit->Unlimbo(coord, (by_turret ? Owner->SecondaryFacing : Owner->PrimaryFacing).Current().As_Dir256());
	if (sets_burst) {
		Owner->BurstIndex = 0;
	}
	if (!placed) {
		return;
	}
	unit->Mark(MARK_UP);
	unit->Set_Coord(coord);
	unit->Mark(MARK_DOWN);
	node.Status = NODE_PREPARING;

	// A CMisl spawn plays V3TAKOFF at its launch point, two frames after it appears (0x6B7552).
	if (SpawnType == Rule->CMisl.Type) {
		Spawn_Named_Anim("V3TAKOFF", coord, 2, -10);
	}

	if (node.IsMissile) {
		Take_New_Target();
		unit->Assign_Mission(MISSION_SLEEP);
		// MissileSpawnAttackCell (Phobos) sends the missile to the cell the target is in. A structure stays the target itself.
		bool const to_cell = Target->RTTI != RTTI_BUILDING && Rule->PhobosKeys.Is_Missile_Sent_To_Cell();
		Coord const target_coord = to_cell ? Map[Target->Center_Coord()].Center_Coord() : Aim_Coord(*Target);
		unit->Locomotion->Move_To(target_coord);
		if (to_cell) {
			AUTOTEST_LOG("missile sent to %d,%d,%d\n", target_coord.X, target_coord.Y, target_coord.Z);
		}
		DebugString("Spawn: %s launches %s at %d,%d\n", Owner->TClass->Name(), unit->Class->Name(), target_coord.As_Cell().X, target_coord.As_Cell().Y);
	} else if (keys.SpawnerAttacksAtOnce.value_or(Rule->TechnoKeys->IsSpawnerAttackingAtOnce)) {
		unit->Assign_Target(Target);
		unit->Assign_Mission(MISSION_ATTACK);
		DebugString("Spawn: %s launches %s facing %d at its target\n", Owner->TClass->Name(), unit->Class->Name(), (int)unit->PrimaryFacing.Current().As_Dir256());
	} else {
		unit->Assign_Destination(&Map[Adjacent_Cell(Owner->Get_Cell(), FACING_N)]);
		unit->Assign_Mission(MISSION_MOVE);
		DebugString("Spawn: %s launches %s\n", Owner->TClass->Name(), unit->Class->Name());
	}
}


/// <summary>
/// Makes the target the owner was given last the one the spawns attack.
/// </summary>
void SpawnManagerClass::Take_New_Target(void)
{
	if (NewTarget != NULL) {
		Set_Ref(Owner, Target, NewTarget);
		Set_Ref(Owner, NewTarget, NULL);
	}
}


/// <summary>
/// Runs the spawns' launch, attack, return, rearm and replacement cycle (SpawnManagerClass::Update,
/// 0x6B7230). It acts every ten frames.
/// </summary>
void SpawnManagerClass::AI(void)
{
	if (Owner == NULL) {
		return;
	}
	PhobosTechnoKeys const & keys = *Owner->TClass->TechnoKeys;
	if (keys.IsSpawnerRangeLimited && Target != NULL && Owner->Distance(Target) > Spawner_Range_Limit(*Owner)) {
		Reset_Target();
	}
	if (Frame < NextUpdateFrame) {
		return;
	}
	NextUpdateFrame = Frame + 10;
	if (keys.SpawnerDelay && Status == STATUS_LAUNCHING && Docked_Count() != 0) {
		NextUpdateFrame = Frame + std::min(*keys.SpawnerDelay, 10);
	}

	// gamemd's SpawnManagerClass::Update (0x6B7230) holds a missile while the owner's locomotor reports
	// motion (ILocomotion slots 0x10 and 0x80), and holds every spawn while a locomotor attack has the
	// owner (FootClass byte +0x6AD).
	bool const owner_moving = Owner->Is_Foot() && (((FootClass *)Owner)->Locomotion->Is_Moving() || ((FootClass *)Owner)->Locomotion->Is_Moving_Now());
	bool const owner_attacked = Owner->IsAttackedByLocomotor;

	if (PhobosRules::Set_Or(Owner->TClass->PromoteIncludeSpawns, Rule->IsPromoteIncludeSpawns)) {
		for (NodeType & node : Nodes) {
			if (node.Unit != NULL) {
				node.Unit->Veterancy.Raise_To(Owner->Veterancy);
			}
		}
	}

	for (int index = 0; index < (int)Nodes.size(); index++) {
		NodeType & node = Nodes[index];
		AircraftClass * unit = node.Unit;

		switch (node.Status) {
			case NODE_IDLE:
				if (Target == NULL || Frame < NextSpawnFrame || Status == STATUS_COOLDOWN || unit == NULL) {
					break;
				}
				if (owner_attacked || (node.IsMissile && owner_moving)) {
					break;
				}
				// gamemd reads MissileSpawn from the launching object's type (0x6B7392), not from the spawn's type.
				NextSpawnFrame = Frame + keys.SpawnerDelay.value_or(Owner->TClass->IsMissileSpawn ? 9 : 20);
				Launch(node, index);
				break;

			case NODE_TAKEOFF:
				if (node.Is_Timer_Expired() && unit != NULL) {
					Detach(unit);
				}
				break;

			case NODE_PREPARING:
				if (node.IsMissile) {
					break;
				}
				Take_New_Target();
				if (unit == NULL) {
					break;
				}
				if (Target == NULL) {
					Send_Home(unit);
					node.Status = NODE_RETURNING;
				} else if (keys.SpawnerAttacksAtOnce.value_or(Rule->TechnoKeys->IsSpawnerAttackingAtOnce)) {
					unit->Assign_Target(Target);
					unit->Assign_Mission(MISSION_ATTACK);
				} else {
					// The spawns gather in the cell south of their owner until the last one is out (0x6B7230, status 2).
					unit->Assign_Destination(&Map[Adjacent_Cell(Owner->Get_Cell(), FACING_S)]);
					unit->Assign_Mission(MISSION_MOVE);
				}
				break;

			case NODE_ATTACKING:
				Take_New_Target();
				if (unit == NULL) {
					break;
				}
				if (unit->Ammo <= 0 || Target == NULL) {
					Send_Home(unit);
					node.Status = NODE_RETURNING;
				} else if (unit->TarCom != Target) {
					unit->Assign_Target(Target);
					unit->Assign_Mission(MISSION_ATTACK);
				}
				break;

			case NODE_RETURNING: {
				Take_New_Target();
				if (unit == NULL) {
					break;
				}
				if (unit->Ammo > 0 && Target != NULL) {
					node.Status = NODE_ATTACKING;
					unit->Assign_Target(Target);
					unit->Assign_Mission(MISSION_ATTACK);
					break;
				}
				// An aircraft docks once it is in its owner's cell and has come down to within 20 leptons of the
				// owner's height (SpawnManagerClass::Update, 0x6B7230, status 4).
				if (Spawner_Recycles(*Owner, *unit)) {
					AUTOTEST_LOG("spawndock %s into %s at distance %d\n", unit->Class->Name(), Owner->TClass->Name(), Distance(unit->Get_Coord(), Owner->Get_Coord()));
					Play_Random_Anim(keys.SpawnerRecycleAnims, unit->Get_Coord(), unit->House);
					unit->Limbo();
					node.Status = NODE_RELOADING;
					node.Start_Timer(ReloadRate);
				} else {
					Send_Home(unit);
				}
				break;
			}

			case NODE_RELOADING:
				if (node.Is_Timer_Expired() && unit != NULL) {
					node.Status = NODE_IDLE;
					unit->Ammo = unit->Class->MaxAmmo;
					unit->Strength = unit->Class->MaxStrength;
				}
				break;

			case NODE_DEAD:
				if (node.Is_Timer_Expired()) {
					Set_Ref(Owner, node.Unit, Create_Spawn(node, Next_Spawn_Type()));
					if (node.Unit != NULL) {
						node.Status = NODE_IDLE;
					}
				}
				break;
		}
	}

	switch (Status) {
		case STATUS_IDLE:
			Take_New_Target();
			if (Target != NULL) {
				// The range is that of the weapon the owner selects for the target (IsCloseEnoughToAttack, 0x6F7780).
				if (!Owner->In_Range(Target, Owner->What_Weapon_Should_I_Use(Target))) {
					Reset_Target();
					break;
				}
				Status = STATUS_LAUNCHING;
			}
			break;

		case STATUS_LAUNCHING: {
			if (Target == NULL) {
				Reset_Target();
				break;
			}
			for (NodeType const & node : Nodes) {
				if (node.Status != NODE_PREPARING && node.Status != NODE_DEAD) {
					return;
				}
			}
			bool missile = false;
			for (NodeType & node : Nodes) {
				if (node.Status != NODE_PREPARING || node.Unit == NULL) {
					continue;
				}
				if (!node.Unit->Class->IsMissileSpawn) {
					node.Status = NODE_ATTACKING;
					node.Unit->Assign_Target(Target);
					node.Unit->Assign_Mission(MISSION_ATTACK);
					continue;
				}

				// A missile joins the kamikaze list aimed at the target, then a rocket takes off and any
				// other missile is released (SpawnManagerClass::Update, 0x6B7230).
				missile = true;
				Release_To_Kamikaze(node.Unit);
				if (node.IsMissile) {
					// gamemd takes the V3's takeoff times for the V3 and the Dreadnought missile's for every other rocket (0x6B7230).
					RulesClass::RocketTypeStruct const & rocket = SpawnType->IsMissileCustom ? SpawnType->MissileFlight : SpawnType == Rule->V3Rocket.Type ? Rule->V3Rocket : Rule->DMisl;
					node.Status = NODE_TAKEOFF;
					node.Start_Timer(rocket.TiltFrames + rocket.PauseFrames);
				} else {
					Detach(node.Unit);
				}
			}
			if (missile) {
				Reset_Target();
			}
			Status = STATUS_COOLDOWN;
			break;
		}

		case STATUS_COOLDOWN:
			for (NodeType const & node : Nodes) {
				if (node.Status == NODE_ATTACKING || node.Status == NODE_RETURNING) {
					return;
				}
			}
			Status = STATUS_IDLE;
			break;
	}
}


/// <summary>
/// Gives up the target and destroys the spawns that attack or fly home, for a structure with Powered.KillSpawns (Phobos)
/// that has no power.
/// </summary>
void SpawnManagerClass::Lose_Power(void)
{
	Reset_Target();
	for (int index = 0; index < (int)Nodes.size(); index++) {
		NodeType const & node = Nodes[index];
		if (node.Unit != NULL && (node.Status == NODE_ATTACKING || node.Status == NODE_RETURNING)) {
			node.Unit->Take_Damage(node.Unit->Strength, 0, Rule->C4Warhead, NULL, true, false);
		}
	}
}


/// <summary>
/// Disposes of the spawns when the owner is destroyed, removed or changes hands. A docked or
/// reloading spawn and a missile still taking off are removed. Any other spawn goes to the
/// kamikaze list: a missile flies on, and an aircraft in flight crashes. The replacement timer
/// is the regeneration delay when the owner is dead, and zero when it is alive (SpawnManagerClass::KillNodes,
/// 0x6B7100).
/// </summary>
void SpawnManagerClass::Kill_Nodes(void)
{
	int const delay = (Owner->Strength < 1 || !Owner->IsActive) ? RegenRate : 0;
	for (int index = (int)Nodes.size() - 1; index >= 0; index--) {
		NodeType & node = Nodes[index];
		AircraftClass * unit = node.Unit;
		int const status = node.Status;
		if (status == NODE_DEAD) {
			continue;
		}
		Set_Ref(Owner, node.Unit, NULL);
		node.Status = NODE_DEAD;
		node.Start_Timer(delay);
		if (unit == NULL || !unit->IsActive) {
			continue;
		}
		Set_Ref(unit, unit->SpawnOwner, NULL);

		if (status == NODE_IDLE || status == NODE_RELOADING || unit->IsInLimbo) {
			unit->Delete_Me();
		} else if (status == NODE_TAKEOFF) {
			Kamikaze.Detach(unit);
			unit->Delete_Me();
		} else {
			Kamikaze.Add(unit, Target);
		}
	}
}


void SpawnManagerClass::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(Owner);
	stream.Serialize(SpawnType);
	stream.Serialize(Nodes);
	stream.Serialize(RegenRate);
	stream.Serialize(ReloadRate);
	stream.Serialize(Target);
	stream.Serialize(NewTarget);
	stream.Serialize(Status);
	stream.Serialize(NextUpdateFrame);
	stream.Serialize(NextSpawnFrame);
}
