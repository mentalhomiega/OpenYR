/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "win.h"

#include <optional>
#include <string>

class SaveFileClass;

enum {
	PIDSI_SCEN_DESCRIP = 2,
	PIDSI_PLAYER_HOUSE = 3,
	// Nothing writes a player name; the identifiers stay reserved because the property set
	// this table replaced numbered them.
	PIDSI_PLAYER_NAME1 = 4,
	PIDSI_PLAYER_NAME2 = 8,
	PIDSI_G_VERSION = 9,
	PIDSI_G_PLAY_TIME = 10,
	PIDSI_G_START_TIME = 12,
	PIDSI_LAST_SAVE_TIME = 13,
	PIDSI_INTERNAL_VER = 16,
	PIDSI_EXEC_NAME = 18,

	PIDSI_SCENARIO_NUM = 100,
	PIDSI_CAMPAIGN_NUM,
	PIDSI_GAME_TYPE,
	PIDSI_MODS,
	PIDSI_SAVE_REVISION,
	PIDSI_ARMOR_TYPES,
	PIDSI_CAMPAIGN_NAME,
};

class SaveVersionInfo
{
	public:
		// The room kept for the mod list, terminator included; a longer list is cut to fit.
		enum { MODS_LENGTH = 1024 };
		enum { DESCRIPTION_LENGTH = 128 };

		/*
		 * The layout of the game state this build saves and loads. Raise it by one with every
		 * change to what a save holds, such as a member added to a Serialize or a saved array
		 * resized; a build refuses a save of a revision it does not read before reading its state.
		 */
		static constexpr int REVISION = 191;

		// Whether this build loads a save of the revision: its own; 190, which holds none of the members read from
		// COMPUTER_AI_REVISION on, the Computer AI setting and those of the Phobos triggers and scripts; and 189, which
		// also differs in how many houses the kill counts cover (Serialize_House_Counts) and holds none of the rule data
		// that RulesClass::Serialize reads from 190 on. Another raise of REVISION ends that unless this says otherwise.
		static constexpr bool Reads_Revision(int revision) {return(revision == REVISION || (REVISION == 191 && (revision == 190 || revision == 189)));}

		SaveVersionInfo(void);

		void Set_Version(int num);
		int Get_Version(void);

		void Set_Internal_Version(int num);
		int Get_Internal_Version(void) const;

		void Set_Scenario_Description(const char * desc);
		const char * Get_Scenario_Description(void);

		void Set_Player_House(const char * name);
		const char * Get_Player_House(void);

		void Set_Campaign_Number(int num);
		int Get_Campaign_Number(void);

		void Set_Scenario_Number(int num);
		int Get_Scenario_Number(void);

		void Set_Executable_Name(const char * name);
		const char * Get_Executable_Name(void);

		void Set_Start_Time(FILETIME &time);
		FILETIME Get_Start_Time(void);

		void Set_Play_Time(FILETIME &time);
		FILETIME Get_Play_Time(void);

		void Set_Last_Time(FILETIME &time);
		FILETIME Get_Last_Time(void);

		void Set_Game_Type(int id);
		int Get_Game_Type(void);

		void Set_Mods(const char * list);
		const char * Get_Mods(void) const;
		bool Has_Mods(void) const;

		void Set_Campaign_Name(std::optional<std::string> const & name);
		std::optional<std::string> const & Get_Campaign_Name(void) const;

		void Set_Armor_Types(std::optional<std::string> const & text);
		std::optional<std::string> const & Get_Armor_Types(void) const;

		void Set_Revision(int num);
		int Get_Revision(void) const;
		bool Is_Readable_Revision(void) const;
		bool Is_Expected_Version(unsigned int expected) const;
		bool Can_Load(unsigned int expected) const;

		void Save(SaveFileClass & file) const;
		bool Load(SaveFileClass const & file);

	private:
		/*
		 * This is the version of the game that wrote the save. A file whose version the
		 * running build does not recognize is never offered to the player.
		 */
		int InternalVersion;

		/*
		 * This is the revision of this information block itself, as opposed to the version
		 * of the game that wrote it, which is kept in InternalVersion.
		 */
		int Version;

		/*
		 * This is the description the player gave the save, as shown in the load dialog.
		 */
		char ScenarioDescription[DESCRIPTION_LENGTH];

		/*
		 * This is the given name of the house the player was commanding, recorded so the
		 * side a save belongs to can be told without reading the game itself back in.
		 */
		char PlayerHouse[64];

		/*
		 * These pin down the mission the save was made in, and a campaign number of -1
		 * means the game was not part of a campaign at all.
		 */
		int CampaignNumber;
		int ScenarioNumber;

		/*
		 * This is the name of the program that wrote the save, so a file can be traced back
		 * to what produced it rather than merely to a version number.
		 */
		char ExecutableName[260];

		/*
		 * These are the times recorded with the save -- when the game was begun, how long
		 * it has been played, and when it was last written out.
		 */
		FILETIME StartTime;
		FILETIME PlayTime;
		FILETIME LastSaveTime;

		/*
		 * This is the kind of session the save was made in, and the one it is restored into.
		 */
		int GameType;

		/*
		 * This is the list of mods that were in force when the save was made, as their
		 * folders' own names. HasMods is false for a save written before saves recorded
		 * them, which says nothing about the mods it was made with.
		 */
		char Mods[MODS_LENGTH];
		bool HasMods;

		// The declared armor types as Armor_Types_To_Text gives them, or nothing for a save written before saves
		// recorded them. The listing holds them, so the revision of the game state did not have to change.
		std::optional<std::string> ArmorTypes;

		// The campaign as Campaign_Save_Name gives it, or nothing for a save written before saves recorded it. The number
		// is only the campaign's place in the list, which another choice of mission packs changes.
		std::optional<std::string> CampaignName;

		/*
		 * This is the layout revision of the game state the save holds. It is 0 for a save
		 * written before saves recorded one, and no build writes 0.
		 */
		int Revision;
};
