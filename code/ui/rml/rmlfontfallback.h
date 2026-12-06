/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <functional>
#include <string>
#include <vector>


// A system font that supplies glyphs the UI's own faces lack. Index selects the face inside a
// font collection (.ttc).
struct UIFallbackFace
{
	char const * File;
	int Index;
	char const * Script;
};


struct UILoadedFallback
{
	char const * File;
	char const * Script;
};


/// <summary>
/// Returns the fonts tried for missing glyphs, in the order they are consulted.
/// </summary>
std::vector<UIFallbackFace> const & UI_Fallback_Faces(void);

/// <summary>
/// Registers each fallback font that find resolves to a readable file as an RmlUi fallback face,
/// and returns the ones that loaded. find takes a file name and returns its full path, or an empty
/// string when the machine does not have it. The bytes go into data and must stay alive until
/// RmlUi shuts down.
/// </summary>
std::vector<UILoadedFallback> UI_Load_Fallback_Fonts(std::function<std::string(char const *)> const & find, std::vector<std::vector<unsigned char>> & data);
