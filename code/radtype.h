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

#include <optional>
#include <string>
#include <vector>

#include "rgb.h"

class CCINIClass;
class SaveStreamClass;
class WarheadTypeClass;


// What one kind of radiation does, with every key that its section leaves out taken from [Radiation].
struct RadiationValues
{
	int DurationMultiple;
	int ApplicationDelay;
	int BuildingApplicationDelay;
	int BuildingDamageMaxCount;
	int LevelMax;
	int LevelDelay;
	int LightDelay;
	double LevelFactor;
	double LightFactor;
	double TintFactor;
	RGBClass Color;
	WarheadTypeClass const * SiteWarhead;
	bool IsWarheadDetonated;
	bool IsWarheadDetonatedFull;
	bool IsOwned;
	bool IsInvokerKept;
};


// The keys of one radiation type, unset where its section leaves them out.
struct RadiationTypeKeys
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("RadDurationMultiple", self.DurationMultiple);
		visit("RadApplicationDelay", self.ApplicationDelay);
		visit("RadApplicationDelay.Building", self.BuildingApplicationDelay);
		visit("RadBuildingDamageMaxCount", self.BuildingDamageMaxCount);
		visit("RadLevelMax", self.LevelMax);
		visit("RadLevelDelay", self.LevelDelay);
		visit("RadLightDelay", self.LightDelay);
		visit("RadLevelFactor", self.LevelFactor);
		visit("RadLightFactor", self.LightFactor);
		visit("RadTintFactor", self.TintFactor);
		visit("RadColor", self.Color);
		visit("RadSiteWarhead", self.SiteWarhead);
		visit("RadSiteWarhead.Detonate", self.IsWarheadDetonated);
		visit("RadSiteWarhead.Detonate.Full", self.IsWarheadDetonatedFull);
		visit("RadHasOwner", self.IsOwned);
		visit("RadHasInvoker", self.IsInvokerKept);
	}

	std::optional<int> DurationMultiple;
	std::optional<int> ApplicationDelay;
	std::optional<int> BuildingApplicationDelay;
	std::optional<int> BuildingDamageMaxCount;
	std::optional<int> LevelMax;
	std::optional<int> LevelDelay;
	std::optional<int> LightDelay;
	std::optional<double> LevelFactor;
	std::optional<double> LightFactor;
	std::optional<double> TintFactor;
	std::optional<RGBClass> Color;
	WarheadTypeClass const * SiteWarhead = nullptr;
	std::optional<bool> IsWarheadDetonated;
	std::optional<bool> IsWarheadDetonatedFull;
	std::optional<bool> IsOwned;
	std::optional<bool> IsInvokerKept;
};


/*
 * The [RadiationTypes] of the rules and the keys Phobos adds to [Radiation]. The type numbered GENERAL is [Radiation] itself. While
 * a mod sets none of this, Is_Custom is false and radiation works as it does without these keys.
 */
class RadiationTypes
{
	public:
		static constexpr int GENERAL = -1;

		// Reads the types on the list and the keys of [Radiation].
		void Read(CCINIClass const & ini);

		// The number of the type a weapon names, which is read and put on the list when it is not there yet.
		int Find_Or_Make(CCINIClass const & ini, char const * name);

		RadiationValues Values(int type) const;
		bool Is_Custom(void) const;

		// Whether any radiation hurts structures.
		bool Reaches_Buildings(void) const;

		char const * Name(int type) const;
		void Serialize(SaveStreamClass & stream);
		void Detach(void const * target);

		// UseGlobalRadApplicationDelay: whether the delays of [Radiation] apply to every type.
		bool IsGlobalDelay = true;

	private:
		struct Type
		{
			void Serialize(SaveStreamClass & stream);

			std::string Name;
			RadiationTypeKeys Keys;
		};

		std::vector<Type> Types;
		RadiationTypeKeys General;
};
