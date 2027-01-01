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

#pragma once

#include <string>

#include "abstype.h"
#include "suprkeys.h"
#include "suprphobos.h"

#include "action.hh"
#include "interfacekeys.h"
#include "mouse.hh"
#include "overlay.hh"
#include "super.hh"
#include "voc.hh"
#include "vox.hh"

class BuildingTypeClass;
class HouseClass;
class ObjectClass;
class Cell;
class SuperWeaponTypeClass;
class ShapeSet;
class WeaponTypeClass;

class SuperWeaponTypeClass : public AbstractTypeClass
{
		typedef AbstractTypeClass BASECLASS;

	public:
		SuperWeaponTypeClass(char const * ininame = NULL);
		virtual ~SuperWeaponTypeClass(void) override;

		virtual ClassID Class_ID(void) const override;

		virtual void Serialize(SaveStreamClass & stream) override;
		virtual void Post_Load(void) override;

		virtual RTTIType Fetch_RTTI(void) const override;
		virtual void Compute_CRC(CRCEngine & crc) const override;
		virtual int Fetch_Heap_ID(void) const override;

		virtual bool Read_INI(CCINIClass const & ini) override;

		virtual ActionType What_Action(Cell const & cell, ObjectClass * object);

		// Does aiming this weapon call for a click on the map?
		bool Needs_Target(void) const;

		// May the house fire this weapon at the cell, given the object the cursor is over (NULL for the cell itself)?
		bool Can_Fire_At(HouseClass const * house, Cell const & cell, ObjectClass const * object) const;

		// Does one of the house's enemies' inhibitors cover the cell, and does one of the house's designators (or none are
		// asked for) cover it? Both read the weapon's SW.Inhibitors and SW.Designators lists.
		bool Is_Inhibited_At(HouseClass const * house, Cell const & cell) const;
		bool Has_Designator_At(HouseClass const * house, Cell const & cell) const;

		// Does a structure of this type fire this EM pulse? EMPulse.Cannons decides when it lists any. Otherwise the cannons
		// that grant the weapon fire it, or every cannon when no cannon grants it.
		bool Fires_From(BuildingTypeClass const * type) const;

		// The cursor for an action while this weapon is being aimed; the stock cursor stands when the weapon names none.
		MouseType Mouse_For(ActionType action, MouseType stock) const;

		static SuperWeaponTypeClass * Find_Or_Make(const char * name);
		static SuperWeaponTypeClass * From_Action(ActionType action);

	private:
		ActionType Stock_Action(Cell const & cell, ObjectClass * object);

	public:
		static SuperWeaponType From_Name(char const * name);

	public:
		/*
		 * This is the index of this super weapon type within the super weapon type heap. It
		 * is assigned as the type is created, and is how the weapon is referred to elsewhere.
		 */
		SuperWeaponType HeapID;

		/*
		 * Pointer to the weapon this super weapon delivers. The missile launched by a silo
		 * takes its bullet, warhead, speed and range from it.
		 */
		WeaponTypeClass const * Weapon;

		/*
		 * These are the voice announcements this super weapon makes -- when it has finished
		 * charging, when it starts charging, when the player clicks its cameo before it is
		 * ready, and when it is clicked while its charging is suspended.
		 */
		VoxType VoxRecharge;
		VoxType VoxCharging;
		VoxType VoxImpatient;
		VoxType VoxSuspend;

		/*
		 * This is how long the super weapon takes to charge, expressed in game frames (the
		 * rules express it in minutes). A charge drain weapon measures its active time
		 * against this as well.
		 */
		int RechargeTime;

		/*
		 * This is which hard coded behavior the super weapon delivers -- the ion cannon, the
		 * multi missile, the firestorm defense, and so on. Several rules entries may share
		 * one behavior, so this is not the same thing as the heap identifier.
		 */
		SuperWeaponType Type;

		/*
		 * Pointer to the sidebar cameo artwork, fetched from the mix files by the name in
		 * SidebarImage. A missing shape falls back on the generic icon.
		 */
		ShapeSet const * CameoData;

		/*
		 * Where this super weapon's cameo sorts among the others of its kind on the sidebar,
		 * lowest first.
		 */
		int CameoSortOrder;

		// CameoPriority (Phobos): in Yuri's Revenge's sidebar order, a greater value goes first, before any other rule.
		int CameoPriority;

		/*
		 * The superweapon sidebar keys of Phobos. SuperBarAllow is 1 or 0 as SuperWeaponSidebar.Allow says,
		 * or -1 to follow the rules' AllowByDefault. The house lists hold country indexes: a weapon whose
		 * required list is not empty shows only for those countries, and one whose priority list holds the
		 * player's country comes first in the column.
		 */
		int SuperBarAllow;
		TypeList<int> SuperBarPriorityHouses;
		TypeList<int> SuperBarRequiredHouses;

		/*
		 * This is the mouse action the player performs to aim this super weapon. It decides
		 * the cursor shown over the map and is how the click finds its way back here.
		 */
		ActionType Action;

		// Played where the weapon is fired, and (for the force shield) as its effect starts to fade.
		VocType StartSound;
		VocType SpecialSound;

		/*
		 * Pointer to a building type that must also be standing before this super weapon is
		 * granted. If NULL, then the building that offers the weapon is enough by itself.
		 */
		BuildingTypeClass const * AuxBuilding;

		/*
		 * This is the base file name of the sidebar cameo artwork, defaulting to the name of
		 * the rules section. The cameo is looked up under it whenever the type is read in.
		 */
		TStringID<24> SidebarImage;

		// A PCX picture drawn as the sidebar cameo instead of the SidebarImage shape (Ares SidebarPCX).
		std::string SidebarPCX;

		// The palette file SidebarImage is drawn with, or empty for CAMEO.PAL (Ares SidebarPalette).
		std::string SidebarPalette;

		/*
		 * If this super weapon stays switched on once fired and drains its charge back down
		 * again rather than discharging in an instant, then this flag will be true. The
		 * firestorm defense works this way, which is why it has a charge drain state.
		 */
		bool UseChargeDrain;

		// A computer house whose base lies near the target of this super weapon may raise its force shield.
		bool AIDefendAgainst;

		/*
		 * If this super weapon needs power in order to charge, then this flag will be true.
		 * An owner short of power suspends the charging rather than losing the weapon.
		 */
		bool IsPowered;

		/*
		 * If this super weapon is charged by hand rather than by the passage of time, then
		 * this flag will be true. Its timer is left stopped when the weapon is granted and
		 * after every firing, so something else must decide when it becomes ready.
		 */
		bool IsManualControl;

		// The match's superweapons option withholds this weapon's building when this is set.
		bool IsDisableableFromShell;

		/*
		 * How long the sidebar tab of this super weapon flashes once it is ready. -1 flashes it for
		 * as long as the weapon is ready, and 0 never flashes it. A positive count is measured from
		 * the frame a recharge finished (SuperClass::Should_Flash_Tab).
		 */
		int FlashSidebarTabFrames;

		/*
		 * A PreClick weapon's shot only picks the cells for the PostClick weapon whose
		 * PreDependent names its Type, and stays ready until that weapon fires. A PostClick
		 * weapon fires whether or not it is present or charged.
		 */
		bool IsPreClick;
		bool IsPostClick;

		// Does every player see this weapon's countdown in the corner of the battlefield while its owner holds it?
		bool IsShowTimer;
		SuperWeaponType PreDependent;

		/*
		 * The target radius, in cells, drawn around the cursor while the weapon is aimed (Range=).
		 * LineMultiplier= is how many rings per cell are drawn across that radius; below one, a single ring.
		 */
		float Range;
		int LineMultiplier;

		// The keys Ares adds to a superweapon (SW.*, Money.Amount, EVA.*, Message.*, Text.* and the per-behavior keys).
		SuperWeaponKeys Keys;

		// The keys Phobos adds to a superweapon (LimboDelivery.*, SW.Next, SW.Link, Detonate.*, Convert.* and others).
		PhobosSuperKeys PhobosKeys;
		SuperInterfaceKeys InterfaceKeys;

		// Does any superweapon type in the rules behave as a Battery? Power calculations skip their search when none does.
		static bool BatteryTypesExist;

		// May the house's computer rules fire this weapon at the cell, by SW.AIRequiresTarget, SW.AIRequiresHouse and the target rules?
		// picks_empty_cell is true for a targeting mode that aims at empty ground, which SW.AIRequiresHouse does not apply to.
		bool Fits_AI_Target(HouseClass const * house, Cell const & cell, bool picks_empty_cell = false) const;

		// Is this weapon's Type a name the engine does not know and do its Phobos keys add no effect, so that firing it does nothing?
		bool Has_Unknown_Type(void) const {return(Type == SUPER_NONE && !PhobosKeys.Has_Effects());}
};

SuperWeaponType Special_From_Name(char const * name);
