/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "ui/rml/rmlimage.h"

#include <string>
#include <vector>


enum UIImageResult
{
	UI_IMAGE_LOADED,
	UI_IMAGE_MISSING,
	UI_IMAGE_UNREADABLE
};


UIImageResult UI_Load_Image(char const * name, std::vector<unsigned char> & rgba, int & width, int & height, bool premultiply);

// Has a function make the pictures whose name ends in the suffix, such as a type's cameo. The function gets the name without
// the suffix and gives opaque pixels. One suffix at a time; the text must outlive its use.
using UIImageMaker = bool (*)(std::string const & name, std::vector<unsigned char> & rgba, int & width, int & height);
void UI_Set_Image_Maker(char const * suffix, UIImageMaker maker);

bool UI_Read_File(char const * path, std::vector<unsigned char> & bytes);

bool UI_Load_Indexed_Image(char const * name, UIImageIndexed & image);
