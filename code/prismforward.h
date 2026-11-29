/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <climits>
#include <string>
#include <vector>

class CCINIClass;
class WeaponTypeClass;

// What a structure does in an Ares prism network (PrismForwarding=).
enum PrismRoleType {
	PRISM_ROLE_DEFAULT = -1,	// yes for [General] PrismType, no for every other type
	PRISM_ROLE_NO,
	PRISM_ROLE_YES,				// supports and fires
	PRISM_ROLE_FORWARD,			// supports only
	PRISM_ROLE_ATTACK,			// fires only
};

// The PrismForwarding.* keys of one BuildingType (Ares). A value that falls back to a [General] key keeps a
// sentinel here, so the [General] value is read when the network forms.
struct PrismForwardingKeys {
	PrismRoleType Role = PRISM_ROLE_DEFAULT;

	// The types this tower supports; empty for its own type only.
	std::vector<std::string> Targets;

	// INT_MIN gives [General] PrismSupportMax; -1 places no limit.
	int MaxFeeds = INT_MIN;
	int MaxChainLength = 1;
	int MaxNetworkSize = INT_MIN;

	// The share of the shot this tower adds, 1.0 for 100%; unset gives [General] PrismSupportModifier.
	double SupportModifier = 0.0;
	bool IsSupportModifierSet = false;

	int DamageAdd = 0;
	bool IsToAllies = false;
	bool IsBreakSupport = false;
	int ChargeDelay = 1;

	// Below 0, the thickness a supported firing beam gains; above 0, the gain per link behind each beam.
	int Intensity = -2;

	WeaponTypeClass * SupportWeapon = nullptr;
	WeaponTypeClass * EliteSupportWeapon = nullptr;

	void Read(CCINIClass const & ini, char const * section);

	template<typename S>
	void Serialize(S & stream)
	{
		stream.Serialize(Role);
		stream.Serialize(Targets);
		stream.Serialize(MaxFeeds);
		stream.Serialize(MaxChainLength);
		stream.Serialize(MaxNetworkSize);
		stream.Serialize(SupportModifier);
		stream.Serialize(IsSupportModifierSet);
		stream.Serialize(DamageAdd);
		stream.Serialize(IsToAllies);
		stream.Serialize(IsBreakSupport);
		stream.Serialize(ChargeDelay);
		stream.Serialize(Intensity);
		stream.Serialize(SupportWeapon);
		stream.Serialize(EliteSupportWeapon);
	}
};

namespace PrismRules
{
	// The PrismForwarding= value as a role: forward, attack, or a yes or no value read as Get_Bool reads one.
	inline PrismRoleType Parse_Role(std::string const & text, PrismRoleType fallback)
	{
		auto same = [&text](char const * word) {
			if (text.size() != std::char_traits<char>::length(word)) return(false);
			for (size_t at = 0; at < text.size(); at++) {
				char a = text[at];
				if (a >= 'A' && a <= 'Z') a = (char)(a - 'A' + 'a');
				if (a != word[at]) return(false);
			}
			return(true);
		};
		if (same("forward")) return(PRISM_ROLE_FORWARD);
		if (same("attack")) return(PRISM_ROLE_ATTACK);
		if (text.empty()) return(fallback);
		char const first = text[0];
		if (first == 'y' || first == 'Y' || first == 't' || first == 'T' || first == '1') return(PRISM_ROLE_YES);
		if (first == 'n' || first == 'N' || first == 'f' || first == 'F' || first == '0') return(PRISM_ROLE_NO);
		return(fallback);
	}

	inline bool Supports(PrismRoleType role) {return(role == PRISM_ROLE_YES || role == PRISM_ROLE_FORWARD);}
	inline bool Fires(PrismRoleType role) {return(role == PRISM_ROLE_YES || role == PRISM_ROLE_ATTACK);}

	// A limit key's value with its [General] fallback; -1 and any other value below 0 mean no limit.
	inline int Limit(int value, int general) {return(value == INT_MIN ? general : value);}
	inline bool Within(int count, int limit) {return(limit < 0 || count < limit);}

	// The damage of the firing tower's shot: the base, plus every member's DamageAdd, times 100% plus every member's
	// SupportModifier, cut to a whole number.
	inline int Network_Damage(int base, int damage_add, double modifier_sum)
	{
		return((int)((base + damage_add) * (1.0 + modifier_sum)));
	}

	// The frames a member at depth `depth` of a network `deepest` links long waits beyond its own charge, so the
	// farthest towers start first; a ChargeDelay below 1 counts as 1.
	inline int Chain_Wait(int deepest, int depth, int charge_delay)
	{
		return((deepest - depth) * (charge_delay < 1 ? 1 : charge_delay));
	}

	// The pixels a beam gains over its stock thickness. `height` is the most links behind the tower that draws it, 0
	// for a tower nothing feeds. A negative intensity thickens only the firing beam, and only when it is supported.
	inline int Beam_Boost(int intensity, int height, bool is_firing, bool is_supported)
	{
		if (intensity < 0) {
			return(is_firing && is_supported ? -intensity : 0);
		}
		return(height * intensity);
	}
}
