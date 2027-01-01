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

/* $Header: /CounterStrike/BUILDING.H 1     3/03/97 10:24a Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : BUILDING.H                                                   *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : April 14, 1994                                               *
 *                                                                                             *
 *                  Last Update : April 14, 1994   [JLB]                                       *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#pragma once

#include "buildingplan.h"
#include "builtype.h"
#include "engineerrules.h"
#include "rect.h"
#include "techno.h"

#include "banim.hh"
#include "bstate.hh"
#include "check.hh"

#include <cstdint>
#include <vector>

#define	MAX_DOOR_STAGE			18	// # of frames of door opening on weapons factory
#define	DOOR_OPEN_STAGE			9	// frame on which the door is entirely open
#define	MAX_REPAIR_ANIM_STAGE	5	// # of stages of anim for repair center cycling
#define BUILDING_UPGRADE_MAX	3
#define MAX_FIRESTORM_WALL_FRAMES 15

class BuildingLightClass;
class LightSourceClass;
class ConvertClass;
template<class T>
class DynamicVectorClass;
class FoggedObjectClass;

/****************************************************************************
**	For each instance of a building in the game, there is one of
**	these structures. This structure holds information that is specific
**	and dynamic for a particular building.
*/
class InfantryClass;

class BuildingClass : public TechnoClass
{
		typedef TechnoClass BASECLASS;

	public:

		/*
		**	This points to the control data that gives this building its characteristics.
		*/
		BuildingTypeClass * Class;

		/*
		**	If this building is in the process of producing something, then this
		**	will point to the factory manager.
		*/
		FactoryClass * Factory;

		/*
		**	Special countdown to destruction value. If the building is destroyed,
		**	it won't actually be removed from the map until this value reaches
		**	zero. This delay is for cosmetic reasons.
		*/
		CDTimerClass<FrameTimerClass> CountDown;

		/*
		**	This is the current animation processing state that the building is
		**	in.
		*/
		BStateType BState;
		BStateType QueueBState;

		/*
		**	For multiplayer games, this keeps track of the last house to damage
		**	this building, so if it burns to death or otherwise gradually dies,
		**	proper credit can be given for the kill.
		*/
		HousesType WhoLastHurtMe;

		/*
		**	This is the saboteur responsible for this building's destruction.
		*/
		AbstractClass * WhomToRepay;

		/*
		**	This is a record of the last strength of the building. Every so often,
		**	it will compare this strength to the current strength. If there is a
		**	discrepancy, then the owner power is adjusted accordingly.
		*/
		int LastStrength;

		/*
		**	This is a target id of an animation we're keeping track of.  Examples
		**	of this usage are the advanced tech center, which needs to know
		**	when the sputdoor animation has reached a certain stage.
		*/
		AbstractClass * AnimToTrack;

		/*
		**	This is the countdown timer that regulates placement retry logic
		**	for factory type buildings.
		*/
		CDTimerClass<FrameTimerClass> PlacementDelay;

		/*
		**	The frame (plus one) at which this structure began waiting for allied soldiers to leave the
		**	cell it undeploys onto, or zero when it is not waiting.
		*/
		int UndeployWaitStart;

		/*
		 * These are the animations this building currently has running, one slot per BAnimType.
		 */
		AnimClass * Anims[BANIM_COUNT];

		// A PoweredEffect animation that losing power stopped, to be restarted when power returns.
		bool AnimStates[BANIM_COUNT];

		// The infantry garrisoned inside, and which of them fires the next shot.
		DynamicVectorClass<InfantryClass *> Occupants;
		int FiringOccupantIndex;

		/*
		 * These are the building types installed in this building as upgrades, in the order
		 * they were added. Each carries the extra weapon, power, and super weapon it grants.
		 */
		BuildingTypeClass const * Upgrades[BUILDING_UPGRADE_MAX];

		/*
		 * This is the super weapon being launched from this building, so that a silo serving
		 * both the nuclear and the chemical missile fires the right one. If -1, none has fired.
		 */
		int LastSuperWeaponIndex;

		// The cell this EM pulse cannon fires at. CELL_NONE is the house's EMPDest, as after loading a save without it.
		Cell EMPulseTarget = CELL_NONE;

		// A structure given by LimboDelivery (Phobos): it stays in limbo for good, serves its owner from there, and
		// carries the number LimboKill.IDs names it by (limbobuilding.h).
		bool IsLimboDelivered = false;
		int LimboID = -1;

		// What the Phobos keys of its type have to remember for this structure.
		PhobosBuildingState PhobosState;

		// The attack orders given in planning mode (BuildingWaypoints, Phobos).
		BuildingPlan Plan;

		// Is the structure being placed by the map's own list? Not saved, as it holds only while the map is read.
		bool IsReadFromMap = false;

		// Does the structure serve its owner: on the map, or delivered off it?
		bool Is_In_Service(void) const {return(!IsInLimbo || IsLimboDelivered);}

		/*
		 * This is the lettered turret variant that this building displays. A turret drawn as
		 * artwork rather than as a voxel has one variant per facing group, and this picks
		 * between them. If -1, then no turret is up at all.
		 */
		int TurretIndex;

		/*
		 * If this building carries a spotlight, then this points to the light that sweeps the
		 * ground in front of it. Its sweep behavior can be changed by a trigger.
		 */
		BuildingLightClass *BuildingLight;

		/*
		 * This is the delay that a gate holds itself open for. It is restarted while anything
		 * stands in the gateway, so that the gate cannot close on what is passing through.
		 */
		ProgressTimerClass<FrameTimerClass> GateTimer;

		/*
		 * If this building tints the terrain around it, then this points to the light source
		 * doing so. It is switched off whenever the building loses power.
		 */
		LightSourceClass *LightSource;

		/*
		 * This is the shape frame that a laser fence section displays. Frames 8 and 12 are the
		 * dormant fence, which can be walked and shot through; the rest are live and kill
		 * whatever shares the cell. On a fence post it is instead a bitfield of the sides that
		 * carried fence, so that the runs can be laid down again afterwards.
		 */
		int LaserFenceFrame;

		/*
		 * This is the shape frame that a firestorm wall section displays. The low bits pick the
		 * artwork joining the section to its neighbors, and 32 is added while the house has its
		 * firestorm defense switched on -- which is also what makes the wall lethal.
		 */
		int FirestormWallFrame;

		/*
		 * This is a second animation stager, for sequences the building's own stager is already
		 * busy with -- an electric turret charging up, or the tick timing of a repair bay.
		 */
		StageClass BuildingStage;

		/*
		 * These record the rectangle that Get_Render_Rect last handed out, along with the
		 * building coordinate and tactical scroll offset it was computed for. The rectangle is
		 * asked for repeatedly, so it is only recomputed once one of those inputs has moved.
		 */
		Rect LastRenderRect;
		Coord LastRenderCoord;
		Point2D LastRenderOffset;

		/*
		 * If this building is switched on, then this flag will be true. A building switched off
		 * draws no power and performs no service until it is switched back on.
		 */
		bool IsOn;

		/*
		 * If this building should always be identified by its real name, then this flag will be
		 * true. An enemy structure is otherwise glossed over with generic help text.
		 */
		bool IsNominal;

		/*
		**	This building should be rebuilt if it is destroyed. This is in spite
		**	of the condition of the prebuilt base list.
		*/
		bool IsToRebuild;

		/*
		**	Is the building allowed to repair itself?
		*/
		bool IsToRepair;

		/*
		**	If the computer owns this building, then it is allowed to sell it if
		**	the situation warrants it. In the other case, it cannot sell the
		**	building regardless of conditions.
		*/
		bool IsAllowedToSell;

		/*
		**	If the building is at a good point to change orders, then this
		**	flag will be set to true.
		*/
		bool IsReadyToCommence;

		/*
		**	If repair is currently in progress and this flag is true, then a wrench graphic
		**	will be overlaid on the building to give visual feedback for the repair process.
		*/
		bool IsWrenchVisible;

		// The countries whose spies infiltrated this SpyEffect.RevealRadar structure since its owner last changed.
		CountrySet RadarRevealedTo;

		/*
		**	This flag is set when a commando has raided the building and planted
		**	plastic explosives.  When the CommandoCountDown timer expires, the
		**	building takes massive damage.
		*/
		bool IsGoingToBlow;

		/*
		**	This flag is set when an infantry C4 is applied to the building. It is separate from
		**	IsGoingToBlow, which a delay-kill warhead also sets, because the computer's sale is
		**	refused only for a C4 (BuildingClass::AssignPlanningPath, 0x447110).
		*/
		bool IsC4Applied;

		/*
		**	If this building was destroyed by some method that would prevent
		**	survivors, then this flag will be true.
		*/
		bool IsSurvivorless;

		// A PreventCrewEscape warhead (Phobos) destroyed the structure, so no crew comes out. Passengers and occupants still do.
		bool IsCrewTrapped = false;

		/*
		**	These state control variables are used by the obelisk for the charging
		**	animation.
		*/
		bool IsCharging;

		/*
		 * A prism tower's part in a charged shot: none, the tower that fires, or a tower that
		 * beams support to it. The frames left before it acts, where a supporting tower aims its
		 * beam, and how many towers support this one's shot.
		 */
		enum PrismStageType { PRISM_IDLE, PRISM_MASTER, PRISM_SLAVE };
		PrismStageType PrismStage;
		int PrismDelay;
		Coord PrismTargetCoord;
		int SupportingPrisms;

		// The DamageAdd and SupportModifier totals of the Ares prism network gathered for this tower's shot.
		int PrismDamageAdd;
		double PrismModifierSum;

		// The pixels the tower's next prism beam gains from PrismForwarding.Intensity.
		int PrismBeamBoost;

		/*
		 * The steps by which a Bunker=yes structure takes a vehicle in, in the order they run, as
		 * gamemd's TankBunkerState (BuildingClass::UpdateBunker, 0x458E50) keeps them. Idle waits for the
		 * vehicle to stop on the structure, and Bunkered holds it.
		 */
		enum BunkerStateType {
			BUNKER_IDLE,
			BUNKER_CHECK_OCCUPANTS,
			BUNKER_ROTATE_TO_TRACK,
			BUNKER_MOVE_ON_TRACK,
			BUNKER_ROTATE_IN_BUNKER,
			BUNKER_RAISE_WALLS,
			BUNKER_BUNKERED
		};
		BunkerStateType BunkerState;

		// Is this Overpowerable structure charged by enough soldiers to work on its own and fire its second weapon?
		bool IsOverpowered;

		// The house this PowersUnit structure counts as a working control structure for, if any.
		HouseClass * PoweredUnitHouse;
		void Update_Powered_Unit_Source(bool working);

		// Was this structure in service on its last update, for its WorkingSound and NotWorkingSound?
		bool WasOnline;

		// Are its powered animations off because a temporal weapon holds it?
		bool IsTemporalPowerCut = false;
		void Update_Temporal_Power(void);

		int Overpower_Level(void) const;

		void Start_Delayed_Fire(PrismStageType stage, int extra_delay = 0);
		bool Prism_Charge(int weapon);
		void Prism_AI(void);
		bool Uses_Ares_Prism(void) const;
		PrismRoleType Prism_Role(void) const;
		bool Is_Prism_Firer(void) const;
		void Ares_Prism_Charge(int weapon);
		void Ares_Prism_Support(void);
		bool IsCharged;

		/*
		**	A building that has been captured will not contain the full compliment
		**	of crew. This is true even if it subsequently gets captured back.
		*/
		bool IsCaptured;

		/*
		**	If Grand_Opening was already called for this building, then this
		**	flag will be true. By utilizing this flag, multiple inadvertant
		**	calls to Grand_Opening won't cause problems.
		*/
		bool HasOpened;

		/// Unused
		bool UnusedBuildingBool1;

		/*
		 * If the animations this building is running are the damaged versions, then this flag
		 * will be true. Taking damage then restarts them only if the form must actually change.
		 */
		bool IsDamagedAnims;

		/*
		 * If this building is being shown as a remembered "fogged" picture rather than drawn
		 * live, then this flag will be true. The building itself must not then draw, be
		 * selected, or plot on the radar, since the player is only seeing what was last seen.
		 */
		bool IsFogged;

		/*
		**	If this building is currently spending money to repair itself, then
		**	this flag is true. It will automatically be set to false when the building
		**	has reached full strength, when money is exhausted, or if the player
		**	specifically stops the repair process.
		*/
		bool IsRepairing;

		/*
		 * If this building's type has buildup animation data, then this flag will be true. A
		 * building without it can never be sold, since there is no animation to play the sale
		 * through. It is answered once, when the building is created, to spare the file read.
		 */
		bool HasBuildupData;

		/*
		 * If this building is on the house power grid, then this flag will be true. It is
		 * cleared while the building is switched off or stunned by an EM pulse, and its light
		 * source, cloaking field, laser fence, and powered animations then all stay shut down.
		 */
		bool IsPoweredOn;

		/*
		 * This is which way a cloak generator's field is moving. It moves one ring of cells a
		 * frame.
		 */
		enum {
			CLOAK_COLLAPSING = -1,
			CLOAK_SETTLED = 0,
			CLOAK_GROWING = 1,
		} CloakGeneratorState;

		/*
		 * This is how far a cloak generator's field currently reaches, expressed in cells.
		 */
		char CurrentCloakRadius;

		// Is this gap generator's shroud in place, and did it count against the local player's view?
		bool IsGeneratingGap;

		// The radius of the shroud this gap generator makes or lifts, 0 until it first does, and whether its owner has
		// charged it to SuperGapRadiusInCells, which costs ExtraPower more drain (BuildingClass::GapRadius, GapSuperCharged, HasExtraPowerDrain).
		int GapRadius;
		bool IsGapSuperCharged;
		bool HasExtraPowerDrain;

		// The fires burning on the structure while it is badly damaged, and whether it should have them.
		AnimClass * DamageFireAnims[8];

		// The psychic warning this silo put on its target when the launch began. It is cleared when the missile bullet takes it over.
		AnimClass * PsiWarnAnim;

		// The frame of this rearming pad's next [General] ReloadRate pass while an aircraft with its own ReloadRate is docked.
		int PadPassFrame;
		bool IsRequiresDamageFires;
		void Create_Damage_Fires(void);
		void Remove_Damage_Fires(void);
		// The human houses this gap generator's working gap shrouds, fixed when the gap goes up.
		HouseSet GapShroudedHouses;

		HouseSet Revealed_To_All(void) const;
		void Create_Gap(void);
		void Destroy_Gap(void);
		void Toggle_Gap_Charge(void);
		void Set_Gap_Charge(bool charged);

		/*
		 * Has this sensor array counted its coverage on the map? The coverage is counted once,
		 * however often the array is switched on.
		 */
		bool IsSensing;

		// Does this disguise detector currently count over its cells?
		bool IsDetectingDisguise;

		void Disguise_Detector(bool on);

		/*
		 * This is how far this building has faded from sight, from 0 (solid) to TRANSLUCENCY_HIDDEN.
		 * A cloaking building steps it up a level per frame and an uncloaking one steps it back.
		 */
		char TranslucencyLevel;

		bool Is_Faded_Out(void) const {return(TranslucencyLevel == TRANSLUCENCY_HIDDEN);}

		/*
		 * This is the lighting level the building was last drawn at (1000 is normal light).
		 * It is kept so that the animations attached to the building can be drawn to match.
		 */
		unsigned short Brightness;

		/*
		 * This is the number of upgrades installed in this building. It doubles as the cursor
		 * into the Upgrades list, so the last upgrade added is the first to be sold or lost.
		 */
		char UpgradeLevel;

		/*
		 * This is the gate animation frame that was last displayed. A gate asks for a redraw
		 * only when this changes, rather than on every frame of the door's travel.
		 */
		char GateFrame;

		/*
		 * Cash production state. Grand_Opening seeds it before the building opens, so what
		 * the constructor leaves behind is never read.
		 */
		CDTimerClass<FrameTimerClass> ProduceCashTimer;
		int ProduceCashRemaining;			// Budget left to move; zero is spent and negative is unlimited.
		bool IsProduceCashStartupPaid;

		// Whether the animations were last drawn with the Force Shield tint. Not saved; a load clears it and the next AI sets it again.
		bool IsShieldTinted;

		// What was last written to every animation in Anims: the drawer and brightness of Set_Anim_Drawer, the level of
		// Set_Anim_Translucency and the flag of Update_Temporal_Anims. A call that would write a known value again leaves
		// the animations alone. Forget_Anim_Writes after any store to Anims. Not saved; a load forgets them.
		// OPENYR_ANIM_WRITE_CHECK=1 reads the animations at each call left out and logs "ANIM WRITE CHECK DIFFERENCE".
		struct AnimWritesType
		{
			bool IsDrawerKnown = false;
			bool IsTranslucencyKnown = false;
			bool IsWarpKnown = false;
			bool IsWarped = false;
			ConvertClass * Drawer = nullptr;
			int Brightness = 0;
			int Translucency = 0;
		} AnimWrites;
		void Forget_Anim_Writes(void) {AnimWrites = AnimWritesType();}

		// Whether the structure was under the Iron Curtain at its last AI. Not saved; the AI sets it again.
		bool IsCurtainDrawn;
		// ProduceCashDisplay text state: cash paid since the last text and the frame that text was shown. Display only, so not saved.
		int ProduceCashShownPending;
		int ProduceCashShownFrame;

		// DisplayIncome text state (Phobos): credits earned since the last text. Display only, so not saved.
		int IncomePending;

		// Set when the building changes owner. Until then a NeedsEngineer building is offline and pays no cash.
		bool HasEngineer;

		// The house the structure was created for, as its house number, or -1 for none (TechnoClass::InitialOwner in
		// gamemd). A computer player sells a structure taken from another player but keeps one first owned by a
		// MultiplayPassive country. Kept as a number so that the saved layout stays one byte.
		signed char InitialOwnerID;

		// The item a tech secret lab drew when the game started, or under Ares rules when a playing country took it; null for none.
		TechnoTypeClass const * SecretProduct;

		/*---------------------------------------------------------------------
		**	Constructors, Destructors, and overloaded operators.
		*/
		BuildingClass(BuildingTypeClass const * type = NULL, HouseClass * house = NULL);
		virtual ~BuildingClass(void) override;

		virtual ClassID Class_ID(void) const override;
		virtual bool Load(SaveStreamClass & stream) override;
		virtual void Serialize(SaveStreamClass & stream) override;
		virtual void Post_Load(void) override;
		static void Post_Load_Game(void);

		/*---------------------------------------------------------------------
		**	Member function prototypes.
		*/

		BuildingTypeClass::AnimControlType const * Fetch_Anim_Control(void) {return(&Class->Anims[BState]);};

		/*
		**	Query functions.
		*/
		virtual RTTIType Fetch_RTTI(void) const override;
		virtual void Compute_CRC(CRCEngine &) const override;
		virtual void const * Get_Image_Data(void) const override;
		virtual int How_Many_Survivors(void) const override;
		virtual void Scatter_Incoming_Infantry(void) const override;
		virtual int Get_Collateral_Damage(void) const override;
		virtual int Get_Z_Adjust(void) const override;
		virtual bool Is_Move_Override(void) const override;
		virtual DirType Turret_Facing(void) const override;
		virtual bool Is_Ready_To_Cloak(void) const override;
		virtual bool Should_Uncloak(void) const override;
		virtual DirType Barrel_Pitch(AbstractClass * target) const override;
		virtual Cell Find_Exit_Cell(TechnoClass const * techno) const override;
		virtual Coord Turret_Coord(int which=0, TPoint3D<int> base=TPoint3D<int>(0, 0, 0)) const override;
		virtual InfantryTypeClass const * Crew_Type(void) const override;
		virtual int Pip_Count(void) const override;
		virtual bool Can_Player_Move(void) const override;
		virtual ActionType What_Action(ObjectClass const * target, bool disallow_force = false) const override;
		virtual ActionType What_Action(Cell const & cell, bool check_fog = false, bool disallow_force = false) const override;
		virtual bool Can_Repair(void) const override;
		virtual bool Can_Demolish(void) const override;
		bool Can_Upgrade(BuildingTypeClass const * upgrade, HouseClass const * upgrader) const;
		bool Add_Upgrade(void);
		bool Remove_Upgrade(void);
		void Sell_All_Upgrades(void);
		HouseClass * Initial_Owner(void) const;
		bool Is_Tech_Structure(void) const;
		EngineerRules::RuleType Engineer_Rule(void) const;
		int Engineer_Damage(void) const;
		int Engineers_To_Capture(void) const;
		virtual ObjectTypeClass const * Class_Of(void) const override;
		virtual char const * Full_Name(void) const override;
		virtual DirType Fire_Direction(void) const override;
		virtual bool Considered_Vehicle(void) const override;
		bool Extends_Base_Area(void) const;
		virtual bool Is_Radar_Visible(DetectedType & detected) const override;
		int Set_Turret_Frame(bool advance = false);
		void Begin_Production_Anim(bool through_roof);
		Dir256 Start_Face(void);
		int Deploy_Fire(void);

		// Does a docked aircraft turn to PoseDir instead of the way this structure faces (AircraftDockingDir.DefaultToPoseDir)?
		bool Poses_Aircraft(void) const;
		void Set_Turret_Index(int index);
		int Shape_Number(void) const;
		int Body_Frame(int frames) const;
		bool Is_Roof_Exit(void) const;
		ShapeSet const * Body_Shape(int & zadjust) const;
		ShapeSet const * Body_Depth_Shape(void) const;
		Point2D Body_Depth_Point(void) const;
		int Depth_Before_Body(Rect const & picture, int zadjust) const;
		int Power_Output(void) const;
		int Power_Drain(void) const;
		Cell Check_Point(CheckPointType cp) const;
		bool Is_Powered_On(void) const;
		void Release_Clones(TechnoClass const * base);
		void Release_Vehicle_Clones(TechnoClass const * product);
		void Start_Powered_Functions(void);
		bool Is_Radar_Jammed(void) const;
		SuperWeaponType Fetch_Super_Weapon(void) const;
		SuperWeaponType Fetch_Super_Weapon2(void) const;
		bool Grants_Super_Weapon(int super) const;
		SuperWeaponType Fetch_First_Super_Weapon(void) const;
		bool Should_Fog(void) const;
		Matrix3D Get_Barrel_Matrix(void) const;

		/*
		**	Coordinate inquiry functions. These are used for both display and
		**	combat purposes.
		*/
		virtual Coord Target_Coord(void) const override;
		virtual Coord Docking_Coord(void) const override;
		Coord Docking_Coord_For(RadioClass const * docker) const;
		// The foundation cell a harvester drives to before it backs in to unload, and the facing it backs in with.
		Cell Dock_Unload_Cell(void) const;
		DirType Dock_Unload_Dir(void) const;
		virtual Coord Render_Coord(void) const override;
		virtual Coord Center_Coord(void) const override;
		virtual Coord Destination_Coord(void) const override;
		virtual Coord Destination_Coord_For(RadioClass const * docker) const override;
		virtual int Sort_Y(void) const override;
		virtual Coord Exit_Coord(void) const override;

		Coord Voxel_Fire_Coord(int which) const;

		/*
		**	Object entry and exit from the game system.
		*/
		virtual void Init(void) override;
		virtual void Detach(AbstractClass const * target, bool all) override;
		virtual void Detach_All(bool all=true) override;
		virtual void Grand_Opening(bool captured = false);
		virtual void Update_Buildables(void);
		virtual MoveType Can_Enter_Cell(CellClass const * cell, FacingType dir = FACING_NONE, int cell_height = -1, CellClass const * = 0, bool = true) const override;
		virtual bool Unlimbo(Coord const & , Dir256 dir = DIR_N) override;
		virtual bool Limbo(void) override;
		void Reserve_Base_Area(bool=false);
		void Release_Base_Area(void);

		/*
		**	Display and rendering support functionality. Supports imagery and how
		**	object interacts with the map and thus indirectly controls rendering.
		*/
		virtual VisualType Visual_Character(bool raw = false, HouseClass const * = NULL) const override;
		virtual void Set_Occupy_Bit(Coord const & coord) override;
		virtual void Clear_Occupy_Bit(Coord const & coord) override;
		virtual int Exit_Object(TechnoClass * base) override;
		int Exit_Object_Toward(TechnoClass * base, Cell const & wanted);
		virtual bool Render(Rect &, bool forced, bool extras_only) const override;
		virtual void Draw_It(Point2D const & point, Rect const & cliprect) const override;
		virtual void Editor_Draw_It(Point2D const & point, Rect const & cliprect) const override;
		virtual bool Mark(MarkType mark=MARK_CHANGE) override;
		virtual Rect Get_Render_Rect(void) override;
		virtual void Draw_Radial_Indicator(void) const override;
		// Draws the weapon range ring of a selected defence when the Show defence range option is on.
		int Defence_Range_Radius(void) const;
		void Draw_Defence_Range(void) const;
		virtual void Draw_Wrench_Icon(Rect const & cliprect) const override;
		bool Is_Wrench_Shown_To(HouseClass const * viewer) const;
		bool Is_Radial_Indicator_Shown(void) const;
		double Radial_Indicator_Radius(void) const;
		void Draw_Overlays(Point2D const & point, Rect const & cliprect) const;
		void Begin_Mode(BStateType bstate);
		virtual void Draw_Extras(Point2D &point, Rect &rect);
		void Draw_Voxel_Turret_And_Barrel(Point2D const & xy, Rect & rect, Cell cell);
		void Draw_Voxel_Barrel_With_Anim(Point2D const & xy, Rect & rect, Cell cell);
		virtual DirType Aim_Direction(AbstractClass * target) const;
		void Make_Fogged(DynamicVectorClass<FoggedObjectClass *> * fogged_objects = NULL, CellClass * cellptr = NULL, bool fade = false);
		void Charge_Turret(void);
		void Discharge_Turret(void);

		/*
		**	User I/O.
		*/
		virtual bool Active_Click_With(ActionType action, ObjectClass * object, bool) override;
		virtual bool Active_Click_With(ActionType action, Cell const & cell, bool) override;
		virtual void Clicked_As_Target(int = 7) override;

		/*
		**	Combat related.
		*/
		virtual void Death_Announcement(TechnoClass const * source=0) const override;
		virtual FireErrorType Can_Fire(AbstractClass *, int which) const override;
		virtual AbstractClass * Greatest_Threat(ThreatType threat, Coord const & coord, bool) const override;
		virtual ResultType Take_Damage(int & damage, int distance, WarheadTypeClass const * warhead, TechnoClass * source=0, bool forced=false, bool=false, HouseClass * sourcehouse=NULL) override;
		virtual void Iron_Curtain(int duration, HouseClass * source, bool force_shield) override;
		virtual bool Captured(HouseClass * newowner) override;
		bool Change_Owner(HouseClass * newowner, bool announce, bool capture);
		virtual WeaponDataStruct const * Get_Class_Weapon_Data(int which=0) const override;
		virtual bool Is_Turret_Equipped() const override;
		void Update_Radar_Spied(void);
		void End_Radar_Reveal(void);
		void Spied_By(HouseClass * house);
		void Custom_Spy_Effect(HouseClass * house, bool victim, bool spy);

		void Update_FS_Wall_State(void);
		bool Crossing_Firestorm(ObjectClass * object, bool do_damage);

		int Anti_Air_Defense_Value(void);
		int Anti_Armor_Defense_Value(void);
		int Anti_Infantry_Defense_Value(void);

		/*
		**	AI.
		*/
		void Charging_AI(void);
		void Rotation_AI(void) {}
		void Factory_AI(void);
		bool Start_Production_Of(TechnoTypeClass const & type);
		bool Other_Factory_Producing(void) const;
		bool Builds_Alone(TechnoTypeClass const * type) const;
		void Repair_AI(void);
		void Produce_Cash_AI(void);
		void Update_Service_State(void);
		void Update_Damage_Fires(void);
		void Update_Gap_State(void);
		void Update_Gattling_Spin(void);
		bool Trigger_C4_Timeout(void);
		void Show_Produced_Cash(int amount);

		// DisplayIncome (Phobos): adds credits this structure earned, or lost to a spy, to the next income text.
		void Note_Income(int amount) {IncomePending += amount;}
		void Show_Income(void);
		TechnoTypeClass const * Secret_Item(void) const;
		void Animation_AI(void);
		virtual bool Revealed(HouseClass * house) override;
		virtual void Repair(int control) override;
		virtual void Sell_Back(int control) override;
		void Assign_Planning_Path(void);
		virtual RadioMessageType Receive_Message(RadioClass * from, RadioMessageType message, intptr_t & param) override;
		virtual void AI(void) override;
		virtual void Cloaking_AI(bool fast) override;
		virtual void Assign_Target(AbstractClass * target) override;
		void After_Destruction(Cell const & crate_cell);
		void Leave_Rubble_Structure(void);
		virtual void Do_Destruction(TechnoClass * last_contact, TechnoClass * source, bool forced, Cell const * offset);
		virtual bool Toggle_Primary(void);
		virtual bool Set_Owning_House(HouseClass * newowner, bool announce) override;
		void Claim_Vacant_Primary(void);
		bool Is_Same_Factory_Kind(BuildingClass const & other) const;
		virtual unsigned entry_380(void); /// Returns 0. A reserved vtable slot that nothing implements.
		void Turn_On(void);
		void Turn_Off(void);
		void Power_On(void);
		void Power_Off(void);
		void Update_Power_Anims(bool online);
		void Power_Anims_On(void);
		bool Can_Be_Occupied_By(InfantryClass const * infantry) const;
		bool Can_Occupy_Fire(void) const;
		void Occupy(InfantryClass * infantry);
		int Occupy_Range(void) const;
		void Eject_Occupants(bool const keep_unplaced = false, bool const hunt = false);
		void Kill_Occupants(TechnoClass * assaulter);
		bool Pass_Damage_To_Occupant(int damage, int distance, WarheadTypeClass const * warhead, TechnoClass * source, HouseClass * sourcehouse);
		void Grind(FootClass * object);
		bool Can_Absorb(FootClass const * object) const;
		bool Has_Absorb_Room(FootClass const * object) const;
		void Absorb(FootClass * object);
		bool Release_Passenger(void);
		bool Release_Absorbed(void);
		void Release_Passengers_On_Sale(Cell const * foundation, int cells);
		void Release_Passengers_On_Loss(void);
		void Release_Patients(void);
		bool Takes_Walk_Ins(FootClass const * object) const;
		bool Holds_Absorbed(void) const {return(Class->Is_Absorber() && Held_Cargo().How_Many() > 0);}

		// What this absorber holds: its own cargo, or for a tunnel entrance its owner's hold in the network.
		bool Shows_Storage_Pips(void) const;
		CargoClass & Held_Cargo(void);
		CargoClass const & Held_Cargo(void) const;
		void Release_Tunnel_On_Loss(TechnoClass * source, bool sold);
		bool Can_Bunker(FootClass const * object) const;
		static bool Is_Bunkerable(FootClass const * object);
		bool Blocks_Cell(CellClass const * cell) const;
		void Update_Bunker(void);
		void Bunker_Down(void);
		void Unload_Bunker(void);
		void Empty_Bunker(void);
		void Bunker_Walls_Down_Anims(void);
		void Garrison_AI(void);
		void Release_Allied_Teams(void) const;
		void Set_Garrison_House(HouseClass * newowner);
		void Refresh_Garrison_Anims(void);
		void Power_Anims_Off(void);
		bool Open_Gate(void);
		bool Is_Gate_Open(void) const;
		bool Is_Blocked_By_Occupier(void);
		int Flush_For_Placement(TechnoClass * techno, Cell const & cell);
		void Enable_Cloak_Generator(void);
		void Disable_Cloak_Generator(void);
		void Collapse_Cloak_Field(void);
		void Restart_Overlapping_Cloak_Generators(Cell const & center) const;
		void Disable_Sensor_Array(void);
		void Enable_Sensor_Array(void);

		virtual bool Ready_To_Commence(void) override;
		virtual int Do_MISSION_UNLOAD(void) override;
		bool Takes_Entrants_At_Once(void) const;
		virtual int Do_MISSION_REPAIR(void) override;
		virtual int Do_MISSION_ATTACK(void) override;
		virtual int Do_MISSION_HARVEST(void) override;
		virtual int Do_MISSION_GUARD(void) override;
		virtual int Do_MISSION_GUARD_AREA(void) override;
		virtual int Do_MISSION_CONSTRUCTION(void) override;
		virtual int Do_MISSION_DECONSTRUCTION(void) override;
		virtual int Do_MISSION_MISSILE(void) override;
		virtual int Do_MISSION_OPEN(void) override;
		bool Can_Be_Undeployed(void);
		bool Packs_Up_On_Sale(void) const;
		bool Bomb_Goes_Off_On_Sale(void) const;
		virtual VocType Deploy_Voice(void) const override;
		bool Undeploy_Cell_Ready(Cell const & cell);
		virtual int Apparent_Brightness(int brightness = 1000) const override;
		virtual void Assign_Destination(AbstractClass * target, bool = true) override;
		void Assign_Rally_Point(Cell const & cell);
		AbstractClass * Rally_Point_For(TechnoClass const * techno) const;
		virtual bool Enter_Idle_Mode(bool initial=false,  bool = true) override;
		void Start_Buildup(void);
		virtual void Radar_Track(void) override;
		virtual void Radar_Untrack(void) override;
		virtual void Plot_On_Radar(void) const override;

		bool Clear_Weapons_Factory_Bib(void);

		void Init_Laser_Fence(void);
		void Update_Laser_Fence_Connections(int explode);
		BuildingClass * Find_Laser_Fence_Post(FacingType dir, bool connected, int range);
		static void Init_All_Laser_Fences(void);
		void Connect_Laser_Fence(FacingType dir);
		void Disconnect_Laser_Fence(FacingType dir, bool explode);
		static void Unlimbo_Laser_Fence_Helper(Cell const & cell);
		void Init_Laser_Fence_Frame(void);
		void Toggle_Laser_Fence_Post(bool force);

		int Get_Firestorm_Wall_Frame(void);

		void Begin_Anim(BAnimType anim, bool damaged, int delay = 0, bool garrisoned = true);
		void Begin_Opening_Anims(bool damaged, int delay = 0, bool placed = false);
		int Opening_Damage_Delay(void) const;
		void Freeze_Powered_Anims(bool frozen);
		int Storage_Anim_Level(void) const;
		void Update_Storage_Anims(void);
		void Update_Absorber_Anims(void);
		void Update_Super_Anims(void);
		void Set_Anim_Coords(void);
		void Create_Anim(char const * name, BAnimType anim, bool damaged, int delay);
		void Detach_Anim(AnimClass * anim);
		void End_Anim(BAnimType anim);
		void Return_Bay_Anims_To_Idle(void);
		void Set_Anim_Damage_State(bool damaged);
		bool Is_Damaged_Art(void) const;
		void Set_Anim_Drawer(ConvertClass * drawer, int brightness);
		void Update_Anim_Appearance(void);
		bool Effect_Tint(int & red, int & green, int & blue) const;
		ConvertClass * Tinted_Converter(ConvertClass * converter) const;
		ConvertClass * Anim_Converter(void) const;
		void Update_Temporal_Anims(void);
		void Set_Anim_Translucency(int translucency);
		static bool Anim_Writes_Checked(void);
		void Log_Anim_Write_Difference(char const * what) const;
		bool Anim_Active(BAnimType anim) { return(Anims[anim] != NULL); }
		void Update_Refinery_Smoke_Systems(void);
		void Start_Psi_Warning(void);

		/*
		**	Scenario and debug support.
		*/
#ifdef _DEBUG
		virtual void Debug_Dump(MonoClass *mono) const override;
#endif

		/*
		**	File I/O.
		*/
		static void Read_INI(CCINIClass const & ini);
		static void Write_All(CCINIClass & ini);
		void Write_INI(CCINIClass & ini);

	private:
		void Destroy_Docked_Objects(std::vector<TechnoClass *> const & docked);
		void Start_Destroy_Anim(void);
		void Start_Destroy_Smoke(void);
		void Drop_Debris(AbstractClass * source = NULL);
		AircraftClass * Place_Free_Aircraft(AircraftTypeClass const * type);
		void Dock_Free_Aircraft(AircraftClass * air);
		void Place_Free_Unit(void);
		void Produce_Cash_Startup(void);
		int Exit_Naval_Object(TechnoClass * base);
		int Exit_Aircraft(TechnoClass * base);
		RadioMessageType Receive_Docking(RadioClass * from, intptr_t & param);
		int Exit_Foot(TechnoClass * base, Cell const & wanted);
		int Exit_Weapons_Factory(TechnoClass * base);
		bool Shares_Exit_With(BuildingClass const & other) const;
		int Exit_Vehicle_Door(TechnoClass * base, Cell const & wanted);
		int Exit_Infantry(TechnoClass * base);
		Cell Depot_Exit_Cell(TechnoClass const * vehicle) const;
		int Exit_Refinery(TechnoClass * base);
		int Exit_Structure(TechnoClass * base);
		void Drop_Unplaceable_Node(BaseNodeClass & node);
		void Send_Computer_Unit_To_Guard(TechnoClass * base);
		Coord Door_Coord(Cell const & exitcell) const;
		std::vector<InfantryClass *> Take_Occupants(void);
		bool Place_Beside_Structure(FootClass * who, SpeedType speed, bool keep_unplaced);
		Cell Occupant_Exit_Cell(InfantryClass const * walker, bool keep_unplaced) const;
		struct CapturedDocker {
			TechnoClass * object;
			bool tethered;
		};
		void Grant_Cloak_And_Clear_Spy_Bits(HouseClass * newowner);
		void Announce_Owner_Change(HouseClass * newowner, bool announce);
		std::vector<CapturedDocker> Hand_Over_Occupants(HouseClass * newowner);
		void Abandon_Computer_Production(void);
		void Leave_Yard_And_Lab_Lists(HouseClass * oldowner);
		void Disable_Cloak_Sensor_And_Gap(void);
		void Change_Techno_Owner(HouseClass * newowner, bool announce, bool capture);
		void Enable_Cloak_And_Sensor(void);
		void Update_Capture_Records(HouseClass * oldowner);
		void Cancel_Placement_If_Yard_Lost(HouseClass * oldowner);
		void Take_Over_Production(HouseClass * oldowner, bool capture);
		void Join_Yard_And_Lab_Lists(HouseClass * newowner);

		void Refresh_Factory_Lists(HouseClass * oldowner, HouseClass * newowner);
		void Welcome_Captured_Dockers(std::vector<CapturedDocker> const & dockers);

		/*
		 * This is the scenario INI section that lists the buildings to place upon the map.
		 */
		static char const * const INI_NAME;
};

void Adjust_House_Power(HouseClass * house);
BuildingClass * Find_Unit_Repair_Facility(HouseClass * house, TechnoClass * obj);
BuildingClass const * Linked_Building_Underfoot(TechnoClass const * unit);
bool Is_On_Own_Weapons_Factory(TechnoClass const * unit);
void Cloak_Cell_Occupiers(CellClass * cellptr);


inline BuildingClass * AbstractClass::As_BuildingClass(void)
{
	return(Rtti_Leaf_Cast<BuildingClass>(this, RTTI_BUILDING));
}


inline BuildingClass const * AbstractClass::As_BuildingClass(void) const
{
	return(Rtti_Leaf_Cast<BuildingClass const>(this, RTTI_BUILDING));
}


// Verdict of a laser fence post or firestorm wall on a mover entering its cell: MOVE_NO for an active
// firestorm wall, otherwise nothing, with `skip` set when the building does not block. Shared by
// UnitClass and InfantryClass.
std::optional<MoveType> Fence_Wall_Verdict(BuildingClass const * building, bool & skip);

