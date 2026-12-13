/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "pixelscale.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>


namespace PixelScale {

namespace {

// How many times the flat art is doubled before it is averaged down to the size asked for.
int const DOUBLINGS = 3;

// The pixels as one number each, so that two are compared at once. A clear pixel is zero whatever colour it held.
std::vector<std::uint32_t> Packed(Image const & image)
{
	std::vector<std::uint32_t> pixels((std::size_t)image.Width * image.Height);
	for (std::size_t index = 0; index < pixels.size(); index++) {
		unsigned char const * bytes = &image.Rgba[index * 4];
		pixels[index] = bytes[3] == 0 ? 0 : ((std::uint32_t)bytes[3] << 24) | ((std::uint32_t)bytes[0] << 16) | ((std::uint32_t)bytes[1] << 8) | bytes[2];
	}
	return(pixels);
}


Image Unpacked(std::vector<std::uint32_t> const & pixels, int width, int height)
{
	Image image = Blank(width, height);
	for (std::size_t index = 0; index < pixels.size(); index++) {
		unsigned char * bytes = &image.Rgba[index * 4];
		bytes[0] = (unsigned char)(pixels[index] >> 16);
		bytes[1] = (unsigned char)(pixels[index] >> 8);
		bytes[2] = (unsigned char)pixels[index];
		bytes[3] = (unsigned char)(pixels[index] >> 24);
	}
	return(image);
}


std::vector<std::uint32_t> Doubled_Pixels(std::vector<std::uint32_t> const & source, int width, int height)
{
	std::vector<std::uint32_t> result((std::size_t)width * height * 4);
	auto at = [&](int x, int y) {
		return(source[(std::size_t)std::clamp(y, 0, height - 1) * width + std::clamp(x, 0, width - 1)]);
	};
	for (int y = 0; y < height; y++) {
		for (int x = 0; x < width; x++) {
			std::uint32_t const here = at(x, y);
			std::uint32_t const above = at(x, y - 1);
			std::uint32_t const below = at(x, y + 1);
			std::uint32_t const left = at(x - 1, y);
			std::uint32_t const right = at(x + 1, y);
			bool const corners = left != right && above != below;
			std::uint32_t * out = &result[((std::size_t)y * 2 * width + x) * 2];
			out[0] = corners && left == above ? above : here;
			out[1] = corners && above == right ? right : here;
			out[(std::size_t)width * 2] = corners && left == below ? below : here;
			out[(std::size_t)width * 2 + 1] = corners && below == right ? right : here;
		}
	}
	return(result);
}


// For each pixel, 1 when it is flat art: clear, or the colour of a pixel beside, above or below it.
std::vector<float> Flat_Map(std::vector<std::uint32_t> const & pixels, int width, int height)
{
	std::vector<float> flat((std::size_t)width * height, 0.0f);
	for (int y = 0; y < height; y++) {
		for (int x = 0; x < width; x++) {
			std::uint32_t const here = pixels[(std::size_t)y * width + x];
			bool const matched = here == 0
				|| (x > 0 && pixels[(std::size_t)y * width + x - 1] == here) || (x + 1 < width && pixels[(std::size_t)y * width + x + 1] == here)
				|| (y > 0 && pixels[(std::size_t)(y - 1) * width + x] == here) || (y + 1 < height && pixels[(std::size_t)(y + 1) * width + x] == here);
			flat[(std::size_t)y * width + x] = matched ? 1.0f : 0.0f;
		}
	}
	return(flat);
}


// The span of source pixels one pixel of the result covers along one axis, and how much of the first and the last it takes.
struct Span {
	int First;
	int Last;
	float FirstShare;
	float LastShare;
};

std::vector<Span> Spans(int source, int target)
{
	std::vector<Span> spans(target);
	for (int index = 0; index < target; index++) {
		float const start = (float)index * source / target;
		float const end = std::min((float)(index + 1) * source / target, (float)source);
		Span & span = spans[index];
		span.First = std::min((int)start, source - 1);
		span.Last = std::min(std::max((int)std::ceil(end) - 1, span.First), source - 1);
		span.FirstShare = span.First == span.Last ? std::max(end - start, 0.0001f) : (span.First + 1) - start;
		span.LastShare = end - span.Last;
	}
	return(spans);
}


// Where a pixel of the result lies between the centres of two source pixels along one axis.
struct Tap {
	int Low;
	int High;
	float HighShare;
};

std::vector<Tap> Taps(int source, int target)
{
	std::vector<Tap> taps(target);
	for (int index = 0; index < target; index++) {
		float const at = std::clamp((index + 0.5f) * source / target - 0.5f, 0.0f, source - 1.0f);
		taps[index].Low = (int)at;
		taps[index].High = std::min(taps[index].Low + 1, source - 1);
		taps[index].HighShare = at - taps[index].Low;
	}
	return(taps);
}

}


Image Blank(int width, int height)
{
	Image image;
	if (width > 0 && height > 0) {
		image.Width = width;
		image.Height = height;
		image.Rgba.assign((std::size_t)width * height * 4, 0);
	}
	return(image);
}


Image Doubled(Image const & source)
{
	if (source.Is_Empty()) {
		return(Image());
	}
	return(Unpacked(Doubled_Pixels(Packed(source), source.Width, source.Height), source.Width * 2, source.Height * 2));
}


Image Enlarged(Image const & source, int width, int height)
{
	if (source.Is_Empty() || width <= 0 || height <= 0) {
		return(Image());
	}

	std::vector<std::uint32_t> const pixels = Packed(source);
	std::vector<float> const flat = Flat_Map(pixels, source.Width, source.Height);
	bool const shaded = std::find(flat.begin(), flat.end(), 0.0f) != flat.end();

	std::vector<std::uint32_t> sharp = pixels;
	int sharp_width = source.Width;
	int sharp_height = source.Height;
	for (int round = 0; round < DOUBLINGS; round++) {
		sharp = Doubled_Pixels(sharp, sharp_width, sharp_height);
		sharp_width *= 2;
		sharp_height *= 2;
	}

	std::vector<Span> const across = Spans(sharp_width, width);
	std::vector<Span> const down = Spans(sharp_height, height);
	std::vector<Tap> const tap_across = Taps(source.Width, width);
	std::vector<Tap> const tap_down = Taps(source.Height, height);

	Image result = Blank(width, height);
	for (int y = 0; y < height; y++) {
		for (int x = 0; x < width; x++) {
			// The doubled art, averaged over the part of it this pixel covers. Colours are weighed by how solid they are.
			float sum[4] = {0.0f, 0.0f, 0.0f, 0.0f};
			float weight = 0.0f;
			for (int row = down[y].First; row <= down[y].Last; row++) {
				float const row_share = row == down[y].First ? down[y].FirstShare : (row == down[y].Last ? down[y].LastShare : 1.0f);
				for (int column = across[x].First; column <= across[x].Last; column++) {
					float const share = row_share * (column == across[x].First ? across[x].FirstShare : (column == across[x].Last ? across[x].LastShare : 1.0f));
					std::uint32_t const pixel = sharp[(std::size_t)row * sharp_width + column];
					float const solid = (float)(pixel >> 24) * share;
					sum[0] += (float)((pixel >> 16) & 255) * solid;
					sum[1] += (float)((pixel >> 8) & 255) * solid;
					sum[2] += (float)(pixel & 255) * solid;
					sum[3] += solid;
					weight += share;
				}
			}
			if (sum[3] <= 0.0f || weight <= 0.0f) {
				continue;
			}
			float colour[3] = {sum[0] / sum[3], sum[1] / sum[3], sum[2] / sum[3]};

			// Shaded art is blended between the four source pixels around instead, as far as those are not flat.
			if (shaded) {
				Tap const & tx = tap_across[x];
				Tap const & ty = tap_down[y];
				float smooth[4] = {0.0f, 0.0f, 0.0f, 0.0f};
				float flatness = 0.0f;
				for (int corner = 0; corner < 4; corner++) {
					std::size_t const index = (std::size_t)((corner & 2) ? ty.High : ty.Low) * source.Width + ((corner & 1) ? tx.High : tx.Low);
					float const share = ((corner & 2) ? ty.HighShare : 1.0f - ty.HighShare) * ((corner & 1) ? tx.HighShare : 1.0f - tx.HighShare);
					std::uint32_t const pixel = pixels[index];
					float const solid = (float)(pixel >> 24) * share;
					smooth[0] += (float)((pixel >> 16) & 255) * solid;
					smooth[1] += (float)((pixel >> 8) & 255) * solid;
					smooth[2] += (float)(pixel & 255) * solid;
					smooth[3] += solid;
					flatness += flat[index] * share;
				}
				if (smooth[3] > 0.0f) {
					for (int index = 0; index < 3; index++) {
						colour[index] = colour[index] * flatness + smooth[index] / smooth[3] * (1.0f - flatness);
					}
				}
			}

			unsigned char * out = &result.Rgba[((std::size_t)y * width + x) * 4];
			for (int index = 0; index < 3; index++) {
				out[index] = (unsigned char)std::clamp((int)(colour[index] + 0.5f), 0, 255);
			}
			out[3] = (unsigned char)std::clamp((int)(sum[3] / weight + 0.5f), 0, 255);
		}
	}
	return(result);
}

}
