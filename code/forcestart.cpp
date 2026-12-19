/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "forcestart.h"

#include "strutil.h"

#include <algorithm>


std::string Force_Start_Names(std::vector<std::string> const & names)
{
	// Four or more would not fit on a line of the question, so the rest are counted.
	std::size_t const shown = names.size() > 3 ? 2 : names.size();
	std::vector<std::string> parts(names.begin(), names.begin() + shown);
	if (names.size() > shown) {
		std::size_t const rest = names.size() - shown;
		parts.push_back(std::to_string(rest) + (rest == 1 ? " other" : " others"));
	}
	std::string text;
	for (std::size_t index = 0; index < parts.size(); ++index) {
		text += (index == 0 ? "" : index + 1 == parts.size() ? " and " : ", ") + parts[index];
	}
	return(text);
}


std::string Force_Start_Question(std::vector<std::string> const & names)
{
	return(Force_Start_Names(names) + (names.size() == 1 ? " is" : " are") + " not ready. Start anyway?");
}


bool Force_Start_Covers(std::vector<std::string> const & named, std::vector<std::string> const & current)
{
	return(std::all_of(current.begin(), current.end(), [&named](std::string const & name) {
		return(std::any_of(named.begin(), named.end(), [&name](std::string const & asked) { return(Lower(asked) == Lower(name)); }));
	}));
}


void ForceStartAskClass::Open(std::vector<std::string> const & names)
{
	if (names.empty()) {
		return;
	}
	Opened = true;
	Asked = names;
	Question = Force_Start_Question(Asked);
}


void ForceStartAskClass::Close(void)
{
	Opened = false;
	Asked.clear();
	Question.clear();
}


bool ForceStartAskClass::Update(std::vector<std::string> const & names, bool possible)
{
	if (!Opened) {
		return(false);
	}
	if (names.empty() || !possible) {
		Close();
		return(true);
	}
	if (names == Asked) {
		return(false);
	}
	Asked = names;
	Question = Force_Start_Question(Asked);
	return(true);
}
