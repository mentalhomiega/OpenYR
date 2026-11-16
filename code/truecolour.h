/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "draw.hh"
#include "surface.h"
#include "zgrad.hh"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

class ConvertClass;
class ShapeSet;

// True-colour PNG sprites drawn in place of SHP pixels; see docs/TRUECOLOUR.md.
void TrueColour_Note_Shape(void const * data, char const * name);
void const * TrueColour_Png_Only_Shape(char const * name);
std::string TrueColour_Tinted_Name(char const * name, int degrees);
// Splits the "~T<degrees>" request of a name such as "HUDAT0~T-38.SHP" off it, as TrueColour_Tinted_Name adds it.
std::string TrueColour_Strip_Tint(std::string const & name, int & degrees);
// Turns the hue of every coloured pixel of RGBA pixels (red in the lowest byte) by the degrees.
void TrueColour_Tint_Pixels(std::vector<std::uint32_t> & pixels, int degrees);
void TrueColour_Forget_Range(void const * begin, std::size_t size);
void TrueColour_Add_Directory(char const * path);
bool TrueColour_Draw(Surface & surface, ConvertClass & convert, ShapeSet const * shapefile, int shapenum, Point2D const & point, Rect const & window, ShapeFlags_Type flags, unsigned char const * remap, int height_offset, ZGradientType zgrad, int intensity, ShapeSet const * z_shapefile, int z_shapenum, Point2D const & z_off);
void TrueColour_Report(char const * name);
bool TrueColour_Export(char const * name, char const * path);
bool TrueColour_Export_Palette(char const * name, char const * palette, char const * path);
