/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <vector>


// Enlarges small pixel art, such as a 47 by 23 flag or a line of the bitmap font, without the blur of a plain enlargement.
// The loading screen's modern style draws the game's own flags and text with it at the screen's resolution.
namespace PixelScale {

// A picture of four bytes for each pixel, red, green, blue and how solid it is (0 is clear), row after row.
struct Image {
	int Width = 0;
	int Height = 0;
	std::vector<unsigned char> Rgba;

	bool Is_Empty(void) const {return(Width <= 0 || Height <= 0);}
};

// A clear picture of the size given.
Image Blank(int width, int height);

// The picture twice as large by the Scale2x rule: a pixel's corner takes the colour of the two neighbours that meet at it when
// they are the same colour and the neighbours opposite them differ. Flat art gets smooth diagonals from it and keeps its colours;
// art in which no two neighbours match comes out as plain doubled pixels.
Image Doubled(Image const & source);

// The picture with every pixel drawn as a square of times by times pixels, so that all its pixels stay the same size.
Image Repeated(Image const & source, int times);

// The picture at width by height: doubled three times and averaged down to the size, so its edges are sharp and its diagonals
// smooth. It suits art of few colours, such as a line of text.
Image Enlarged(Image const & source, int width, int height);

}
