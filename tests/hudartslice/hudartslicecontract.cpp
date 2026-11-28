/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Pins how the classic panel art is cut to the modern panel's pieces: a tile repeats from the area's corner and is cut at its
// edge, a nine-slice keeps its corners and stretches the rest, and an area smaller than the corners shrinks them together.

#include "hudartslice.h"

#include <algorithm>
#include <cstdio>

namespace {

int Failures = 0;


void Check(bool condition, char const * what)
{
	std::printf("%-88s %s\n", what, condition ? "ok" : "FAILED");
	if (!condition) {
		Failures++;
	}
}


// A picture whose pixel at (x, y) is red x*10, green y*10 and opaque, so that a copy shows where it came from.
HudArtImage Gradient(int width, int height)
{
	HudArtImage image = Hud_Art_Blank(width, height);
	for (int y = 0; y < height; y++) {
		for (int x = 0; x < width; x++) {
			std::uint8_t * pixel = image.Pixel(x, y);
			pixel[0] = (std::uint8_t)(x * 10);
			pixel[1] = (std::uint8_t)(y * 10);
			pixel[2] = 0;
			pixel[3] = 255;
		}
	}
	return(image);
}


bool Is(HudArtImage const & image, int x, int y, int red, int green)
{
	std::uint8_t const * pixel = image.Pixel(x, y);
	return(pixel[0] == red && pixel[1] == green && pixel[3] == 255);
}


void Test_Tile(void)
{
	HudArtImage const source = Gradient(4, 3);
	HudArtImage dest = Hud_Art_Blank(10, 8);
	Hud_Art_Tile(dest, {1, 1, 9, 6}, source, {0, 0, 4, 3});
	Check(Is(dest, 1, 1, 0, 0) && Is(dest, 4, 3, 30, 20), "a tile starts at the area's top left and runs through the part");
	Check(Is(dest, 5, 5, 0, 10) && Is(dest, 9, 1, 0, 0), "the tile repeats across and down");
	Check(dest.Pixel(0, 0)[3] == 0 && dest.Pixel(5, 7)[3] == 0, "nothing outside the area is drawn");

	HudArtImage part_only = Hud_Art_Blank(4, 3);
	Hud_Art_Tile(part_only, {0, 0, 4, 3}, source, {2, 1, 2, 2});
	Check(Is(part_only, 0, 0, 20, 10) && Is(part_only, 3, 1, 30, 20), "a tile of a part of the source takes the part's pixels");

	HudArtImage bad = Hud_Art_Blank(4, 3);
	Hud_Art_Tile(bad, {0, 0, 4, 3}, source, {3, 0, 4, 3});
	Check(bad.Pixel(0, 0)[3] == 0, "a part that leaves the source draws nothing");
}


void Test_Nine_Slice(void)
{
	HudArtImage const source = Gradient(6, 6);
	HudArtImage dest = Hud_Art_Blank(12, 10);
	Hud_Art_Nine_Slice(dest, {0, 0, 12, 10}, source, {0, 0, 6, 6}, {2, 2, 2, 2});
	Check(Is(dest, 0, 0, 0, 0) && Is(dest, 1, 1, 10, 10), "the top left corner keeps its pixels");
	Check(Is(dest, 11, 0, 50, 0) && Is(dest, 10, 1, 40, 10), "the top right corner keeps its pixels");
	Check(Is(dest, 0, 9, 0, 50) && Is(dest, 11, 9, 50, 50), "the bottom corners keep their pixels");
	Check(Is(dest, 5, 0, 20, 0) && Is(dest, 5, 1, 20, 10), "the top edge stretches along its length");
	Check(Is(dest, 5, 5, 20, 30), "the middle stretches in both directions");

	HudArtImage small = Hud_Art_Blank(3, 3);
	Hud_Art_Nine_Slice(small, {0, 0, 3, 3}, source, {0, 0, 6, 6}, {2, 2, 2, 2});
	bool whole = true;
	for (int y = 0; y < 3; y++) {
		for (int x = 0; x < 3; x++) {
			whole = whole && small.Pixel(x, y)[3] == 255;
		}
	}
	Check(whole, "an area smaller than the corners is still covered");

	HudArtImage plate = Hud_Art_Blank(20, 9);
	Hud_Art_Nine_Slice(plate, {0, 0, 20, 9}, source, {0, 0, 6, 6}, {0, 2, 0, 2});
	Check(Is(plate, 19, 0, 50, 0) && Is(plate, 0, 8, 0, 50), "an inset of 0 stretches the part across the width");
}


void Test_Fill_And_Clip(void)
{
	HudArtImage dest = Hud_Art_Blank(4, 4);
	Hud_Art_Fill(dest, {-2, 1, 4, 10}, 9, 8, 7);
	Check(Is(dest, 0, 1, 9, 8) && Is(dest, 1, 3, 9, 8), "a fill is cut to the picture");
	Check(dest.Pixel(2, 1)[3] == 0 && dest.Pixel(0, 0)[3] == 0, "a fill leaves the rest alone");

	HudArtImage half = Hud_Art_Blank(1, 1);
	half.Rgba = {100, 100, 100, 255};
	std::uint8_t const glass[4] = {200, 0, 0, 128};
	HudArtImage layer = Hud_Art_Blank(1, 1);
	std::copy(glass, glass + 4, layer.Pixel(0, 0));
	Hud_Art_Tile(half, {0, 0, 1, 1}, layer, {0, 0, 1, 1});
	Check(half.Pixel(0, 0)[0] > 140 && half.Pixel(0, 0)[0] < 160 && half.Pixel(0, 0)[3] == 255, "a translucent source pixel blends over the picture");
}

}


// A picture resized is the coverage- and alpha-weighted average of the pixels each new pixel covers.
void Test_Resized(void)
{
	// Four columns, opaque red 0, 100, 200 and a transparent one, two rows alike.
	HudArtImage source = Hud_Art_Blank(4, 2);
	int const reds[] = {0, 100, 200, 50};
	for (int y = 0; y < 2; y++) {
		for (int x = 0; x < 4; x++) {
			std::uint8_t * pixel = source.Pixel(x, y);
			pixel[0] = (std::uint8_t)reds[x];
			pixel[3] = (std::uint8_t)(x == 3 ? 0 : 255);
		}
	}

	HudArtImage const half = Hud_Art_Resized(source, 2, 1);
	Check(half.Width == 2 && half.Height == 1, "resized: the picture has the size asked for");
	Check(half.Pixel(0, 0)[0] == 50 && half.Pixel(0, 0)[3] == 255, "resized: two opaque pixels average");
	Check(half.Pixel(1, 0)[0] == 200 && half.Pixel(1, 0)[3] == 128, "resized: a transparent pixel gives no colour and halves the alpha");

	// Three pixels from four: the middle one covers half of the second and half of the third.
	HudArtImage const three = Hud_Art_Resized(source, 3, 2);
	Check(three.Pixel(0, 0)[0] == 25, "resized: a pixel covering one and a third takes a quarter of the second");
	Check(three.Pixel(1, 1)[0] == 150 && three.Pixel(1, 1)[3] == 255, "resized: a pixel across two halves averages them");

	HudArtImage const twice = Hud_Art_Resized(source, 8, 4);
	Check(twice.Pixel(2, 3)[0] == 100 && twice.Pixel(3, 0)[0] == 100 && twice.Pixel(4, 2)[0] == 200, "resized: a larger picture repeats each pixel");
	Check(twice.Pixel(7, 0)[3] == 0, "resized: a transparent pixel stays transparent");

	HudArtImage const same = Hud_Art_Resized(source, 4, 2);
	Check(same.Rgba == source.Rgba, "resized: the same size gives the same picture");
	Check(Hud_Art_Resized(source, 0, 2).Empty() && Hud_Art_Resized(Hud_Art_Blank(0, 0), 2, 2).Empty(), "resized: no area gives an empty picture");
}


void Test_Flip(void)
{
	HudArtImage image = Gradient(4, 5);
	Hud_Art_Flip(image, {1, 1, 2, 3});
	Check(Is(image, 1, 1, 10, 30) && Is(image, 2, 3, 20, 10) && Is(image, 1, 2, 10, 20), "flip: the part's rows change places top to bottom");
	Check(Is(image, 0, 1, 0, 10) && Is(image, 3, 3, 30, 30) && Is(image, 1, 0, 10, 0) && Is(image, 1, 4, 10, 40), "flip: pixels outside the part stay");
	HudArtImage const before = image;
	Hud_Art_Flip(image, {2, 2, 4, 2});
	Check(image.Rgba == before.Rgba, "flip: a part that reaches outside the picture changes nothing");
}


void Test_Fade(void)
{
	HudArtImage image = Hud_Art_Blank(4, 4);
	Hud_Art_Fill(image, {0, 0, 4, 4}, 10, 20, 30);
	Hud_Art_Fade(image, {0, 0, 4, 4}, 1, 50);
	Check(image.Pixel(1, 1)[3] == 127 && image.Pixel(2, 2)[3] == 127, "fade: the pixels inside the inset take the percent of their alpha");
	Check(image.Pixel(0, 0)[3] == 255 && image.Pixel(3, 2)[3] == 255 && image.Pixel(1, 1)[0] == 10, "fade: the inset ring and the colour stay");
	HudArtImage const before = image;
	Hud_Art_Fade(image, {0, 0, 4, 4}, 0, 100);
	Check(image.Rgba == before.Rgba, "fade: 100 percent changes nothing");
	Hud_Art_Fade(image, {-2, -2, 20, 20}, 0, 0);
	Check(image.Pixel(0, 0)[3] == 0 && image.Pixel(3, 3)[3] == 0, "fade: an area past the edges is cut to the picture");
}


int main(void)
{
	Test_Tile();
	Test_Nine_Slice();
	Test_Fill_And_Clip();
	Test_Resized();
	Test_Flip();
	Test_Fade();
	return(Failures == 0 ? 0 : 1);
}
