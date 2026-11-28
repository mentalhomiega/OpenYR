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


void Hud_Art_Fade(HudArtImage & image, HudArtRect const & area, int inset, int percent)
{
	if (percent >= 100) {
		return;
	}
	percent = std::max(percent, 0);
	int const left = std::max(area.X + inset, 0);
	int const top = std::max(area.Y + inset, 0);
	int const right = std::min(area.X + area.Width - inset, image.Width);
	int const bottom = std::min(area.Y + area.Height - inset, image.Height);
	for (int row = top; row < bottom; row++) {
		for (int column = left; column < right; column++) {
			std::uint8_t * pixel = image.Pixel(column, row);
			pixel[3] = (std::uint8_t)(pixel[3] * percent / 100);
		}
	}
}


void Hud_Art_Flip(HudArtImage & image, HudArtRect const & part)
{
	if (!Hud_Art_Holds(image, part)) {
		return;
	}
	for (int row = 0; row < part.Height / 2; row++) {
		std::uint8_t * upper = image.Pixel(part.X, part.Y + row);
		std::uint8_t * lower = image.Pixel(part.X, part.Y + part.Height - 1 - row);
		std::swap_ranges(upper, upper + (size_t)part.Width * 4, lower);
	}
}


namespace
{

// How much of each source pixel one pixel of a line resized from length to count covers: the first source pixel and the share
// of each one from there on, which add up to one.
struct HudArtSpan
{
	int First = 0;
	std::vector<double> Shares;
};


std::vector<HudArtSpan> Spans(int length, int count)
{
	std::vector<HudArtSpan> spans((size_t)count);
	double const step = (double)length / count;
	for (int index = 0; index < count; index++) {
		double const start = index * step;
		double const end = std::min((double)length, start + step);
		HudArtSpan & span = spans[(size_t)index];
		span.First = std::min((int)start, length - 1);
		for (int pixel = span.First; pixel < length && pixel < end; pixel++) {
			double const covered = std::min(end, pixel + 1.0) - std::max(start, (double)pixel);
			span.Shares.push_back(std::max(covered, 0.0) / step);
		}
	}
	return(spans);
}

}


HudArtImage Hud_Art_Resized(HudArtImage const & source, int width, int height)
{
	if (source.Empty() || width <= 0 || height <= 0) {
		return(Hud_Art_Blank(0, 0));
	}
	if (width == source.Width && height == source.Height) {
		return(source);
	}

	std::vector<HudArtSpan> const columns = Spans(source.Width, width);
	std::vector<HudArtSpan> const rows = Spans(source.Height, height);
	HudArtImage result = Hud_Art_Blank(width, height);
	for (int y = 0; y < height; y++) {
		HudArtSpan const & row = rows[(size_t)y];
		for (int x = 0; x < width; x++) {
			HudArtSpan const & column = columns[(size_t)x];
			double sum[3] = {};
			double alpha = 0.0;
			for (size_t down = 0; down < row.Shares.size(); down++) {
				for (size_t across = 0; across < column.Shares.size(); across++) {
					std::uint8_t const * pixel = source.Pixel(column.First + (int)across, row.First + (int)down);
					double const weight = row.Shares[down] * column.Shares[across] * pixel[3];
					sum[0] += pixel[0] * weight;
					sum[1] += pixel[1] * weight;
					sum[2] += pixel[2] * weight;
					alpha += weight;
				}
			}
			std::uint8_t * out = result.Pixel(x, y);
			if (alpha > 0.0) {
				for (int channel = 0; channel < 3; channel++) {
					out[channel] = (std::uint8_t)std::clamp((int)(sum[channel] / alpha + 0.5), 0, 255);
				}
				out[3] = (std::uint8_t)std::clamp((int)(alpha + 0.5), 0, 255);
			}
		}
	}
	return(result);
}
