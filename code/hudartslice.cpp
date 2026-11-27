/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "hudartslice.h"

#include <algorithm>


namespace
{

// Lays one source pixel over the destination pixel.
void Lay_Pixel(std::uint8_t * dest, std::uint8_t const * source)
{
	int const alpha = source[3];
	if (alpha == 255) {
		std::copy(source, source + 4, dest);
	} else if (alpha != 0) {
		for (int channel = 0; channel < 3; channel++) {
			dest[channel] = (std::uint8_t)((source[channel] * alpha + dest[channel] * (255 - alpha) + 127) / 255);
		}
		dest[3] = (std::uint8_t)std::max<int>(dest[3], alpha);
	}
}


// The area cut to the picture.
HudArtRect Clipped(HudArtImage const & dest, HudArtRect const & area)
{
	int const left = std::max(area.X, 0);
	int const top = std::max(area.Y, 0);
	int const right = std::min(area.X + area.Width, dest.Width);
	int const bottom = std::min(area.Y + area.Height, dest.Height);
	return(HudArtRect{left, top, std::max(right - left, 0), std::max(bottom - top, 0)});
}


// Draws the part of source stretched over the area by the nearest pixel. Only what lies inside the picture is drawn, but each
// pixel keeps the place it has in the whole area.
void Stretch(HudArtImage & dest, HudArtRect const & area, HudArtImage const & source, HudArtRect const & part)
{
	if (area.Width <= 0 || area.Height <= 0 || part.Width <= 0 || part.Height <= 0) {
		return;
	}
	HudArtRect const inside = Clipped(dest, area);
	for (int y = inside.Y; y < inside.Y + inside.Height; y++) {
		int const row = part.Y + (int)((long long)(y - area.Y) * part.Height / area.Height);
		for (int x = inside.X; x < inside.X + inside.Width; x++) {
			int const column = part.X + (int)((long long)(x - area.X) * part.Width / area.Width);
			Lay_Pixel(dest.Pixel(x, y), source.Pixel(column, row));
		}
	}
}


// The sizes of the two fixed strips of an axis, cut down by the same share when they need more than the area or the part has.
void Fit_Strips(int & low, int & high, int part_length, int area_length)
{
	int const wanted = low + high;
	int const room = std::min(part_length, area_length);
	if (wanted > room && wanted > 0) {
		low = low * room / wanted;
		high = std::min(high, room - low);
	}
}

}


HudArtImage Hud_Art_Blank(int width, int height)
{
	HudArtImage image;
	image.Width = std::max(width, 0);
	image.Height = std::max(height, 0);
	image.Rgba.assign((size_t)image.Width * image.Height * 4, 0);
	return(image);
}


void Hud_Art_Fill(HudArtImage & dest, HudArtRect const & area, std::uint8_t red, std::uint8_t green, std::uint8_t blue)
{
	HudArtRect const inside = Clipped(dest, area);
	std::uint8_t const colour[4] = {red, green, blue, 255};
	for (int y = inside.Y; y < inside.Y + inside.Height; y++) {
		for (int x = inside.X; x < inside.X + inside.Width; x++) {
			std::copy(colour, colour + 4, dest.Pixel(x, y));
		}
	}
}


bool Hud_Art_Holds(HudArtImage const & source, HudArtRect const & part)
{
	return(part.Width > 0 && part.Height > 0 && part.X >= 0 && part.Y >= 0 && part.X + part.Width <= source.Width && part.Y + part.Height <= source.Height);
}


void Hud_Art_Tile(HudArtImage & dest, HudArtRect const & area, HudArtImage const & source, HudArtRect const & part)
{
	if (!Hud_Art_Holds(source, part)) {
		return;
	}
	HudArtRect const inside = Clipped(dest, area);
	for (int y = inside.Y; y < inside.Y + inside.Height; y++) {
		int const row = part.Y + (y - area.Y) % part.Height;
		for (int x = inside.X; x < inside.X + inside.Width; x++) {
			Lay_Pixel(dest.Pixel(x, y), source.Pixel(part.X + (x - area.X) % part.Width, row));
		}
	}
}


void Hud_Art_Nine_Slice(HudArtImage & dest, HudArtRect const & area, HudArtImage const & source, HudArtRect const & part, HudArtInsets const & insets)
{
	if (!Hud_Art_Holds(source, part) || area.Width <= 0 || area.Height <= 0) {
		return;
	}

	int left = insets.Left;
	int right = insets.Right;
	int top = insets.Top;
	int bottom = insets.Bottom;
	Fit_Strips(left, right, part.Width, area.Width);
	Fit_Strips(top, bottom, part.Height, area.Height);

	int const source_x[3] = {part.X, part.X + left, part.X + part.Width - right};
	int const source_w[3] = {left, part.Width - left - right, right};
	int const area_x[3] = {area.X, area.X + left, area.X + area.Width - right};
	int const area_w[3] = {left, area.Width - left - right, right};
	int const source_y[3] = {part.Y, part.Y + top, part.Y + part.Height - bottom};
	int const source_h[3] = {top, part.Height - top - bottom, bottom};
	int const area_y[3] = {area.Y, area.Y + top, area.Y + area.Height - bottom};
	int const area_h[3] = {top, area.Height - top - bottom, bottom};

	for (int row = 0; row < 3; row++) {
		for (int column = 0; column < 3; column++) {
			Stretch(dest, HudArtRect{area_x[column], area_y[row], area_w[column], area_h[row]}, source,
				HudArtRect{source_x[column], source_y[row], source_w[column], source_h[row]});
		}
	}
}
