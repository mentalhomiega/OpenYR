/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "ui/screens/room/uiroomdlg.h"

#include "_rules.h"
#include "data.h"
#include "globals.h"
#include "options.h"
#include "rules.h"
#include "session.h"

#include <algorithm>


/// <summary>
/// The options a match has when nobody changes one: the values of [MultiplayerDialogSettings].
/// </summary>
static UIRoomOptions Rules_Options(UIRoomSetup const & setup)
{
	UIRoomOptions options;
	options.Bases = Rule->IsMPBasesOn;
	options.Crates = Rule->IsMPCrates;
	options.ShortGame = Rule->IsMPShortGame;
	options.Allies = Rule->AllyChangeAllowed;
	options.FogOfWar = Rule->IsMPFogOfWar;
	options.Bridges = Rule->IsMPBridgeDestruction;
	options.MultiEngineer = Rule->IsMPMultiEngineer;
	options.Redeploy = Rule->IsMPMCVRedeploys;
	options.SuperWeapons = Rule->IsMPSuperWeapons;
	options.BuildOffAlly = Rule->IsMPBuildOffAlly;
	options.GameSpeed = OptionsClass::Slider_From_Speed(Rule->MPGameSpeed);
	options.Credits = std::max(setup.CreditsMin, std::min(Rule->MPMoney, setup.CreditsMax));
	options.UnitCount = std::clamp(Rule->MPUnitCount, setup.UnitCountMin, setup.UnitCountMax);
	options.TechLevel = std::clamp(Rule->MPBuildLevel, 1, static_cast<int>(MPLAYER_BUILD_LEVEL_MAX));
	return(options);
}


void UI_Room_Read_Session(UIRoomSetup & setup, int credits_min, int credits_step)
{
	setup.CreditsMin = credits_min;
	setup.CreditsMax = Rule->MPMaxMoney;
	setup.CreditsStep = credits_step;
	setup.UnitCountMin = SessionClass::CountMin[1];
	setup.UnitCountMax = SessionClass::CountMax[1];
	setup.TechLevelMax = MPLAYER_BUILD_LEVEL_MAX;
	setup.Defaults = Rules_Options(setup);

	GameOptionsType const & options = Session.Options;
	setup.Bases = options.Bases;
	setup.Crates = options.Goodies;
	setup.ShortGame = options.ShortGame;
	setup.Allies = options.AlliesAllowed;
	setup.HarvesterTruce = options.HarvTruce;
	setup.FogOfWar = options.FogOfWar;
	setup.Bridges = options.BridgeDestruction;
	setup.MultiEngineer = options.CrapEngineers;
	setup.Redeploy = options.MCVRedeploy;
	setup.SuperWeapons = options.SWAllowed;
	setup.BuildOffAlly = options.BuildOffAlly;
	setup.GameSpeed = OptionsClass::Slider_From_Speed(options.GameSpeed);
	setup.UnitCount = options.UnitCount;
	setup.TechLevel = BuildLevel;
	setup.Credits = options.Credits;
}


void UI_Room_Write_Session(UIRoomOptions const & options)
{
	Session.Options.Bases = options.Bases;
	Session.Options.Goodies = options.Crates;
	Session.Options.ShortGame = options.ShortGame;
	Session.Options.AlliesAllowed = options.Allies;
	Session.Options.HarvTruce = options.HarvesterTruce;
	Session.Options.FogOfWar = options.FogOfWar;
	Session.Options.BridgeDestruction = options.Bridges;
	Session.Options.CrapEngineers = options.MultiEngineer;
	Session.Options.MCVRedeploy = options.Redeploy;
	Session.Options.SWAllowed = options.SuperWeapons;
	Session.Options.BuildOffAlly = options.BuildOffAlly;
	Session.Options.GameSpeed = OptionsClass::Speed_From_Slider(options.GameSpeed);
	Session.Options.UnitCount = options.UnitCount;
	Session.Options.Credits = options.Credits;
	BuildLevel = options.TechLevel;
}
