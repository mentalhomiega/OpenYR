/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "cncnet/cncnettext.h"

#include "strutil.h"

#include <algorithm>


bool CnCNet_Equals_No_Case(std::string_view left, std::string_view right)
{
	return(Equals_No_Case(left, right));
}


bool CnCNet_Less_No_Case(std::string_view left, std::string_view right)
{
	auto const fold = [](char ch) {
		return(static_cast<unsigned char>(ch >= 'A' && ch <= 'Z' ? ch - 'A' + 'a' : ch));
	};
	return(std::lexicographical_compare(left.begin(), left.end(), right.begin(), right.end(), [&](char a, char b) {
		return(fold(a) < fold(b));
	}));
}


bool CnCNet_Is_Control_Byte(char ch)
{
	unsigned char const byte = static_cast<unsigned char>(ch);
	return(byte < 0x20 || byte == 0x7F);
}


bool CnCNet_Is_Join_Unsafe(char ch)
{
	return(CnCNet_Is_Control_Byte(ch) || ch == ' ' || ch == ',');
}


// IRC allows letters, digits and "-_[]\`^{}|" in a nickname, and no digit or hyphen first.
std::string CnCNet_Nick_From_Name(std::string_view name, int max_length)
{
	std::string_view const marks = "_[]\\`^{}|";
	std::string nick;
	for (char c : name) {
		char const next = c == ' ' ? '_' : c;
		bool const letter = (next >= 'a' && next <= 'z') || (next >= 'A' && next <= 'Z');
		bool const digit = next >= '0' && next <= '9';
		if (letter || marks.find(next) != std::string_view::npos || (!nick.empty() && (digit || next == '-'))) {
			nick.push_back(next);
		}
		if (static_cast<int>(nick.size()) == max_length) {
			break;
		}
	}
	return(nick.empty() ? std::string("Commander") : nick);
}
