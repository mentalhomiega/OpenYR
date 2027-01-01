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

/* $Header: /CounterStrike/MAP.H 1     3/03/97 10:25a Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : MAP.H                                                        *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : April 29, 1994                                               *
 *                                                                                             *
 *                  Last Update : April 29, 1994   [JLB]                                       *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#pragma once

#include "coord.h"
#include "crate.h"
#include "gscreen.h"
#include "rect.h"
#include "vector.h"
#include "houseset.h"

#include "house.hh"
#include "isotype.hh"
#include "overlay.hh"
#include "mzone.hh"
#include "passblty.hh"
#include "speed.hh"
#include "zone.hh"

#include <algorithm>
#include <bit>
#include <optional>

class AbstractClass;
class ObjectClass;
class HouseClass;
class Straw;
class Pipe;
class CellClass;
class BuildingTypeClass;
class FootClass;
class SaveStreamClass;
struct ConcreteFamily;


// How a moving projectile or particle passed through a bridge deck during one step.
enum BridgeDeckCrossing {
	DECK_CROSSING_NONE,
	DECK_CROSSING_FELL_ONTO,	// dropped onto the deck from above
	DECK_CROSSING_ROSE_INTO		// rose into the deck from below
};


class MapClass: public GScreenClass
{
		typedef GScreenClass BASECLASS;

	public:

		MapClass(void);
		virtual ~MapClass(void) override;

		virtual void Serialize(SaveStreamClass & stream) override;

		/*
		 * Isometric playfield <-> cell coordinate conversions
		 */
		Point2D PlayRect_To_Cell_Point(Point2D const & point) const;
		Point2D LocalRect_To_Cell_Point(Point2D const & point) const;
		Point2D Cell_To_PlayRect_Point(Point2D const & point) const;
		Point2D Cell_To_LocalRect_Point(Point2D const & point) const;
		Cell PlayRect_To_Cell(Cell const & cell);
		Cell LocalRect_To_Cell(Cell const & cell);
		Cell Cell_To_PlayRect(Cell const & cell);
		Cell Cell_To_LocalRect(Cell const & cell);

		/*
		 * Cell access, validity and visibility
		 */
		CellClass & operator [] (Coord const & coord) const;
		CellClass & operator [] (Cell const & cell) const
		{
			int const cellnum = cell.X + cell.Y * MAP_CELL_H;
			if (cellnum >= 0 && cellnum < MAP_CELL_TOTAL && Array[cellnum] != NULL) {
				return(*Array[cellnum]);
			}
			return(Off_Map_Cell(cell));
		}
		CellClass & Off_Map_Cell(Cell const & cell) const;
		// Whether the subscript operators find a cell under the coordinate, and so leave the scratch cell alone.
		bool Holds_Cell(Coord const & coord) const
		{
			int const cellnum = coord.X / CELL_LEPTON_W + (coord.Y / CELL_LEPTON_H) * MAP_CELL_H;
			return(cellnum >= 0 && cellnum < MAP_CELL_TOTAL && cellnum < Array.Length() && Array[cellnum] != NULL);
		}
		int ID(CellClass * ptr) {return(Array.ID(ptr));};
		int ID(CellClass & ptr) {return(Array.ID(&ptr));};
		bool Is_Valid(Cell const & cell);
		int Cell_Slot(Cell const & cell) const;

		/*
		**	Initialization
		*/
		virtual void One_Time(void) override;     // Theater-specific inits
		virtual void Init_Clear(void) override;   // Clears all to known state
		virtual void Alloc_Cells(void);           // Allocates buffers
		virtual void Free_Cells(void);            // Frees buffers
		virtual void Init_Cells(void);            // Frees buffers

		/*--------------------------------------------------------
		**	Main functions that deal with groupings of cells within the map or deals with the cell
		**	as it relates to the map - not what the cell contains.
		*/
		void Fresh_Map(void);
		void Sight_From(Coord const & coord, int sightrange, HouseClass * house, bool incremental=false, bool=false, bool=false, bool=true);
		void Sight_From(Coord const & coord, int sightrange, HouseSet const & sharing, bool incremental, bool dont_map, bool unfog=false, bool byheight=true);
		static Cell Sight_Center_Cell(Coord const & coord);
		// Defined in sightcells.h.
		template<typename Fn>
		void For_Each_Sight_Cell(Coord const & from, int range, bool incremental, bool byheight, Fn && fn) const;
		bool In_Radar(Cell const & cell) const
		{
			int const x = cell.X;
			int const y = cell.Y;
			return(x + y > PlayRect.Width && x - y < PlayRect.Width && y - x < PlayRect.Width && x + y <= PlayRect.Width + 2 * PlayRect.Height);
		}
		// The first and last In_Radar cell of a row or column, by its other coordinate. In_Radar treats X and Y
		// alike, so line is the Y of a row or the X of a column. first is above last when the line has none.
		void Radar_Span(int line, int & first, int & last) const
		{
			first = std::max(PlayRect.Width - line, line - PlayRect.Width) + 1;
			last = std::min(PlayRect.Width + line - 1, PlayRect.Width + 2 * PlayRect.Height - line);
		}
		bool In_Radar(Coord const & coord) const;
		void Place_Down(Cell const & cell, ObjectClass * object);
		void Pick_Up(Cell const & cell, ObjectClass * object);
		int Overpass(void);
		ObjectClass * Close_Object(Coord const & coord) const;
		Cell Nearby_Location(Cell const & cell, SpeedType speed, int zone=-1, MZoneType check=MZONE_NORMAL, bool checkbridge=false, Point2D dimensions=Point2D(1,1), bool checkoverlay=false, bool checkheight=false, bool checkburrow=false, bool allowunderbridge=true, Cell const & nearto=Cell(0, 0)) const;
		bool Base_Region(Cell const & cell, HousesType & house, ZoneType & zone) const;
		int Cell_Region(Cell const & cell);
		int Cell_Threat(Cell const & cell, HouseClass const & house);
		Cell Pick_Random_Location(void) const;
		bool Place_Random_Crate(void);
		void Log_Crates(void) const;
		bool Place_Crate(Cell const & cell, int powerup);
		bool Remove_Crate(Cell const & cell);
		void Shroud_The_Map(HouseClass * house);
		void Reveal_The_Map(HouseClass * house, bool unfog = false);
		virtual void Detach(AbstractClass const * , bool all = true);

		/*
		 * Movement zones
		 */
		bool Is_Same_Cell_Zone(Cell const & from, Cell const & to, MZoneType mzone=MZONE_NORMAL, bool isbridge1=false, bool isbridge2=false, bool leavemap=false);
		int Get_Cell_Zone(Cell const & cell, MZoneType mzone=MZONE_NORMAL, bool bridge=false);
		int Get_Cell_Zone_ID(Cell const & cell);
		int Cell_Zone_Slot(Cell const & cell) const;
		int Get_Cell_Zone_Index(Cell const & cell);
		int Get_Cell_Subzone_Index(Cell const & cell);
		void Update_Cell_Zone(Cell const & cell);
		void Update_Cell_Zone_Constructively(Cell const & cell);
		int Zone_Reset(void);
		int Zone_Span(CellZoneStruct * data, int zone, int & skip);
		void Compute_Zone_Connections(void);
		int Zone_Connection_Index(Cell const & cell, int maxdist, int index = 0);
		bool Register_Subzone_Connections(Cell const & cell);
		bool Unregister_Subzone_Connections(Cell const & cell);

		/*
		 * Zone / subzone connection graph
		 */
		void Reset_All_Subzones(void);

		// The subzones and their links as they are, in one row of numbers. Patches of changed terrain number them in another order than
		// a rebuild does, and paths of equal cost go by that order.
		std::vector<int> Copy_Subzones(void) const;
		bool Put_Back_Subzones(std::vector<int> const & copy);
		void Reset_Subzone(int subzone);
		int Subzone_Span(CellSubzoneStruct * seed, int subzone_level, int subzone_id, Rect const & bounds, Cell const & cell);
		void Register_Subzone_Zone_Connections(int subzone);
		void Register_Zone_Connection_Entries(ZoneConnectionClass & connection, int index);
		void Register_Staged_Subzone_Connections(int subzone);
		Cell Get_Bridge_Zone_Connection_Cell(CellClass * cptr, bool isbridge);
		Cell Get_Zone_Connection_Destination(Cell const & cell, Cell const & reference);
		Cell Find_Bridge_Span_End_Cell(Cell const & cell, Cell const & reference);
		Cell Find_Bridge_End_Cell_For_Subzone(Cell const & cell, int subzone_level, int subzone_id);
		bool Build_Reachable_Subzones(CellClass * cptr, int subzone_level, DynamicVectorClass<int> & connections, FootClass const * foot);
		void Update_Cell_Subzones(Cell const & cell);
		void Register_Subzone_Connection(ZoneConnectionClass * connection);
		void Unregister_Subzone_Connection(ZoneConnectionClass * connection);

		/*
		 * Bridge damage, destruction and repair
		 */
		bool Damage_Bridge(Cell const & cell);
		bool Damage_Low_Bridge(Cell const & cell);
		bool Damage_Concrete_Bridge(Cell const & cell);
		void Repair_Train_Bridge(Cell const & cell);
		void Repair_Bridge(Cell const & cell);
		void Repair_Concrete_Bridge(Cell const & cell);
		bool Can_Repair_Bridge(Cell const & cell);
		void Destroy_Bridge_At(Cell const & cell);

	private:

		/*
		 * Bridge tile state helpers
		 */
		void Set_Bridge_End_State(Cell const & cell, bool damaged, bool recursive);
		void Set_Bridge_Middle_State(Cell const & cell, IsometricTileType new_tile, IsometricTileType match_tile, int cell_height, bool recursive);

		/*
		 * Train / high per-direction damage and destruction walkers
		 */
		void Internal_Damage_Bridge_EW_BottomRight(Cell const & cell, FacingType dir, IsometricTileType tileset);
		void Internal_Damage_Bridge_EW_TopLeft(Cell const & cell, FacingType dir, IsometricTileType tileset);
		void Internal_Destroy_Bridge_EW_BottomRight(Cell const & cell, FacingType dir, IsometricTileType tileset);
		void Internal_Destroy_Bridge_EW_TopLeft(Cell const & cell, FacingType dir, IsometricTileType tileset);
		void Internal_Damage_Bridge_NS_BottomLeft(Cell const & cell, FacingType dir, IsometricTileType tileset);
		void Internal_Damage_Bridge_NS_TopRight(Cell const & cell, FacingType dir, IsometricTileType tileset);
		void Internal_Destroy_Bridge_NS_BottomLeft(Cell const & cell, FacingType dir, IsometricTileType tileset);
		void Internal_Destroy_Bridge_NS_TopRight(Cell const & cell, FacingType dir, IsometricTileType tileset);

		/*
		 * Train and high bridge span damage and destruction
		 */
		bool Damage_Train_Bridge(Cell const & cell);
		bool Destroy_Train_Bridge_Span(Cell const & cell, FacingType dir, Rect * dirty);
		void Destroy_Train_Bridge_Connections(Cell const & cell);
		bool Damage_High_Bridge(Cell const & cell);
		bool Destroy_High_Bridge_Span(Cell const & cell, FacingType dir, Rect * dirty);
		bool Destroy_Bridge_Span(Cell const & cell, FacingType dir, Rect * dirty, IsometricTileType tileset);
		void Destroy_High_Bridge_Connections(Cell const & cell);
		void Spring_Bridge_Destruction_Triggers(Cell cell1, Cell cell2);

		/*
		 * gamemd's DestroyWoodBridgeAt and DestroyConcreteBridgeAt and the routines they call.
		 */
		void Destroy_Wood_Bridge_At(Cell const & cell);
		void Destroy_Concrete_Bridge_At(Cell const & cell);
		void Destroy_Concrete_Bridge_Neighbors(Cell const & cell);
		void Detonate_Concrete_Bridge_Run(Cell const & cell, FacingType axis);
		void Set_Concrete_Piece(Cell const & cell, int overlay);
		void Set_Concrete_Section(Cell const & cell, Cell const & across, int overlay);
		bool Damage_Concrete_Section(ConcreteFamily const & family, Cell const & cell);
		void Update_Concrete_Side(ConcreteFamily const & family, Cell const & cell);
		void Spring_Concrete_Bridge_Destroyed(ConcreteFamily const & family, Cell cell);
		void Repair_Concrete_Bridge_Span(Cell const & cell);
		void Repair_Concrete_Run(ConcreteFamily const & family, Cell const & cell);
		bool Concrete_Bridge_Repairable(Cell const & cell);
		void Destroy_Bridge_Span_Near(Cell const & cell);
		void Destroy_Wood_Bridge_Neighbors(Cell const & cell);
		void Detonate_Wood_Bridge_Run(Cell const & cell, FacingType axis);
		template<typename Is_Run_Cell, typename Damage_Cell>
		void Detonate_Bridge_Run(Cell const & cell, FacingType axis, Is_Run_Cell is_run_cell, int skip_overlay, Damage_Cell damage_cell);
		void Spawn_Bridge_Explosion(Cell const & cell);
		bool Damage_Bridge_At_Cell(Cell const & cell);
		bool Blow_Up_High_Bridge_Area(Cell const & cell);
		void Lower_Bridge_Deck(Cell const & cell, bool east_west);
		void Weaken_Deck_East(Cell const & cell);
		void Weaken_Deck_West(Cell const & cell);
		void Weaken_Deck_South(Cell const & cell);
		void Weaken_Deck_North(Cell const & cell);
		void Weaken_Deck_Step(Cell const & cell, FacingType dir, bool east_west, bool towards_far);
		void Collapse_Deck_Section(Cell const & cell, bool east_west);
		void Collapse_Deck_Step(Cell const & cell, FacingType dir, bool east_west, bool towards_far);

		/*
		 * Train and high bridge span repair walkers
		 */
		void Repair_High_Bridge_Span(CellClass * cptr, FacingType dir, Rect * dirty = NULL);
		void Repair_Train_Bridge_Span(CellClass * cptr, FacingType dir, Rect * dirty);
		bool Locate_Bridge_Repair_Origin(Cell const & cell, Cell & origin, bool & east_west);
		void Repair_Bridge_Span(CellClass * cptr, FacingType dir, Rect * dirty, IsometricTileType tileset, OverlayType overlay_ew, OverlayType overlay_ns);
		void Repair_All_High_Bridges(void);
		void Repair_High_Bridge_From_Cell(Cell const & cell);
		void Repair_Train_Bridge_From_Cell(Cell const & cell);
		void Repair_Bridge_From_Cell(Cell const & cell, IsometricTileType tileset, OverlayType overlay_ew, OverlayType overlay_ns);

		/*
		 * Low bridge piece damage and repair
		 */
		static int Get_Low_Bridge_EW_Neighbor_Mask(Cell const & cell);
		static int Get_Low_Bridge_NS_Neighbor_Mask(Cell const & cell);
		bool Damage_Low_Bridge_EW(Cell const & cell);
		bool Damage_Low_Bridge_NS(Cell const & cell);
		void Low_Bridge_Span_Damaged(Cell const & cell, CellClass * cellptr1, CellClass * cellptr2, CellClass * cellptr3, Rect draw_rect, bool destroyed);
		void Damage_Low_Bridge_Piece_EW(Cell const & cell);
		void Damage_Low_Bridge_Piece_NS(Cell const & cell);
		void Spring_Low_Bridge_Destroyed_EW(Cell cell);
		void Spring_Low_Bridge_Destroyed_NS(Cell cell);
		void Repair_Low_Bridge_Span(Cell const & cell);
		void Repair_Low_Bridge_EW(Cell const & cell);
		void Repair_Low_Bridge_NS(Cell const & cell);
		static bool Is_Low_Bridge(Cell const & cell);

	public:

		/*
		 * Ice
		 */
		void Smoothen_Ice(Cell const & cell, bool smooth_shore);
		void Smoothen_Full_Ice(Cell const & cell, bool not_cracked);
		void Smoothen_Ice_Shore(Cell const & cell);
		void Smoothen_Ice_Edge(Cell const & cell);
		bool Crack_Ice(CellClass * cellptr, FootClass * object);
		bool Break_Ice(CellClass * cellptr, FootClass * object);
		static bool Is_Tile_Water_Ice(IsometricTileType tile);
		bool Ice_Growth_AI(void);
		void Ice_Solidification_AI(void);
		void Recalc_Ice_Cells(void);

		/*
		 * Procedural map generation: cliffs and shores
		 */
		void Mark_Fill_Area(Cell const & origin, bool on_water);
		bool Rebuild_Cliffs_At(Cell const & cell);
		bool Build_All_Cliffs(int, int region_id);
		bool Expand_High_Ground(CellClass * cellptr, int region_id);
		bool Place_Cliff(CellClass * cellptr, int region_id);
		int Get_High_Ground_Mask(CellClass * cellptr);
		bool Rebuild_Shores_At(Cell const & origin);
		bool Build_All_Shores(int region_id);
		bool Expand_Water(CellClass * cellptr, int region_id);
		void Prune_Water(CellClass * cellptr);
		bool Place_Shore(CellClass * cellptr, int pass, int region_id);
		int Get_Water_Mask(CellClass * cellptr, int control);
		static int Straight_Shore_Length(CellClass * cellptr, FacingType direction);
		bool Pick_Random_Tile_Variant(IsometricTileType tile, int max_tile, int base_height, int seed, bool & success);
		static bool Is_Tile_Shore(IsometricTileType tile);
		static bool Is_Tile_Cliff(IsometricTileType tile, int subtile);

		/*
		 * Terrain deformation and cell recalculation
		 */
		bool Deform_Terrain(Cell const & cell, bool forced);
		void Terrain_Deformation_AI(void);
		void Collapse_Cliff(CellClass * cptr);
		void Collapse_Cliff_Tile(Cell point, int tile_type, int slope_a, int slope_b, Cell slope_b_offset, Cell extent);
		void Area_Reduce_Tiberium(Cell const & cell);
		void Recalc_Cells_In_Rect(Rect const & rect);
		void Recalc_Cells_In_List(DynamicVectorClass<Cell> const & vec);
		void Set_WasUnderBridge_Flags(void);

		/*
		 * Cell iteration and local radar
		 */
		CellClass * Iterate(void);
		void Reset_Iterator(void);
		CellClass * Local_Iterate(void);
		void Reset_Local_Iterator(void);
		CellClass * Get_Local_Grid_Cell(Cell const & cell, int spacing, bool unbiased);
		bool In_Local_Radar(Rect const & rect, bool useheight = true) const;
		bool In_Local_Radar(Cell const & cell, bool useheight = true) const;
		bool In_Local_Radar(CellClass const * cell, bool useheight = true) const;
		bool In_Local_Radar(Coord const & rect) const;
		bool In_Area_Radar(Rect const & rect, Cell const & cell, bool useheight = true) const;
		int Cell_To_Local_Sector_Index(Cell const & cell);
		Cell Local_Sector_Index_To_Cell(int index);

		/*
		 * Fog and shroud
		 */
		bool Is_Cloaked(Coord const & coord, HouseClass const * house) const;
		bool Is_Cloaked(Cell const & cell, HouseClass const * house) const;
		bool Is_Sensed(Coord const & coord, HouseClass const * house) const;
		bool Is_Shrouded(Coord const & coord);
		bool Is_Shrouded(Coord const & coord, HouseClass const * house);
		std::optional<bool> Is_Shrouded_By_Filter(Coord const & coord);
		bool Is_Shrouded_By_Cells(Coord const & coord, HouseClass const * house);
		bool Is_Fogged(Coord const & coord);
		bool Is_Fogged(Coord const & coord, HouseClass const * house);
		void Init_Fog_System(void);
		void Deinit_Fog_System(void);
		void Reveal_Nearby_Technos(CellClass * cptr, HouseClass * house, bool onradar);
		void Radar_Ground_Under(Cell const & cell);
		CellClass * Find_Nearby_Shroud(FootClass * foot);

		/*
		 * Miscellaneous map queries and helpers
		 */
		int Get_Height_GL(Coord const & coord);
		BridgeDeckCrossing Cross_Bridge_Deck(Coord const & old_coord, Coord const & new_coord, int bridge_height);
		void Increment_Redraw_Counter(void);
		bool Try_Open_Gate(FootClass * foot, Cell const & cell);
		bool Is_Something_Nearby(Cell const & cell, int radius);
		int Region_Threat(HouseClass * house, int level, int from_subzone, int to_subzone);
		bool Is_Area_Available(Rect const & rect, HouseClass const * house);
		bool Is_Clear_To_Move(Cell const & cell, int width, int height, SpeedType speed, int zone, MZoneType check, int cell_height, bool checkbridge, bool block_overlays);
		Cell Closest_Edge_Cell(Cell const & cell, bool inset = false);
		Cell Clip_To_Map(Cell const & cell);
		Cell Closest_Passable_Cell(Cell const & tarcell, Cell const & objcell);
		bool Check_Map_Integrity(void);
		void Initialize_Wall_Ownership(void);
		Coord Firestorm_On_Path(Coord const & from, Coord const & to, HouseClass * house);
		void Place_Firestorm_Wall(Cell const & cell, HouseClass * owner, BuildingTypeClass * type);
		void Place_Wall(Cell const & cell, HouseClass * owner, BuildingTypeClass * type);
		void Shutdown(void);

		/*
		 * Binary map save / load
		 */
		int Write_Binary_1(Pipe & pipe);
		int Write_Binary_2(Pipe & pipe);
		int Write_Binary_3(Pipe & pipe);
		int Write_Binary_4(Pipe & pipe);
		int Write_Binary_5(Pipe & pipe);
		bool Read_Binary_1(Straw & straw);
		bool Read_Binary_2(Straw & straw);
		bool Read_Binary_3(Straw & straw);
		bool Read_Binary_4(Straw & straw);
		bool Read_Binary_5(Straw & straw);

		/*
		**	Debug routine
		*/
		int Validate(void);

		virtual bool Is_Scrolling(void) const {return(false);};
		virtual void Logic(void);
		virtual void Set_Map_Dimensions(Rect const & size, bool, int cell_height, bool);
		virtual void Set_Local_Dimensions(Rect const & size);

		/*
		 * These are the pairs of base terrain zones that touch one another, filled while the
		 * zones are flood filled and gaining a pair for every intact bridge and tunnel, so
		 * that the zones can be unioned into the movement zones of each MZoneType. A pair is
		 * held as the site that found it wrote it, so one touching may appear as both (a,b)
		 * and (b,a).
		 */
		ZonePairSet ZoneAdjacency;

		/*
		 * This records the movement zones for this map. Cells share the same zone
		 * number if they are contiguous (terrain consideration only) for a given
		 * style of movement. There is a separate zone layer for each movement type
		 * (see MZoneType). Each layer maps a base terrain-zone ID to its movement-zone
		 * number, so two cells are mutually reachable by a given movement type only
		 * when their zones map to the same number.
		 */
		int * Zones[MZONE_COUNT];

		/*
		 * This is the number of base terrain zones the last rebuild produced, and thus the
		 * length of every one of the Zones layers. Zone number 0 is never handed out to a
		 * cell -- it stands for "outside the playfield or not yet assigned".
		 */
		int ZoneCount;

		/*
		 * These are the bridge spans and tunnels that link two cells lying in separate
		 * terrain zones. Each one is what lets a movement zone reach across the water or
		 * cliff between its ends, so a connection whose span has been destroyed is left out
		 * of the zone and subzone graphs until it is repaired.
		 */
		DynamicVectorClass<ZoneConnectionClass> ZoneConnections;

		/*
		 * These are the per-cell zone and subzone layers, one entry each for every cell of the
		 * rotated playfield square (CellZoneCount of them). CellZones records a cell's base
		 * terrain zone along with the passability and height that zone was grown from, and
		 * CellSubzones its subzone at each level of pathfinding coarseness.
		 */
		CellZoneStruct * CellZones;
		int CellZoneCount;
		CellSubzoneStruct * CellSubzones;

		/*
		 * This is the subzone graph itself, one slot per level of coarseness. SubzoneTracking
		 * holds a level's subzone records and SubzoneTrackingEntryCount how many of them are
		 * valid, while SubzoneConnectionStaging is only scratch: a rebuild clears it, gathers
		 * the level's adjacency pairs there so that duplicates fall out, then unpacks them
		 * into the records. What it holds after that is left until the next rebuild clears it.
		 */
		int SubzoneTrackingEntryCount[SUBZONE_COUNT];
		SubzoneLinkStaging SubzoneConnectionStaging[SUBZONE_COUNT];
		DynamicVectorClass<SubzoneTrackingStruct> SubzoneTracking[SUBZONE_COUNT];

		/*
		 * These are the bridge cells that the damage pass in progress has destroyed. A cell
		 * coming down kills its occupiers and disturbs its neighbors, so the collapse itself
		 * is held back until the whole span has been resolved.
		 */
		DynamicVectorClass<Cell> PendingBridgeCells;

		/*
		 * These are the cells whose ice has been broken since the last recalculation. Ice
		 * cracks a cell at a time, but the attribute and zone bookkeeping it disturbs is far
		 * cheaper to redo in one go, so the cells are collected here and brought up to date
		 * once the frame's damage has been tallied.
		 */
		DynamicVectorClass<Cell> DirtyIceCells;

		/*
		 * This is the size of the whole isometric playfield -- the rotated "diamond" of cells
		 * the map is laid out in -- with its origin forced to (0,0). The In_Radar diamond
		 * test, the radar map and the zone layer's cell indexing are all sized from it.
		 */
		Rect PlayRect;

		/*
		 * This is the playable sub-region of the playfield, as the scenario declares it: the
		 * requested area intersected with PlayRect and then pulled a couple of cells further
		 * in. In_Local_Radar tests against it, so a cell outside it is treated as lying beyond
		 * the edge of the map even though it is part of the playfield.
		 */
		Rect LocalRect;

		unsigned IterX;				/// Iterator cell X
		unsigned IterY;				/// Iterator cell Y
		unsigned IterColumn;		/// Iterator position on row (column number)
		CellClass ** IterCell;		/// Iterator cell
		int LocalIterX;				/// Local iterator cell X
		int LocalIterY;				/// Local iterator cell Y

		/*
		**	This is the dimensions and position of the sub section of the global map.
		**	It is this region that appears on the radar map and constrains normal
		**	movement.
		*/
		Rect MapRect;

		/*
		**	This is the total value of all harvestable Tiberium on the map.
		*/
		int TotalValue;

		/*
		 * Tracks a cracked ice cell awaiting re-solidification. SolidifyFrame is the
		 * game frame at which the cell turns back into full ice.
		 */
		struct CrackedIceStruct
		{
			CrackedIceStruct(int solidify_frame = 0) : CellID(0,0), SolidifyFrame(solidify_frame) {}

			bool operator==(const CrackedIceStruct & that) const { return(that.CellID == CellID && that.SolidifyFrame == SolidifyFrame); }
			bool operator!=(const CrackedIceStruct & that) const { return(that.CellID != CellID || that.SolidifyFrame != SolidifyFrame); }

			// Carries the cracked ice record to or from a save game.
			template<typename S>
			void Serialize(S & stream)
			{
				stream.Serialize(CellID);
				stream.Serialize(SolidifyFrame);
			}

			/*
			 * This is the cell whose ice was cracked by something crossing it.
			 */
			Cell CellID;

			/*
			 * This is the game frame at which the cell may freeze back to solid ice, set
			 * IceSolidifyDelay frames ahead when the crack happens. Every cracked cell
			 * heals on its own schedule, so the ice recovers raggedly rather than all at
			 * once.
			 */
			int SolidifyFrame;
		};

	protected:

		/*
		 * These record the unfinished half of a terrain deformation. When an explosion
		 * craters a cell, one corner of it slumps immediately and DeformMask keeps the
		 * corners still to come at DeformCell, which are reshaped once the game frame
		 * reaches DeformFrame. The delay is what makes the ground appear to cave in rather
		 * than snap into its new shape.
		 */
		int DeformMask;
		Cell DeformCell;
		int DeformFrame;

		/*
		 * These are the ice cells that are currently cracked, each one waiting for the frame
		 * at which it may freeze over again. Only the cells on this list have to be revisited
		 * as the ice recovers, rather than every cell of the playfield.
		 */
		DynamicVectorClass<CrackedIceStruct> CrackedIce;

	public:
		/*
		**	This is the array of cell objects.
		*/
		VectorClass<CellClass *> Array;

	protected:
		/*
		 * These are the tables that drive a scan of the cells around a point, laid out as
		 * rings of increasing distance: RadiusOffset holds the cell offsets in scan order,
		 * RadiusCount the running total through each radius (0 - 10) so that an incremental
		 * scan can start at an outer ring, and OcclusionOffset the neighbor of each offset
		 * whose height decides whether that cell lies hidden behind higher ground.
		 */
		static int const RadiusCount[11];
		static Cell const RadiusOffset[];
		static Cell const OcclusionOffset[];

		/*
		**	These are the size dimensions of the underlying array of cell objects.
		**	This is the dimensions of the "map" that the tactical view is
		**	restricted to.
		*/
		int	XSize;
		int	YSize;
		int	Size;

		/*
		**	This specifies the information for the various crates in the game.
		*/
		CrateClass Crates[256];

	protected:
		friend class CellClass;

		/*
		 * This counter advances every time the screen is flagged for a redraw. A cell that
		 * caches an expensive draw -- the bridge deck is the one that does -- remembers the
		 * count it last drew under, so it can tell a fresh redraw from being asked to draw
		 * a second time within the same one.
		 */
		unsigned char Redraws;

		/*
		 * These are the cells that currently have a trigger Tag attached to them. Detaching a
		 * tag has to reach every cell that references it, and walking this short list is far
		 * cheaper than sweeping the whole map for it.
		 */
		DynamicVectorClass<Cell> TaggedCells;
};

extern CellClass BlubCell;

void Restore_Off_Map_Cell_Location(void);
void Remember_Off_Map_Cell_Location(void);
void Reset_Off_Map_Cell_Location(void);
void Serialize_Off_Map_Cell_Location(SaveStreamClass & stream);
Cell Off_Map_Cell_Logic_Location(void);

// Cell occupancy filter for area scans. A clear bit means the map holds a cell at that location and the
// cell has no occupier on the ground or on a bridge. A set bit says nothing: the cell must be read.
// CellOccupancyBits has the bits of a row side by side and CellOccupancyColumnBits those of a column, so
// Next_Cell_May_Be_Occupied walks either a word at a time.
// Any code that fills or removes a slot of Map.Array, or copies one cell over another, must call
// Invalidate_Cell_Occupancy. OPENYR_OCCUPANCY_CHECK=1 reads every cell a scan skips and logs
// "CELL OCCUPANCY CHECK DIFFERENCE" for one that is missing or occupied. It also compares the cells a ring
// scan takes from the two bitmaps with the cell-by-cell walk and logs "RING WALK CHECK DIFFERENCE".
extern unsigned CellOccupancyBits[MAP_CELL_TOTAL / 32];
extern unsigned CellOccupancyColumnBits[MAP_CELL_TOTAL / 32];
extern bool IsCellOccupancyStale;
extern bool IsCellOccupancyChecked;

// Shroud filter for MapClass::Is_Shrouded. A slot has its bit in CellMappedBits when the map holds a cell there
// that the local player has mapped, and its bit in CellShroudedBits when the map holds one the player has not
// mapped. A slot with neither bit must be read. Any code that changes the IsMapped of a cell must call
// Note_Cell_Mapping for it, or Invalidate_Shroud_Filter after changing many. Invalidate_Cell_Occupancy
// invalidates this filter too. OPENYR_SHROUD_CHECK=1 reads the cells behind every answer of the filter and logs
// "SHROUD FILTER CHECK DIFFERENCE" when they say otherwise.
extern unsigned CellMappedBits[MAP_CELL_TOTAL / 32];
extern unsigned CellShroudedBits[MAP_CELL_TOTAL / 32];
extern bool IsShroudFilterStale;

inline void Invalidate_Shroud_Filter(void)
{
	IsShroudFilterStale = true;
}

void Note_Cell_Mapping(CellClass const & cell);

// Cell mark filter for MapClass::Is_Cloaked and Is_Sensed. A clear bit in CellCloakBits means the map holds a cell at
// that slot and no house cloaks it; a clear bit in CellSensorBits means the same for sensing. A set bit says nothing:
// the cell must be read. Any code that changes the CloakCount or SensorCount of a cell must call Note_Cell_Cloak or
// Note_Cell_Sensor for it, or Invalidate_Cell_Marks after changing many. Invalidate_Cell_Occupancy invalidates this
// filter too. OPENYR_CELL_MARK_CHECK=1 reads the cell behind every answer of the filter and logs
// "CELL MARK CHECK DIFFERENCE" when it says otherwise.
extern unsigned CellCloakBits[MAP_CELL_TOTAL / 32];
extern unsigned CellSensorBits[MAP_CELL_TOTAL / 32];
extern bool IsCellMarkFilterStale;

inline void Invalidate_Cell_Marks(void)
{
	IsCellMarkFilterStale = true;
}

void Note_Cell_Cloak(CellClass const & cell);
void Note_Cell_Sensor(CellClass const & cell);

// Cell owner filter for target scans. CellOwners has, for each slot, the houses that may own an object in the
// occupier lists of the cell there, a list being every object reached from its first by Next. An object without a
// house counts as every house. A house in the set says nothing; a house not in it owns nothing in the lists.
// CellClass::Occupy_Down notes what it adds. Any code that changes the owner of an object, or links an object
// into a list another way, must call Invalidate_Cell_Owners. Invalidate_Cell_Occupancy invalidates this filter
// too. OPENYR_CELL_OWNER_CHECK=1 has a scan evaluate every cell it would pass over and compare the filter with
// the lists of every cell it visits; a difference logs "CELL OWNER CHECK DIFFERENCE".
extern HouseSet CellOwners[MAP_CELL_TOTAL];
extern bool IsCellOwnersStale;

inline void Invalidate_Cell_Owners(void)
{
	IsCellOwnersStale = true;
}

void Refresh_Cell_Owners(void);
void Note_Cell_Owner(Cell const & cell, ObjectClass const * object);
HouseSet Read_Cell_Owners(CellClass const & cell);

// Call Refresh_Cell_Owners before the first test of a scan.
inline HouseSet Cell_May_Be_Owned_By(Cell const & cell)
{
	unsigned const slot = (unsigned)(cell.X + cell.Y * MAP_CELL_H);
	return(slot < MAP_CELL_TOTAL ? CellOwners[slot] : HouseSet::All());
}

inline void Invalidate_Cell_Occupancy(void)
{
	IsCellOccupancyStale = true;
	IsShroudFilterStale = true;
	IsCellMarkFilterStale = true;
	IsCellOwnersStale = true;
}

inline void Note_Cell_Occupied(Cell const & cell)
{
	unsigned const slot = (unsigned)(cell.X + cell.Y * MAP_CELL_H);
	if (slot < MAP_CELL_TOTAL) {
		CellOccupancyBits[slot >> 5] |= 1u << (slot & 31);
		unsigned const column_slot = (unsigned)(cell.Y + cell.X * MAP_CELL_W);
		CellOccupancyColumnBits[column_slot >> 5] |= 1u << (column_slot & 31);
	}
}

// Call Refresh_Cell_Occupancy before the first test of a scan.
inline bool Cell_Slot_May_Be_Occupied(unsigned slot)
{
	return(slot >= MAP_CELL_TOTAL || (CellOccupancyBits[slot >> 5] & (1u << (slot & 31))) != 0);
}

inline bool Cell_May_Be_Occupied(Cell const & cell)
{
	return(Cell_Slot_May_Be_Occupied((unsigned)(cell.X + cell.Y * MAP_CELL_H)));
}

// The first position from first to last along a line whose cell may be occupied, or last + 1 when the filter
// knows them all to be empty. The line is row Y when by_column is false and column X when it is true, and it
// must lie on the map array from first to last. Call Refresh_Cell_Occupancy before the first call of a scan.
inline int Next_Cell_May_Be_Occupied(bool by_column, int line, int first, int last)
{
	static_assert(MAP_CELL_W == MAP_CELL_H);
	unsigned const * const bits = by_column ? CellOccupancyColumnBits : CellOccupancyBits;
	int position = first;
	while (position <= last) {
		unsigned const slot = (unsigned)(line * MAP_CELL_W + position);
		unsigned const word = bits[slot >> 5] >> (slot & 31);
		if (word != 0) {
			return(std::min(position + std::countr_zero(word), last + 1));
		}
		position += 32 - (int)(slot & 31);
	}
	return(last + 1);
}

void Refresh_Cell_Occupancy(void);
void Note_Cell_Read_Empty(Cell const & cell);
void Check_Cell_Skipped_Empty(Cell const & cell);

extern int MZonePassability[MZONE_COUNT][PASSABLE_COUNT];


/// <summary>
/// Works out the slot a cell coordinate has in the zone tables, whether or not the cell lies inside them.
/// Slot = cell.X + cell.Y * (PlayRect.Height + PlayRect.Width + 1). A cell off the playfield square
/// has a slot below 0 or at CellZoneCount and over; use this to tell such a cell from one that has a record.
/// </summary>
/// <param name="cell">The cell to convert.</param>
/// <returns>The slot of the cell, which may lie outside the tables.</returns>
inline int MapClass::Cell_Zone_Slot(Cell const & cell) const
{
	return(cell.X + cell.Y * (PlayRect.Height + PlayRect.Width + 1));
}


/// <summary>
/// Converts a cell coordinate into a flat index into the CellZones array.
/// Index = cell.X + cell.Y * (PlayRect.Height + PlayRect.Width + 1), held inside the table as gamemd does
/// (MapClass::Get_Cell_Zone_Index, 0x56D3F0): a cell before the first record gets the first, and a cell past the
/// last gets the last. Pathing reaches such a cell when an object's target stands off the playfield square.
/// </summary>
/// <param name="cell">The cell to convert.</param>
/// <returns>The flat array index for the cell, always inside the table.</returns>
inline int MapClass::Get_Cell_Zone_Index(Cell const & cell)
{
	int const slot = Cell_Zone_Slot(cell);
	if (slot < 0) {
		return(0);
	}
	return(slot >= CellZoneCount ? CellZoneCount - 1 : slot);
}
