/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <cctype>
#include <string>
#include <vector>

class BuildingClass;
class CCINIClass;
class FootClass;
class TechnoClass;

// One Ares tunnel network: the structures whose Tunnel= names it share one hold per house.
struct TunnelTypeStruct {
	std::string Name;

	// The most objects the network holds, each taking one place whatever its size.
	int Passengers = 0;

	// The largest Size that may enter; ejection does not check it.
	double MaxSize = 0.0;

	template<typename S>
	void Serialize(S & stream)
	{
		stream.Serialize(Name);
		stream.Serialize(Passengers);
		stream.Serialize(MaxSize);
	}
};

namespace TunnelNetworks
{
	// Adds the networks [TunnelTypes] lists and reads each one's section. A name listed before keeps its index
	// and reads its section again.
	void Read(CCINIClass const & ini, std::vector<TunnelTypeStruct> & types);

	// The index of the network with that name, matched without regard to case, or -1.
	inline int Find(std::vector<TunnelTypeStruct> const & types, char const * name)
	{
		if (name == nullptr) {
			return(-1);
		}
		for (int index = 0; index < (int)types.size(); index++) {
			std::string const & known = types[index].Name;
			size_t at = 0;
			while (at < known.size() && name[at] != '\0' && std::tolower((unsigned char)known[at]) == std::tolower((unsigned char)name[at])) {
				at++;
			}
			if (at == known.size() && name[at] == '\0') {
				return(index);
			}
		}
		return(-1);
	}

	// Whether an object of that size fits through an entrance of a network that holds `held` objects now.
	inline bool Admits(TunnelTypeStruct const & type, int held, double size)
	{
		return(held < type.Passengers && size <= type.MaxSize);
	}

	// Whether another entrance of the same network than this one still stands for its owner.
	bool Has_Other_Entrance(BuildingClass const & entrance);
}
