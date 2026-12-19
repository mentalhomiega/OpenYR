/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The host's Force start in a CnCNet room or the LAN lobby: the question that names the players who are not ready, and the
// bookkeeping that keeps it true while the list changes (docs/LOBBY_MODES.md).

#pragma once

#include <string>
#include <vector>


// "Player_ and Other_ are not ready. Start anyway?" for one, two or three names; from four, the first two and a count.
std::string Force_Start_Question(std::vector<std::string> const & names);

// "Alpha, Beta and Gamma", or "Alpha, Beta and 3 others" from four names on.
std::string Force_Start_Names(std::vector<std::string> const & names);

// Whether every player in current is also in named, ignoring case. A forced start only goes ahead when this holds, so it
// never starts with somebody the host was not asked about.
bool Force_Start_Covers(std::vector<std::string> const & named, std::vector<std::string> const & current);


// The question the host answers. Update keeps it true to the list: it follows a changed list, and closes when nobody is
// left to wait for or the start can no longer be forced.
class ForceStartAskClass
{
	public:
		bool Is_Open(void) const { return(Opened); }
		std::vector<std::string> const & Names(void) const { return(Asked); }
		std::string const & Text(void) const { return(Question); }

		// The host pressed Force start with these players not ready.
		void Open(std::vector<std::string> const & names);
		void Close(void);

		// The players not ready now, and whether a forced start is possible. True when what the screen shows changed.
		bool Update(std::vector<std::string> const & names, bool possible);

	private:
		bool Opened = false;
		std::vector<std::string> Asked;
		std::string Question;
};
