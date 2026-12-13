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

// How many times the art is doubled before it is averaged down to the size asked for.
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


Image Repeated(Image const & source, int times)
{
	if (source.Is_Empty() || times <= 0) {
		return(Image());
	}
	Image result = Blank(source.Width * times, source.Height * times);
	for (int y = 0; y < result.Height; y++) {
		for (int x = 0; x < result.Width; x++) {
			std::memcpy(&result.Rgba[((std::size_t)y * result.Width + x) * 4], &source.Rgba[((std::size_t)(y / times) * source.Width + x / times) * 4], 4);
		}
	}
	return(result);
}


Image Enlarged(Image const & source, int width, int height)
{
	if (source.Is_Empty() || width <= 0 || height <= 0) {
		return(Image());
	}

	std::vector<std::uint32_t> sharp = Packed(source);
	int sharp_width = source.Width;
	int sharp_height = source.Height;
	for (int round = 0; round < DOUBLINGS; round++) {
		sharp = Doubled_Pixels(sharp, sharp_width, sharp_height);
		sharp_width *= 2;
		sharp_height *= 2;
	}

	std::vector<Span> const across = Spans(sharp_width, width);
	std::vector<Span> const down = Spans(sharp_height, height);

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
			unsigned char * out = &result.Rgba[((std::size_t)y * width + x) * 4];
			for (int index = 0; index < 3; index++) {
				out[index] = (unsigned char)std::clamp((int)(sum[index] / sum[3] + 0.5f), 0, 255);
			}
			out[3] = (unsigned char)std::clamp((int)(sum[3] / weight + 0.5f), 0, 255);
		}
	}
	return(result);
}

}
