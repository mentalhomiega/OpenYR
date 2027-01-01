/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "autosave.h"
#include "matchsaves.h"
#include "mpload.h"

#include <future>
#include <string>

class FileEntryClass;

/*
 * The save and load policy of a running game: when a save is written and under which name,
 * and how every machine of a network match agrees to load one. Serialization stays in
 * saveload.cpp.
 */
class SaveManagerClass
{
	public:

		// Which line a completed request leaves in the message list.
		enum class NoticeType {
			None,       // the caller reports the outcome itself
			Requested,  // a save the player asked for
			Automatic,  // a save the game asked for, reported in place of its announcement
			Trigger,    // a save that Save Game of Phobos asked for, reported likewise with the game's own texts
		};

		AutosaveClass Autosave;
		MultiplayerLoadClass MultiplayerLoad;

		bool Request_Save_Game(char const * file_name, char const * descr, bool quiet, NoticeType notice);
		void Request_Quick_Save(void);

		// Asks for a timed save at the next frame boundary. A text takes the place of the slot's number in the description.
		void Request_Trigger_Save(std::string const & text);

		// The file the running game's quick save is written to and read from.
		std::string Quick_Save_File(void) const;

		// Whether a quick save or load may run: a campaign or skirmish game in play that is not being won or lost, with the
		// player's input unlocked.
		static bool Quick_Save_Allowed(void);

		// Starts watching a mission for completed objectives, each of which is saved while the setting is on. Call it when a
		// mission starts, with is_start, and when a saved game is loaded.
		void Begin_Objective_Saves(bool is_start);

		// Waits until the last timed or objective save of a game without other machines is on disk. Call it before reading saves.
		void Finish_Automatic_Save(void);

		// What a save of the running game is called: the map's name in a skirmish, else the scenario's.
		static std::string Save_Title(void);

		// Remembers that the file holds the mission being played, so that a save under a name the player typed is found too.
		void Note_Mission_Save(char const * file_name);

		// The newest save of the campaign mission being played: one this run wrote or read, or one named after the mission.
		bool Find_Mission_Save(FileEntryClass & found);

		// Gives the quick and timed saves of total conversions their own names and picks the timed saves' first slots. Call it
		// once when the game starts, unless a launch file gives the slots.
		void Prepare_Save_Files(void);
		bool Request_Multiplayer_Save(bool timed, NoticeType notice);
		void Post_Save_Notice(int text);
		void Note_Different_Mods(char const * saved, char const * active);

		void Reset_Multiplayer_Save_State(void);
		void Disable_Multiplayer_Saving(void);
		bool Is_Multiplayer_Saving_Allowed(void) const;
		void Multiplayer_Saves_Begin_Match(bool resumed);

		// The timed saves of the next match against other machines: the frames between two, which every machine must be given
		// alike, and how many are kept, or zero to keep every one.
		void Set_Match_Autosave(int frames, int keep);

		// What the lockstep found out about the match's saves. Queue_AI_Multiplayer calls these.
		void Note_Frame_Checksum(int frame, unsigned int checksum) {MatchSaves.Note_Checksum(frame, checksum);}
		void Note_Agreed_Frame(int frame) {MatchSaves.Agree(frame);}
		void Note_Out_Of_Sync(bool start_differs);

		// The saves of the match this machine can load with the others, newest first.
		std::vector<MatchSaveType> Loadable_Match_Saves(void) const {return(MatchSaves.Loadable());}
		bool Is_Match_Save_Offered(int slot) const;

		// Waits until the file of the match's last save is on disk.
		void Finish_Match_Save(void);

		bool Multiplayer_Load_Is_Allowed(void) const;
		bool Multiplayer_Load_Prompt(void);
		bool Multiplayer_Load_Request(int slot);
		void Multiplayer_Load_Receive(int slot, MatchSaveIDType const & id);
		bool Multiplayer_Load_Is_Pending(void) const;
		bool Multiplayer_Load_Is_In_Progress(void) const;
		void Multiplayer_Load_Unseat(int index);

		// The frame-boundary save and load work, in the order the main loop ran it.
		void Service(void);

	private:

		void Autosave_Service(void);
		void Quick_Save_Service(void);
		void Objective_Save_Service(void);
		void Write_Automatic_Save(std::string const & file_name, std::string const & description, NoticeType notice);
		void Process_Pending_Save_Game(void);
		void Record_Save_Outcome(NoticeType notice, bool saved);
		std::string TriggerSaveText;
		void Post_Pending_Notice(void);
		void Process_Pending_Load_Game(void);
		bool Perform_Multiplayer_Load(char const * file_name);
		void Write_Spawn_Copy(void);
		void Drop_Unagreed_Match_Saves(void);
		void Drop_Match_Save(int slot);

		bool MultiplayerSavingAllowed = true;
		bool MultiplayerSavePending = false;
		bool MultiplayerSaveTimed = false;
		bool MultiplayerLoadInProgress = false;
		bool MultiplayerLoadMissing = false;
		bool SpawnCopyPending = false;
		NoticeType PendingSaveNotice = NoticeType::None;

		MatchSavesClass MatchSaves;
		int MatchSavesKept = 0;
		int LoadedMatchSave = -1;

		// The write of the match's last save. Collecting the state holds the match up on every machine; the disk need not.
		std::future<bool> MatchSaveWrite;
		int MatchSaveSlot = -1;
		NoticeType MatchSaveNotice = NoticeType::None;
		bool QuickSaveRequested = false;

		// The name of the objective completed last that no save has been made for, while a save is not allowed.
		std::string PendingObjective;

		// Is the save at the start of a mission (SaveGameOnScenarioStart of Phobos) still to come?
		bool IsStartSavePending = false;

		// The write of the last timed or objective save of a game without other machines, its file and the scenario it is of.
		std::future<bool> AutomaticSaveWrite;
		std::string AutomaticSaveFile;
		std::string AutomaticSaveScenario;
		NoticeType AutomaticSaveNotice = NoticeType::None;

		// The outcome the frame boundary still owes the message list.
		NoticeType OutcomeNotice = NoticeType::None;
		bool OutcomeSaved = false;

		// The line a load made under a different set of mods still owes the message list.
		std::string ModsNotice;

		// The last save of a mission written or read, the mission it is of and when the file was written.
		std::string NotedSaveFile;
		std::string NotedSaveMission;
		unsigned long long NotedSaveTime = 0;
};

extern SaveManagerClass SaveManager;
