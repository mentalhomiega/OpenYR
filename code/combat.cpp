/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2025 Electronic Arts Inc.
 * Copyright 2026 OpenTS contributors
 *
 * Contains material derived from Electronic Arts source code.
 * Modified by OpenTS contributors, 2026.
 * EA's GPLv3 Section 7 additional terms and supplemental warranty
 * disclaimers apply; see LICENSE.md.
 ******************************************************************************/

/* $Header: /CounterStrike/COMBAT.CPP 1     3/03/97 10:24a Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : COMBAT.CPP                                                   *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : September 19, 1994                                           *
 *                                                                                             *
 *                  Last Update : July 26, 1996 [JLB]                                          *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 *   Combat_Anim -- Determines explosion animation to play.                                    *
 *   Explosion_Damage -- Inflict an explosion damage affect.                                   *
 *   Modify_Damage -- Adjusts damage to reflect the nature of the target.                      *
 *   Wide_Area_Damage -- Apply wide area damage to the map.                                    *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "always.h"

#include "combat.h"

#include "_map.h"
#include "_rtti.h"
#include "_rules.h"
#include "_tactica.h"
#include "aircraft.h"
#include "alphashp.h"
#include "anim.h"
#include "autotest.h"
#include "building.h"
#include "builtype.h"
#include "ccrand.h"
#include "cell.h"
#include "cellspread.h"
#include "dbgprint.h"
#include "envswitch.h"
#include "globals.h"
#include "gmmath.h"
#include "goptions.h"
#include "incdec.h"
#include "infantry.h"
#include "ionblast.h"
#include "infatype.h"
#include "inline.h"
#include "isotype.h"
#include "logic.h"
#include "mouse.h"
#include "overtype.h"
#include "ovrlight.h"
#include "particle.h"
#include "partsys.h"
#include "psystype.h"
#include "rules.h"
#include "scenario.h"
#include "stimer.h"
#include "tactical.h"
#include "team.h"
#include "teamtype.h"
#include "tiberium.h"
#include "unit.h"
#include "unittype.h"
#include "vanim.h"
#include "vein.h"
#include "bullettype.h"
#include "warheadrules.h"
#include <map>
#include "warhead.h"
#include "warheadblast.h"
#include "warheadeffects.h"
#include "warheadhit.h"

#include "mph.hh"

#include <algorithm>
#include <bit>
#include <cstdint>
#include <vector>
#include <windef.h>


/***********************************************************************************************
 * Modify_Damage -- Adjusts damage to reflect the nature of the target.                        *
 *                                                                                             *
 *    This routine is the core of combat tactics. It implements the                            *
 *    affect various armor types have against various weapon types. By                         *
 *    careful exploitation of this table, tactical advantage can be                            *
 *    obtained.                                                                                *
 *                                                                                             *
 * INPUT:   damage   -- The damage points to process.                                          *
 *                                                                                             *
 *          warhead  -- The source of the damage points.                                       *
 *                                                                                             *
 *          armor    -- The type of armor defending against the damage.                        *
 *                                                                                             *
 *          distance -- The distance (in leptons) from the source of the damage.               *
 *                                                                                             *
 * OUTPUT:  Returns with the adjusted damage points to inflict upon the                        *
 *          target.                                                                            *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   04/16/1994 JLB : Created.                                                                 *
 *   04/17/1994 JLB : Always does a minimum of damage.                                         *
 *   01/01/1995 JLB : Takes into account distance from damage source.                          *
 *   04/11/1996 JLB : Changed damage fall-off formula for less damage fall-off.                *
 *=============================================================================================*/
int Modify_Damage(int damage, WarheadTypeClass const * warhead, ArmorType armor, int distance)
{
	/*
	**	If there is no raw damage value to start with, then
	**	there can be no modified damage either.
	*/
	if (!damage || Scen->Special.IsInert || warhead == NULL) return(0);

	/*
	**	Negative damage (i.e., heal) is always applied full strength, but only if the heal
	**	effect is close enough.
	*/
	// With ApplyModifiersOnNegativeDamage (Phobos) it is worked out as any other damage.
	bool const is_healing = damage < 0;
	if (is_healing && !warhead->Keys.IsHealingModified.value_or(Rule->WarheadDefault.General.IsHealingModified)) {
		if (distance < 0x008) return(damage);
		return(0);
	}

	/*
	**	Damage falls off in a straight line from the full amount at the point of impact to
	**	PercentAtMax of it at CellSpread cells, and only then meets the warhead's verses
	**	against the armor (MapClass::GetTotalDamage, 0x489180).
	*/
	float const full = (float)damage;
	// gamemd's fstp dword truncates the edge to single precision (0x489180, 0x4891C6-0x4891D4).
	float const edge = Truncate_To_Single((double)full * (double)warhead->PercentAtMax);
	int const spread = (int)(warhead->CellSpread * 256.0f);
	if (edge != full && spread != 0) {
		// Double precision matches gamemd's x87 steps; in float a distance-0 hit can lose a point.
		damage = (int)(((double)full - (double)edge) * (spread - distance) / spread + (double)edge);
	}
	if (!is_healing) {
		damage = std::max(damage, 0);
	}
	damage = (int)(damage * warhead->Versus(armor));

	damage = std::min(damage, Rule->MaxDamage);
	return(damage);
}


int Cell_Spread_Count(int radius)
{
	return(CellSpread::Count(radius));
}

Cell Cell_Spread_Offset(int index)
{
	return(Cell(CellSpread::Table[index].X, CellSpread::Table[index].Y));
}


/*
 * Concrete low bridge overlays from OVERLAY_CONCRETE_BRIDGE_FIRST through this id take the strength
 * roll (gamemd 0x48A214). The span end pieces after it do not, so this is not OVERLAY_CONCRETE_BRIDGE_LAST.
 */
constexpr int CONCRETE_LOW_BRIDGE_ROLL_LAST = 230;


static bool Bridge_Takes_Hit(WarheadTypeClass const * warhead, int strength)
{
	return(warhead->Is_Bridge_Absolute_Destroyer() || Random_Pick(1, Rule->BridgeStrength) < strength);
}


/*
 * Each bridge set holds its four middle pieces as consecutive tile ids from its BridgeMiddle value,
 * and the two sets are read from the INI separately.
 */
static bool Is_Bridge_Middle(IsometricTileType ittype)
{
	return((ittype >= IsometricTileTypeClass::BridgeMiddle1 && ittype <= IsometricTileTypeClass::BridgeMiddle1 + 3) ||
		(ittype >= IsometricTileTypeClass::BridgeMiddle2 && ittype <= IsometricTileTypeClass::BridgeMiddle2 + 3));
}


/*
 * Damages the bridge span at the cell when the blast reaches its deck height. The redraw area is
 * dirty_size pixels square, centered on the blast.
 */
static void Damage_Bridge_Span(Cell const & cell, CellClass * cellptr, Coord const & coord, WarheadTypeClass const * warhead, int strength, int dirty_size)
{
	if (!cellptr->IsUnderBridge || (coord.Z <= BRIDGE_LEPTON_HEIGHT + LEVEL_LEPTON_H * (cellptr->Height + 1) && coord.Z > BRIDGE_LEPTON_HEIGHT + LEVEL_LEPTON_H * (cellptr->Height - 2))) {
		if (warhead->IsWallDestroyer && Bridge_Takes_Hit(warhead, strength)) {
			bool bridge_damaged = false;
			int tries = 4;
			bool const absolute = warhead->Is_Bridge_Absolute_Destroyer();
			do {
				bridge_damaged = Map.Damage_Bridge(cell);
				tries--;
				if (bridge_damaged) {
					break;
				}
			} while (absolute && tries > 0);

			if (bridge_damaged) {
				TechnoClass::Remove_Target(cellptr);
			}
			Point2D point;
			TacticalMap->Coord_To_Pixel(coord, point);
			TacticalMap->Register_Dirty_Area(Rect(point.X - dirty_size / 2, point.Y - dirty_size / 2, dirty_size, dirty_size), false);
		}
	}
}


// One object in reach of a blast and its distance from ground zero.
struct BlastHit {
	ObjectClass * Object;
	int Distance;
	bool EffectsOnly = false;	// The firer, which takes the warhead's attached effect but no damage.
};


// Does the object hover below the height In_Air asks for? It is in no cell's occupier list then, and gamemd's blast finds every
// object its aircraft tracker holds, whatever its height (0x489280). No stock type has a JumpjetHeight this low.
static bool Hovers_Low(FootClass const * foot)
{
	return(foot->TClass->JumpjetHeight < 2 * LEVEL_LEPTON_H && !foot->In_Air() && foot->In_Which_Layer() != LAYER_GROUND);
}


// Adds the airborne objects in range of the blast to hits. A pinpoint blast on an Iron Curtained one sets curtain_hit.
static void Collect_Flying_Hits(Coord const & coord, Cell const & cell, WarheadTypeClass const * warhead, int range, bool pinpoint, std::vector<BlastHit> & hits, bool & curtain_hit)
{
	/*
	 * Objects flying over the blast. A pinpoint blast on an object under the Iron Curtain
	 * spends itself there and spares everything else.
	 */
	int height = coord.Z - Map.Get_Height_GL(cell);
	if (Rule->IsDamageAirConsiderBridges && Map[cell].IsUnderBridge && height >= BRIDGE_LEPTON_HEIGHT) {
		height -= BRIDGE_LEPTON_HEIGHT;
	}
	if (height > warhead->DamageAirThreshold) {
		DynamicVectorClass<FootClass *> flyers;
		for (int index = 0; index < Aircraft.Count(); index++) {
			flyers.Add(Aircraft[index]);
		}
		for (int index = 0; index < Infantry.Count(); index++) {
			if (Infantry[index]->Class->IsJumpJet) flyers.Add(Infantry[index]);
		}
		for (int index = 0; index < Units.Count(); index++) {
			if (Units[index]->Class->IsJellyfish || Units[index]->In_Air() || Hovers_Low(Units[index])) flyers.Add(Units[index]);
		}
		for (int index = 0; index < flyers.Count(); index++) {
			FootClass * flyer = flyers[index];
			if (flyer->IsActive && flyer->IsDown && flyer->Strength > 0 && (flyer->In_Air() || Hovers_Low(flyer)) && Warhead_Reaches_Height(warhead, flyer)) {
				int const distance = Blast_Distance(warhead, coord, flyer->PositionCoord);
				if (distance <= range) {
					if (pinpoint && distance < 85 && flyer->Is_Iron_Curtained() && !flyer->IsForceShielded) {
						curtain_hit = true;
					}
					hits.push_back({flyer, distance});
				}
			}
		}
	}
}


static bool Blast_Reduces_Ore(OverlayTypeClass const * optr, WarheadTypeClass const * warhead, bool dochainreaction)
{
	return(optr->IsChainReaction && (!optr->IsTiberium || warhead->IsTiberiumDestroyer) && dochainreaction);
}


// Ore and walls in the cell take their share of the blast.
static void Damage_Overlay_In_Reach(CellClass * cptr, int strength, WarheadTypeClass const * warhead, bool dochainreaction)
{
	if (cptr->Overlay != OVERLAY_NONE) {
		OverlayTypeClass const * optr = OverlayTypes[cptr->Overlay];
		if (Blast_Reduces_Ore(optr, warhead, dochainreaction)) {
			cptr->Reduce_Tiberium(strength / 10);
		}
		if (optr->IsWall) {
			if (warhead->IsWallAbsoluteDestroyer) {
				cptr->Reduce_Wall(-1);
			} else if (warhead->IsWallDestroyer || (warhead->IsWoodDestroyer && optr->Armor == ARMOR_WOOD)) {
				cptr->Reduce_Wall(strength);
			}
		}
		if (cptr->Overlay == OVERLAY_NONE) {
			TechnoClass::Remove_Target(cptr);
		}
	}
}


namespace
{

// The cells around a blast that have an occupier at the blast's level, or an overlay the blast can reduce or a
// veinhole monster, read row by row. A blast gives no cell either, so a cell without a mark has nothing for the
// blast when its turn comes. OPENYR_SPREAD_CHECK=1 walks every cell beyond the spread table and logs
// "CELL SPREAD CHECK DIFFERENCE" for an unmarked one that has something, or when the marked cells do not come
// in the order of that walk.
class BlastCellMarks
{
	public:
		BlastCellMarks(Cell const & centre, int radius, bool isbridge, WarheadTypeClass const * warhead, bool dochainreaction) :
			Centre(centre),
			Radius(radius),
			Size(2 * radius + 1),
			IsBridge(isbridge),
			Warhead(warhead),
			IsChainReaction(dochainreaction)
		{
			Bits.assign(((std::size_t)Size * Size + 63) / 64, 0);
			for (int y = std::max(centre.Y - radius, 0); y <= std::min(centre.Y + radius, MAP_CELL_H - 1); y++) {
				int radar_first;
				int radar_last;
				Map.Radar_Span(y, radar_first, radar_last);
				int const last = std::min({centre.X + radius, MAP_CELL_W - 1, radar_last});
				for (int x = std::max({centre.X - radius, 0, radar_first}); x <= last; x++) {
					if (Has_Something(Cell(x, y))) {
						std::size_t const bit = Bit_Of(x - centre.X, y - centre.Y);
						Bits[bit >> 6] |= std::uint64_t(1) << (bit & 63);
					}
				}
			}
		}

		// The offsets of the marked cells that CellSpread::Cells_Beyond_Table lists for the radius, in its order.
		// The list is kept between blasts and is good until the next call.
		std::vector<CellSpread::Extra> const & Marked_Beyond_Table(void) const
		{
			static std::vector<CellSpread::Extra> marked;
			marked.clear();
			for (std::size_t word = 0; word < Bits.size(); word++) {
				for (std::uint64_t left = Bits[word]; left != 0; left &= left - 1) {
					std::size_t const bit = word * 64 + std::countr_zero(left);
					int const x = (int)(bit % Size) - Radius;
					int const y = (int)(bit / Size) - Radius;
					if (CellSpread::Is_Beyond_Table(x, y, Radius)) {
						marked.push_back({x, y});
					}
				}
			}
			CellSpread::Sort_Nearest_First(marked);
			if (Is_Checked()) {
				Check_Against_Walk(marked);
			}
			return(marked);
		}

	private:
		std::size_t Bit_Of(int x, int y) const { return((std::size_t)(y + Radius) * Size + (x + Radius)); }

		static bool Is_Checked(void)
		{
			static bool const checked = Environment_Is_Set("OPENYR_SPREAD_CHECK");
			return(checked);
		}

		// Walks every cell beyond the spread table in its order, as a blast did before it took the marked cells alone.
		void Check_Against_Walk(std::vector<CellSpread::Extra> const & marked) const
		{
			std::size_t next = 0;
			bool same = true;
			for (CellSpread::Extra const & offset : CellSpread::Cells_Beyond_Table(Radius)) {
				std::size_t const bit = Bit_Of(offset.X, offset.Y);
				if ((Bits[bit >> 6] >> (bit & 63)) & 1) {
					same = same && next < marked.size() && marked[next].X == offset.X && marked[next].Y == offset.Y;
					next++;
				} else if (Map.In_Radar(Centre + Cell(offset.X, offset.Y)) && Has_Something(Centre + Cell(offset.X, offset.Y))) {
					DebugString("CELL SPREAD CHECK DIFFERENCE at %d,%d frame %d\n", Centre.X + offset.X, Centre.Y + offset.Y, Frame);
				}
			}
			if (!same || next != marked.size()) {
				DebugString("CELL SPREAD CHECK DIFFERENCE in the order of %d marked cells at %d,%d frame %d\n", (int)marked.size(), Centre.X, Centre.Y, Frame);
			}
		}

		bool Has_Something(Cell const & cell) const
		{
			CellClass const & cellref = Map[cell];
			if (cellref.Cell_Occupier(IsBridge) != NULL) {
				return(true);
			}
			if (cellref.Overlay == OVERLAY_NONE) {
				return(false);
			}
			OverlayTypeClass const * optr = OverlayTypes[cellref.Overlay];
			return(optr->IsWall || optr->IsVeinholeMonster || Blast_Reduces_Ore(optr, Warhead, IsChainReaction));
		}

		Cell Centre;
		int Radius;
		int Size;
		bool IsBridge;
		WarheadTypeClass const * Warhead;
		bool IsChainReaction;
		// Kept between blasts so that a blast allocates nothing; only the logic thread makes blasts.
		static std::vector<std::uint64_t> Bits;
};

std::vector<std::uint64_t> BlastCellMarks::Bits;

}


// Adds the occupiers and veinhole monsters of every cell in reach to hits. A pinpoint blast on an Iron Curtained one sets curtain_hit.
static void Collect_Cell_Hits(Coord const & coord, int strength, TechnoClass * source, WarheadTypeClass const * warhead, bool dochainreaction, HouseClass const * spare_infantry_of, Cell const & cell, bool pinpoint, bool isbridge, std::vector<BlastHit> & hits, bool & curtain_hit)
{
	int const radius = CellSpread::Radius_For(warhead->CellSpread);
	int const count = Cell_Spread_Count(radius);

	// The table ends at CELL_SPREAD_MAX cells, which is as far as Yuri's Revenge lets a blast reach. Ares has no
	// such limit, so a larger CellSpread goes on over the cells past the table, by the table's distance rule.
	// Of those cells only the ones that have something for the blast are visited, in the same order.
	int const beyond_radius = (int)(warhead->CellSpread + 0.99f);
	static std::vector<CellSpread::Extra> const none_beyond;
	std::vector<CellSpread::Extra> const & beyond = beyond_radius > CELL_SPREAD_MAX
		? BlastCellMarks(cell, beyond_radius, isbridge, warhead, dochainreaction).Marked_Beyond_Table() : none_beyond;

	for (int index = 0; index < count + (int)beyond.size(); index++) {
		Cell const offset = index < count ? Cell_Spread_Offset(index) : Cell(beyond[index - count].X, beyond[index - count].Y);
		Cell const where = cell + offset;
		if (!Map.In_Radar(where)) continue;
		CellClass * cptr = &Map[where];

		Damage_Overlay_In_Reach(cptr, strength, warhead, dochainreaction);

		/*
		 * A structure is measured from the cell it is found in, so a large one is struck once
		 * for each of its cells in reach. The firer is spared unless its type is DamageSelf or
		 * the blast is CrushWarhead's. Harvesters are spared in a scenario that protects them.
		 */
		for (ObjectClass * object = cptr->Cell_Occupier(isbridge); object != NULL; object = object->Next) {
			if (object == source && !source->TClass->IsDamageSelf && warhead != Rule->CrushWarhead && !Warhead_Hurts_Firer(warhead)) {
				// The firer is spared the damage but still gets an attached effect, such as a shadow ring that cloaks the firer, and an EMP (Ares).
				if (warhead->AttachEffect.Is_Defined() || warhead->EMPDuration != 0) {
					hits.push_back({object, (object->Target_Coord() - coord).Gamemd_Length(), true});
				}
				continue;
			}
			if (!object->IsActive) continue;
			if (!Warhead_Reaches_Height(warhead, object)) continue;
			if (object->RTTI == RTTI_UNIT && Scen->Special.IsHarvesterImmune && Rule->HarvesterUnit.Is_In_List((UnitTypeClass *)object->Class_Of())) continue;
			if (spare_infantry_of != NULL && object->RTTI == RTTI_INFANTRY && spare_infantry_of->Is_Ally(((InfantryClass *)object)->House)) continue;

			int distance;
			if (object->RTTI == RTTI_BUILDING) {
				Coord const cell_coord = cptr->Center_Coord();
				if (index != 0) {
					distance = Blast_Distance(warhead, coord, cell_coord);
				} else if (coord.Z - cell_coord.Z > 2 * LEVEL_LEPTON_H && !warhead->Keys.IsCylinder) {
					distance = (cell_coord - coord).Gamemd_Length() - 2 * LEVEL_LEPTON_H;
				} else {
					distance = 0;
				}
			} else {
				distance = Blast_Distance(warhead, coord, object->Target_Coord());
			}

			if (pinpoint && index == 0 && object->Is_Techno() && ((TechnoClass *)object)->Is_Iron_Curtained() && !((TechnoClass *)object)->IsForceShielded && distance < 85) {
				curtain_hit = true;
			}
			hits.push_back({object, distance});
		}

		if (cptr->Overlay != OVERLAY_NONE && OverlayTypes[cptr->Overlay]->IsVeinholeMonster) {
			VeinholeMonsterClass * veinhole = VeinholeMonsterClass::Get_Monster_At(where);
			if (veinhole != NULL) {
				hits.push_back({veinhole, (veinhole->Target_Coord() - coord).Gamemd_Length()});
			}
		}
	}
}


// Whether a blast still hurts the object when its turn comes.
static bool Is_Open_To_Blast(ObjectClass const * object, WarheadTypeClass const * warhead, bool curtain_hit)
{
	if (!object->IsActive) return(false);
	if (object->RTTI == RTTI_BUILDING && ((BuildingClass const *)object)->Class->IsInvisibleInGame) return(false);
	return(!curtain_hit || (object->Is_Techno() && ((TechnoClass const *)object)->Is_Iron_Curtained()));
}


// Damages each structure once, by the damage of all its cells in reach together (MergeBuildingDamage), and returns the other hits.
static std::vector<BlastHit> Deal_Merged_Building_Damage(std::vector<BlastHit> const & hits, int strength, TechnoClass * source, WarheadTypeClass const * warhead, HouseClass * sourcehouse, int range, bool curtain_hit)
{
	std::vector<BlastHit> others;
	std::vector<std::pair<BuildingClass *, double>> buildings;
	for (BlastHit const & hit : hits) {
		if (hit.EffectsOnly || hit.Object->RTTI != RTTI_BUILDING) {
			others.push_back(hit);
			continue;
		}
		if (hit.Distance > range) {
			continue;
		}
		BuildingClass * const building = (BuildingClass *)hit.Object;
		auto entry = std::find_if(buildings.begin(), buildings.end(), [building](auto const & known) {return(known.first == building);});
		if (entry == buildings.end()) {
			entry = buildings.insert(buildings.end(), {building, 0.0});
		}
		entry->second += WarheadRules::Share_At_Distance(warhead->PercentAtMax, hit.Distance, range);
	}
	for (auto const & [building, share] : buildings) {
		if (Is_Open_To_Blast(building, warhead, curtain_hit) && building->Strength > 0 && building->IsDown && !building->IsInLimbo) {
			int damage = WarheadRules::Scaled_Damage(strength, share);
			AUTOTEST_LOG("blast %s hits all of %s with %d\n", warhead->Name(), building->Class->Name(), damage);
			building->Take_Damage(damage, 0, warhead, source, false, false, sourcehouse);
		}
	}
	return(others);
}


// Hurts the objects that are digging below a blast of an AffectsUnderground warhead.
static void Damage_Underground(Coord const & coord, int strength, TechnoClass * source, WarheadTypeClass const * warhead, HouseClass * sourcehouse, int range)
{
	std::vector<FootClass *> diggers;
	for (int index = 0; index < DisplayClass::Layer[LAYER_UNDERGROUND].Count(); index++) {
		FootClass * const foot = DisplayClass::Layer[LAYER_UNDERGROUND][index]->As_FootClass();
		if (foot != NULL) {
			diggers.push_back(foot);
		}
	}
	for (FootClass * const foot : diggers) {
		if (!foot->IsActive || foot->IsInLimbo || foot->Strength <= 0 || foot->Is_Iron_Curtained()) {
			continue;
		}
		int const distance = Blast_Distance(warhead, coord, foot->Center_Coord());
		if (distance <= range) {
			int damage = strength;
			AUTOTEST_LOG("blast %s hits %s underground distance %d\n", warhead->Name(), foot->TClass->Name(), distance);
			foot->Take_Damage(damage, distance, warhead, source, false, false, sourcehouse);
		}
	}
}


// Damages every collected object that is still alive and in range. After a curtain_hit only Iron Curtained objects are damaged.
static void Deal_Blast_Damage(std::vector<BlastHit> const & hits, Coord const & coord, int strength, TechnoClass * source, WarheadTypeClass const * warhead, HouseClass * sourcehouse, int range, bool curtain_hit)
{
	/*
	 * Deal the damage. An aircraft in the air counts as half as far away.
	 */
	for (BlastHit const & hit : hits) {
		ObjectClass * object = hit.Object;
		object->IsToDamage = false;
		if (!Is_Open_To_Blast(object, warhead, curtain_hit)) continue;

		int distance = hit.Distance;
		if (object->RTTI == RTTI_AIRCRAFT && object->In_Air()) {
			distance /= 2;
		}
		if (hit.EffectsOnly) {
			if (object->Is_Techno() && distance <= range) {
				((TechnoClass *)object)->Attach_Warhead_Effects_To_Self(warhead);
			}
			// A shell that bursts at the muzzle is well above the firer, as that of Mental Omega's M.A.D.M.A.N. is, so its height does not count.
			Coord const target = object->Target_Coord();
			if (Gamemd_Length_2D(target.X - coord.X, target.Y - coord.Y) <= range) {
				((TechnoClass *)object)->Stun_Self(warhead);
			}
			continue;
		}
		if (object->Strength > 0 && object->IsDown && !object->IsInLimbo && distance <= range) {
			int damage = strength;
			if (warhead != Rule->IonStormWarhead || !object->Is_Foot() || ((FootClass *)object)->Team == NULL || !((FootClass *)object)->Team->Class->IsIonImmune) {
				AUTOTEST_LOG("blast %s at %d,%d,%d hits %s at %d,%d,%d in air %d distance %d range %d\n", warhead->Name(), coord.X, coord.Y, coord.Z, object->Class_Of()->Name(), object->Center_Coord().X, object->Center_Coord().Y, object->Center_Coord().Z, (int)object->In_Air(), distance, range);
				object->Take_Damage(damage, distance, warhead, source, false, false, sourcehouse);
			}
		}
	}
}


// Rocks the vehicles and infantry around ground zero when the warhead is a Rocker.
static void Rock_Blast_Cells(Coord const & coord, Cell const & cell, int strength, TechnoClass * source, WarheadTypeClass const * warhead, bool isbridge)
{
	double const rocking_force = Warhead_Rocking_Force(warhead, strength);
	if (warhead->IsRocker && rocking_force > 0.3) {
		for (int x = cell.X - 3; x <= cell.X + 3; x++) {
			for (int y = cell.Y - 3; y <= cell.Y + 3; y++) {
				ObjectClass * object = isbridge ? Map[Cell(x, y)].Cell_Occupier(true) : Map[Cell(x, y)].Cell_Occupier(false);

				while (object) {
					TechnoClass * techno = Dynamic_Cast<TechnoClass *>(object);
					if (techno != NULL) {
						if (Cell(x, y) == cell && source) {
							Coord tcoord = techno->PositionCoord;

							Coord scoord = source->PositionCoord;
							TPoint3D<float> rockdirf((float)(scoord.X - tcoord.X), (float)(scoord.Y - tcoord.Y), (float)(scoord.Z - tcoord.Z));
							rockdirf = rockdirf.Normalize() * 10;

							tcoord += Coord(rockdirf.X, rockdirf.Y, rockdirf.Z);
							techno->Rock(tcoord, rocking_force);
						} else if (warhead->CellSpread > 0.0f) {
							// A zero-spread warhead rocks only what stands on ground zero and has a firer (0x48A2A0).
							techno->Rock(coord, rocking_force);
						}
					}
					object = object->Next;
				}
			}
		}
	}
}


// Damages the bridge piece at the cell when the warhead destroys bridges.
static void Damage_Blast_Bridges(Coord const & coord, Cell const & cell, CellClass * cellptr, int strength, WarheadTypeClass const * warhead)
{
	/*
	**	If there is a bridge at this location, then it may be destroyed by the
	**	combat damage.
	*/
	if (Scen->Special.IsDestroyBridges && warhead->IsWallDestroyer) {

		IsometricTileType ittype1 = IsometricTileType(cellptr->ITType - IsometricTileTypeClass::BridgeSet + 1);
		CellClass * bridge_deck = cellptr->Get_Bridge_Deck_CellClass();

		if (bridge_deck && bridge_deck->Is_Overlay_Bridge() || Is_Bridge_Middle(ittype1)) {
			Damage_Bridge_Span(cell, cellptr, coord, warhead, strength, 256);
		}

		IsometricTileType ittype2 = IsometricTileType(cellptr->ITType - IsometricTileTypeClass::TrainBridgeSet + 1);

		if (bridge_deck && bridge_deck->Is_Overlay_Rail_Bridge() || Is_Bridge_Middle(ittype2)) {
			Damage_Bridge_Span(cell, cellptr, coord, warhead, strength, 192);
		}

		if (cellptr->Overlay >= OVERLAY_LOWBRIDGE_01 && cellptr->Overlay <= OVERLAY_LOWBRIDGE_26) {
			if (Bridge_Takes_Hit(warhead, strength)) {
				// gamemd's wood gate (0x48A214) calls MapClass::Damage_Bridge once per impact (0x48A25A).
				bool destroyed = Map.Damage_Bridge(cell);
				if (destroyed) {
					TechnoClass::Remove_Target(cellptr);
				}
			}
		}

		/*
		 * A concrete low bridge piece (overlays 205 to 230) takes the same strength roll, once, and
		 * then its state routine runs (gamemd 0x48A214, FUN_0057CCF0).
		 */
		if (cellptr->Overlay >= OVERLAY_CONCRETE_BRIDGE_FIRST && cellptr->Overlay <= CONCRETE_LOW_BRIDGE_ROLL_LAST) {
			if (Bridge_Takes_Hit(warhead, strength)) {
				bool const destroyed = Map.Damage_Concrete_Bridge(cell);
				if (destroyed) {
					TechnoClass::Remove_Target(cellptr);
				}
			}
		}
	}
}


// Detonates the explosive barrel at the cell, if there is one, and sets fire to explosive neighbours. A blast at or below a
// positive [General] OverlayExplodeThreshold leaves it be (Ares).
static void Explode_Barrel(Coord const & coord, CellClass * cellptr, int strength)
{
	if (Rule->OverlayExplodeThreshold > 0 && strength <= Rule->OverlayExplodeThreshold) {
		return;
	}
	if (cellptr->Overlay != OVERLAY_NONE && OverlayTypes[cellptr->Overlay]->IsExplosive) {
		cellptr->Register_For_Redraw();
		cellptr->Overlay = OVERLAY_NONE;
		cellptr->Recalc_Attributes();
		Map.Update_Cell_Zone(cellptr->CellID);
		Map.Update_Cell_Subzones(cellptr->CellID);
		TechnoClass::Remove_Target(cellptr);

		new AnimClass(Rule->BarrelExplode, coord);
		Explosion_Damage(coord, Rule->AmmoCrateDamage, NULL, Rule->C4Warhead, true);
		for (int i = 0; i < Rule->BarrelDebris.Count(); i++) {
			if (Percent_Chance(15)) {
				new VoxelAnimClass(Rule->BarrelDebris[i], coord);
				break;
			}
		}
		if (Percent_Chance(25)) {
			ParticleSystemClass * psys = new ParticleSystemClass(Rule->BarrelParticle, coord);
			psys->Spawn_Held_Particle(coord, coord);
		}

		static FacingType _part_facings[] = { FACING_N, FACING_E, FACING_S, FACING_W };

		for (int f = 0; f < ARRAY_SIZE(_part_facings); f++) {
			Coord adjacent = Adjacent_Coord_With_Height(coord, _part_facings[f]);
			if (Map[adjacent].Overlay != OVERLAY_NONE && OverlayTypes[Map[adjacent].Overlay]->IsExplosive) {
				Spawn_Named_Anim("FIRE3", adjacent, Random_Pick(1, 3) + 3);
			}
		}
	}
}


// Deforms the terrain, collapses cliffs, spawns the warhead's particle and cracks ice at the blast.
static void Apply_Blast_Terrain_Effects(Coord const & coord, CellClass * cellptr, int strength, WarheadTypeClass const * warhead, HouseClass * sourcehouse)
{
	if (strength > warhead->DeformThreshhold) {
		if (Percent_Chance((strength * 0.01) * warhead->Deform * 100.0) && !(Map[coord].IsUnderBridge && coord.Z >= BRIDGE_LEPTON_HEIGHT + Map.Get_Height_GL(coord))) {
			Map.Deform_Terrain(coord.As_Cell(), false);
		}
	}

	if (cellptr->Is_Tile_Destroyable_Cliff()) {
		if (Percent_Chance(Rule->CollapseChance)) {
			Map.Collapse_Cliff(cellptr);
		}
	}

	if (warhead->Particle) {
		// The light of the particle counts as a flash under AlphaImageIsLightFlash (Phobos).
		AlphaShapeClass::IsMakingFlash = warhead->Blast.IsParticleAlphaFlash.value_or(Rule->WarheadDefault.Visual.IsParticleAlphaFlash);
		// Only the global system holds the poison cloud. Any other gas-type system (a mod's light, rage or barrier effect)
		// gets a system of its own, which retires when its particles are gone, as it holds a different particle type.
		ParticleSystemClass * psys;
		if (GasSystem != NULL && warhead->Particle == GasSystem->Class) {
			psys = GasSystem;
		} else {
			psys = new ParticleSystemClass(warhead->Particle, coord);
			if (psys->Class->BehavesLike == PSYS_BEHAVIOR_GAS) {
				psys->Delete_Me();
			}
		}
		ParticleClass * particle = psys->Spawn_Held_Particle(coord, coord);
		if (particle != NULL) {
			particle->SourceHouse = sourcehouse;
		}
		AlphaShapeClass::IsMakingFlash = false;
	}

	if ((warhead->IsWallDestroyer || warhead->IsFire) && !(Map[coord].IsUnderBridge && coord.Z >= BRIDGE_LEPTON_HEIGHT + Map.Get_Height_GL(coord))) {
		Map.DirtyIceCells.Clear();
		if (Map.Crack_Ice(cellptr, NULL)) {
			Map.Recalc_Ice_Cells();
		}
	}
}


// CellSpread.MaxAffect keeps only the nearest hits an object would take from this blast (Ares).
static void Keep_Nearest_Hits(WarheadTypeClass const * warhead, std::vector<BlastHit> & hits)
{
	if (warhead->CellSpreadMaxAffect < 0 || hits.size() <= 1) {
		return;
	}

	std::map<ObjectClass *, std::vector<size_t>> by_object;
	for (size_t index = 0; index < hits.size(); index++) {
		by_object[hits[index].Object].push_back(index);
	}
	std::vector<bool> dropped(hits.size(), false);
	for (auto const & entry : by_object) {
		if (entry.second.size() > (size_t)warhead->CellSpreadMaxAffect) {
			std::vector<int> distances;
			for (size_t index : entry.second) {
				distances.push_back(hits[index].Distance);
			}
			std::vector<bool> const kept = WarheadRules::Hits_Kept(distances, warhead->CellSpreadMaxAffect);
			for (size_t slot = 0; slot < kept.size(); slot++) {
				dropped[entry.second[slot]] = !kept[slot];
			}
		}
	}
	std::vector<BlastHit> remaining;
	for (size_t index = 0; index < hits.size(); index++) {
		if (!dropped[index]) {
			remaining.push_back(hits[index]);
		}
	}
	hits.swap(remaining);
}


static BulletTypeClass const * ExplodingProjectile = NULL;
static HouseClass const * BlastAttackingHouse = NULL;


BulletTypeClass const * Exploding_Projectile(void)
{
	return(ExplodingProjectile);
}


HouseClass const * Blast_Attacking_House(void)
{
	return(BlastAttackingHouse);
}


/***********************************************************************************************
 * Explosion_Damage -- Inflict an explosion damage affect.                                     *
 *                                                                                             *
 *    Processes the collateral damage affects typically caused by an                           *
 *    explosion.                                                                               *
 *                                                                                             *
 * INPUT:   coord    -- The coordinate of ground zero.                                         *
 *                                                                                             *
 *          strength -- Raw damage points at ground zero.                                      *
 *                                                                                             *
 *          source   -- Source of the explosion (who is responsible).                          *
 *                                                                                             *
 *          warhead  -- The kind of explosion to process.                                      *
 *                                                                                             *
 *          sourcehouse -- The house that gets the credit for what the blast destroys when     *
 *                      no attacker does. It goes to every victim as the house argument of     *
 *                      Take_Damage (Explosion_Damage, 0x489280).                              *
 *                                                                                             *
 *          house_attacks -- The sourcehouse also counts as the attacker for AffectsAllies     *
 *                      and AffectsOwner, as for an owned animation's damage (Ares).           *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   This routine can consume some time and will affect the AI                       *
 *             of nearby enemy units (possibly).                                               *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/16/1991 JLB : Created.                                                                 *
 *   11/30/1991 JLB : Uses coordinate system.                                                  *
 *   12/27/1991 JLB : Radius of explosion damage effect.                                       *
 *   04/13/1994 JLB : Streamlined.                                                             *
 *   04/16/1994 JLB : Warhead damage type modifier.                                            *
 *   04/17/1994 JLB : Cleaned up.                                                              *
 *   06/20/1994 JLB : Uses object pointers to distribute damage.                               *
 *   06/20/1994 JLB : Source is a pointer.                                                     *
 *   06/18/1996 JLB : Strength could be negative for healing effects.                          *
 *=============================================================================================*/
bool Explosion_Damage(Coord const & coord, int strength, TechnoClass * source, WarheadTypeClass const * warhead, bool dochainreaction, HouseClass * sourcehouse, HouseClass const * spare_infantry_of, BulletTypeClass const * projectile, bool house_attacks)
{
	if (warhead != NULL && !Scen->Special.IsInert && Has_Burst_Effects(warhead)) {
		Apply_Burst_Effects({
			.Warhead = warhead,
			.Where = coord,
			.Firer = source,
			.House = sourcehouse == NULL && source != NULL ? source->House : sourcehouse,
			.Projectile = projectile,
		});
	}
	return(Blast_Damage(coord, strength, source, warhead, dochainreaction, sourcehouse, spare_infantry_of, projectile, house_attacks));
}


bool Blast_Damage(Coord const & coord, int strength, TechnoClass * source, WarheadTypeClass const * warhead, bool dochainreaction, HouseClass * sourcehouse, HouseClass const * spare_infantry_of, BulletTypeClass const * projectile, bool house_attacks)
{
	struct BlastScope {
		BulletTypeClass const * Saved;
		HouseClass const * SavedHouse;
		BlastScope(BulletTypeClass const * now, HouseClass const * house) : Saved(ExplodingProjectile), SavedHouse(BlastAttackingHouse) { ExplodingProjectile = now; BlastAttackingHouse = house; }
		~BlastScope() { ExplodingProjectile = Saved; BlastAttackingHouse = SavedHouse; }
	} const scope(projectile, house_attacks ? sourcehouse : NULL);

	if (Scen->Special.IsInert || warhead == NULL) return(false);

	// An IonCannon warhead (Ares) sets off a whole ion blast, whose shockwave takes the place of the ripple.
	if (warhead->IsIonCannon) {
		if (!IonBlastClass::Is_Dealing_Damage()) {
			new IonBlastClass(coord, false, warhead->HasIonRipple ? warhead->IonRipple : IonBlastClass::WAVE_FRAMES, warhead);
		}
	} else {
		IonBlastClass::Ripple(coord, warhead->IonRipple);
	}

	// A warhead whose effect needs no damage (an attached effect, an EMP.Duration, webs) reaches the objects in its spread
	// even with none to deal.
	if (!strength && !warhead->Reaches_At_Zero_Damage()) return(false);

	/*
	 * The blast reaches CellSpread cells. Every object in that reach is listed with its distance
	 * from the blast, and damaged once the list is complete (MapClass::DamageArea, 0x489280).
	 */
	int const range = (int)(warhead->CellSpread * CELL_LEPTON_W);
	bool const pinpoint = warhead->CellSpread <= 0.5f;
	bool curtain_hit = false;
	Cell const cell = coord.As_Cell();

	CellClass * cellptr = &Map[cell];

	std::vector<BlastHit> hits;

	Collect_Flying_Hits(coord, cell, warhead, range, pinpoint, hits, curtain_hit);

	bool isbridge = false;
	if (cellptr->IsUnderBridge && coord.Z > Map.Get_Height_GL(coord) + BRIDGE_LEPTON_HEIGHT / 2) {
		isbridge = true;
	}

	Collect_Cell_Hits(coord, strength, source, warhead, dochainreaction, spare_infantry_of, cell, pinpoint, isbridge, hits, curtain_hit);
	Keep_Nearest_Hits(warhead, hits);
	if (Is_Building_Damage_Merged(warhead)) {
		hits = Deal_Merged_Building_Damage(hits, strength, source, warhead, sourcehouse, range, curtain_hit);
	}
	Deal_Blast_Damage(hits, coord, strength, source, warhead, sourcehouse, range, curtain_hit);
	if (warhead->Keys.IsAffectsUnderground && !curtain_hit) {
		Damage_Underground(coord, strength, source, warhead, sourcehouse, range);
	}
	Rock_Blast_Cells(coord, cell, strength, source, warhead, isbridge);
	Damage_Blast_Bridges(coord, cell, cellptr, strength, warhead);
	Explode_Barrel(coord, cellptr, strength);
	Apply_Blast_Terrain_Effects(coord, cellptr, strength, warhead, sourcehouse);
	return(curtain_hit);
}


// Whether a burst there splashes: a Conventional warhead on open water, low over it and not under a bridge.
bool Is_Splash(WarheadTypeClass const * warhead, LandType land, Coord const & coord)
{
	return(land == LAND_WATER && warhead->IsConventional && !Map[coord].IsUnderBridge && coord.Z < Map.Get_Height_GL(coord) + 2 * LEVEL_LEPTON_H);
}


/***********************************************************************************************
 * Combat_Anim -- Determines explosion animation to play.                                      *
 *                                                                                             *
 *    This routine is called when a projectile impacts. This routine will determine what       *
 *    animation should be played.                                                              *
 *                                                                                             *
 * INPUT:   damage   -- The amount of damage this warhead possess (warhead size).              *
 *                                                                                             *
 *          warhead  -- The type of warhead.                                                   *
 *                                                                                             *
 *          land     -- The land type that this explosion is over. Sometimes, this makes       *
 *                      a difference (especially over water).                                  *
 *                                                                                             *
 * OUTPUT:  Returns with the animation to play. If no animation is to be played, then          *
 *          ANIM_NONE is returned.                                                             *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/19/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
AnimTypeClass const * Combat_Anim(int damage, WarheadTypeClass const * warhead, LandType land, Coord const & coord, bool critical)
{
	enum {
		DAMAGE_PER_SPLASH_ANIM = 35,
		DAMAGE_PER_EXPLOSION_ANIM = 25
	};

	/*
	**	For cases of no damage or invalid warhead, don't have any
	**	animation effect at all.
	*/
	if (warhead == NULL || (damage == 0 && !warhead->Blast.IsAnimWithoutDamage.value_or(Rule->WarheadDefault.General.IsAnimWithoutDamage))) {
		return(NULL);
	}

	if (Is_Splash(warhead, land, coord)) {
		TypeList<AnimTypeClass const *> const & splashes = Splash_List(warhead);
		if (splashes.Count() == 0) {
			return(NULL);
		}
		if (warhead->Blast.Splash.IsRandom) {
			return(splashes[Random_Pick(0, splashes.Count() - 1)]);
		}
		int val = std::max(0, std::min(damage, DAMAGE_PER_SPLASH_ANIM * splashes.Count() - 1));
		return(splashes[val / DAMAGE_PER_SPLASH_ANIM]);
	}

	if (warhead == Rule->LightningWarhead) {
		return(Rule->WeatherConBoltExplosion);
	}

	// A Phobos critical hit takes the animation from Crit.AnimList instead of AnimList.
	bool const crit_list = critical && warhead->Crit.Replaces_Blast_Anim();
	TypeList<AnimTypeClass const *> const & set = crit_list ? warhead->Crit.AnimList : warhead->ExplosionSet;
	if (set.Count()) {
		bool const random = warhead->Blast.Anims.IsRandom;
		if (warhead->Is_EM_Pulse() || (crit_list ? PhobosRules::Set_Or(warhead->Crit.AnimListPickRandom, random) : random)) {
			return(set[Random_Pick(0, set.Count() - 1)]);
		}
		int val = std::max(0, std::min(damage, DAMAGE_PER_EXPLOSION_ANIM * set.Count() - 1));
		return(set[val / DAMAGE_PER_EXPLOSION_ANIM]);
	}

	return(NULL);
}


/// <summary>
/// Creates the lighting flash of an explosion.
/// This routine is called alongside the explosion animation so that a bright warhead
/// briefly lights up the terrain around the blast.
/// </summary>
/// <param name="coord">The coordinate the blast is centered upon.</param>
/// <param name="damage">The strength of the blast, which governs the size of the flash.</param>
/// <param name="forced">Should the flash occur even if the warhead is not a bright one?</param>
/// <param name="disabled_channels">The SpotLightClass channel flags the flash leaves out.</param>
/// <remarks>A flash that leaves out no channel is not made at detail level 0 or while the frame count is
/// below the detail minimum. A flash that leaves out a channel is made whatever the detail level and frame count.</remarks>
void Combat_Lighting(Coord coord, int damage, WarheadTypeClass const * warhead, bool forced, int disabled_channels)
{
	if ((forced || warhead != NULL && warhead->IsBright) && Combat_Light_Shows(warhead, (disabled_channels & 0xf) != 0)) {
		if (warhead != NULL && warhead->Blast.IsLightBlack) {
			disabled_channels |= SpotLightClass::DISABLE_RED|SpotLightClass::DISABLE_GREEN|SpotLightClass::DISABLE_BLUE;
		}
		if (warhead != NULL && warhead->Blast.Changes_Light()) {
			AUTOTEST_LOG("combat light %s channels %d\n", warhead->Name(), disabled_channels);
		}
		int const size = WarheadRules::Combat_Light_Size(damage, warhead != NULL ? warhead->CombatLightSize : 0.0f);
		SpotLightClass * light = new SpotLightClass(coord, size);
		light->Set_Disabled_Channels(disabled_channels);
	}
}


/// <summary>
/// Damages one cell that a lightning bolt struck. The blast and its flash go off first; then debris is thrown
/// up if the cell's building, techno or height changed, or if the cell was empty ground of a debris land type.
/// </summary>
/// <param name="owner">The house credited with what the blast destroys, or NULL for none.</param>
/// <param name="debris_over_infantry">Whether debris is thrown when the cell held infantry.</param>
/// <param name="debris">The animations the debris is picked from, and how many pieces fly: a random number from least to most.</param>
void Strike_Cell_Damage(CellClass & cellptr, Coord const & coord, int damage, WarheadTypeClass const * warhead, HouseClass * owner, bool debris_over_infantry, TypeList<AnimTypeClass const *> const & debris_types, int least, int most)
{
	BuildingClass * building = cellptr.Cell_Building();
	TechnoClass * techno = cellptr.Cell_Techno();
	bool const infantry = techno != NULL && techno->RTTI == RTTI_INFANTRY;
	int const level = cellptr.Height;
	bool thrown = false;
	if (building == NULL && techno == NULL) {
		switch (cellptr.Land_Type()) {
			case LAND_ROAD:
			case LAND_ROCK:
			case LAND_WALL:
			case LAND_WEEDS:
				thrown = true;
				break;

			default:
				break;
		}
	}

	Combat_Lighting(coord, damage, warhead);
	Explosion_Damage(coord, damage, NULL, warhead, true, owner);

	if (building != cellptr.Cell_Building() || techno != cellptr.Cell_Techno() || cellptr.Height != level) {
		thrown = true;
	}
	if ((debris_over_infantry || !infantry) && thrown && debris_types.Count() > 0) {
		int const count = most > least ? Random_Pick(least, most) : std::max(least, 0);
		for (int piece = count; piece > 0; piece--) {
			new AnimClass(debris_types[Random_Pick(0, debris_types.Count() - 1)], coord);
		}
	}
}


/***********************************************************************************************
 * Wide_Area_Damage -- Apply wide area damage to the map.                                      *
 *                                                                                             *
 *    This routine will apply damage to a very wide area on the map. The damage will be        *
 *    spread out from the coordinate specified by the radius specified. The amount of damage   *
 *    will attenuate according to the distance from center.                                    *
 *                                                                                             *
 * INPUT:   coord    -- The coordinate that the explosion damage will center about.            *
 *                                                                                             *
 *          radius   -- The radius of the explosion.                                           *
 *                                                                                             *
 *          damage   -- The amount of damage to apply at the center location.                  *
 *                                                                                             *
 *          source   -- Pointer to the purpetrator of the damage (if any).                     *
 *                                                                                             *
 *          warhead  -- The type of warhead that is causing the damage.                        *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/26/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void Wide_Area_Damage(Coord const & coord, LEPTON radius, int rawdamage, TechnoClass * source, WarheadTypeClass const * warhead)
{
	if (warhead == NULL) return;

	int cell_radius = (radius + CELL_LEPTON_W-1) / CELL_LEPTON_W;
	Cell cell = coord.As_Cell();

	if (rawdamage > warhead->DeformThreshhold) {
		if (Percent_Chance((rawdamage * 0.01) * warhead->Deform * 100.0)) {
			Map.Deform_Terrain(coord.As_Cell(), false);
		}
	}

	for (int x = -cell_radius; x <= cell_radius; x++) {
		for (int y = -cell_radius; y <= cell_radius; y++) {
			int xpos = cell.X + x;
			int ypos = cell.Y + y;

			/*
			**	If the potential damage cell is outside of the map bounds,
			**	then don't process it. This unusual check method ensures that
			**	damage won't wrap from one side of the map to the other.
			*/
			if ((unsigned)xpos > MAP_CELL_W) {
				continue;
			}
			if ((unsigned)ypos > MAP_CELL_H) {
				continue;
			}
			Cell tcell = Cell(xpos, ypos);
			if (!Map.In_Radar(tcell)) continue;

			int dist_from_center = Gamemd_Distance(Coord(x+cell_radius, y+cell_radius), Coord(cell_radius, cell_radius));
			double damagemod = 1;
			if (dist_from_center > 0) {
				damagemod = 1.0 / ((double)cell_radius / dist_from_center);
			}
			Coord tcoord = tcell.As_Coord();
			tcoord.Z = Map.Get_Height_GL(tcoord.As_Cell());
			Explosion_Damage(tcoord, rawdamage * damagemod, source, warhead);
		}
	}
}


/// <summary>
/// Determines the pitch to launch a ballistic projectile at.
/// This is the routine the weapon code calls when it wants to lob something at a target.
/// It takes the solution from Calculate_Projectile_Angle and turns it into a pitch the launcher
/// can be aimed with, correcting the flat solution when it would send the shot skyward.
/// </summary>
/// <param name="high_arc">Should the shot be lobbed rather than fired flat?</param>
/// <param name="speed">The speed the projectile will be launched at.</param>
/// <param name="distance">The horizontal distance to the target.</param>
/// <param name="height">The height of the target relative to the launch point.</param>
/// <param name="gravity">The gravity that will act upon the projectile.</param>
/// <param name="pitch">Reference to the pitch to be filled in.</param>
/// <returns>bool; Was a firing solution found?</returns>
bool Calculate_Projectile_Pitch(bool high_arc, int speed, int distance, int height, double gravity, DirType & pitch)
{
	/*
	 * Try launching the projectile as requested.
	 */
	double angle;
	if (Calculate_Projectile_Angle(high_arc, speed, distance, height, gravity, angle)) {

		/*
		 * The high arc always goes upwards, so just return the angle.
		 */
		if (high_arc) {
			pitch = DirType(angle);
			return(true);
		}

		/*
		 * The low arc solution can also come back pointing upwards, which makes no sense for
		 * a flat shot. Solving again for a slightly greater distance reveals which way it
		 * points: a smaller angle means the solution is the wrong way round and is reversed.
		 */
		double test;
		Calculate_Projectile_Angle(false, speed, distance + 1, height, gravity, test);
		if (test < angle) {
			pitch = DirType(-angle);
		} else {
			pitch = DirType(angle);
		}
		return(true);
	}
	return(false);
}


/// <summary>
/// Determines the elevation angle for a ballistic shot.
/// This routine solves the projectile equation for the angle that will drop the shot onto
/// the target. A reachable target usually has two answers -- a flat fast one and a lobbed
/// one -- and the caller says which of them it wants.
/// </summary>
/// <param name="high_arc">Should the lobbed solution be returned rather than the flat one?</param>
/// <param name="speed">The speed the projectile will be launched at.</param>
/// <param name="distance">The horizontal distance to the target.</param>
/// <param name="height">The height of the target relative to the launch point.</param>
/// <param name="gravity">The gravity that will act upon the projectile.</param>
/// <param name="angle">Reference to the angle, in radians, to be filled in.</param>
/// <returns>bool; Was a firing solution found?</returns>
bool Calculate_Projectile_Angle(bool high_arc, int speed, int distance, int height, double gravity, double & angle)
{
	/*
	 * gamemd answers any target above the launch point with this fixed angle, whatever the
	 * speed, distance, or arc. The literal is the double gamemd stores (bits 0x3FE921D9F4D37C12),
	 * which is not pi / 4.
	 */
	if (height > 0) {
		angle = 0.7853822499999998;
		return(true);
	}

	if ((double)distance == 0.0) {
		distance = 0;
	}

	double dx = (double)distance;
	double dy = (double)height;
	double v = (double)speed;

	double dy2 = dy * dy;
	double vsq = v * v;
	double base = vsq - (dy * gravity);
	double g2 = gravity * gravity;
	double dx2 = dx * dx;

	/*
	 * Check if the equation has solutions.
	 */
	double value = (v * v * vsq)
				 - (2 * vsq * dy * gravity)
				 - (g2 * dx2);

	/*
	 * Ensure we're not trying to divide by zero.
	 */
	double denominator = ((dy2 / dx2) + 1.0) * 2;

	if (value < 0.0 || denominator == 0.0) {
		return(false); /// No valid trajectory
	}

	double numerator = !high_arc ? base + Gamemd_Sqrt(value)
								  : base - Gamemd_Sqrt(value);

	value = numerator / denominator;

	if (value >= 0.0) {
		/// Calculate the angle
		angle = Gamemd_Acos(Gamemd_Sqrt(value) / v);
		return(true);
	}
	return(false);
}


/// <summary>
/// Determines the launch speed needed to cover a range.
/// This routine is used by artillery style weapons to pick a muzzle velocity that will
/// carry the shot out as far as the target sits.
/// </summary>
/// <param name="range">The distance the projectile must cover.</param>
/// <param name="gravity">The gravity that will act upon the projectile.</param>
/// <returns>Returns with the speed to launch the projectile at.</returns>
MPHType Calculate_Projectile_Speed(int range, double gravity)
{
	return((MPHType)(int)Gamemd_Sqrt((double)range * gravity * 1.2));
}


/// <summary>
/// Can a ballistic projectile reach the target at all?
/// This routine is used before a lobbed weapon is allowed to fire so that the object does
/// not line up a shot that gravity will never let it complete.
/// </summary>
/// <param name="speed">The speed the projectile would be launched at.</param>
/// <param name="distance">The horizontal distance to the target.</param>
/// <param name="height">The height of the target relative to the launch point.</param>
/// <param name="gravity">The gravity that will act upon the projectile.</param>
/// <returns>bool; Does a firing solution exist?</returns>
bool Is_Projectile_Trajectory_Valid(int speed, int distance, int height, double gravity)
{
	double v = (double)speed;
	double dx = (double)distance;
	if (dx == 0.0) dx = 0.001; /// Avoid division by zero
	double dy = (double)height;

	double y2 = dy * dy;
	double vsq = v * v;
	double g2 = gravity * gravity;
	double x2 = dx * dx;

	/*
	 * Check if the equation has solutions.
	 */
	double discriminant = (v * v * vsq)
						- (2 * vsq * dy * gravity)
						- (g2 * x2);

	if (discriminant < 0.0) {
		return(false);
	}

	/*
	 * Ensure we're not trying to divide by zero.
	 */
	double denominator = 2 * ((y2 / x2) + 1.0);
	if (denominator == 0.0) {
		return(false); /// No valid trajectory
	}

	double base = vsq - (dy * gravity);

	if (((base + Gamemd_Sqrt(discriminant)) / denominator) >= 0.0 ||
		((base - Gamemd_Sqrt(discriminant)) / denominator) >= 0.0) {
		return(true); /// Valid trajectory exists
	}
	return(false); /// No valid trajectory
}


/// <summary>
/// Fetches the Z adjustment to display an explosion with.
/// Explosion animations are nudged toward the viewer so that the blast draws over the
/// object it is consuming instead of disappearing behind it.
/// </summary>
/// <returns>Returns with the Z adjustment to hand to the animation.</returns>
int Get_Explosion_Z(Coord coord)
{
	return(-15);
}


/// <summary>
/// Fetches the gravity that acts upon a floating projectile.
/// Bullets marked as floaters drift toward their target rather than plummeting, so the
/// firing and trajectory routines use this gentler pull in place of the rule gravity.
/// </summary>
/// <returns>Returns with the gravity to use for a floating projectile.</returns>
double Get_Floater_Gravity(void)
{
	return(Rule->Gravity * 0.5);
}
