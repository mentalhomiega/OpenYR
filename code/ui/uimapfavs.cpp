/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "strutil.h"
#include "ui/uimapfavs.h"

#include <algorithm>


namespace
{

std::vector<std::string>::const_iterator Find(std::vector<std::string> const & list, std::string const & file)
{
	std::string const wanted = Lower(file);
	return(std::find_if(list.begin(), list.end(), [&wanted](std::string const & name) { return(Lower(name) == wanted); }));
}

}


bool UIMapFavoritesClass::Is_Favorite(std::string const & file) const
{
	return(Find(Starred, file) != Starred.end());
}


bool UIMapFavoritesClass::Toggle_Favorite(std::string const & file)
{
	bool const starred = !Is_Favorite(file);
	Set_Favorite(file, starred);
	return(starred);
}


void UIMapFavoritesClass::Set_Favorite(std::string const & file, bool starred)
{
	auto const found = Find(Starred, file);
	if (starred && found == Starred.end() && !file.empty()) {
		Starred.push_back(file);
	} else if (!starred && found != Starred.end()) {
		Starred.erase(Starred.begin() + (found - Starred.begin()));
	}
}


void UIMapFavoritesClass::Note_Played(std::string const & file)
{
	if (file.empty()) {
		return;
	}
	auto const found = Find(Played, file);
	if (found != Played.end()) {
		Played.erase(Played.begin() + (found - Played.begin()));
	}
	Played.insert(Played.begin(), file);
	if (Played.size() > RECENT_MAX) {
		Played.resize(RECENT_MAX);
	}
}


int UIMapFavoritesClass::Recent_Rank(std::string const & file) const
{
	auto const found = Find(Played, file);
	return(found == Played.end() ? 0 : static_cast<int>(found - Played.begin()) + 1);
}


void UIMapFavoritesClass::Assign(std::vector<std::string> const & favorites, std::vector<std::string> const & recent)
{
	Starred.clear();
	Played.clear();
	for (std::string const & file : favorites) {
		Set_Favorite(file, true);
	}
	for (auto name = recent.rbegin(); name != recent.rend(); ++name) {
		Note_Played(*name);
	}
}
