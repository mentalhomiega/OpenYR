/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.

#include "always.h"

#include "phobosgeneral.h"

#include "ccini.h"
#include "dbgprint.h"
#include "nametable.h"
#include "savestream.h"

#include <algorithm>
#include <cstdio>
#include <iterator>


PhobosGeneralKeys::TeamDelayKind Team_Delay_Kind_From_Name(char const * text, PhobosGeneralKeys::TeamDelayKind fallback)
{
	static constexpr NameEntry Names[] = {
		{"startingpoint", PhobosGeneralKeys::TEAM_DELAY_STARTING_POINT},
		{"playercount", PhobosGeneralKeys::TEAM_DELAY_PLAYER_COUNT},
		{"allies", PhobosGeneralKeys::TEAM_DELAY_ALLIES},
		{"ally", PhobosGeneralKeys::TEAM_DELAY_ALLIES},
		{"enemies", PhobosGeneralKeys::TEAM_DELAY_ENEMIES},
		{"enemy", PhobosGeneralKeys::TEAM_DELAY_ENEMIES},
		{"alivecount", PhobosGeneralKeys::TEAM_DELAY_ALIVE_COUNT},
		{"aliveallies", PhobosGeneralKeys::TEAM_DELAY_ALIVE_ALLIES},
		{"alliveally", PhobosGeneralKeys::TEAM_DELAY_ALIVE_ALLIES},
		{"aliveenemies", PhobosGeneralKeys::TEAM_DELAY_ALIVE_ENEMIES},
		{"aliveenemy", PhobosGeneralKeys::TEAM_DELAY_ALIVE_ENEMIES},
		{"none", PhobosGeneralKeys::TEAM_DELAY_NONE},
	};
	int const kind = Enum_From_Name(Names, text, -1);
	if (kind < 0 && text[0] != '\0') {
		DebugString("Rules: TeamDelays.DynamicType=%s is not a known kind\n", text);
	}
	return(kind >= 0 ? (PhobosGeneralKeys::TeamDelayKind)kind : fallback);
}


int PhobosGeneralKeys::Team_Delay(int players, int difficulty) const
{
	if (players < 1 || players > TEAM_DELAY_COUNTS || difficulty < 0 || difficulty >= (int)std::size(TeamDelays[0].Frames)) {
		return(0);
	}
	return(std::max(TeamDelays[players - 1].Frames[difficulty], 0));
}


/// <summary>
/// Reads the keys from a rules file or a map. An absent key keeps its value.
/// </summary>
void PhobosGeneralKeys::Read(CCINIClass const & ini)
{
	static char const * const GENERAL = "General";

	TeamDelaysCounted = Team_Delay_Kind_From_Name(ini.Get_String(GENERAL, "TeamDelays.DynamicType").c_str(), TeamDelaysCounted);
	for (int index = 0; index < TEAM_DELAY_COUNTS; index++) {
		char entry[32];
		std::snprintf(entry, sizeof(entry), "TeamDelays.Count%d", index + 1);
		std::array<int, 3> & frames = TeamDelays[index].Frames;
		std::sscanf(ini.Get_String(GENERAL, entry).c_str(), "%d,%d,%d", &frames[0], &frames[1], &frames[2]);
	}
	RecruitableOnLiberate = ini.Get_Int(GENERAL, "SetRecruitableOnLiberate", RecruitableOnLiberate);
	AIChronoSphere = ini.Get_String(GENERAL, "AIChronoSphereSW", AIChronoSphere.c_str());
	AIChronoWarp = ini.Get_String(GENERAL, "AIChronoWarpSW", AIChronoWarp.c_str());
	IsControlledMCVDeployAllowed = ini.Get_Bool(GENERAL, "AllowDeployControlledMCV", IsControlledMCVDeployAllowed);
	Read_Banner_Types(ini, BannerTypes);
}


void PhobosGeneralKeys::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(TeamDelaysCounted);
	for (TeamDelayType & delay : TeamDelays) {
		stream.Serialize(delay);
	}
	stream.Serialize(RecruitableOnLiberate);
	stream.Serialize(AIChronoSphere);
	stream.Serialize(AIChronoWarp);
	stream.Serialize(IsControlledMCVDeployAllowed);
	stream.Serialize(BannerTypes);
}
