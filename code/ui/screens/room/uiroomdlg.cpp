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
	RulesClass const & rules = Lobby_Rules();
	UIRoomOptions options;
	options.Bases = rules.IsMPBasesOn;
	options.Crates = rules.IsMPCrates;
	options.ShortGame = rules.IsMPShortGame;
	options.Allies = rules.AllyChangeAllowed;
	options.FogOfWar = rules.IsMPFogOfWar;
	options.Bridges = rules.IsMPBridgeDestruction;
	options.MultiEngineer = rules.IsMPMultiEngineer;
	options.Redeploy = rules.IsMPMCVRedeploys;
	options.SuperWeapons = rules.IsMPSuperWeapons;
	options.BuildOffAlly = rules.IsMPBuildOffAlly;
	options.GameSpeed = OptionsClass::Slider_From_Speed(rules.MPGameSpeed);
	options.Credits = std::max(setup.CreditsMin, std::min(rules.MPMoney, setup.CreditsMax));
	options.UnitCount = std::clamp(rules.MPUnitCount, setup.UnitCountMin, setup.UnitCountMax);
	options.TechLevel = std::clamp(rules.MPBuildLevel, 1, static_cast<int>(MPLAYER_BUILD_LEVEL_MAX));
	return(options);
}


void UI_Room_Read_Session(UIRoomSetup & setup, int credits_min, int credits_step)
{
	setup.CreditsMin = credits_min;
	setup.CreditsMax = Lobby_Rules().MPMaxMoney;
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
