/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "cncnet/cncnetignore.h"

#include "cncnet/cncnetlobby.h"
#include "cncnet/cncnettext.h"

#include <algorithm>


bool CnCNetIgnoreListClass::Contains(std::string const & nick) const
{
	return(std::any_of(List.begin(), List.end(), [&nick](std::string const & entry) { return(CnCNetLobbyClass::Same_Nick(entry, nick)); }));
}


bool CnCNetIgnoreListClass::Add(std::string const & nick)
{
	if (nick.empty() || std::any_of(nick.begin(), nick.end(), [](char c) { return(CnCNet_Is_Join_Unsafe(c)); }) || Contains(nick)) {
		return(false);
	}
	List.push_back(nick);
	return(true);
}


bool CnCNetIgnoreListClass::Remove(std::string const & nick)
{
	return(std::erase_if(List, [&nick](std::string const & entry) { return(CnCNetLobbyClass::Same_Nick(entry, nick)); }) > 0);
}


bool CnCNetIgnoreListClass::Toggle(std::string const & nick)
{
	if (Remove(nick)) {
		return(false);
	}
	return(Add(nick));
}


void CnCNetIgnoreListClass::Assign(std::vector<std::string> const & names)
{
	List.clear();
	for (std::string const & nick : names) {
		Add(nick);
	}
}
