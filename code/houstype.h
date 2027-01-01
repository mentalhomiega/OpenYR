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

#include "abstype.h"
#include "effecttype.h"
#include "keytable.h"
#include "paragroup.h"

#include "house.hh"
#include "side.hh"
#include "typelist.h"

#include <string>
#include <vector>

class AircraftTypeClass;
class BuildingTypeClass;
class CCINIClass;
class InfantryTypeClass;
class UnitTypeClass;

/**********************************************************************
**	Each house has certain unalienable characteristics. This structure
**	elaborates these.
*/
class HouseTypeClass : public AbstractTypeClass
{
		typedef AbstractTypeClass BASECLASS;

	public:

		/*
		**	This is the house number (enum). This is a unique identification
		**	number for the house.
		*/
		HousesType HeapID;
		HousesType House;

		/*
		 * This is the side this house fights for, expressed as an index into the Sides list.
		 * The house is added to that side's roster as the rules are read, and the side then
		 * decides such things as which music it may play. If SIDE_NONE, then it belongs to
		 * no side.
		 */
		SideType Side;

		/*
		**	This points to the default remap table for this house.
		*/
		int Scheme;

		/*
		**	This controls the various general adjustments to the house owned
		**	unit and building ratings. The default value for these ratings is
		**	a fixed point number of 1.0.
		*/
		double FirepowerBias;
		double GroundspeedBias;
		double AirspeedBias;
		double ArmorBias;
		double ROFBias;
		double CostBias;
		double BuildSpeedBias;

		// Scales the credits this country earns from delivered ore.
		double IncomeMult;

		// Scale the prices this country pays for infantry, vehicles, aircraft, structures and
		// BuildCat=Combat structures.
		double CostInfantryMult;
		double CostUnitsMult;
		double CostAircraftMult;
		double CostBuildingsMult;
		double CostDefensesMult;

		// Divide the damage this country's infantry, vehicles, aircraft, structures and
		// BuildCat=Combat structures take.
		double ArmorInfantryMult;
		double ArmorUnitsMult;
		double ArmorAircraftMult;
		double ArmorBuildingsMult;
		double ArmorDefensesMult;

		// Scale the top speed of this country's infantry, vehicles and aircraft.
		double SpeedInfantryMult;
		double SpeedUnitsMult;
		double SpeedAircraftMult;

		// Scale the time this country takes to build infantry, vehicles, aircraft, structures and
		// BuildCat=Combat structures.
		double BuildTimeInfantryMult;
		double BuildTimeUnitsMult;
		double BuildTimeAircraftMult;
		double BuildTimeBuildingsMult;
		double BuildTimeDefensesMult;

		/*
		**	This is the filename suffix to use when creating a house specific
		**	file name. Longer suffixes such as "Allied" are kept whole, up to
		**	31 characters.
		*/
		char Suffix[32];

		/*
		**	This is a unique ASCII character used when constructing filenames. It
		**	serves a similar purpose as the "Suffix" element, but is only one
		**	character long.
		*/
		char Prefix;

		/*
		 * If this house may be picked as a country by a player setting up a multiplayer or
		 * skirmish game, then this flag will be true. It is what keeps the story only houses
		 * out of the country lists offered in the lobby.
		 */
		bool IsMultiplay;

		/*
		 * If this house takes no part in the multiplayer contest, then this flag will be
		 * true. A passive house is not treated as an opponent -- it is left out of the
		 * victory test and the score screen, and the computer players will not hunt for it.
		 */
		bool IsMultiplayPassive;

		// RandomSelectionWeight (Ares): this country's share of a random country pick among the Multiplay=yes ones; 0 never.
		int RandomSelectionWeight;
		// AIRandomSelectionWeight (Ares): the same share for a computer player's country, below 0 for RandomSelectionWeight.
		int AIRandomSelectionWeight;

		// Degrades (Ares): 1 or 0 when written; -1 leaves low-power wear to all but MultiplayPassive countries.
		int Degrades;

		// CanBeDriven (Ares): 1 or 0 as the country says, or -1 to follow MultiplayPassive.
		signed char CanBeDriven;

		/*
		 * Interface files and labels of the country, from its own section: the loading screen's
		 * picture, palette, text labels and text color scheme, the flag shown beside its player's
		 * name, and where the country sits in the lobby's country list. An empty name or a
		 * ListIndex of 100 means the country takes the loading screen, flag and place the stock
		 * rules give it.
		 */
		std::string LoadScreenFile;
		std::string LoadScreenPalette;
		std::string LoadScreenWideFile;
		std::string LoadScreenWidePalette;
		std::string LoadScreenName;
		std::string LoadScreenSpecialName;
		std::string LoadScreenBrief;
		std::string LoadScreenColor;
		std::string FlagFile;

		/*
		 * More interface keys of the country: the music a multiplayer match plays while it loads,
		 * the label of the status text for the lobby's country list, and the files for taunts and
		 * for the observer's flag and background. An empty name means the key is unset. The taunt
		 * and observer files are read but nothing draws or plays them.
		 */
		std::string LoadingTheme;
		std::string StatusText;
		std::string TauntFile;
		std::string ObserverFlagFile;
		std::string ObserverBackgroundFile;
		bool IsObserverFlagAltPalette;
		int ListIndex;

		// Whether destroying this country's objects pays bounty (Ares GivesBounty).
		bool IsGivesBounty;

		/*
		 * If a wall may be credited to this house, then this flag will be true. A wall
		 * section belongs to whichever wall owning house has a building nearest it, so a
		 * house without this flag never inherits the walls around it.
		 */
		bool IsWallOwner;

		/// Unused
		bool IsSmartAI;

		// Ares StartInMultiplayer.WithConst: a multiplayer start gives the country a built construction yard in place
		// of its base unit. It only matters when a match starts, so it is not saved.
		bool IsStartWithConst;

		// The country this one is based on, set by ParentCountry= or by a house taking its
		// Country=, or HOUSE_NONE for a country that stands alone. Trigger house lookups read
		// it, so a loaded game must carry it.
		HousesType ParentCountry;

		// A house of this country makes each new object of a listed type a veteran. The lists
		// come from VeteranInfantry=, VeteranUnits= and VeteranAircraft=.
		TypeList<InfantryTypeClass const *> VeteranInfantry;
		TypeList<UnitTypeClass const *> VeteranUnits;
		TypeList<AircraftTypeClass const *> VeteranAircraft;

		// VeteranBuildings (Ares): a house of this country makes each new structure of a listed type a veteran.
		TypeList<BuildingTypeClass const *> VeteranBuildings;

		// VeteranDefenses (Phobos): the same for structures with BuildCat=Combat. A country with the key has those out of
		// VeteranBuildings no longer count.
		TypeList<BuildingTypeClass const *> VeteranDefenses;
		bool Is_Veteran_Structure(BuildingTypeClass const & type) const;

		// The power plants the computer builds for a house of this country (Ares AI.PowerPlants). Empty follows the side.
		TypeList<BuildingTypeClass const *> AIPowerPlants;

		// The country's own ParaDrop.Types, ParaDrop.Num and ParaDrop.Aircraft (Ares); what is left out follows the side.
		ParaDropList ParaDrop;

		// The AttachEffect.* keys (Phobos): the effects every object of a house of this country gets on itself, with their
		// durations and delays. A country based on another does not take them from it.
		EffectAttachRules EffectAttach;
		// AttachEffect.AttachOnOwnerChange (Phobos): 1 or 0 when set, -1 for [General] AttachEffects.AttachOnOwnerChange.
		int AttachEffectAttachOnOwnerChange = -1;
		// RevealHouses (Phobos): who sees what the objects of a house of this country see.
		KeyTable::MaybeHouses RevealHouses;

		//------------------------------------------------------------------------
		HouseTypeClass(char const * ininame = NULL);
		virtual ~HouseTypeClass() override;

		virtual ClassID Class_ID(void) const override;


		virtual void Serialize(SaveStreamClass & stream) override;

		bool Can_Be_Driven(void) const {return(CanBeDriven < 0 ? IsMultiplayPassive : CanBeDriven != 0);}

		virtual RTTIType Fetch_RTTI(void) const override;
		virtual void Compute_CRC(CRCEngine &) const override;
		virtual int Fetch_Heap_ID(void) const override;

		static HousesType From_Name(char const * name);
		static void Prepare_RA2_Numbering(CCINIClass const & scenario);
		static bool RA2_Numbering_Loaded(void);
		static HousesType From_RA2_Number(HousesType number);
		static bool Set_RA2_Numbering(bool enabled);

		/*
		 * The countries a lobby offers, in the order it lists them: the countries a player can pick
		 * (Multiplay=yes), by ListIndex and then by place in the rules, without any whose ListIndex is
		 * negative. Each entry is an index into HouseTypes.
		 */
		static std::vector<int> Lobby_Countries(void);
		static void One_Time(void);
		static HouseTypeClass * Find_Or_Make(char const * ininame);

		HousesType Root_Country(void) const;
		void Inherit_Country(HouseTypeClass const & parent);
		void Inherit_Side(HouseTypeClass const & parent);
		void Inherit_Lists(HouseTypeClass const & country);

		virtual bool Read_INI(CCINIClass const & ini) override;
};
