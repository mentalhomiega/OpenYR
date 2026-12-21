/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "ui/uilobbysounds.h"

#include "_deploymentconfig.h"
#include "_rules.h"
#include "dbgprint.h"
#include "deploymentconfig.h"
#include "goptions.h"
#include "rules.h"
#include "sdl/sdlwindow.h"
#include "strutil.h"
#include "voc.h"

#include <chrono>



extern bool GameInFocus;


namespace
{

// The sound a cue plays: the mod's named sound, none when the mod says "none", else the rules' own. The stock rules set no
// PlayerLeft, so a leaving player sounds as GameClosed there.
VocType Sound_Of(UILobbyCue cue)
{
	if (cue == UILobbyCue::READY) {
		return(VOC_NONE);
	}
	std::string const & named = DeploymentConfig.LobbySoundNames[(int)cue];
	if (!named.empty()) {
		return(Equals_No_Case(named, "none") ? VOC_NONE : VocClass::From_Name(named.c_str()));
	}
	switch (cue) {
		case UILobbyCue::JOIN:
			return(Rule->PlayerJoined);
		case UILobbyCue::LEAVE:
			return(Rule->PlayerLeft != VOC_NONE ? Rule->PlayerLeft : Rule->GameClosed);
		case UILobbyCue::MESSAGE:
			return(Rule->IncomingMessage);
		default:
			return(Rule->GameForming);
	}
}

long long Now_Ms(void)
{
	return(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
}

LobbyAlertGateClass Gate;

}


bool UI_Lobby_Sounds_In_Force(void)
{
	return(DeploymentConfig.LobbySounds.value_or(Options.LobbyAlerts != (int)LobbyAlertMode::OFF));
}


bool UI_Lobby_Sounds_Forced(void)
{
	return(DeploymentConfig.LobbySounds.has_value());
}


char const * UI_Lobby_Cue_Name(UILobbyCue cue)
{
	static char const * const names[] = {"join", "leave", "message", "start", "ready"};
	return(names[(int)cue]);
}


void UI_Lobby_Alert_Raise(UILobbyEvent const & event)
{
	LobbyAlertCase c;
	c.Event = event.Cue;
	c.Own = event.Own;
	c.Ignored = event.Ignored;
	c.Host = event.Host;
	c.Mentioned = event.Mentioned;
	c.InFront = event.InFront.value_or(GameInFocus);
	c.Mode = (LobbyAlertMode)std::clamp(Options.LobbyAlerts, 0, 2);
	c.SoundForced = DeploymentConfig.LobbySounds;
	c.NowMs = Now_Ms();
	LobbyAlertDecision const decision = Gate.Decide(c);

	DebugString("AUTOTEST lobby alert %s sound=%d flash=%d front=%d\n", UI_Lobby_Cue_Name(event.Cue), decision.Sound ? 1 : 0,
		decision.Flash ? 1 : 0, c.InFront ? 1 : 0);
	if (decision.Sound && Rule != NULL) {
		VocType const voc = Sound_Of(event.Cue);
		if (voc != VOC_NONE) {
			Sound_Effect(voc);
		}
	}
	if (decision.Flash) {
		Main_Window_Flash(true);
	}
}


namespace
{
// The game raises alerts; a test harness that does not link this file has no handler.
bool const Registered = (UI_Lobby_Alert_Handler() = UI_Lobby_Alert_Raise, true);
}
