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
#include "data.h"
#include "event.h"
#include "gamedlg.h"
#include "globals.h"
#include "goptions.h"
#include "house.h"
#include "ipxmgr.h"
#include "language/language.h"
#include "loaddlg.h"
#include "nettiming.h"
#include "options.h"
#include "playerdisplay.h"
#include "queue.h"
#include "replay.h"
#include "savemgr.h"
#include "scenario.h"
#include "session.h"
#include "stimer.h"
#include "ui/screens/colorpick/uicolorpick.h"
#include "ui/screens/gameopt/uigameopt.h"
#include "ui/screens/keys/uikeys.h"
#include "ui/screens/players/uiplayers.h"
#include "ui/uienginehost.h"
#include "ui/uishell.h"
#include "ui/uiview.h"

#include <cstdio>
#include <cstring>
#include <string>


namespace
{

std::string Player_Status(HouseClass const & house)
{
	if (house.IsObserver) {
		return("Watching");
	}
	if (house.IsDefeated) {
		return("Defeated");
	}
	if (house.Is_Watching()) {
		return("Watching");
	}
	if (&house == PlayerPtr) {
		return("You");
	}
	int const index = Ipx.Connection_Index(house.HeapID);
	if (index == ConnManClass::CONNECTION_NONE) {
		return("Not connected");
	}
	int const milliseconds = (int)Ipx.Avg_Response_Time(index) * TIMER_TICK_MILLISECONDS;
	return(milliseconds > 0 ? std::to_string(milliseconds) + " ms" : std::string("-"));
}


void Read_Players(UIGameOptionsState & state)
{
	state.Players.clear();
	state.Watchers.clear();
	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass const * const house = Houses[index];
		if (house != NULL && house->IsHuman) {
			(house->IsObserver ? state.Watchers : state.Players).push_back(
				{Session.Shown_Name(house), Player_Status(*house), "background-color: " + UI_Color_CSS(House_Display_RGB(house))});
		}
	}
}


void Read_Connection(UIGameOptionsState & state)
{
	if (!state.Internet) {
		return;
	}

	NetTiming::TimingSettings const settings = Session.Network_Quality_Settings();
	NetTiming::ConnectionQuality const quality = NetTiming::Connection_Quality_For_Settings(settings);
	unsigned int const rung = (settings.FrameSendRate >= NetTiming::MINIMUM_TIMING_RUNG
		&& settings.FrameSendRate <= NetTiming::MAXIMUM_TIMING_RUNG)
		? settings.FrameSendRate : NetTiming::MAXIMUM_TIMING_RUNG;

	state.ConnectionLowest = (int)NetTiming::MINIMUM_TIMING_RUNG;
	state.ConnectionHighest = (int)NetTiming::MAXIMUM_TIMING_RUNG;
	state.Connection = (int)(NetTiming::MINIMUM_TIMING_RUNG + NetTiming::MAXIMUM_TIMING_RUNG - rung);

	char label[64];
	std::snprintf(label, sizeof(label), Fetch_String(TXT_CONNECTION_QUALITY_RUNG),
		Fetch_String(Network_Quality_Text_ID(quality)));
	state.ConnectionName = label;
}


class UIGameOptionsEngineServiceClass : public UIGameOptionsServiceClass
{
	public:
		virtual void Read(UIGameOptionsState & state) override
		{
			UI_Game_Options_State(state);
		}

		virtual void Read_Match(UIGameOptionsState & state) override
		{
			Read_Players(state);
			Read_Connection(state);
		}

		virtual void Save(void) override
		{
			char description[512];
			std::snprintf(description, sizeof(description), "%s", SaveManager.Save_Title().c_str());
			LoadOptionsClass().Save(description, sizeof(description));
		}

		virtual void Delete(void) override
		{
			LoadOptionsClass().Delete();
		}

		virtual bool Load(void) override
		{
			return(LoadOptionsClass().Load());
		}

		virtual void Show_Players(void) override
		{
			UI_Players_Dialog();
		}

		virtual void Show_Keys(void) override
		{
			UI_Keys_Dialog();
		}
};

}


void UI_Game_Options_State(UIGameOptionsState & state)
{
	state = UIGameOptionsState();
	state.Solo = (Session.Type == GAME_NORMAL || Session.Type == GAME_SKIRMISH);
	state.Internet = (Session.Type == GAME_INTERNET);

	if (state.Solo) {
		bool const present = LoadOptionsClass().Files_Present();
		state.LoadEnabled = present;
		state.DeleteEnabled = present;
		state.BriefingEnabled = (Session.Type != GAME_SKIRMISH);
	} else {
		state.SaveEnabled = SaveManager.Is_Multiplayer_Saving_Allowed();
		state.LoadEnabled = SaveManager.Multiplayer_Load_Is_Allowed()
			&& MultiplayerLoadOptionsClass().Files_Present();
		Read_Players(state);
		Read_Connection(state);
	}

	if (Session.Type != GAME_NORMAL) {
		state.AbortCaption = "Leave Match";
		state.ResumeCaption = "Resume Match";
	}

	// A replay is watched, so there is nothing to save, and a loaded save would leave the replay.
	if (Replay_Is_Playing()) {
		state.AbortCaption = "Leave Replay";
		state.ResumeCaption = "Resume Replay";
		state.SaveEnabled = false;
		state.LoadEnabled = false;
		state.DeleteEnabled = false;
	}

	if (!state.Internet) {
		return;
	}

	for (int index = 0; index < OptionsClass::MAX_SPEED_SETTING; index++) {
		state.SpeedNames.push_back(Fetch_String(GameSpeedNames[index]));
	}
	state.Speed = OptionsClass::Slider_From_Speed(Options.GameSpeed);
}


void UI_Game_Options_Warm(void)
{
	UIGameOptionsState state;
	UI_Game_Options_State(state);

	UIGameOptionsEngineServiceClass service;
	UIGameOptionsPresenterClass presenter(service, state);
	std::unique_ptr<UIViewClass> view = UI_Game_Options_View(presenter);
	view->Prepare(UIShell);
}


UIGameOptionsChoice UI_Game_Options_Dialog(void)
{
	UIGameOptionsState state;
	UI_Game_Options_State(state);

	UIGameOptionsEngineServiceClass service;
	UIGameOptionsPresenterClass presenter(service, state);
	std::unique_ptr<UIViewClass> view = UI_Game_Options_View(presenter);

	if (UI_Run_Modal(*view) == UI_RESULT_FAILED_TO_OPEN) {
		return(UI_GAME_OPTIONS_RESUME);
	}

	UIGameOptionsChoice const choice = presenter.Choice;

	if (state.Internet && presenter.SpeedChanged) {
		int const speed = OptionsClass::Speed_From_Slider(presenter.State.Speed);
		if (Options.GameSpeed != speed && !PlayerPtr->Is_Watching()) {
			OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::GAMESPEED, speed));
		}
	}

	if (!state.Solo && choice == UI_GAME_OPTIONS_SAVE) {
		OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::SAVEGAME));
	}
	if (!state.Solo && choice == UI_GAME_OPTIONS_LOAD) {
		SpecialDialog = SDLG_LOAD;
	}

	return(choice);
}
