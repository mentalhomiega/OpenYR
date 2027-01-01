/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.

#pragma once

#include "phobosbanner.h"

#include <array>
#include <optional>
#include <string>
#include <vector>

class CCINIClass;
class SaveStreamClass;


/*
 * The keys of [General], [AudioVisual], [CombatDamage] and [CrateRules] that Phobos adds for the computer player's teams,
 * structures, crates and other parts that no object type owns. Every default keeps the game as it is without the key.
 */
struct PhobosGeneralKeys
{
	void Read(CCINIClass const & ini);
	void Serialize(SaveStreamClass & stream);

	// Which players TeamDelays.Count<n> counts.
	enum TeamDelayKind : int {
		TEAM_DELAY_STARTING_POINT,	// The start positions of the map.
		TEAM_DELAY_PLAYER_COUNT,
		TEAM_DELAY_ALLIES,
		TEAM_DELAY_ENEMIES,
		TEAM_DELAY_ALIVE_COUNT,
		TEAM_DELAY_ALIVE_ALLIES,
		TEAM_DELAY_ALIVE_ENEMIES,
		TEAM_DELAY_NONE,
	};
	static constexpr int TEAM_DELAY_COUNTS = 8;

	struct TeamDelayType
	{
		std::array<int, 3> Frames = {};		// By the computer player's difficulty, as TeamDelays.

		template<typename S>
		void Serialize(S & stream)
		{
			for (int & frames : Frames) {
				stream.Serialize(frames);
			}
		}
	};

	TeamDelayKind TeamDelaysCounted = TEAM_DELAY_STARTING_POINT;
	std::array<TeamDelayType, TEAM_DELAY_COUNTS> TeamDelays;

	// The frames between two teams when this many players are counted, or 0 to keep TeamDelays.
	int Team_Delay(int players, int difficulty) const;

	// SetRecruitableOnLiberate: above 0 a unit that leaves a team may join another one, 0 it may not, below 0 it stays as it is.
	int RecruitableOnLiberate = -1;

	// The superweapons with which a computer player's team chronoshifts, or empty for those of the house.
	std::string AIChronoSphere;
	std::string AIChronoWarp;

	// AllowDeployControlledMCV: may a construction vehicle or yard under mind control deploy and pack up?
	bool IsControlledMCVDeployAllowed = false;

	// The types of [BannerTypes].
	std::vector<PhobosBannerType> BannerTypes;
};


// Reads the kind of TeamDelays.DynamicType. An unknown word keeps the fallback.
PhobosGeneralKeys::TeamDelayKind Team_Delay_Kind_From_Name(char const * text, PhobosGeneralKeys::TeamDelayKind fallback);
