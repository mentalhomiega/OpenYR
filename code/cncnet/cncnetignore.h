/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The nicknames a player ignores in the CnCNet lobby and rooms. A nickname matches without regard to case, with
// the chat network's own folding ("[" and "{" are one letter). The list is kept in memory here; the screens'
// code keeps it in a file of the user folder (ui/uicncnetignore.h).

#pragma once

#include <string>
#include <vector>


class CnCNetIgnoreListClass
{
	public:
		bool Contains(std::string const & nick) const;

		/// Adds the nick. False when it is empty, holds a space, comma or control character (not a nick), or is listed already.
		bool Add(std::string const & nick);

		/// Takes the nick off. False when it was not listed.
		bool Remove(std::string const & nick);

		/// Adds the nick, or removes it when listed. Returns whether it is ignored now.
		bool Toggle(std::string const & nick);

		/// The nicks as they were first given, in the order added.
		std::vector<std::string> const & Names(void) const { return(List); }
		bool Empty(void) const { return(List.empty()); }

		/// Replaces the list, as read from a file; unusable and repeated nicks are dropped.
		void Assign(std::vector<std::string> const & names);

	private:
		std::vector<std::string> List;
};
