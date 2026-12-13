/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Checks the pixel art enlargement on pictures made here: sizes, flat colours, a smoothed diagonal, the outline of the solid
// part and the whole-number enlargement. Run as "pixelscale_test <in.ppm> <width> <height> <out.ppm> [ground]" to enlarge a picture, whose magenta
// pixels are clear and show the ground colour, RRGGBB, black when none is given. Needs no GPU or game data.

#include "pixelscale.h"

#include <cstdio>
#include <cstdlib>
#include <algorithm>

namespace
{

int checks = 0;
int failures = 0;

void Expect_True(char const * name, bool passed)
{
	checks++;
	if (!passed) {
		failures++;
		std::printf("FAIL %s\n", name);
	}
}

void Set(PixelScale::Image & image, int x, int y, unsigned rgb, int solid = 255)
{
	unsigned char * pixel = &image.Rgba[((std::size_t)y * image.Width + x) * 4];
	pixel[0] = (unsigned char)(rgb >> 16);
	pixel[1] = (unsigned char)(rgb >> 8);
	pixel[2] = (unsigned char)rgb;
	pixel[3] = (unsigned char)solid;
}

void Fill(PixelScale::Image & image, int left, int top, int right, int bottom, unsigned rgb)
{
	for (int y = top; y < bottom; y++) {
		for (int x = left; x < right; x++) {
			Set(image, x, y, rgb);
		}
	}
}

// True when the pixel is the colour and as solid as given, within a few steps.
bool Pixel_Is(PixelScale::Image const & image, int x, int y, unsigned rgb, int solid = 255)
{
	unsigned char const * pixel = &image.Rgba[((std::size_t)y * image.Width + x) * 4];
	int const wanted[4] = {(int)((rgb >> 16) & 255), (int)((rgb >> 8) & 255), (int)(rgb & 255), solid};
	for (int index = 0; index < 4; index++) {
		if (std::abs((int)pixel[index] - wanted[index]) > 3 && (index == 3 || solid != 0)) {
			return(false);
		}
	}
	return(true);
}

int Solid(PixelScale::Image const & image, int x, int y)
{
	return(image.Rgba[((std::size_t)y * image.Width + x) * 4 + 3]);
}

bool Read_Token(FILE * file, int & value)
{
	return(std::fscanf(file, "%d", &value) == 1);
}

int Enlarge_File(char const * in, int width, int height, char const * out, unsigned ground)
{
	FILE * file = std::fopen(in, "rb");
	char magic[3] = {};
	int source_width = 0;
	int source_height = 0;
	int maximum = 0;
	if (file == nullptr || std::fscanf(file, "%2s", magic) != 1 || magic[0] != 'P' || magic[1] != '6' || !Read_Token(file, source_width) || !Read_Token(file, source_height)
		|| !Read_Token(file, maximum) || source_width <= 0 || source_height <= 0) {
		std::printf("cannot read %s as a PPM picture\n", in);
		return(1);
	}
	std::fgetc(file);
	PixelScale::Image source = PixelScale::Blank(source_width, source_height);
	for (int index = 0; index < source_width * source_height; index++) {
		unsigned char rgb[3] = {};
		if (std::fread(rgb, 1, 3, file) != 3) {
			break;
		}
		bool const clear = rgb[0] == 255 && rgb[1] == 0 && rgb[2] == 255;
		Set(source, index % source_width, index / source_width, (unsigned)(rgb[0] << 16 | rgb[1] << 8 | rgb[2]), clear ? 0 : 255);
	}
	std::fclose(file);

	PixelScale::Image const large = PixelScale::Enlarged(source, width, height);
	file = std::fopen(out, "wb");
	if (file == nullptr || large.Is_Empty()) {
		std::printf("cannot write %s\n", out);
		return(1);
	}
	std::fprintf(file, "P6\n%d %d\n255\n", large.Width, large.Height);
	for (int index = 0; index < large.Width * large.Height; index++) {
		unsigned char const * pixel = &large.Rgba[(std::size_t)index * 4];
		unsigned char rgb[3];
		for (int channel = 0; channel < 3; channel++) {
			int const under = (int)((ground >> (16 - channel * 8)) & 255);
			rgb[channel] = (unsigned char)(under + (pixel[channel] - under) * pixel[3] / 255);
		}
		std::fwrite(rgb, 1, 3, file);
	}
	std::fclose(file);
	return(0);
}

}


int main(int argc, char ** argv)
{
	if (argc == 5 || argc == 6) {
		return(Enlarge_File(argv[1], std::atoi(argv[2]), std::atoi(argv[3]), argv[4], argc == 6 ? (unsigned)std::strtoul(argv[5], nullptr, 16) : 0));
	}

	using PixelScale::Image;

	Image const blank = PixelScale::Blank(4, 3);
	Expect_True("blank is clear", blank.Width == 4 && blank.Height == 3 && blank.Rgba.size() == 48 && Solid(blank, 2, 1) == 0);
	Expect_True("no size", PixelScale::Blank(0, 3).Is_Empty() && PixelScale::Enlarged(blank, 0, 5).Is_Empty() && PixelScale::Enlarged(Image(), 5, 5).Is_Empty()
		&& PixelScale::Doubled(Image()).Is_Empty());

	// Three flat bands, as a tricolour: every band keeps its colour and the edges between them stay sharp.
	Image bands = PixelScale::Blank(9, 6);
	Fill(bands, 0, 0, 3, 6, 0x0000AA);
	Fill(bands, 3, 0, 6, 6, 0xFFFFFF);
	Fill(bands, 6, 0, 9, 6, 0xCC0000);
	Image const large_bands = PixelScale::Enlarged(bands, 36, 22);
	Expect_True("size asked for", large_bands.Width == 36 && large_bands.Height == 22 && large_bands.Rgba.size() == 36 * 22 * 4);
	Expect_True("bands keep their colours", Pixel_Is(large_bands, 5, 10, 0x0000AA) && Pixel_Is(large_bands, 18, 10, 0xFFFFFF) && Pixel_Is(large_bands, 30, 10, 0xCC0000));
	Expect_True("band edge is sharp", Pixel_Is(large_bands, 11, 10, 0x0000AA) && Pixel_Is(large_bands, 12, 10, 0xFFFFFF));

	// A staircase of two colours doubles into a diagonal: the corner cells take the neighbouring colour.
	Image stairs = PixelScale::Blank(4, 4);
	Fill(stairs, 0, 0, 4, 4, 0xFFFFFF);
	for (int y = 0; y < 4; y++) {
		Fill(stairs, 0, y, y + 1, y + 1, 0x000000);
	}
	Image const doubled = PixelScale::Doubled(stairs);
	Expect_True("doubled size", doubled.Width == 8 && doubled.Height == 8);
	Expect_True("doubling cuts the step's corner", Pixel_Is(doubled, 2, 0, 0xFFFFFF) && Pixel_Is(doubled, 2, 1, 0x000000) && Pixel_Is(doubled, 3, 1, 0xFFFFFF) && Pixel_Is(doubled, 3, 2, 0xFFFFFF));
	Expect_True("doubling keeps flat parts", Pixel_Is(doubled, 0, 7, 0x000000) && Pixel_Is(doubled, 7, 0, 0xFFFFFF));

	// A solid block on a clear ground: clear stays clear, the block stays solid, and its colour does not darken at the edge.
	Image block = PixelScale::Blank(6, 6);
	Fill(block, 2, 2, 4, 4, 0xFF0000);
	Image const large_block = PixelScale::Enlarged(block, 21, 21);
	Expect_True("clear stays clear", Solid(large_block, 1, 1) == 0 && Solid(large_block, 19, 10) == 0);
	Expect_True("solid stays solid", Pixel_Is(large_block, 10, 10, 0xFF0000));
	bool edge_found = false;
	for (int x = 0; x < 21; x++) {
		int const solid = Solid(large_block, x, 10);
		if (solid > 0 && solid < 255) {
			edge_found = true;
			Expect_True("edge keeps its colour", Pixel_Is(large_block, x, 10, 0xFF0000, solid));
		}
	}
	Expect_True("edge is smoothed", edge_found);

	// A whole-number enlargement: every pixel becomes a square of its own colour, clear ones stay clear and nothing is blended.
	Image patch = PixelScale::Blank(3, 2);
	Set(patch, 0, 0, 0x102030);
	Set(patch, 1, 0, 0x405060);
	Set(patch, 0, 1, 0x708090);
	Set(patch, 2, 1, 0xA0B0C0);
	Image const repeated = PixelScale::Repeated(patch, 3);
	bool squares = repeated.Width == 9 && repeated.Height == 6;
	for (int index = 0; squares && index < 9 * 6; index++) {
		std::size_t const from = ((std::size_t)(index / 9 / 3) * 3 + index % 9 / 3) * 4;
		squares = std::equal(&repeated.Rgba[(std::size_t)index * 4], &repeated.Rgba[(std::size_t)index * 4] + 4, &patch.Rgba[from]);
	}
	Expect_True("repeating makes equal squares", squares);
	Expect_True("repeating keeps clear pixels", Solid(repeated, 8, 0) == 0 && Solid(repeated, 5, 5) == 0 && Solid(repeated, 6, 3) == 255);
	Expect_True("repeating once is the picture", PixelScale::Repeated(patch, 1).Rgba == patch.Rgba);
	Expect_True("repeating no times", PixelScale::Repeated(patch, 0).Is_Empty() && PixelScale::Repeated(Image(), 2).Is_Empty());

	// Art in which no pixel has a neighbour of its colour keeps its colours where one source pixel covers the whole result pixel.
	Image shade = PixelScale::Blank(4, 1);
	Set(shade, 0, 0, 0x000000);
	Set(shade, 1, 0, 0x404040);
	Set(shade, 2, 0, 0x808080);
	Set(shade, 3, 0, 0xC0C0C0);
	Image const large_shade = PixelScale::Enlarged(shade, 16, 4);
	Expect_True("unmatched pixels keep their colours", Pixel_Is(large_shade, 1, 1, 0x000000) && Pixel_Is(large_shade, 6, 2, 0x404040) && Pixel_Is(large_shade, 9, 1, 0x808080) && Pixel_Is(large_shade, 14, 2, 0xC0C0C0));

	// A line of one-colour text: only the one colour comes out, more or less solid.
	Image glyph = PixelScale::Blank(5, 5);
	for (int index = 0; index < 5; index++) {
		Set(glyph, index, index, 0xFFFFFF);
	}
	Image const large_glyph = PixelScale::Enlarged(glyph, 18, 18);
	bool one_colour = true;
	for (int index = 0; index < 18 * 18; index++) {
		unsigned char const * pixel = &large_glyph.Rgba[(std::size_t)index * 4];
		one_colour = one_colour && (pixel[3] == 0 || (pixel[0] == 255 && pixel[1] == 255 && pixel[2] == 255));
	}
	Expect_True("text keeps one colour", one_colour && Solid(large_glyph, 9, 9) == 255 && Solid(large_glyph, 16, 2) == 0);

	std::printf("%d checks, %d failed\n", checks, failures);
	return(failures == 0 ? 0 : 1);
}
