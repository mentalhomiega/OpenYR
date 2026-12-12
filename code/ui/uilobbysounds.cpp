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
#include "strutil.h"
#include "voc.h"



namespace
{

// The sound a cue plays: the mod's named sound, none when the mod says "none", else the rules' own.
VocType Sound_Of(UILobbyCue cue)
{
	std::string const & named = DeploymentConfig.LobbySoundNames[(int)cue];
	if (!named.empty()) {
		return(Equals_No_Case(named, "none") ? VOC_NONE : VocClass::From_Name(named.c_str()));
	}
	switch (cue) {
		case UILobbyCue::JOIN:
			return(Rule->PlayerJoined);
		case UILobbyCue::LEAVE:
			return(Rule->PlayerLeft);
		case UILobbyCue::MESSAGE:
			return(Rule->IncomingMessage);
		default:
			return(Rule->GameForming);
	}
}

}


bool UI_Lobby_Sounds_In_Force(void)
{
	return(DeploymentConfig.LobbySounds.value_or(Options.LobbySounds));
}


bool UI_Lobby_Sounds_Forced(void)
{
	return(DeploymentConfig.LobbySounds.has_value());
}


char const * UI_Lobby_Cue_Name(UILobbyCue cue)
{
	static char const * const names[] = {"join", "leave", "message", "start"};
	return(names[(int)cue]);
}


void UI_Lobby_Cue_Play(UILobbyCue cue)
{
	bool const on = UI_Lobby_Sounds_In_Force();
	DebugString("AUTOTEST lobby cue %s %s\n", UI_Lobby_Cue_Name(cue), on ? "played" : "muted");
	if (on && Rule != NULL) {
		VocType const voc = Sound_Of(cue);
		if (voc != VOC_NONE) {
			Sound_Effect(voc);
		}
	}
}


namespace
{
// The game plays cues; a test harness that does not link this file has no handler.
bool const Registered = (UI_Lobby_Cue_Handler() = UI_Lobby_Cue_Play, true);
}
