/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Case-blind comparison and byte tests for the CnCNet protocol text. Splitting, lower-casing and integer reading
// are in strutil.h.

#pragma once

#include <string>
#include <string_view>


// Whether the texts are equal, ignoring the case of ASCII letters only.
bool CnCNet_Equals_No_Case(std::string_view left, std::string_view right);

// Orders texts byte by byte, folding only ASCII letters to lower case like CnCNet_Equals_No_Case.
bool CnCNet_Less_No_Case(std::string_view left, std::string_view right);

// True for the bytes 0x00 to 0x1F and 0x7F.
bool CnCNet_Is_Control_Byte(char ch);

// True for a control byte, a space or a comma, which a room channel or password cannot contain.
bool CnCNet_Is_Join_Unsafe(char ch);

// The chat network's form of a player name: a space becomes "_", a character it does not allow is dropped, and the
// name is cut to max_length. A name with nothing left gives "Commander".
std::string CnCNet_Nick_From_Name(std::string_view name, int max_length);
