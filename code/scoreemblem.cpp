/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "scoreemblem.h"

#include <algorithm>


namespace {

struct OutlinePoint
{
	float X;
	float Y;
};

using Outline = std::vector<OutlinePoint>;

/*
 * All three sides' emblems are mounted on the same machine: a barrel with a ring in front of it. The outlines
 * are in the pixels of the 230 pixels high Soviet and Yuri pictures. The Allied picture is 220 pixels high and
 * shows everything 12 pixels higher. Mental Omega's Foehn picture has a size of its own, with the machine where
 * Yuri's picture has it.
 */
constexpr int EMBLEM_WIDTH = 424;
constexpr int EMBLEM_HEIGHT = 230;
constexpr int ALLIED_EMBLEM_HEIGHT = 220;
constexpr int FOEHN_EMBLEM_WIDTH = 425;
constexpr int FOEHN_EMBLEM_HEIGHT = 232;
constexpr int ALLIED_RISE = 12;

constexpr float BARREL_MIRROR = 422.5f;		// The right end's x is this less the left end's.
Outline const BARREL_LEFT_END = {
	{55, 39}, {48, 46}, {38, 64}, {29, 85}, {23, 104}, {21, 122}, {22, 138}, {25, 153}, {31, 171}, {40, 190}, {48, 201}, {58, 206}
};

constexpr OutlinePoint RING_CENTRE = { 212.6f, 118.0f };
constexpr float RING_RADIUS = 106.5f;

// The parts of each side's emblem that stand out from the machine.
std::vector<Outline> const ALLIED_PARTS = {
	{ {110, 49}, {313, 49}, {300, 90}, {125, 90} },
	{ {190, 190}, {235, 190}, {213, 233}, {210, 233} }
};
std::vector<Outline> const SOVIET_PARTS = { { {213, 6}, {233, 60}, {193, 60} } };
std::vector<Outline> const YURI_PARTS = { { {119, 35}, {303, 35}, {314, 52}, {314, 80}, {300, 110}, {112, 75}, {110, 54} } };

// The bulbs stand on both ends of the barrel, this many pixels out from it. Dark pixels between them are background.
constexpr float BULB_LENGTH = 8.0f;
constexpr float BULB_DARK = 45.0f;
constexpr float BULB_BRIGHT = 105.0f;

// A pixel outside the machine shows only the light the emblem adds to it. Differences up to GLOW_NOISE are none.
constexpr float GLOW_NOISE = 10.0f;
constexpr float EDGE_FADE = 14.0f;

// Samples across and down each pixel for a smooth outline.
constexpr int SAMPLES = 4;

// The machine's rim against the background just above it, at both ends of the barrel.
constexpr int RIM_TOP = 41;
constexpr int RIM_BOTTOM = 46;
constexpr int ABOVE_TOP = 30;
constexpr int ABOVE_BOTTOM = 36;
constexpr float RIM_CONTRAST = 2.0f;


bool Is_Inside(Outline const & outline, float x, float y)
{
	bool inside = false;
	for (size_t i = 0, last = outline.size() - 1; i < outline.size(); last = i++) {
		OutlinePoint const & a = outline[i];
		OutlinePoint const & b = outline[last];
		if ((a.Y > y) != (b.Y > y) && x < (b.X - a.X) * (y - a.Y) / (b.Y - a.Y) + a.X) {
			inside = !inside;
		}
	}
	return(inside);
}


Outline Barrel_Outline(float longer)
{
	Outline outline;
	for (OutlinePoint const & point : BARREL_LEFT_END) {
		outline.push_back({ point.X - longer, point.Y });
	}
	for (auto point = BARREL_LEFT_END.rbegin(); point != BARREL_LEFT_END.rend(); ++point) {
		outline.push_back({ BARREL_MIRROR - point->X + longer, point->Y });
	}
	return(outline);
}


float Brightness(EmblemFrame const & frame, size_t at)
{
	return(std::max(frame.Colors[at * 3], std::max(frame.Colors[at * 3 + 1], frame.Colors[at * 3 + 2])));
}


float Average_Brightness(EmblemFrame const & frame, int top, int bottom)
{
	float sum = 0.0f;
	int count = 0;
	for (int y = top; y < bottom; y++) {
		for (int x = 60; x < 105; x++) {
			sum += Brightness(frame, (size_t)y * frame.Width + x) + Brightness(frame, (size_t)y * frame.Width + (int)BARREL_MIRROR - x);
			count += 2;
		}
	}
	return(sum / count);
}


// A mod may put its own picture under the stock name, and the outline fits only the stock machine.
bool Shows_Stock_Machine(EmblemFrame const & unlit, int rise)
{
	return(Average_Brightness(unlit, RIM_TOP - rise, RIM_BOTTOM - rise)
		> RIM_CONTRAST * Average_Brightness(unlit, ABOVE_TOP - rise, ABOVE_BOTTOM - rise));
}


float Edge_Fade(int x, int y, int width, int height)
{
	int const edge = std::min(std::min(x, width - 1 - x), std::min(y, height - 1 - y));
	return(std::clamp(edge / EDGE_FADE, 0.0f, 1.0f));
}

}


/// <summary>
/// Traces the machine and the emblem in a side's emblem animation. The outline is the same for all its frames.
/// </summary>
/// <param name="unlit">The animation's first frame, in which nothing glows.</param>
/// <param name="side_letter">The letter of the side whose emblem it is: A, S or Y.</param>
/// <returns>Returns with the outline, or with an empty one for a picture that does not show the stock machine.</returns>
EmblemOutline Trace_Emblem(EmblemFrame const & unlit, char side_letter)
{
	bool const allied = side_letter == 'A';
	int const rise = allied ? ALLIED_RISE : 0;
	bool const foehn = side_letter == 'Y' && unlit.Width == FOEHN_EMBLEM_WIDTH && unlit.Height == FOEHN_EMBLEM_HEIGHT;
	bool const stock_size = unlit.Width == EMBLEM_WIDTH && unlit.Height == (allied ? ALLIED_EMBLEM_HEIGHT : EMBLEM_HEIGHT);
	EmblemOutline outline;
	if ((!foehn && !stock_size) || !Shows_Stock_Machine(unlit, rise)) {
		return(outline);
	}

	Outline const barrel = Barrel_Outline(0.0f);
	Outline const bulbs = Barrel_Outline(BULB_LENGTH);
	// The Foehn emblem lies within the machine.
	std::vector<Outline> const parts = foehn ? std::vector<Outline>() : allied ? ALLIED_PARTS : side_letter == 'S' ? SOVIET_PARTS : YURI_PARTS;

	for (int y = 0; y < unlit.Height; y++) {
		for (int x = 0; x < unlit.Width; x++) {
			int solid = 0;
			int bulb = 0;
			for (int sample = 0; sample < SAMPLES * SAMPLES; sample++) {
				float const sx = x + (sample % SAMPLES + 0.5f) / SAMPLES;
				float const sy = y + rise + (sample / SAMPLES + 0.5f) / SAMPLES;
				float const across = sx - RING_CENTRE.X;
				float const down = sy - RING_CENTRE.Y;
				if (across * across + down * down <= RING_RADIUS * RING_RADIUS || Is_Inside(barrel, sx, sy)
					|| std::any_of(parts.begin(), parts.end(), [sx, sy](Outline const & part) { return(Is_Inside(part, sx, sy)); })) {
					solid++;
				} else if (Is_Inside(bulbs, sx, sy)) {
					bulb++;
				}
			}
			outline.Solid.push_back((float)solid / (SAMPLES * SAMPLES));
			outline.Bulbs.push_back((float)bulb / (SAMPLES * SAMPLES));
		}
	}
	return(outline);
}


/// <summary>
/// Cuts a frame of the campaign score's emblem animation out of the background it was painted on. The machine and the
/// emblem stay whole, dark parts included. The glow around them is what the frame adds to the unlit one. A picture
/// without an outline keeps its background and fades out at its edges.
/// </summary>
/// <param name="unlit">The animation's first frame, of the same size.</param>
/// <param name="outline">The animation's outline from Trace_Emblem.</param>
/// <returns>Returns with premultiplied RGBA, four floats a pixel: colors to 255 and alpha to 1.</returns>
std::vector<float> Cut_Out_Emblem(EmblemFrame const & frame, EmblemFrame const & unlit, EmblemOutline const & outline)
{
	std::vector<float> picture((size_t)frame.Width * frame.Height * 4);
	for (int y = 0; y < frame.Height; y++) {
		for (int x = 0; x < frame.Width; x++) {
			size_t const at = (size_t)y * frame.Width + x;
			float const fade = Edge_Fade(x, y, frame.Width, frame.Height);
			float alpha = fade;
			float glow[3] = { 0.0f, 0.0f, 0.0f };

			if (!outline.Solid.empty()) {
				float const lit = std::clamp((Brightness(frame, at) - BULB_DARK) / (BULB_BRIGHT - BULB_DARK), 0.0f, 1.0f);
				alpha = outline.Solid[at] + outline.Bulbs[at] * lit;
				for (int k = 0; k < 3; k++) {
					glow[k] = std::max(frame.Colors[at * 3 + k] - unlit.Colors[at * 3 + k] - GLOW_NOISE, 0.0f) * (1.0f - alpha) * fade;
				}
			}

			for (int k = 0; k < 3; k++) {
				picture[at * 4 + k] = frame.Colors[at * 3 + k] * alpha + glow[k];
			}
			picture[at * 4 + 3] = std::max(alpha, std::max(glow[0], std::max(glow[1], glow[2])) / 255.0f);
		}
	}
	return(picture);
}
