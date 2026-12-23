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

#include "ui/dialogpreview.h"

#include "ui/screens/abort/uiabort.h"
#include "ui/screens/desync/uidesync.h"
#include "ui/screens/display/uidisplay.h"
#include "ui/screens/missionlost/uimissionlost.h"
#include "ui/screens/msgbox/uimsgbox.h"
#include "ui/screens/reconnect/uireconnect.h"
#include "ui/screens/version/uiversion.h"
#include "ui/uienginehost.h"
#include "ui/uishell.h"
#include "ui/uiview.h"

#include <memory>

namespace {

// The desync dialog with a made-up session: it never settles, so only a click closes it.
class PreviewDesyncServiceClass : public UIDesyncServiceClass
{
	public:
		explicit PreviewDesyncServiceClass(bool host) : Host(host) {}

		virtual void Read(UIDesyncState & state) override
		{
			state = UIDesyncState();
			state.Host = Host;
			state.Players = {
				{"Mentalhomiega", "OK", "#80ff80", "wolhost.pcx"},
				{"Guest Two", "Out of sync", "#ff6060", ""},
				{"Guest Three", "OK", "#80ff80", ""},
			};
			state.Chat = {"Mentalhomiega: what happened?", "Guest Two: my game stopped at frame 4021"};
			state.LoadEnabled = Host;
			state.Report = true;
			state.ContinueEnabled = Host;
			state.QuitEnabled = true;
			state.Counting = !Host;
			state.CountdownText = "Host deciding in 24 seconds";
			state.Countdown = 0.6f;
			state.CountdownColor = "#ffcc66";
		}

		virtual void Say(char const *) override {}
		virtual bool Settled(void) override { return(false); }

	private:
		bool Host;
};

UIReconnectBoxClass & Reconnect_Box(void)
{
	static UIReconnectBoxClass box;
	return(box);
}

}	// namespace


bool UI_Show_Sample_Dialog(std::string const & name)
{
	if (name == "message") {
		UI_Message_Box("The map could not be found on this computer. Download it from the host, or choose another one?", 0, "Download", "Choose another", "Cancel");
	} else if (name == "abort") {
		UIAbortState state;
		state.RestartCaption = "Restart";
		UIAbortPresenterClass presenter(state);
		std::unique_ptr<UIViewClass> view = UI_Abort_View(presenter);
		UI_Run_Modal(*view);
	} else if (name == "mission-lost" || name == "mission-lost-new") {
		UIMissionLostState state;
		state.Mission = "Operation: Time Lapse";
		state.SaveStamp = (name == "mission-lost") ? "23/12/2026  15:04" : "";
		state.Difficulty = 1;
		state.DifficultyNames = UI_Difficulty_Names();
		UIMissionLostPresenterClass presenter(state);
		std::unique_ptr<UIViewClass> view = UI_Mission_Lost_View(presenter);
		UI_Run_Modal(*view);
	} else if (name == "desync" || name == "desync-wait") {
		PreviewDesyncServiceClass service(name == "desync");
		UIDesyncPresenterClass presenter(service);
		std::unique_ptr<UIViewClass> view = UI_Desync_View(presenter);
		UIShell.Run_Modal(*view, []() { return(false); });
	} else if (name == "confirm") {
		UI_Confirm_Mode_Dialog();
	} else if (name == "version") {
		UI_Version_Dialog();
	} else if (name == "reconnect") {
		UIReconnectState state;
		state.Players = {{"You", 1.0f, "#00c800"}, {"Guest Two", 0.3f, "#c80000", "11 s", true}, {"Guest Three", 0.7f, "#c8c800", "5 s", true}};
		state.Messages = {"Waiting for Guest Two", "Guest Three is catching up"};
		state.TimeRemaining = "Time remaining: 0:42";
		Reconnect_Box().Show(state);
	} else if (name == "reconnect-hide") {
		Reconnect_Box().Hide();
	} else {
		return(false);
	}
	return(true);
}
