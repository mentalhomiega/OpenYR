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
#include "interfacekeys.h"
#include "paragroup.h"
#include "typelist.h"

#include "rgb.h"
#include "side.hh"

#include <string>

class BuildingTypeClass;
class UnitTypeClass;
class InfantryTypeClass;


class SideClass : public AbstractTypeClass
{
		typedef AbstractTypeClass BASECLASS;

	public:
		SideClass(char const * ininame = NULL);
		virtual ~SideClass() override;

		virtual ClassID Class_ID(void) const override;

		/*
		**	Query functions.
		*/
		virtual void Serialize(SaveStreamClass & stream) override;

		virtual RTTIType Fetch_RTTI(void) const override {return(RTTI_SIDE);}
		virtual void Compute_CRC(CRCEngine &) const override;

		static SideType From_Name(char const * name);

		/*
		 * The place a side holds in the [Sides] list, counting from zero, or -1 when the side is
		 * none or no entry lists it. gamemd's HouseTypeClass::SideIndex counts it the same way, and
		 * the survivor divisor and the crew both follow it.
		 */
		static int Place_In_Sides(SideType side);

		/*
		 * The number that names this side's sidebar archives (SIDEC<n>MD.MIX, SIDEC<n>.MIX and
		 * SIDENC<n>.MIX), from the side's own section or, without one, from the side's place in the
		 * list. The third side shares the archives of the second, as Yuri's Revenge does.
		 */
		int Sidebar_Archive_Number(void) const;

		/*
		 * Does the side draw its radar logo from the Yuri files (RADARY.SHP and RADARYURI.PAL)? The
		 * side's own section decides; without a setting only the third side does.
		 */
		bool Uses_Yuri_File_Names(void) const;

		/*
		 * The survivors and the disguise of this side: the side's own section when it names one,
		 * otherwise the rules' key for the side's place in the list. A side whose place the rules
		 * give no key falls back to the rules' technician and engineer, and to the third side's disguise.
		 */
		InfantryTypeClass const * Crew_Type(void) const;
		InfantryTypeClass const * Engineer_Type(void) const;
		InfantryTypeClass const * Technician_Type(void) const;
		InfantryTypeClass const * Disguise_Type(void) const;

		/*
		 * The survivor divisor for buildings of this side: the side's own section, else the rules'
		 * key for the side's place in the list, or 0 (no survivors) for a place with none.
		 */
		int Survivor_Divisor(void) const;

		/*
		 * The announcer voice the side speaks in, as a name in the EVA file: the side's own tag, else
		 * Allied for the first side, Russian for the second and Yuri for any later one. An empty name
		 * means the side has no announcer.
		 */
		std::string Eva_Voice_Name(void) const;

		/*
		 * The colour the modern in-game interface frames this side's panel in: the side's own
		 * Hud.Color, else the hue of the colour scheme of the side's first country. Returns false,
		 * leaving the colour untouched, when the side sets none and has no country with a coloured
		 * scheme.
		 */
		bool Hud_Color(RGBClass & color) const;

		virtual bool Read_INI(CCINIClass const & ini) override;

		/*
		 * Reads only the keys that dress the side's interface, which Read_INI reads too. It draws no
		 * object ID, so it is safe for one machine to call it for its own player's side.
		 */
		void Read_Presentation_INI(CCINIClass const & ini);

	public:
		/*
		 * These are the house types that belong to this side, listed by heap index. The
		 * list is kept in step with each house type's own Side field.
		 */
		TypeList<int> Houses;

		// The keys that Phobos adds for what the player of this side sees on the screen.
		SideInterfaceKeys InterfaceKeys;

		/*
		 * The place this side has in the [Sides] list that the rules read (see Place_In_Sides), or -1
		 * until the list names it.
		 */
		int ListPosition;

		/*
		 * The base building the computer does when it plays for this side, read from the
		 * section carrying the side's own name. The first two sides inherit the rules' GDI and
		 * Nod keys as each file sets them; a side naming no plant falls back to the role lists.
		 */
		BuildingTypeClass const * RegularPowerPlant;
		BuildingTypeClass const * AdvancedPowerPlant;
		BuildingTypeClass const * PowerTurbine;
		UnitTypeClass const * HunterSeeker;
		TypeList<BuildingTypeClass const *> AIWallTowers;
		double AIBaseDefenseCoefficient;
		double AIWallDefense;
		double AIWallDefenseCoefficient;
		bool IsAIBuildsWalls;
		int AIBaseDefensePlaceholders;
		bool IsAIBaseDefensesWithWalls;

		/*
		 * Interface and survivor keys read from the side's own section. SidebarMixFileIndex is 0 and
		 * SidebarYuriFileNames, SurvivorDivisor are -1 until the section sets them.
		 */
		int SidebarMixFileIndex;
		int SidebarYuriFileNames;
		bool IsToolTipColor;
		int ToolTipColor[3];
		std::string MessageTextColor;
		std::string EvaTag;
		InfantryTypeClass const * Crew;

		// The side's own ParaDrop.Types, ParaDrop.Num and ParaDrop.Aircraft (Ares); what is left out follows the rules.
		ParaDropList ParaDrop;
		InfantryTypeClass const * Engineer;
		InfantryTypeClass const * Technician;
		InfantryTypeClass const * DefaultDisguise;
		int SurvivorDivisor;

		/*
		 * The interface colour from the side's own Hud.Color key; IsHudColor is false until the
		 * section sets it.
		 */
		bool IsHudColor;
		int HudColor[3];

		/*
		 * The theme a multiplayer match plays while it loads for a player of this side, from the
		 * side's own section. Empty leaves the loading screen as it was.
		 */
		std::string LoadingTheme;

		// The theme of the page with which a mission starts when neither the mission nor MISSIONMD.INI names one (Phobos BriefingTheme).
		// A saved game does without it, as the rules are read again for the next mission.
		std::string BriefingTheme;

		/*
		 * The pictures of the superweapon sidebar (SuperWeaponSidebar.OnPCX, .OffPCX, .TopPCX, .CenterPCX
		 * and .BottomPCX of the side's own section): the toggle button when the column is shown and when it
		 * is hidden, and the top, repeated middle and bottom of each column's backing. An empty name leaves
		 * that part out.
		 */
		std::string SuperBarOnPCX;
		std::string SuperBarOffPCX;
		std::string SuperBarTopPCX;
		std::string SuperBarCenterPCX;
		std::string SuperBarBottomPCX;

		/*
		 * The score screens' art and music from the side's own section. An empty name leaves the
		 * side's stock art, or the SCORE theme.
		 */
		std::string MultiplayerScoreBackground;
		std::string MultiplayerScorePalette;
		std::string MultiplayerScoreBars;
		std::string MultiplayerScoreWinTheme;
		std::string MultiplayerScoreLoseTheme;
		std::string CampaignScoreBackground;
		std::string CampaignScoreAnimation;
		std::string CampaignScorePalette;
		std::string CampaignScoreTransition;
		std::string CampaignScoreUnderParTheme;
		std::string CampaignScoreOverParTheme;

		// The banner shown over the tactical view when a mission or match is won or lost (Ares GraphicalText.Image and
		// GraphicalText.Palette). An empty name leaves GRFXTXT.SHP and GRFXTXT.PAL.
		std::string GraphicalTextImage;
		std::string GraphicalTextPalette;

		// The base defenses a computer player of this side plans and its per-difficulty limit on them, or empty for the
		// [AI] and [General] lists of the side's place in [Sides] (Ares AI.BaseDefenses, AI.BaseDefenseCounts).
		TypeList<BuildingTypeClass const *> AIBaseDefenses;
		TypeList<int> AIBaseDefenseCounts;
};
