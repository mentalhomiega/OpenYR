/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "nativecolour.h"

#include <vector>


// The flags of the stock countries and of an observer, drawn by our own code from simple shapes, so they stay sharp at any size.
// The national flags follow the public domain designs listed in docs/NATIVE_LOADING_UI.md; the Yuri and Observer emblems are our own.
namespace LoadFlags {

enum class Kind {America, Korea, France, Germany, Britain, Libya, Iraq, Cuba, Russia, Yuri, Observer, Count};

// The flag of a stock country, by its place in the [Countries] list, or Count when the country has none of ours.
Kind Kind_Of_Country(int country);

// A name for logs, such as "america".
char const * Name(Kind kind);

// A flag rendered at a size: three bytes for each pixel, row after row.
struct Image {
	int Width = 0;
	int Height = 0;
	std::vector<unsigned char> Rgb;
};

// Renders the flag over a Width by Height box, sampling each pixel several times so the edges are smooth.
Image Render(Kind kind, int width, int height);

}
