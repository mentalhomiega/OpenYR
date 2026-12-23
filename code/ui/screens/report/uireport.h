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

#include <memory>
#include <optional>
#include <string>
#include <vector>

class UIViewClass;


// How far the report in the window has come.
enum class UIReportStage
{
	Ready,		// Nothing is sent. The player can type, send, copy or close.
	Sending,
	Sent,
	Waiting,	// It could not be sent, and a later game start tries again.
	Refused,	// It could not be sent and is not tried again.
};


// What the last button did, shown in place of the stage's own text.
enum class UIReportNote
{
	None,
	Copied,
	CopyFailed,
	FolderFailed,
	SaveFailed,
};


struct UIReportState
{
	std::string Title;
	// The lines of the list: the files with their sizes, or the names of the zips when Late is set.
	std::vector<std::string> Files;
	std::string Words;
	UIReportStage Stage = UIReportStage::Ready;
	UIReportNote Note = UIReportNote::None;
	bool CanSend = true;
	// Set for a window that only tells the result of reports sent earlier.
	bool Late = false;
};


// What the buttons of the report window do. words is what the player typed.
class UIReportServiceClass
{
	public:
		virtual ~UIReportServiceClass(void) = default;
		// Hands the report to the sender. Returns false when it could not be saved for sending.
		virtual bool Send(std::string const & words) = 0;
		// Saves the zip in the Reports folder and puts it on the clipboard.
		virtual bool Copy(std::string const & words) = 0;
		// Saves the zip in the Reports folder and shows it in the file manager.
		virtual bool Open_Folder(std::string const & words) = 0;
		// The stage a sent report ended in, once it is known.
		virtual std::optional<UIReportStage> Outcome(void) = 0;
};


class UIReportPresenterClass : public UIPresenterClass
{
	public:
		UIReportPresenterClass(UIReportState state, UIReportServiceClass & service);
		virtual void Execute(UIIntent const & intent) override;
		virtual void Refresh(void) override;

		bool Can_Send(void) const { return(State.Stage == UIReportStage::Ready && State.CanSend); }
		bool Can_Hand_Over(void) const { return(State.Stage != UIReportStage::Sending && State.Stage != UIReportStage::Sent); }
		// One to three words on where the report stands, and a sentence that adds to them. Both can be empty.
		std::string Status(void) const;
		std::string Detail(void) const;

		UIReportState State;

	private:
		UIReportServiceClass & Service;
};


std::unique_ptr<UIViewClass> UI_Report_View(UIReportPresenterClass & presenter);

// Shows the window until the player closes it. A report still on its way then goes on being sent.
void UI_Report_Dialog(UIReportState state, UIReportServiceClass & service);
