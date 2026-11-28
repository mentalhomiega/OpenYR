/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

// Slicing of the classic sidebar art onto the modern build panel's pieces (docs/INGAME_UI.md, "Classic panel art"). The
// functions work on plain RGBA pictures so that they need nothing of the game.

#include <cstddef>
#include <cstdint>
#include <vector>


// A picture of 8-bit RGBA pixels, row by row from the top left. Alpha 0 is transparent.
struct HudArtImage
{
	int Width = 0;
	int Height = 0;
	std::vector<std::uint8_t> Rgba;

	bool Empty(void) const {return(Width <= 0 || Height <= 0);}
	std::uint8_t * Pixel(int x, int y) {return(&Rgba[((size_t)y * Width + x) * 4]);}
	std::uint8_t const * Pixel(int x, int y) const {return(&Rgba[((size_t)y * Width + x) * 4]);}
};


struct HudArtRect
{
	int X = 0;
	int Y = 0;
	int Width = 0;
	int Height = 0;

	bool operator==(HudArtRect const &) const = default;
};


// The sizes of the four edge strips of a part that stay as they are when the part is fitted to another size.
struct HudArtInsets
{
	int Left = 0;
	int Top = 0;
	int Right = 0;
	int Bottom = 0;
};


// A picture of that size with every pixel transparent.
HudArtImage Hud_Art_Blank(int width, int height);

// Lays the colour over the area of the picture, which is cut to the picture's edges.
void Hud_Art_Fill(HudArtImage & dest, HudArtRect const & area, std::uint8_t red, std::uint8_t green, std::uint8_t blue);

// Repeats the part of source over the area from the area's top left corner, cutting the last copy at the area's edge. A part
// as large as the area is drawn once as it is.
void Hud_Art_Tile(HudArtImage & dest, HudArtRect const & area, HudArtImage const & source, HudArtRect const & part);

// Fits the part of source to the area: the four corners keep their size, the four edges stretch along their length and the
// middle in both. Insets larger than the area allows are cut down by the same share, so that the corners never overlap. Pixels
// are taken by the nearest, so the art stays as sharp as it was drawn.
void Hud_Art_Nine_Slice(HudArtImage & dest, HudArtRect const & area, HudArtImage const & source, HudArtRect const & part, HudArtInsets const & insets);

// Turns the part of the picture upside down in place. A part that reaches outside the picture is left as it is.
void Hud_Art_Flip(HudArtImage & image, HudArtRect const & part);

// Scales the alpha of the pixels inside the area, shrunk by inset pixels on each side, to percent of what it was. The area is cut
// to the picture's edges; a percent of 100 or more changes nothing.
void Hud_Art_Fade(HudArtImage & image, HudArtRect const & area, int inset, int percent);

// Does the part lie wholly inside the picture, with a size?
bool Hud_Art_Holds(HudArtImage const & source, HudArtRect const & part);

// The picture at another size. Each pixel is the average of the source pixels it covers, weighted by how much of each it
// covers and by their alpha, so a picture made smaller keeps thin lines and soft edges without uneven steps. An empty
// picture, or a size without area, gives an empty picture.
HudArtImage Hud_Art_Resized(HudArtImage const & source, int width, int height);
