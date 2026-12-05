/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Turns a decoded Bink picture into RGB pixels the way Red Alert 2's BINKW32.DLL copies a frame:
// each 2x2 block of pixels shares one chroma sample, and the colour conversion gives the same
// 8-bit channels, which the 16-bit forms keep the top bits of.

#pragma once

#include <cstdint>

class BinkVideoDecoderClass;


enum BinkPixelFormatType {
	BINK_PIXELS_555,
	BINK_PIXELS_565,
	BINK_PIXELS_XRGB8888,   // Blue in the lowest byte; the top byte is zero.
};


// Writes the picture's top-left width by height pixels to dest, rows pitch bytes apart.
void Bink_Copy_Picture(BinkVideoDecoderClass const & video, int width, int height, void * dest, int pitch, BinkPixelFormatType format);
