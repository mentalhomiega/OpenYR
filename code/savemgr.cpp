/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "collectedsave.h"
#include "playerdisplay.h"
#include "replay.h"
#include "savemgr.h"

#include "_deploymentconfig.h"
#include "_map.h"
#include "_rules.h"
#include "_ui.h"
#include "_wsproto.h"
#include "campaignname.hh"
#include "cinematic.h"
#include "ccfile.h"
#include "data.h"
#include "deploymentconfig.h"
#include "dbgprint.h"
#include "desyncdlg.h"
#include "gamedirs.h"
#include "globals.h"
#include "goptions.h"
#include "house.h"
#include "ipxmgr.h"
#include "language/language.h"
#include "loaddlg.h"
#include "modinstall.h"
#include "missionobjectives.h"
#include "mods.h"
#include "msgbox.h"
#include "nettiming.h"
#include "netdlg.h"
#include "netglobal.h"
#include "phobosplayer.h"
#include "rawfile.h"
#include "rules.h"
#include "saveload.h"
#include "savefile.h"
#include "savever.h"
#include "scenario.h"
#include "session.h"
#include "spawner.h"
#include "stimer.h"
#include "strutil.h"
#include "ui/screens/waitbox/uiwaitbox.h"
#include "ui/uienginehost.h"
#include "ui/uishell.h"
#include "watchtable.h"
#include "wsproto.h"

#include "dialog.hh"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <future>
#include <string>
#include <utility>
#include <vector>


static AutosaveClass::KindType Single_Player_Kind(void)
{
	return(Session.Type == GAME_NORMAL ? AutosaveClass::KindType::Campaign : AutosaveClass::KindType::Skirmish);
}


// The total conversion whose saves this game's quick and timed saves are kept with, or empty for Yuri's Revenge. A client that
// launched the game looks for the plain names, whatever the mods.
static std::string Save_Game_Owner(void)
{
	if (!Spawner_Is_Active()) {
		for (ModClass const & mod : Active_Mods()) {
			if (mod.Kind == ModKindType::TOTAL) {
				return(Mod_Folder_Own_Name(mod.Folder));
			}
		}
	}
	return(std::string());
}


// Not 0: every other notice takes that, and so does a chat line from the first house.
static constexpr int SAVE_ANNOUNCEMENT_ID = -1;


// The frames the game runs in a second at the player's speed, which turns the frames that pass into play time.
static double Autosave_Frames_Per_Second(void)
{
	if (Session.Type == GAME_NORMAL || Session.Type == GAME_SKIRMISH) {
		return(NetTiming::Frames_Per_Second(NetTiming::Solo_Frame_Period(Options.GameSpeed, Session.Type == GAME_NORMAL, Options.ClassicGameSpeeds)));
	}
	return(AutosaveClass::NORMAL_FRAMES_PER_SECOND);
}


void SaveManagerClass::Service(void)
{
	Autosave_Service();
	Quick_Save_Service();
	Objective_Save_Service();
	Process_Pending_Save_Game();
	if (MatchSaveWrite.valid() && MatchSaveWrite.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
		Finish_Match_Save();
	}
	if (AutomaticSaveWrite.valid() && AutomaticSaveWrite.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
		Finish_Automatic_Save();
	}
	Post_Pending_Notice();
	Process_Pending_Load_Game();
}


static int Save_Message_Timeout(void)
{
	return(int(Rule->MessageDelay * TICKS_PER_MINUTE));
}


static void Add_Save_Message(int id, int text)
{
	Session.Messages.Add_Message(NULL, id, Fetch_String(text), House_Display_Scheme(PlayerPtr),
		TextPrintType(TPF_6PT_GRAD|TPF_USE_GRAD_PAL|TPF_FULLSHADOW), Save_Message_Timeout());
	Map.Flag_To_Redraw();
}


/// <summary>
/// Reports the outcome of a save, or why one was refused, in the message list.
/// </summary>
void SaveManagerClass::Post_Save_Notice(int text)
{
	Add_Save_Message(0, text);
}


/// <summary>
/// Queues a line for the message list naming the mods a just-loaded save was made with and
/// the mods in force now. The line is posted at the next frame boundary if a scenario is in
/// play there, and dropped otherwise.
/// </summary>
/// <param name="saved">The mods the save records, comma separated; empty when there were none.</param>
/// <param name="active">The mods in force now, in the same form.</param>
void SaveManagerClass::Note_Different_Mods(char const * saved, char const * active)
{
	char buffer[200];
	std::snprintf(buffer, sizeof(buffer), "This save was made with mods: %s. Mods in force now: %s.",
		*saved != '\0' ? saved : "none", *active != '\0' ? active : "none");
	ModsNotice = buffer;
}


/// <summary>
/// Accepts a save request at the boundary shared by every engine caller.
/// Solo and skirmish games save immediately. A game against other machines names its own
/// saves, so there the request becomes the match's next numbered save.
/// </summary>
/// <returns>Returns true when the save completed or the multiplayer request was accepted.</returns>
bool SaveManagerClass::Request_Save_Game(char const * file_name, char const * descr, bool quiet,
	NoticeType notice)
{
	if (file_name == NULL || descr == NULL) return(false);

	if (Session.Type == GAME_NORMAL || Session.Type == GAME_SKIRMISH) {
		// An older state that is still being written would get the later file time, and count as the last save.
		Finish_Automatic_Save();
		bool saved = Save_Game(file_name, descr);
		Record_Save_Outcome(notice, saved);
		return(saved);
	}
	return(Request_Multiplayer_Save(quiet, notice));
}


/// <summary>
/// Accepts a request for the match's next numbered save, which every machine makes on the same frame. It is held until the
/// frame has finished retiring dead objects. A timed save is written without the saving box; the first request of a frame
/// settles that and what the save reports.
/// </summary>
bool SaveManagerClass::Request_Multiplayer_Save(bool timed, NoticeType notice)
{
	if (!MultiplayerSavingAllowed && !(timed && MatchSavesKept > 0)) {
		DebugString("Ignoring multiplayer save request because a player has left this match\n");
		Record_Save_Outcome(notice, false);
		return(false);
	}

	if (MultiplayerLoad.Is_Pending()) {
		DebugString("Ignoring multiplayer save request because a load is pending\n");
		Record_Save_Outcome(notice, false);
		return(false);
	}

	if (MultiplayerSavePending) {
		DebugString("Coalescing duplicate multiplayer save request\n");
		return(true);
	}

	MultiplayerSaveTimed = timed;
	PendingSaveNotice = notice;
	MultiplayerSavePending = true;
	return(true);
}


// The line the load list shows for a save of a match: its time, map and players.
static std::string Match_Save_Description(bool timed)
{
	std::string players;
	for (int house = 0; house < Houses.Count(); house++) {
		if (Houses[house]->IsHuman) {
			players += (players.empty() ? "" : ", ") + Session.Shown_Name(Houses[house]);
		}
	}
	// A launch file need not name the map.
	std::string const map = Session.Options.ScenarioDescription;
	return(std::string(Fetch_String(timed ? TXT_AUTOSAVE_MULTIPLAYER : TXT_MULTIPLAYER_GAME)) + " " + Watch_Clock_Text(Scen->ElapsedTimer / TIMER_SECOND)
		+ (map.empty() ? "" : " - ") + map + " - " + players);
}


// Writes a collected save on another thread, which owns it from here on.
static std::future<bool> Write_In_Background(CollectedSave && save, std::string const & path)
{
	return(std::async(std::launch::async, [save = std::move(save), path]() mutable {
		try {
			return(Write_Save_File(save.Finish(), path));
		} catch (std::bad_alloc const &) {
			return(false);
		}
	}));
}


/// <summary>
/// Makes the synchronized save accepted during this frame, if any. Every machine that accepted it adds it to its list of the
/// match's saves, written or not. The file is written by another thread.
/// The request is cleared before saving so a callback cannot cause it to be made twice.
/// </summary>
void SaveManagerClass::Process_Pending_Save_Game(void)
{
	if (!MultiplayerSavePending) return;

	bool const timed = MultiplayerSaveTimed;
	NoticeType const notice = PendingSaveNotice;
	MultiplayerSavePending = false;
	PendingSaveNotice = NoticeType::None;

	Finish_Match_Save();

	UIWaitBoxClass box;
	if (!timed) {
		box.Show(Fetch_String(TXT_SAVING_GAME));
	}

	int const slot = MatchSaves.Add(Frame, timed);
	std::string const path = Saved_Game_Name(Multiplayer_Save_File_Name(slot).c_str());
	std::string const description = Match_Save_Description(timed);
	DebugString("Saving the match on frame %d as %s [%s]\n", Frame, Multiplayer_Save_File_Name(slot).c_str(), description.c_str());

	auto const start = std::chrono::steady_clock::now();
	CollectedSave save;
	if (Collect_Save(save, description.c_str())) {
		MatchSaveSlot = slot;
		MatchSaveNotice = notice;
		MatchSaveWrite = Write_In_Background(std::move(save), path);
	} else {
		Record_Save_Outcome(notice, false);
	}
	DebugString("The save held the match up for %d ms\n", (int)Monotonic_Elapsed_Milliseconds(start));

	if (!timed) {
		Finish_Match_Save();
	}
	box.Hide();
}


void SaveManagerClass::Finish_Match_Save(void)
{
	if (!MatchSaveWrite.valid()) {
		return;
	}

	bool const saved = MatchSaveWrite.get();
	MatchSaves.Set_Written(MatchSaveSlot, saved);
	Record_Save_Outcome(MatchSaveNotice, saved);
	if (saved && SpawnCopyPending) {
		Write_Spawn_Copy();
	}
}


void SaveManagerClass::Set_Match_Autosave(int frames, int keep)
{
	Autosave.Set_Interval(frames);
	MatchSavesKept = keep;
}


/// <summary>
/// Forgets a save of the match and deletes its file.
/// </summary>
void SaveManagerClass::Drop_Match_Save(int slot)
{
	std::string const name = Multiplayer_Save_File_Name(slot);
	DebugString("Dropping %s\n", name.c_str());
	MatchSaves.Drop(slot);
	DeleteFileA(Saved_Game_Name(name.c_str()).c_str());
}


/// <summary>
/// Drops the saves whose state the machines never found to be the same, so none of them is offered later.
/// </summary>
void SaveManagerClass::Drop_Unagreed_Match_Saves(void)
{
	Finish_Match_Save();
	for (int slot : MatchSaves.Drop_Unagreed()) {
		Drop_Match_Save(slot);
	}
}


/// <summary>
/// The match is out of sync. A match that differs as soon as a save is loaded differs because of that save, so the save goes too.
/// </summary>
void SaveManagerClass::Note_Out_Of_Sync(bool start_differs)
{
	Drop_Unagreed_Match_Saves();
	if (start_differs && LoadedMatchSave >= 0) {
		Drop_Match_Save(LoadedMatchSave);
	}
	LoadedMatchSave = -1;
}


/// <summary>
/// Is this numbered save of the running match one its players can load together? While the out-of-sync dialog is open, every
/// player must have said that they hold it.
/// </summary>
bool SaveManagerClass::Is_Match_Save_Offered(int slot) const
{
	std::vector<MatchSaveType> const saves = MatchSaves.Loadable();
	return(std::any_of(saves.begin(), saves.end(), [slot](MatchSaveType const & save) {
		return(save.Slot == slot && (!DesyncDialog.Is_Active() || DesyncDialog.Save_Is_Held_By_All(save.ID)));
	}));
}


/// <summary>
/// Holds the outcome of a completed request until the frame boundary reports it. A request
/// with no notice of its own leaves an outcome already waiting untouched.
/// </summary>
void SaveManagerClass::Record_Save_Outcome(NoticeType notice, bool saved)
{
	if (notice == NoticeType::None) return;

	OutcomeNotice = notice;
	OutcomeSaved = saved;
}


/// <summary>
/// Reports the outcome of the save that completed this frame. A save the game asked for
/// reports in place of the announcement it posted, and says nothing about a success it never
/// announced. An outcome that cannot be shown is dropped rather than held over.
/// </summary>
void SaveManagerClass::Post_Pending_Notice(void)
{
	if (!ModsNotice.empty()) {
		if (ScenarioActive && !Session.Play && PlayerPtr != NULL) {
			Session.Messages.Add_Message(NULL, 0, ModsNotice.c_str(), House_Display_Scheme(PlayerPtr),
				TextPrintType(TPF_6PT_GRAD|TPF_USE_GRAD_PAL|TPF_FULLSHADOW), Save_Message_Timeout());
			Map.Flag_To_Redraw();
		}
		ModsNotice.clear();
	}

	if (OutcomeNotice == NoticeType::None) return;

	NoticeType notice = OutcomeNotice;
	bool saved = OutcomeSaved;
	OutcomeNotice = NoticeType::None;
	OutcomeSaved = false;

	if (!ScenarioActive || Session.Play || PlayerPtr == NULL) return;

	if (notice == NoticeType::Requested) {
		Post_Save_Notice(saved ? TXT_GAME_SAVED : TXT_SAVE_FAILED);
		return;
	}

	int text = notice == NoticeType::Trigger ? (saved ? TXT_GAME_WAS_SAVED : TXT_ERROR_SAVING_GAME)
		: saved ? TXT_GAME_AUTO_SAVED : TXT_AUTOSAVE_FAILED;
	if (Session.Messages.Replace_Message(SAVE_ANNOUNCEMENT_ID, 0, Fetch_String(text), Save_Message_Timeout())) {
		Map.Flag_To_Redraw();
		return;
	}
	if (!saved) {
		Post_Save_Notice(text);
	}
}


/// <summary>
/// Opens the save boundary for a newly selected game and discards stale work from the last one.
/// Mission restart deliberately does not call this routine.
/// </summary>
void SaveManagerClass::Reset_Multiplayer_Save_State(void)
{
	Finish_Match_Save();
	// The host's interval was for a match against other machines; the player's own minutes time any other game.
	if (!Session.Has_Peers() && !Spawner_Is_Active()) {
		Set_Match_Autosave(0, 0);
	}
	MultiplayerSavingAllowed = true;
	MultiplayerSavePending = false;
	PendingSaveNotice = NoticeType::None;
	QuickSaveRequested = false;
	OutcomeNotice = NoticeType::None;
	OutcomeSaved = false;
}


/// <summary>
/// Closes the players' saves for the rest of the current match and cancels a pending one. The timed saves of a match that keeps
/// a number of them go on: they are made on a frame every machine counts alike, whenever each one lost the player.
/// </summary>
void SaveManagerClass::Disable_Multiplayer_Saving(void)
{
	MultiplayerSavingAllowed = false;
	MultiplayerSavePending = false;
	PendingSaveNotice = NoticeType::None;
}


/// <summary>
/// Reports whether the current multiplayer match may still accept a save request.
/// </summary>
bool SaveManagerClass::Is_Multiplayer_Saving_Allowed(void) const
{
	return(MultiplayerSavingAllowed);
}


/// <summary>
/// Arms the next automatic save when it falls due and writes an armed one through the save
/// boundary a frame later, once its notice has been drawn.
/// </summary>
void SaveManagerClass::Autosave_Service(void)
{
	if (Session.Play || Replay_Is_Playing()) return;

	Autosave.Tick(Frame, Autosave_Frames_Per_Second());

	bool single = Session.Type == GAME_NORMAL || Session.Type == GAME_SKIRMISH;

	if (!single && ((!MultiplayerSavingAllowed && MatchSavesKept <= 0) || MultiplayerLoad.Is_Pending())) return;

	if (Autosave.Take_Armed()) {
		Autosave.Schedule(Frame);

		if (single) {
			AutosaveClass::KindType kind = Single_Player_Kind();
			int slot = Autosave.Advance(kind);

			char buffer[512];
			std::string const text = std::exchange(TriggerSaveText, std::string());
			if (text.empty()) {
				std::snprintf(buffer, sizeof(buffer), Fetch_String(TXT_AUTOSAVE_DESCRIPTION), slot + 1, Save_Title().c_str());
			} else {
				std::snprintf(buffer, sizeof(buffer), "%s - %s", Save_Title().c_str(), text.c_str());
			}

			Write_Automatic_Save(AutosaveClass::File_Name(kind, slot, Save_Game_Owner()), buffer, text.empty() ? NoticeType::Automatic : NoticeType::Trigger);
		} else {
			TriggerSaveText.clear();
			Request_Multiplayer_Save(true, NoticeType::Automatic);
		}
		return;
	}

	// Machines that play together share the frames of their interval, and not the minutes of each player's own setting.
	if (single ? Autosave.Is_Due(Frame) : Autosave.Is_Due_On_Frame(Frame)) {
		Autosave.Arm();
		Add_Save_Message(SAVE_ANNOUNCEMENT_ID, TXT_AUTOSAVING);
	}
}


void SaveManagerClass::Request_Trigger_Save(std::string const & text)
{
	TriggerSaveText = text;
	Autosave.Arm();
	if (!text.empty()) {
		Add_Save_Message(SAVE_ANNOUNCEMENT_ID, TXT_SAVING_GAME);
	}
}


std::string SaveManagerClass::Quick_Save_File(void) const
{
	return(Quick_Save_File_Name(Single_Player_Kind(), Save_Game_Owner()));
}


// Renames a quick or timed save that Beta 37 or earlier wrote for a total conversion to the name it has now, so that neither
// Yuri's Revenge writes over it nor the conversion's quick load misses it. A save already under that name stays.
static void Move_Save_To_Its_Game(std::string const & name, std::string const & stem, std::vector<ModChoiceType> const & mods)
{
	SaveVersionInfo info;
	if (GetFileAttributesA(Saved_Game_Name(name.c_str()).c_str()) == INVALID_FILE_ATTRIBUTES || !Get_Savefile_Info(name.c_str(), &info)) {
		return;
	}
	for (std::string const & made_with : Parse_Mod_List(info.Get_Mods())) {
		std::string const folder = Trimmed(made_with, TRIM_SPACE_TAB);
		auto const mod = std::find_if(mods.begin(), mods.end(), [&folder](ModChoiceType const & choice) {
			return(choice.Kind == ModKindType::TOTAL && Equals_No_Case(Mod_Folder_Own_Name(choice.Folder), folder));
		});
		if (mod != mods.end()) {
			std::string const now = stem + "_" + Mod_Folder_Own_Name(mod->Folder) + ".SAV";
			if (MoveFileA(Saved_Game_Name(name.c_str()).c_str(), Saved_Game_Name(now.c_str()).c_str())) {
				DebugString("%s is a save of %s and is named %s now\n", name.c_str(), folder.c_str(), now.c_str());
			}
			return;
		}
	}
}


// When the saved game of the name was last written, or 0 when there is none.
static unsigned long long Saved_Game_Time(char const * file_name)
{
	WIN32_FILE_ATTRIBUTE_DATA data;
	if (!GetFileAttributesExA(Saved_Game_Name(file_name).c_str(), GetFileExInfoStandard, &data)) {
		return(0);
	}
	return(((unsigned long long)data.ftLastWriteTime.dwHighDateTime << 32) | data.ftLastWriteTime.dwLowDateTime);
}


// The slot whose file, named by the function, is missing or was written longest ago.
template<class T>
static int Oldest_Save(int slots, T const & file_name)
{
	std::vector<unsigned long long> written;
	for (int slot = 0; slot < slots; slot++) {
		written.push_back(Saved_Game_Time(file_name(slot).c_str()));
	}
	return(AutosaveClass::Oldest_Slot(written));
}


void SaveManagerClass::Prepare_Save_Files(void)
{
	using KindType = AutosaveClass::KindType;

	ModChoiceClass choices = Mod_Choices("", Data_Directory());
	choices.Apply_Kinds(Mod_Kinds());
	for (KindType kind : {KindType::Campaign, KindType::Skirmish}) {
		std::vector<std::string> names = {Quick_Save_File_Name(kind)};
		for (int slot = 0; slot < AutosaveClass::SLOT_COUNT; slot++) {
			names.push_back(AutosaveClass::File_Name(kind, slot));
		}
		for (std::string const & name : names) {
			Move_Save_To_Its_Game(name, name.substr(0, name.rfind('.')), choices.Mods());
		}
	}

	auto const oldest = [](KindType kind) {
		return(Oldest_Save(AutosaveClass::SLOT_COUNT, [kind](int slot) {return(AutosaveClass::File_Name(kind, slot, Save_Game_Owner()));}));
	};
	Autosave.Seed_Slots(oldest(KindType::Campaign), oldest(KindType::Skirmish));
}


// The side and number of a stock campaign mission's map, as "Allied 1" or "Red Alert 2 Soviet 3", or empty for any other map.
// Yuri's Revenge's mission maps end in MD, so SOV02SMD.MAP is its second Soviet mission.
static std::string Mission_Number_Caption(std::string const & scenario)
{
	std::string const map = Upper(scenario);
	CampaignSideType const side = Campaign_Side_Of_Map(map);
	if (side == CAMPAIGN_SIDE_OTHER || map.size() < 5 || !std::isdigit((unsigned char)map[3]) || !std::isdigit((unsigned char)map[4])) {
		return(std::string());
	}

	// A mod with missions of its own numbers them its own way.
	bool const yuri = map.ends_with("MD.MAP");
	if (!(yuri ? DeploymentConfig.Offers_YR_Missions() : DeploymentConfig.Offers_RA2_Missions())) {
		return(std::string());
	}

	std::string caption = yuri ? "" : "Red Alert 2 ";
	caption += (side == CAMPAIGN_SIDE_ALLIED) ? "Allied " : "Soviet ";
	return(caption + std::to_string((map[3] - '0') * 10 + (map[4] - '0')));
}


// The mission's name in front of an objective's: its side and number, or its whole name when it has none.
static std::string Short_Mission_Title(void)
{
	std::string const number = Mission_Number_Caption(Scen->ScenarioName);
	return(!number.empty() ? number : Scen->Description);
}


namespace
{

// Lists the saves of the campaign mission being played: the noted file, the saves whose description ends with the mission's
// name, as the quick and timed saves and the suggested name do, and the objective saves that start with it.
class MissionSaveListClass : public LoadOptionsClass
{
	public:
		explicit MissionSaveListClass(std::string noted) : Noted(std::move(noted)) {}

		virtual bool Read_File(FileEntryClass * entry, WIN32_FIND_DATAA * ff) override
		{
			return(LoadOptionsClass::Read_File(entry, ff) && entry->Type == GAME_NORMAL && entry->Loadable
				&& entry->Num == Scen->Campaign
				&& (_stricmp(entry->Filename, Noted.c_str()) == 0
					|| (Scen->Description[0] != '\0' && std::string_view(entry->Descr).ends_with(Scen->Description))
					|| (Is_Objective_Save_File(entry->Filename) && std::string_view(entry->Descr).starts_with(Objective_Save_Title(Short_Mission_Title(), "", SaveVersionInfo::DESCRIPTION_LENGTH)))));
		}

		bool Newest(FileEntryClass & found)
		{
			Gather_Files();
			if (Files.Count() == 0) {
				return(false);
			}
			found = *Files[0];
			return(true);
		}

	private:
		std::string Noted;
};

}


/// <summary>
/// Names the game being saved, as its autosaves, quick saves and the suggested name show it. A skirmish map names no
/// scenario of its own, so a skirmish goes by the name its map was chosen under. A stock campaign mission carries its side
/// and number, as the mission list groups it.
/// </summary>
std::string SaveManagerClass::Save_Title(void)
{
	if (Session.Type == GAME_SKIRMISH) {
		return(Session.Options.ScenarioDescription[0] != '\0' ? Session.Options.ScenarioDescription : "Skirmish");
	}
	if (Session.Type == GAME_NORMAL) {
		std::string const number = Mission_Number_Caption(Scen->ScenarioName);
		if (!number.empty()) {
			return(number + " - " + Scen->Description);
		}
	}
	return(Scen->Description);
}


void SaveManagerClass::Note_Mission_Save(char const * file_name)
{
	if (Session.Type != GAME_NORMAL) return;

	NotedSaveFile = file_name;
	NotedSaveMission = Scen->ScenarioName;
	NotedSaveTime = Saved_Game_Time(file_name);
}


bool SaveManagerClass::Find_Mission_Save(FileEntryClass & found)
{
	Finish_Automatic_Save();

	// A file written again since holds another game.
	bool const noted = _stricmp(NotedSaveMission.c_str(), Scen->ScenarioName) == 0
		&& NotedSaveTime != 0 && Saved_Game_Time(NotedSaveFile.c_str()) == NotedSaveTime;
	return(MissionSaveListClass(noted ? NotedSaveFile : std::string()).Newest(found));
}


bool SaveManagerClass::Quick_Save_Allowed(void)
{
	if (!ScenarioActive || Session.Play || Scen->IsInputLocked) {
		return(false);
	}
	if (Session.Type != GAME_NORMAL && Session.Type != GAME_SKIRMISH) {
		return(false);
	}
	return(!PlayerPtr->IsToWin && !PlayerPtr->IsToLose && !PlayerPtr->IsToDie);
}


/// <summary>
/// Asks for a quick save at the next frame boundary.
/// </summary>
void SaveManagerClass::Request_Quick_Save(void)
{
	QuickSaveRequested = true;
}


/// <summary>
/// Writes a requested quick save once the frame has retired its dead objects, behind the box
/// a menu save shows, and reports the outcome in the message list.
/// </summary>
void SaveManagerClass::Quick_Save_Service(void)
{
	if (!QuickSaveRequested) return;
	QuickSaveRequested = false;

	if (!ScenarioActive || Session.Play) return;
	if (Session.Type != GAME_NORMAL && Session.Type != GAME_SKIRMISH) return;

	char description[512];
	std::snprintf(description, sizeof(description), Fetch_String(TXT_QUICKSAVE_DESCRIPTION), Save_Title().c_str());

	UIWaitBoxClass box;
	box.Show(Fetch_String(TXT_SAVING_GAME));
	Request_Save_Game(Quick_Save_File().c_str(), description, false,
		NoticeType::Requested);
	box.Hide();
}


void SaveManagerClass::Begin_Objective_Saves(bool is_start)
{
	MissionObjectives.Reset(is_start);
	PendingObjective.clear();
	IsStartSavePending = is_start && PhobosPlayer.IsSaveOnStart && Session.Type == GAME_NORMAL;
}


/// <summary>
/// Saves the mission when its triggers complete an objective. While a save is not allowed, as in a scene that locks the input,
/// the save waits; it is dropped when the mission ends. Objectives completed during the wait share one save, named after the last.
/// </summary>
void SaveManagerClass::Objective_Save_Service(void)
{
	if (std::optional<ObjectiveTrackerClass::CompletedType> const completed = MissionObjectives.Take_Completed()) {
		char number[64];
		std::snprintf(number, sizeof(number), Fetch_String(TXT_OBJECTIVE_NUMBER_COMPLETE), completed->Number);
		PendingObjective = !completed->Text.empty() ? completed->Text : completed->IsSecondary ? Fetch_String(TXT_SECONDARY_OBJECTIVE_COMPLETE)
			: completed->Number > 0 ? number : Fetch_String(TXT_OBJECTIVE_COMPLETE);
	}
	auto const file_name = [](int slot) {return(Objective_Save_File_Name(slot, Save_Game_Owner()));};
	if (IsStartSavePending && Quick_Save_Allowed()) {
		IsStartSavePending = false;
		Write_Automatic_Save(file_name(Oldest_Save(OBJECTIVE_SAVE_SLOTS, file_name)), Save_Title(), NoticeType::Automatic);
		return;
	}
	if (PendingObjective.empty()) {
		return;
	}

	bool const is_over = PlayerPtr->IsToWin || PlayerPtr->IsToLose || PlayerPtr->IsToDie || PlayerWins || PlayerLoses;
	if (is_over || !Options.AutoSaveObjectives || Cinematic_Active() || Session.Type != GAME_NORMAL) {
		PendingObjective.clear();
		return;
	}
	if (Quick_Save_Allowed()) {
		std::string const description = Objective_Save_Title(Short_Mission_Title(), std::exchange(PendingObjective, std::string()), SaveVersionInfo::DESCRIPTION_LENGTH - 1);
		Finish_Automatic_Save();
		Write_Automatic_Save(file_name(Oldest_Save(OBJECTIVE_SAVE_SLOTS, file_name)), description, NoticeType::Requested);
	}
}


/// <summary>
/// Saves a game without other machines on its own account. The game waits only while the state is collected; another thread
/// writes the file, and the notice follows once it is on disk.
/// </summary>
void SaveManagerClass::Write_Automatic_Save(std::string const & file_name, std::string const & description, NoticeType notice)
{
	Finish_Automatic_Save();
	DebugString("SAVING GAME [%s - %s] on frame %d\n", file_name.c_str(), description.c_str(), Frame);

	auto const start = std::chrono::steady_clock::now();
	CollectedSave save;
	if (Collect_Save(save, description.c_str())) {
		Autosave.Schedule(Frame);
		AutomaticSaveFile = file_name;
		AutomaticSaveScenario = Scen->ScenarioName;
		AutomaticSaveNotice = notice;
		AutomaticSaveWrite = Write_In_Background(std::move(save), Saved_Game_Name(file_name.c_str()));
	} else {
		Record_Save_Outcome(notice, false);
	}
	DebugString("The save held the game up for %d ms\n", (int)Monotonic_Elapsed_Milliseconds(start));
}


void SaveManagerClass::Finish_Automatic_Save(void)
{
	if (!AutomaticSaveWrite.valid()) {
		return;
	}

	bool const saved = AutomaticSaveWrite.get();
	DebugString("SAVING GAME [%s] - %s\n", AutomaticSaveFile.c_str(), saved ? "Complete" : "Failed");
	if (saved && _stricmp(AutomaticSaveScenario.c_str(), Scen->ScenarioName) == 0) {
		Note_Mission_Save(AutomaticSaveFile.c_str());
	}
	Record_Save_Outcome(AutomaticSaveNotice, saved);
}


/// <summary>
/// Begins the numbered saves of a network match. A new match drops the files a previous match
/// left, its launch-file copy included, so numbering starts at zero on every machine, and a
/// client-launched match owes a fresh copy of its launch file at its first save. A resumed
/// match keeps its files and carries the numbering on.
/// </summary>
void SaveManagerClass::Multiplayer_Saves_Begin_Match(bool resumed)
{
	Finish_Match_Save();
	LoadedMatchSave = -1;

	if (resumed) {
		std::vector<int> present;
		for (int slot = 0; slot < MULTIPLAYER_SAVE_SLOTS; slot++) {
			if (GetFileAttributesA(Saved_Game_Name(Multiplayer_Save_File_Name(slot).c_str()).c_str()) != INVALID_FILE_ATTRIBUTES) {
				present.push_back(slot);
			}
		}
		MatchSaves.Begin(MatchSavesKept, present);
		return;
	}
	MatchSaves.Begin(MatchSavesKept, {});

	int removed = 0;
	for (int slot = 0; slot < MULTIPLAYER_SAVE_SLOTS; slot++) {
		std::string path = Saved_Game_Name(Multiplayer_Save_File_Name(slot).c_str());
		if (DeleteFileA(path.c_str())) {
			removed++;
		}
	}
	if (removed > 0) {
		DebugString("Removed %d multiplayer saves of a previous match\n", removed);
	}
	if (DeleteFileA(Saved_Game_Name("spawnSG.ini").c_str())) {
		DebugString("Removed the launch-file copy of a previous match\n");
	}

	SpawnCopyPending = Spawner_Is_Active();
}


/// <summary>
/// Copies the launch file beside the numbered saves as spawnSG.ini, which the client resumes
/// the match from. The copy stays owed until it is written, so a failed attempt is retried at
/// the next save.
/// </summary>
void SaveManagerClass::Write_Spawn_Copy(void)
{
	CCFileClass source("SPAWN.INI");
	std::vector<unsigned char> bytes;
	if (!Read_File_Bytes(source, bytes)) {
		DebugString("SPAWN.INI could not be read for spawnSG.ini\n");
		return;
	}

	// The file object keeps the name pointer, so the path must outlive it.
	std::string copy_path = Saved_Game_Name("spawnSG.ini");
	RawFileClass copy(copy_path.c_str());
	bool written = copy.Open(FileClass::WRITE) && copy.Write(bytes.data(), (int)bytes.size()) == (int)bytes.size();
	copy.Close();
	DebugString(written ? "Wrote spawnSG.ini beside the multiplayer saves\n" : "spawnSG.ini could not be written\n");
	if (written) {
		SpawnCopyPending = false;
	}
}


/// <summary>
/// May this machine ask every machine to load a multiplayer save now? Only the master of a
/// network game may, while no load is pending and no recording plays.
/// </summary>
bool SaveManagerClass::Multiplayer_Load_Is_Allowed(void) const
{
	return(Session.Has_Peers() && Session.Am_I_Master() && !MultiplayerLoad.Is_Pending());
}


/// <summary>
/// Offers the master the match's saved games and asks every machine to load the pick. The list
/// pumps the game underneath it unless the session is suspended, so between frames the match
/// keeps running while the master browses.
/// </summary>
/// <returns>bool; Was a load requested?</returns>
bool SaveManagerClass::Multiplayer_Load_Prompt(void)
{
	if (!Multiplayer_Load_Is_Allowed()) {
		return(false);
	}

	MultiplayerLoadOptionsClass list;
	return(list.Load() && Multiplayer_Load_Request(Multiplayer_Save_Slot(list.Picked_File())));
}


/// <summary>
/// Schedules the numbered multiplayer save on this machine and asks every other seat to do the
/// same. The file must be here with the running version's stamp and layout revision, and
/// from this kind of game.
/// </summary>
/// <returns>bool; Was the load scheduled?</returns>
bool SaveManagerClass::Multiplayer_Load_Request(int slot)
{
	if (!MultiplayerLoadClass::Slot_Is_Valid(slot) || !Multiplayer_Load_Is_Allowed()) {
		return(false);
	}

	std::string file_name = Multiplayer_Save_File_Name(slot);
	MatchSaveType const * const save = MatchSaves.Find(slot);
	SaveVersionInfo info;
	if (save == NULL || !Is_Match_Save_Offered(slot) || !Get_Savefile_Info(file_name.c_str(), &info) || !info.Can_Load(ExpectedGameVersion) || (GameType)info.Get_Game_Type() != Session.Type) {
		DebugString("Refusing to request the multiplayer save %s\n", file_name.c_str());
		return(false);
	}

	if (!MultiplayerLoad.Schedule(slot, Monotonic_Milliseconds())) {
		return(false);
	}
	DebugString("Asking every machine to load %s of frame %d\n", file_name.c_str(), save->ID.Frame);

	GlobalPacketType packet;
	NetGlobal::Initialize_Packet(packet, NET_LOAD_GAME);
	std::snprintf(packet.Name, sizeof(packet.Name), "%s", Session.Players[0]->Name);
	packet.LoadGame.Slot = (unsigned short)slot;
	packet.LoadGame.ID = save->ID;

	for (int index = 1; index < Session.Players.Count(); index++) {
		Ipx.Send_Global_Message(&packet, sizeof(packet), 1, &Session.Players[index]->Address);
		Ipx.Service();
	}
	return(true);
}


/// <summary>
/// Schedules the save the master named, once the packet has passed validation. The master's file number is used only for a
/// save an earlier run of the match left, which nothing else names; a machine without the save the master means cannot load.
/// </summary>
void SaveManagerClass::Multiplayer_Load_Receive(int slot, MatchSaveIDType const & id)
{
	if (Session.Type != GAME_IPX && Session.Type != GAME_INTERNET) {
		DebugString("Ignoring a load request outside a network game\n");
		return;
	}

	if (MultiplayerLoad.Is_Pending()) {
		DebugString("Ignoring a load request while slot %d is pending\n", MultiplayerLoad.Slot());
		return;
	}

	MatchSaves.Agree_On(id);
	MatchSaveType const * const save = MatchSaves.Find(id);
	MultiplayerLoadMissing = id.Is_Known() && save == NULL;
	if (save != NULL) {
		slot = save->Slot;
	}

	if (MultiplayerLoad.Schedule(slot, Monotonic_Milliseconds())) {
		DebugString("The master asked every machine to load %s\n", Multiplayer_Save_File_Name(slot).c_str());
	}
}


bool SaveManagerClass::Multiplayer_Load_Is_Pending(void) const
{
	return(MultiplayerLoad.Is_Pending());
}


bool SaveManagerClass::Multiplayer_Load_Is_In_Progress(void) const
{
	return(MultiplayerLoadInProgress);
}


/// <summary>
/// Drops a seat whose player signed off while this machine was loading, when no connection
/// exists to destroy. The seats are matched to the loaded houses afterwards, so the house
/// passes to the computer as it does for any player who left.
/// </summary>
void SaveManagerClass::Multiplayer_Load_Unseat(int index)
{
	if (index <= 0 || index >= Session.Players.Count()) {
		return;
	}

	NodeNameType * seat = Session.Players[index];
	DebugString("%s signed off during the load; dropping the seat\n", seat->Name);
	Session.Players.Delete(seat);
	delete seat;
	Session.NumPlayers--;
}


/// <summary>
/// Loads a multiplayer save in place of the running match, keeping the seats and rebuilding the
/// connections around the loaded houses. The next frame runs the usual post-load barrier.
/// </summary>
/// <returns>bool; Is the loaded game ready to synchronize? On false the match is lost.</returns>
bool SaveManagerClass::Perform_Multiplayer_Load(char const * file_name)
{
	DebugString("Loading %s in place of the running match\n", file_name);

	// Nothing sent or received for the running match may reach the loaded one.
	if (PacketTransport != NULL) {
		PacketTransport->Discard_In_Buffers();
		PacketTransport->Discard_Out_Buffers();
	}
	while (Ipx.Num_Connections() > 0) {
		Ipx.Delete_Connection(Ipx.Connection_ID(0));
	}
	DoList.clear();
	OutList.clear();

	Session.LoadGame = true;
	MultiplayerLoadInProgress = true;
	bool const loaded = LoadOptionsClass().Load_File(file_name);
	MultiplayerLoadInProgress = false;
	if (!loaded) {
		return(false);
	}
	if (!Reconcile_Players()) {
		return(false);
	}

	if (PacketTransport != NULL) {
		PacketTransport->Discard_In_Buffers();
		PacketTransport->Discard_Out_Buffers();
	}
	if (!Session.Create_Connections()) {
		return(false);
	}
	Ipx.Set_Timing(std::max<unsigned>(TIMER_SECOND, Ipx.Global_Response_Time() + 2), (unsigned int)-1, 10 * TIMER_SECOND);
	Spawner_Announce_Master();

	Reset_Multiplayer_Save_State();
	Map.Flag_To_Redraw(GS_REDRAW_ALL);
	return(true);
}


/// <summary>
/// Waits out the countdown of a scheduled multiplayer load at the end of the frame, then loads
/// the save in place of the running match. A machine whose load fails leaves the match.
/// </summary>
void SaveManagerClass::Process_Pending_Load_Game(void)
{
	if (!MultiplayerLoad.Is_Pending()) {
		return;
	}

	// Nothing of the running match is sent or executed once the load is agreed on.
	DoList.clear();
	OutList.clear();

	Session.Suspended++;
	TacticalActive = false;

	UIWaitBoxClass box;
	box.Show(Fetch_String(TXT_LOADING_SAVED_GAME));

	int shown = -1;
	while (!MultiplayerLoad.Is_Due(Monotonic_Milliseconds())) {
		int seconds = MultiplayerLoad.Seconds_Left(Monotonic_Milliseconds());
		if (box.Is_Shown() && seconds != shown) {
			shown = seconds;
			char buffer[128];
			std::snprintf(buffer, sizeof(buffer),
				Fetch_String(seconds == 1 ? TXT_LOADING_IN_SECOND : TXT_LOADING_IN_SECONDS), seconds);
			box.Set_Text(buffer);
		}
		UI_Service_Game();
		UIShell.Tick();
		Sleep(10);
	}

	box.Hide();
	Session.Suspended--;
	TacticalActive = true;

	int const slot = MultiplayerLoad.Slot();
	std::string file_name = Multiplayer_Save_File_Name(slot);
	MultiplayerLoad.Clear();

	Drop_Unagreed_Match_Saves();
	LoadedMatchSave = slot;

	bool const missing = std::exchange(MultiplayerLoadMissing, false);
	if (missing || !Perform_Multiplayer_Load(file_name.c_str())) {
		DebugString("The multiplayer load of %s failed; leaving the match\n", file_name.c_str());
		Session.LoadGame = false;
		Sign_Off_Match();
		Session.Suspended++;
		WWMessageBox().Process(TXT_ERROR_LOADING_GAME, TXT_OK);
		Session.Suspended--;
		GameActive = false;
	}
}
