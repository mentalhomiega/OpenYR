/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "ui/uiscreen.h"

#include <functional>
#include <memory>
#include <string>
#include <vector>

class UIViewClass;


struct UIReplayRow
{
	// What the list shows for the recording.
	std::string Map;
	std::string Players;
	std::string Date;
	std::string Length;
	std::string Result;

	// The file, as it is named in the Replays folder.
	std::string File;

	// Why this game cannot play the recording; empty when it can.
	std::string Fault;

	// What else there is to say about it, such as that the match went out of sync.
	std::string Note;

	// The player marked it, so it is not deleted to make room.
	bool Kept = false;
};


struct UIReplaysState
{
	std::string Title;
	std::string PlayCaption;
	std::string DeleteCaption;
	std::string KeepCaption;
	std::string UnkeepCaption;
	std::string BackCaption;
	// What the empty list says while matches are recorded, and while they are not.
	std::string EmptyText;
	std::string OffText;
	// Whether matches are recorded, the setting the switch on the screen holds.
	bool Record = false;
	std::vector<UIReplayRow> Rows;
	int Selected = 0;
};


enum UIReplaysChoice
{
	UI_REPLAYS_NONE,
	UI_REPLAYS_PLAY,
	UI_REPLAYS_DELETE,
	UI_REPLAYS_KEEP,
};


class UIReplaysPresenterClass : public UIPresenterClass
{
	public:
		explicit UIReplaysPresenterClass(UIReplaysState state);
		virtual void Execute(UIIntent const & intent) override;
		virtual void Refresh(void) override;

		// The text under the list: the reason the selected recording cannot play, else its note, or empty.
		std::string Status(void) const;

		// Whether that text is such a reason.
		bool Is_Faulty(void) const;

		// The caption of the button that marks the selected recording to keep, or takes the mark off.
		std::string Keep_Caption(void) const;

		UIReplaysState State;
		// Applies the switch as soon as the player turns it.
		std::function<void(bool)> Set_Record;
		UIReplaysChoice Choice = UI_REPLAYS_NONE;
};


std::unique_ptr<UIViewClass> UI_Replays_View(UIReplaysPresenterClass & presenter);

// Lists the recordings in the Replays folder. Delete asks first and removes the file. Keep marks a recording so that it
// is not deleted to make room for new ones, and takes the mark off a marked one. Play answers true
// with the file name of the picked recording, which the caller starts; a recording this game cannot
// play is explained and the list stays open. Back or Escape answers false.
bool UI_Replays_Dialog(std::string & file);
