/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "utf8.h"

#include <cstddef>
#include <string_view>


struct MessageBreakType
{
	std::size_t Length;		// Bytes of the line that are kept.
	std::size_t Next;		// Where the rest starts, or the line's size when there is none.
};


/// <summary>
/// Breaks a message line wider than the width at its last space that fits, else before the first character that does
/// not. The first `prefix` bytes hold the sender's name, which is never broken inside; a name that leaves no room
/// for a character of the text is kept as a line of its own. A line that has to be broken always gives up less than
/// its whole text, so repeating the call on the rest ends.
/// </summary>
template<class CharWidthType>
MessageBreakType Message_Line_Break(std::string_view line, std::size_t prefix, int width, CharWidthType char_width)
{
	MessageBreakType const whole{line.size(), line.size()};
	std::size_t at = 0;
	std::size_t space = 0;
	double used = 0;
	while (at < line.size() && line[at] != '\n') {
		int length = 0;
		used += char_width(UTF8::Peek(line.data() + at, length));
		if (at > prefix && line[at] == ' ') {
			space = at;
		}
		if (used > width) {
			break;
		}
		at += length;
	}
	if (used <= width) {
		return(whole);
	}

	std::size_t const cut = space > 0 ? space : at;
	if (cut <= prefix) {
		return(prefix > 0 ? MessageBreakType{prefix - 1, prefix} : whole);
	}
	return(MessageBreakType{cut, line[cut] == ' ' ? cut + 1 : cut});
}
