/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "_ui.h"
#include "csf.h"
#include "dbgprint.h"
#include "gamedirs.h"
#include "language/language.h"
#include "msgbox.h"
#include "nettiming.h"
#include "globals.h"
#include "goptions.h"
#include "replay.h"
#include "replaylist.h"
#include "session.h"
#include "ui/screens/replays/uireplays.h"
#include "ui/uienginehost.h"
#include "ui/uishell.h"
#include "ui/uiview.h"

#include <filesystem>
#include <system_error>


namespace
{

/// <summary>
/// The seconds a number of frames take at the game speed the recording was made at. A recording of a skirmish does not say
/// which frame lengths it was played at, so this uses the ones the ClassicGameSpeeds option names now.
/// </summary>
std::uint32_t Seconds_Of(std::uint32_t frames, ReplayFile::HeaderType const & header)
{
	double const rate = header.Match == ReplayFile::MatchType::SKIRMISH
		? NetTiming::Frames_Per_Second(NetTiming::Solo_Frame_Period(header.GameSpeed, false, Options.ClassicGameSpeeds))
		: static_cast<double>(NetTiming::Game_Speed_Frame_Rate(header.GameSpeed));
	return(static_cast<std::uint32_t>(frames / (rate > 0.0 ? rate : 15.0)));
}


UIReplayRow Row_Of(ReplayList::EntryType const & entry)
{
	UIReplayRow row;
	row.File = entry.File;

	if (entry.Load != ReplayFile::LoadResult::OK) {
		row.Map = entry.File;
		row.Fault = ReplayFile::Load_Result_Text(entry.Load);
		return(row);
	}

	ReplayFile::HeaderType const & header = entry.Header;
	row.Map = header.MapTitle.empty() ? header.Map : header.MapTitle;
	row.Players = ReplayList::Describe_Players(header);
	row.Date = ReplayList::Format_Date(entry.When);
	row.Length = ReplayList::Format_Length(Seconds_Of(entry.Frames, header));
	row.Result = entry.Result == ReplayFile::ResultType::WON ? "Won" : entry.Result == ReplayFile::ResultType::LOST ? "Lost" : "-";
	row.Fault = Replay_Playability(header);
	row.Kept = entry.IsKept;
	if (entry.OutOfSyncFrame != 0) {
		row.Note = "Out of sync at " + ReplayList::Format_Length(Seconds_Of(entry.OutOfSyncFrame, header)) + ".";
	}
	if (entry.IsKept) {
		row.Note += (row.Note.empty() ? "" : " ") + std::string("Kept when old replays are deleted.");
	}
	return(row);
}


void Fill_Rows(UIReplaysState & state)
{
	state.Rows.clear();
	for (ReplayList::EntryType const & entry : ReplayList::Scan(Replay_Name(""))) {
		state.Rows.push_back(Row_Of(entry));
	}
	if (state.Selected >= (int)state.Rows.size()) {
		state.Selected = (int)state.Rows.size() - 1;
	}
}

}


bool UI_Replays_Dialog(std::string & file)
{
	// A map in a map pack is found only once the packs are mounted.
	Mount_Map_Packs();

	UIReplaysState state;
	state.Title = StringTable.Find_UTF8("GUI:Replays", "Replays");
	state.PlayCaption = StringTable.Find_UTF8("GUI:PlayReplay", "Play");
	state.DeleteCaption = StringTable.Find_UTF8("GUI:DeleteReplay", "Delete");
	state.KeepCaption = StringTable.Find_UTF8("GUI:KeepReplay", "Keep");
	state.UnkeepCaption = StringTable.Find_UTF8("GUI:UnkeepReplay", "Unkeep");
	state.BackCaption = StringTable.Find_UTF8("GUI:Back", "Back");
	state.EmptyText = "No replays yet. Play a match, and it is listed here.";
	state.OffText = "No replays yet. Turn on Record, play a match, and it is listed here.";
	state.Record = Replay_Is_Recording_Enabled();
	Fill_Rows(state);

	while (true) {
		UIReplaysPresenterClass presenter(state);
		presenter.Set_Record = [&state](bool on) {
			state.Record = on;
			Replay_Set_Recording(on);
			Options.Save_Settings();
		};
		std::unique_ptr<UIViewClass> view = UI_Replays_View(presenter);

		UIResult const result = UIShell.Run_Modal(*view, UI_Service_Title);
		if (result != UI_RESULT_ACCEPTED || presenter.State.Selected < 0 || presenter.State.Selected >= (int)state.Rows.size()) {
			return(false);
		}

		state.Selected = presenter.State.Selected;
		UIReplayRow const & row = state.Rows[(std::size_t)state.Selected];

		if (presenter.Choice == UI_REPLAYS_DELETE) {
			std::string const question = StringTable.Find_UTF8("GUI:DeleteReplayQuery", "Delete this replay?") + "\n" + row.File;
			std::string const yes = StringTable.Find_UTF8("GUI:Yes", "Yes");
			std::string const no = StringTable.Find_UTF8("GUI:No", "No");
			if (WWMessageBox()._Process(question.c_str(), 1, yes.c_str(), no.c_str(), NULL) == 0) {
				std::error_code error;
				std::filesystem::remove(std::filesystem::path(Replay_Name(row.File.c_str())), error);
				if (error) {
					DebugString("Replays: %s could not be deleted: %s\n", row.File.c_str(), error.message().c_str());
				}
				Fill_Rows(state);
			}
			continue;
		}

		if (presenter.Choice == UI_REPLAYS_KEEP) {
			if (!ReplayFile::Set_Kept(Replay_Name(row.File.c_str()).c_str(), !row.Kept)) {
				DebugString("Replays: %s could not be marked\n", row.File.c_str());
			}
			Fill_Rows(state);
			continue;
		}

		if (!row.Fault.empty()) {
			WWMessageBox().Process(row.Fault.c_str(), TXT_OK);
			continue;
		}

		file = row.File;
		return(true);
	}
}
