/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "slaveman.h"

#include "_map.h"
#include "_rules.h"
#include "building.h"
#include "builtype.h"
#include "cell.h"
#include "dbgprint.h"
#include "economyrules.h"
#include "globals.h"
#include "house.h"
#include "houstype.h"
#include "infantry.h"
#include "infatype.h"
#include "inline.h"
#include "map.h"
#include "ramp.hh"
#include "rules.h"
#include "savestream.h"
#include "side.h"
#include "techno.h"
#include "unit.h"
#include "unittype.h"

#include <cstring>
#include <string>


namespace {

// Calls visit(x, y) for each offset on the square ring at the given distance, row by row.
template<typename Visit>
void For_Each_Ring_Offset(int ring, Visit visit)
{
	for (int y = -ring; y <= ring; y++) {
		for (int x = -ring; x <= ring; x++) {
			if (std::abs(x) != ring && std::abs(y) != ring) {
				continue;
			}
			visit(x, y);
		}
	}
}

// Shows what a returned slave paid as DisplayIncome text: over a deployed miner as that structure's income, and over a
// mobile one by the DisplayIncome of the structure it deploys into and the [AudioVisual] houses (Phobos).
void Show_Slave_Income(TechnoClass * miner, int amount)
{
	if (BuildingClass * const building = miner->As_BuildingClass()) {
		building->Note_Income(amount);
	} else if (miner->RTTI == RTTI_UNIT) {
		BuildingTypeClass const * const into = static_cast<UnitClass *>(miner)->Class->DeploysInto;
		if (into != NULL && into->DisplayIncome.Shown(Rule->DisplayIncome.Shown(false))) {
			Add_Flying_Money(amount, miner, miner->House, Rule->DisplayIncome.Allowed_Houses(PhobosRules::HOUSE_ALL), miner->Center_Coord());
		}
	}
}

}


bool SlaveManagerClass::NodeType::Is_Timer_Expired(void) const
{
	return(Timer.Is_Expired());
}


void SlaveManagerClass::NodeType::Start_Timer(int frames)
{
	Timer.Begin(frames);
}


void SlaveManagerClass::NodeType::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(Slave);
	stream.Serialize(Status);
	stream.Serialize(Timer.Start);
	stream.Serialize(Timer.Length);
}


/// <summary>
/// Creates a manager holding count slaves of the type, all docked and ready to go out.
/// </summary>
SlaveManagerClass::SlaveManagerClass(TechnoClass * owner, InfantryTypeClass * type, int count, int regenrate, int reloadrate) :
	Owner(owner),
	SlaveType(type),
	RegenRate(regenrate),
	ReloadRate(reloadrate)
{
	Nodes.resize(std::max(count, 0));
	for (NodeType & node : Nodes) {
		Set_Ref(Owner, node.Slave, Create_Slave());
		node.Status = node.Slave != NULL ? NODE_READY : NODE_DEAD;
		node.Start_Timer(0);
	}
	NextUpdateFrame = Frame + 10;
	MinerTimer = Frame;
}


InfantryClass * SlaveManagerClass::Create_Slave(void) const
{
	if (SlaveType == NULL || Owner == NULL) {
		return(NULL);
	}
	InfantryClass * slave = (InfantryClass *)SlaveType->Create_One_Of(Owner->House);
	if (slave != NULL) {
		Set_Ref(slave, slave->SlaveOwner, Owner);
	}
	return(slave);
}


/// <summary>
/// Hands the slaves to a new owner, as when the miner deploys or packs up (SlaveManagerClass::SetOwner, 0x6AF580).
/// </summary>
void SlaveManagerClass::Set_Owner(TechnoClass * owner)
{
	for (NodeType & node : Nodes) {
		Referrer_Moved(Owner, owner, node.Slave);
	}
	Owner = owner;
	for (NodeType & node : Nodes) {
		if (node.Slave != NULL) {
			Set_Ref(node.Slave, node.Slave->SlaveOwner, owner);
		}
	}
}


/// <summary>
/// The cell slaves report to: the middle of the right edge of a deployed miner, or the cell of
/// a mobile one.
/// </summary>
Cell SlaveManagerClass::Dock_Cell(void) const
{
	if (Owner->RTTI == RTTI_BUILDING) {
		BuildingClass const * building = (BuildingClass const *)Owner;
		return(building->PositionCell + Cell(building->Class->Width() - 1, building->Class->Height() / 2));
	}
	return(Owner->Get_Cell());
}


void SlaveManagerClass::Go_Idle(void)
{
	MinerStatus = MINER_IDLE;
	MinerTimer = Frame;
}


void SlaveManagerClass::Send_Home(NodeType & node) const
{
	node.Status = NODE_RETURNING;
	node.Start_Timer(0);
	node.Slave->Assign_Target(NULL);
	node.Slave->Assign_Destination(&Map[Dock_Cell()]);
	node.Slave->Assign_Mission(MISSION_MOVE);
}


/// <summary>
/// Turns the ore a returned slave carries into money for the owner, purifier bonus included
/// (InfantryClass::UnloadToMaster, 0x522D50).
/// </summary>
void SlaveManagerClass::Unload(NodeType & node)
{
	InfantryClass * slave = node.Slave;
	int total = 0;
	int const available_before = Owner->House->Available_Money();
	for (int slot = slave->Storage.First_Used_Slot(); slot != -1; slot = slave->Storage.First_Used_Slot()) {
		int const amount = slave->Storage.Decrease_Amount(slave->Storage.Get_Total_Amount(), slot);
		if (amount <= 0) {
			break;
		}
		Owner->House->Harvested(amount, (TiberiumType)slot);
		Owner->House->Purified(amount, (TiberiumType)slot);
		total += amount;
	}
	Show_Slave_Income(Owner, Owner->House->Available_Money() - available_before);
	if (total > 0) {
		DebugString("Slave: %s unloads %d ore at %s\n", slave->Class->Name(), total, Owner->TClass->Name());
	}
}


/// <summary>
/// Runs the slaves' cycle every ten frames (SlaveManagerClass::Update, 0x6AF5F0): while the miner
/// is deployed they go out to the richest ore within SlaveMinerSlaveScan cells, shovel it until
/// they are full, and carry it back; while it is mobile they come home and stay docked.
/// </summary>
void SlaveManagerClass::AI(void)
{
	if (Owner == NULL || Owner->IsInLimbo || Frame < NextUpdateFrame) {
		return;
	}
	NextUpdateFrame = Frame + 10;

	bool const working = Owner->RTTI == RTTI_BUILDING;

	for (NodeType & node : Nodes) {
		if (node.Slave == NULL && node.Status != NODE_DEAD) {
			node.Status = NODE_DEAD;
			node.Start_Timer(RegenRate);
		}

		switch (node.Status) {
			case NODE_READY:
				// A docked slave comes out only when the miner's state machine releases it (Release_Slaves).
				break;

			case NODE_SCANNING:
				Node_Scanning(node, working);
				break;

			case NODE_MOVING:
				Node_Moving(node, working);
				break;

			case NODE_HARVESTING:
				Node_Harvesting(node, working);
				break;

			case NODE_RETURNING:
				Node_Returning(node);
				break;

			case NODE_RELOADING:
				if (node.Is_Timer_Expired()) {
					node.Slave->Strength = node.Slave->Class->MaxStrength;
					node.Status = NODE_READY;
				}
				break;

			case NODE_DEAD:
				if (node.Is_Timer_Expired()) {
					Set_Ref(Owner, node.Slave, Create_Slave());
					if (node.Slave != NULL) {
						node.Status = NODE_READY;
					}
				}
				break;
		}
	}

	Miner_AI();
}


/// <summary>
/// Lets the docked slaves out, last node first, each onto a free infantry spot of the dock cell. A slave
/// that finds no spot stays docked until the next update (0x6B04C0). A released slave starts on a Move order, as in gamemd.
/// </summary>
void SlaveManagerClass::Release_Slaves(void)
{
	CellClass & dock = Map[Dock_Cell()];
	for (int index = (int)Nodes.size() - 1; index >= 0; index--) {
		NodeType & node = Nodes[index];
		if (node.Status != NODE_READY || node.Slave == NULL) {
			continue;
		}
		Coord const spot = dock.Closest_Free_Spot(dock.Center_Coord());
		if (spot == COORD_NONE || !node.Slave->Unlimbo(spot, DIR_E)) {
			continue;
		}
		node.Status = NODE_SCANNING;
		node.Slave->Assign_Mission(MISSION_MOVE);
	}
}


void SlaveManagerClass::Node_Scanning(NodeType & node, bool working)
{
	if (!working) {
		Send_Home(node);
		return;
	}
	InfantryClass * slave = node.Slave;
	Cell const ore = slave->Storage.Get_Total_Amount() >= slave->Class->Capacity ? CELL_NONE : slave->Search_For_Tiberium(EconomyRules::Harvester_Cells(slave->Class->HarvesterShortScan, Rule->SlaveMinerSlaveScan));
	if (ore == CELL_NONE) {
		Send_Home(node);
	} else {
		node.Status = NODE_MOVING;
		slave->Assign_Destination(&Map[ore]);
		slave->Assign_Mission(MISSION_MOVE);
	}
}


void SlaveManagerClass::Node_Moving(NodeType & node, bool working)
{
	InfantryClass * slave = node.Slave;
	if (!working) {
		Send_Home(node);
	} else if (Map[slave->Get_Cell()].Land_Type() == LAND_TIBERIUM) {
		// Ore underfoot starts the shoveling even while a move order is pending, as in SlaveManagerClass::Update.
		slave->Assign_Destination(NULL);
		node.Status = NODE_HARVESTING;
		// The first shovelful comes at once and each later one HarvestRate frames after (InfantryClass::Mission_Harvest).
		node.Start_Timer(0);
		slave->Assign_Mission(MISSION_GUARD);
	} else if (slave->NavCom == NULL) {
		node.Status = NODE_SCANNING;
	}
}


void SlaveManagerClass::Node_Harvesting(NodeType & node, bool working)
{
	InfantryClass * slave = node.Slave;
	if (!working) {
		Send_Home(node);
		return;
	}
	if (!node.Is_Timer_Expired()) {
		slave->Do_Action(DO_SHOVEL);
		return;
	}
	CellClass & cell = Map[slave->Get_Cell()];
	bool gathered = false;
	if (cell.Land_Type() == LAND_TIBERIUM && slave->Storage.Get_Total_Amount() < slave->Class->Capacity) {
		TiberiumType const tib = cell.Tiberium_Type_Here();
		if (cell.Reduce_Tiberium(1) > 0) {
			slave->Storage.Increase_Amount(1, tib);
			gathered = true;
		}
	}
	if (slave->Storage.Get_Total_Amount() >= slave->Class->Capacity) {
		Send_Home(node);
	} else if (!gathered) {
		// A slave whose cell runs dry looks for more ore before it goes home.
		node.Status = NODE_SCANNING;
	} else {
		node.Start_Timer(slave->Class->HarvestRate);
	}
}


void SlaveManagerClass::Node_Returning(NodeType & node)
{
	InfantryClass * slave = node.Slave;
	Cell const dock = Dock_Cell();
	// A slave unloads only once it stands on the dock cell with no destination left.
	if (slave->Get_Cell() == dock && slave->NavCom == NULL) {
		Unload(node);
		// Limbo detaches the slave from this manager as if it had died, so keep it.
		slave->Limbo();
		Set_Ref(Owner, node.Slave, slave);
		node.Status = NODE_RELOADING;
		node.Start_Timer(ReloadRate);
		return;
	}

	// A slave heading for a spot that is no longer by its miner is sent to the miner again (SlaveManagerClass::Update, 0x6AF6C0).
	bool strayed = false;
	if (slave->NavCom != NULL) {
		Cell const there = slave->NavCom->Center_Coord().As_Cell();
		int const dx = there.X - dock.X;
		int const dy = there.Y - dock.Y;
		strayed = Rule->ApproachTargetResetMultiplier < Gamemd_Length_2D(dx, dy);
	}
	if (slave->NavCom == NULL || strayed) {
		slave->Assign_Destination(&Map[Dock_Cell()]);
		slave->Assign_Mission(MISSION_MOVE);
	}
}


/// <summary>
/// The richest ore cell within radius cells of the miner, searching outward ring by ring and
/// stopping at the first ring that has any (the first of equally rich cells in the scan's order); CELL_NONE when there is none.
/// </summary>
Cell SlaveManagerClass::Find_Ore(int radius) const
{
	Cell const center = Dock_Cell();
	if (Map[center].Land_Type() == LAND_TIBERIUM) {
		return(center);
	}
	Cell best = CELL_NONE;
	int bestvalue = -1;
	for (int ring = 1; ring < radius && best == CELL_NONE; ring++) {
		// The order TechnoClass::ScanForTiberium (0x70F8F0) visits a ring in decides which of equally rich cells wins.
		auto consider = [&](int x, int y) {
			Cell const cell = center + Cell(x, y);
			if (!Map.In_Radar(cell) || Map[cell].Land_Type() != LAND_TIBERIUM) {
				return;
			}
			int const value = Map[cell].Tiberium_Value();
			if (value > bestvalue) {
				bestvalue = value;
				best = cell;
			}
		};
		for (int x = -ring; x <= ring; x++) {
			consider(x, -ring);
			consider(x, ring);
			consider(-ring, x);
			consider(ring, x);
		}
	}
	return(best);
}


// A structure cannot stand on a slope or a bridge, so a deploy spot there is never usable.
static bool Foundation_Is_Flat(BuildingTypeClass const * type, Cell const & corner)
{
	Cell const * offset = type->Occupy_List(true);
	while (*offset != REFRESH_EOL) {
		Cell const cell = corner + *offset++;
		if (!Map.In_Radar(cell)) {
			return(false);
		}
		CellClass const & cellptr = Map[cell];
		if (cellptr.Ramp != RAMP_NONE || cellptr.Is_Bridge_Here() || cellptr.WasUnderBridge) {
			return(false);
		}
	}
	return(true);
}


/// <summary>
/// The cell the mobile miner stops on to deploy beside the ore: the structure's top-left cell is
/// the nearest place the miner can reach where its footprint fits, moved one cell east when the
/// foundation is wider than 2 and one cell south when it is taller than 2 (0x6B0300).
/// </summary>
Cell SlaveManagerClass::Deploy_Cell(Cell ore) const
{
	BuildingTypeClass const * type = NULL;
	if (Owner->RTTI == RTTI_BUILDING) {
		type = ((BuildingClass const *)Owner)->Class;
	} else if (Owner->RTTI == RTTI_UNIT) {
		type = ((UnitClass const *)Owner)->Class->DeploysInto;
	}
	if (type == NULL) {
		return(CELL_NONE);
	}
	Cell const from = Dock_Cell();
	int const zone = Map.Get_Cell_Zone(from, MZONE_NORMAL);
	Cell corner = Map.Nearby_Location(ore, SPEED_TRACK, zone, MZONE_NORMAL, false, Point2D(type->Width(), type->Height()), true);
	Cell const stand(type->Width() > 2 ? 1 : 0, type->Height() > 2 ? 1 : 0);
	if (corner == CELL_NONE) {
		return(corner);
	}
	if (type->Is_Mobile_Deployer()) {
		return(corner + stand);
	}

	// The nearest reachable corner may lie on a slope; look outward from the ore for the nearest flat one instead.
	if (!Foundation_Is_Flat(type, corner)) {
		Cell best = CELL_NONE;
		int bestdistance = INT_MAX;
		for (int ring = 0; ring < 16 && best == CELL_NONE; ring++) {
			For_Each_Ring_Offset(ring, [&](int x, int y) {
				Cell const candidate = ore + Cell(x, y);
				if (!Map.In_Radar(candidate) || !Map.In_Radar(candidate + stand) || x * x + y * y >= bestdistance) {
					return;
				}
				if (Foundation_Is_Flat(type, candidate)
					&& Map.Is_Clear_To_Move(candidate, type->Width(), type->Height(), SPEED_TRACK, zone, MZONE_NORMAL, -1, false, true)
					&& Map.Is_Clear_To_Move(candidate + stand, 1, 1, SPEED_TRACK, zone, MZONE_NORMAL, -1, false, false)) {
					best = candidate;
					bestdistance = x * x + y * y;
				}
			});
		}
		if (best != CELL_NONE) {
			corner = best;
		}
	}
	return(corner + stand);
}


/// <summary>
/// Whether a mobile miner that has stood idle for SlaveMinerKickFrameDelay frames should go and
/// deploy on its own: a computer player's always, and a human player's when it stands on ore or
/// has ore within SlaveMinerShortScan (SlaveManagerClass::ShouldWakeUp, 0x6B1020).
/// </summary>
bool SlaveManagerClass::Should_Wake_Up(void) const
{
	if (Owner == NULL || Owner->RTTI != RTTI_UNIT || MinerStatus != MINER_IDLE) {
		return(false);
	}
	// Harvester.KickDelay (Ares): the vehicle type's own delay, where -1 leaves the miner to its player.
	UnitTypeClass const * type = static_cast<UnitClass const *>(Owner)->Class;
	if (!EconomyRules::Kick_Due(Frame - MinerTimer, Rule->SlaveMinerKickFrameDelay, type->HasHarvesterKickDelay, type->HarvesterKickDelay)) {
		return(false);
	}
	if (!Owner->House->Is_Human_Player()) {
		return(true);
	}
	if (Map[Owner->Get_Cell()].Land_Type() == LAND_TIBERIUM) {
		return(true);
	}
	return(Find_Ore(EconomyRules::Harvester_Cells(Owner->TClass->HarvesterShortScan, Rule->SlaveMinerShortScan)) != CELL_NONE);
}


void SlaveManagerClass::Wake_Up(void)
{
	if (MinerStatus == MINER_IDLE) {
		MinerStatus = MINER_SEEKING;
	}
}


/// <summary>
/// Moves the miner itself (SlaveManagerClass::Update, 0x6AFD60): a woken mobile miner drives to
/// the ore within SlaveMinerLongScan and deploys beside it, and a deployed miner whose ore within
/// SlaveMinerShortScan has run out packs up when that brings it more than SlaveMinerScanCorrection closer to new ore.
/// </summary>
void SlaveManagerClass::Miner_AI(void)
{
	if (Owner == NULL) {
		return;
	}

	switch (MinerStatus) {
		case MINER_IDLE:
			if (Owner->RTTI == RTTI_BUILDING && Owner->Get_Mission() != MISSION_DECONSTRUCTION && Owner->Get_Mission() != MISSION_CONSTRUCTION) {
				MinerStatus = MINER_WORKING;
			}
			break;

		case MINER_SEEKING:
			Miner_Seeking();
			break;

		case MINER_MOVING:
		case MINER_WAITING:
			Miner_Moving();
			break;

		case MINER_DEPLOYING:
			Miner_Deploying();
			break;

		case MINER_WORKING:
			Miner_Working();
			break;

		case MINER_PACKING:
			if (Owner->RTTI == RTTI_UNIT) {
				MinerStatus = MINER_MOVING;
			}
			break;
	}
}


void SlaveManagerClass::Miner_Seeking(void)
{
	bool const mobile = Owner->RTTI == RTTI_UNIT;
	if (!mobile) {
		Go_Idle();
		return;
	}
	UnitClass * unit = (UnitClass *)Owner;
	if (unit->NavCom != NULL) {
		MinerStatus = MINER_MOVING;
		return;
	}
	Cell const ore = Find_Ore(EconomyRules::Harvester_Cells(Owner->TClass->HarvesterLongScan, Rule->SlaveMinerLongScan));
	Cell const spot = ore != CELL_NONE ? Deploy_Cell(ore) : CELL_NONE;
	if (spot == CELL_NONE) {
		Go_Idle();
		DebugString("Slave: %s (%s) finds no ore to deploy at\n", unit->Class->Name(), unit->House->Class->Name());
		return;
	}
	// The guard point left by an earlier stop would pull the miner back as soon as it arrives.
	unit->ArchiveTarget = NULL;
	unit->Assign_Destination(&Map[spot]);
	unit->Assign_Mission(MISSION_MOVE);
	MinerStatus = MINER_MOVING;
	DebugString("Slave: %s (%s) at %d,%d heads for %d,%d to deploy\n", unit->Class->Name(), unit->House->Class->Name(), unit->Get_Cell().X, unit->Get_Cell().Y, spot.X, spot.Y);
}


void SlaveManagerClass::Miner_Moving(void)
{
	bool const mobile = Owner->RTTI == RTTI_UNIT;
	if (!mobile) {
		Go_Idle();
		return;
	}
	UnitClass * unit = (UnitClass *)Owner;
	if (unit->NavCom != NULL || unit->Locomotion->Is_Moving()) {
		return;
	}
	if (MinerStatus == MINER_WAITING && Frame - MinerTimer < 30) {
		return;
	}
	BuildingTypeClass const * type = unit->Class->DeploysInto;
	unit->Mark(MARK_UP);
	unit->Locomotion->Mark_All_Occupation_Bits(MARK_UP);
	Cell const place = type->Vehicle_On_Corner() ? unit->Get_Cell() : Adjacent_Cell(unit->Get_Cell(), FACING_NW);
	bool const legal = type->Legal_Placement(place);
	// A computer player's miner clears friendly units off the foundation, as a failed deploy does in the original.
	if (!legal && !unit->House->Is_Human_Player()) {
		type->Flush_For_Placement(place, unit->House);
	}
	unit->Locomotion->Mark_All_Occupation_Bits(MARK_DOWN);
	unit->Mark(MARK_DOWN);
	bool const moving = MinerStatus == MINER_MOVING;
	if (legal) {
		// Deploys at once with no order, as gamemd's miner does (0x6AFD60, state 2): a queued order can be replaced by a team's Guard order before it starts.
		MinerStatus = MINER_DEPLOYING;
		// A deploy that completes at once moves this manager into the new structure, so nothing after this call may use it.
		if (unit->Try_To_Deploy()) {
			return;
		}
	}
	if (moving) {
		MinerStatus = MINER_WAITING;
		MinerTimer = Frame;
	} else {
		MinerStatus = MINER_SEEKING;
	}
}


void SlaveManagerClass::Miner_Deploying(void)
{
	bool const deployed = Owner->RTTI == RTTI_BUILDING;
	bool const mobile = Owner->RTTI == RTTI_UNIT;
	// The structure's build-up has to end first (0x6AFD60, state 4).
	if (deployed && ((BuildingClass const *)Owner)->BState != BSTATE_CONSTRUCTION) {
		MinerStatus = MINER_WORKING;
		DebugString("Slave: %s (%s) deploys at %d,%d\n", Owner->TClass->Name(), Owner->House->Class->Name(), Owner->Get_Cell().X, Owner->Get_Cell().Y);
	} else if (mobile && !((UnitClass *)Owner)->IsDeploying && Owner->Get_Mission() != MISSION_UNLOAD) {
		MinerStatus = MINER_WAITING;
		MinerTimer = Frame;
	}
}


void SlaveManagerClass::Miner_Working(void)
{
	bool const mobile = Owner->RTTI == RTTI_UNIT;
	if (mobile) {
		Go_Idle();
		return;
	}
	if (Find_Ore(EconomyRules::Harvester_Cells(Owner->TClass->HarvesterShortScan, Rule->SlaveMinerShortScan)) != CELL_NONE) {
		Release_Slaves();
		return;
	}
	Cell const ore = Find_Ore(EconomyRules::Harvester_Cells(Owner->TClass->HarvesterLongScan, Rule->SlaveMinerLongScan));
	Cell const spot = ore != CELL_NONE ? Deploy_Cell(ore) : CELL_NONE;
	Cell const here = Owner->Get_Cell();
	// Harvester.ScanCorrection (Ares): the structure type's own distance that is not worth the move.
	int const type_correction = Owner->RTTI == RTTI_BUILDING ? static_cast<BuildingClass const *>(Owner)->Class->HarvesterScanCorrection : -1;
	int const correction = EconomyRules::Harvester_Cells(type_correction, Rule->SlaveMinerScanCorrection);
	// The move has to bring the miner more than the correction closer to the ore (0x6B00EB-0x6B01BF).
	if (spot == CELL_NONE || correction + spot.Gamemd_Distance_To(ore) >= here.Gamemd_Distance_To(ore)) {
		Release_Slaves();
		return;
	}
	Owner->ArchiveTarget = &Map[spot];
	Owner->Assign_Mission(MISSION_DECONSTRUCTION);
	MinerStatus = MINER_PACKING;
	DebugString("Slave: %s (%s) packs up for ore at %d,%d\n", Owner->TClass->Name(), Owner->House->Class->Name(), spot.X, spot.Y);
}


/// <summary>
/// Carries out a harvest order (0x6B0DB0). A mobile miner drives to the place by the ordered cell where its structure
/// fits and deploys there; without such a place, or without a destination, it guards. A structure about to pack up has
/// its ArchiveTarget moved to that place, so the vehicle deploys there again.
/// </summary>
void SlaveManagerClass::Order_Harvest(void)
{
	FootClass * const foot = Owner->As_FootClass();
	if (foot != NULL && foot->NavCom != NULL) {
		Cell const spot = Deploy_Cell(foot->NavCom->Center_Coord().As_Cell());
		if (spot != CELL_NONE) {
			foot->Assign_Destination(&Map[spot]);
			foot->Assign_Mission(MISSION_MOVE);
			MinerStatus = MINER_MOVING;
			Guard_Slaves();
			DebugString("Slave: %s (%s) at %d,%d is sent to %d,%d to deploy\n", foot->TClass->Name(), foot->House->Class->Name(), foot->Get_Cell().X, foot->Get_Cell().Y, spot.X, spot.Y);
			return;
		}
	} else if (Owner->RTTI == RTTI_BUILDING && Owner->ArchiveTarget != NULL) {
		Cell const spot = Deploy_Cell(Owner->ArchiveTarget->Center_Coord().As_Cell());
		if (spot != CELL_NONE) {
			Owner->ArchiveTarget = &Map[spot];
			MinerStatus = MINER_PACKING;
			Guard_Slaves();
		}
		return;
	}
	Go_Idle();
	Owner->Assign_Mission(MISSION_GUARD);
}


/// <summary>
/// Drops what the miner set out to do by itself and sends each slave still in the field to guard where it stands
/// (SlaveManagerClass::AllGuard, 0x6B0C80).
/// </summary>
void SlaveManagerClass::All_Guard(void)
{
	Go_Idle();
	Guard_Slaves();
}


void SlaveManagerClass::Guard_Slaves(void)
{
	for (int index = (int)Nodes.size() - 1; index >= 0; index--) {
		NodeType & node = Nodes[index];
		if (node.Status != NODE_DEAD && node.Slave != NULL) {
			node.Slave->Assign_Destination(NULL);
			node.Slave->Assign_Target(NULL);
			node.Slave->Assign_Mission(MISSION_GUARD);
		}
	}
}


/// <summary>
/// Frees the slaves when their miner is destroyed or removed (SlaveManagerClass::Killed, 0x6B0AE0).
/// A slave docked in the miner dies, credited to the killer. With no killer and no Civilian-side
/// house, each slave in the field takes C4 damage. Otherwise a slave in the field goes to the
/// killer's house, or to the Civilian-side house without a killer; it then guards and cheers
/// (0x3D4, 0x3D0, 0x388). The free sound plays when a slave changed hands outside scenario start.
/// </summary>
void SlaveManagerClass::Free_All(TechnoClass * killer)
{
	HouseClass * house = killer != NULL ? killer->House : Civilian_House();
	bool freed = false;
	for (NodeType & node : Nodes) {
		InfantryClass * slave = node.Slave;
		Set_Ref(Owner, node.Slave, NULL);
		node.Status = NODE_DEAD;
		if (slave == NULL || !slave->IsActive) {
			continue;
		}
		Set_Ref(slave, slave->SlaveOwner, NULL);
		if (slave->IsInLimbo) {
			slave->Record_The_Kill(killer);
			slave->Delete_Me();
			continue;
		}
		SlaveFateType const fate = (SlaveFateType)slave->Class->Unit.Service.SlaveFate.Value;
		HouseClass * const heir = fate == SLAVES_STAY ? slave->House : fate == SLAVES_TO_NEUTRAL && Civilian_House() != NULL ? Civilian_House() : house;
		if (heir == NULL || fate == SLAVES_DIE) {
			int damage = slave->Strength;
			slave->Take_Damage(damage, 0, Rule->C4Warhead, NULL, fate == SLAVES_DIE);
			continue;
		}
		slave->Storage = StorageClass();
		slave->Assign_Destination(NULL);
		slave->Assign_Target(NULL);
		if (heir != slave->House) {
			slave->Set_Owning_House(heir, true);
		}
		slave->Assign_Mission(MISSION_GUARD);
		slave->Cheer(true);
		freed = true;
	}
	if (freed && ScenarioInit == 0 && Rule->SlavesFreeSound != VOC_NONE) {
		Sound_Effect(Rule->SlavesFreeSound, Owner->Center_Coord());
	}
	if (freed) {
		DebugString("Slave: %s's slaves are freed\n", Owner->TClass->Name());
	}
	Owner = NULL;
}


/// <summary>
/// Forgets a slave that is leaving the game; it is replaced after the regeneration delay.
/// </summary>
void SlaveManagerClass::Detach(AbstractClass const * target)
{
	for (NodeType & node : Nodes) {
		if (node.Slave != NULL && node.Slave == target) {
			Set_Ref(Owner, node.Slave, NULL);
			node.Status = NODE_DEAD;
			node.Start_Timer(RegenRate);
		}
	}
}


/// <summary>
/// Tells whether a slave of this manager may stand in a cell of its deployed miner's dock
/// (SlaveManagerClass 0x6B0880): the dock cell itself, or the cell above it while the miner
/// occupies that cell too. A miner on wheels has no such cells.
/// </summary>
bool SlaveManagerClass::Is_Dock_Cell_For(InfantryClass const * slave, CellClass const * cell) const
{
	Cell const dock = Dock_Cell();
	Cell above = CELL_NONE;
	if (Owner->RTTI == RTTI_BUILDING && Map[dock + Cell(0, -1)].Cell_Building() == Owner) {
		above = dock + Cell(0, -1);
	}

	if (cell != &Map[dock] && (above == CELL_NONE || cell != &Map[above])) {
		return(false);
	}

	for (NodeType const & node : Nodes) {
		if (node.Slave == slave) {
			return(true);
		}
	}
	return(false);
}


/// <summary>
/// Writes one AUTOTEST slaves line: the owner's object number, type and kind, the miner state and, for each node, its
/// status number and its slave's object number (0 for none). The gamemd comparison harness reads the same fields from
/// Yuri's Revenge, so keep their order and meaning.
/// </summary>
void SlaveManagerClass::Log_Sample(void) const
{
	if (Owner == NULL) {
		return;
	}
	std::string nodes;
	for (NodeType const & node : Nodes) {
		nodes += (nodes.empty() ? "" : ",") + std::to_string(node.Status) + ":" + std::to_string(node.Slave != NULL ? (int)node.Slave->ID : 0);
	}
	DebugString("AUTOTEST slaves frame %d owner %d type %s kind %s state %d nodes %s\n", Frame, (int)Owner->ID, Owner->TClass->Name(),
		Owner->RTTI == RTTI_BUILDING ? "building" : "unit", MinerStatus, nodes.c_str());
}


void SlaveManagerClass::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(Owner);
	stream.Serialize(SlaveType);
	stream.Serialize(Nodes);
	stream.Serialize(RegenRate);
	stream.Serialize(ReloadRate);
	stream.Serialize(NextUpdateFrame);
	stream.Serialize(MinerStatus);
	stream.Serialize(MinerTimer);
}
