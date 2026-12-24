/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "rect.h"

#include <cstddef>
#include <list>
#include <vector>

// Copies of the tile layer as it stands under the buildings: the ground, overlays, terrain objects and shadows of the
// area a building is redrawn in. A building whose picture changes every frame is redrawn over its copy, and the
// layers below it are not drawn again. Areas are in pixels from the corner of the map view.
struct KeptGround
{
	Rect Area;

	// False until the area has come up a second time and been copied.
	bool IsFilled = false;

	int LastPass = 0;

	// What ZBuffer::Get_Scroll_Delta gave for the area's top row; the stored depths hold only while it stays.
	int DepthBias = 0;

	std::vector<unsigned short> Colour;
	std::vector<unsigned short> Depth;
	std::vector<unsigned short> Light;
};


class KeptGroundList
{
	public:
		// Passes an area may go without being redrawn, and the pixels all areas may hold, before the oldest go.
		static constexpr int PASS_LIMIT = 64;
		static constexpr std::size_t PIXEL_LIMIT = 2 * 1024 * 1024;

		void Clear(void) { Entries.clear(); }

		// Starts a pass of a view of the given size whose picture moved by offset.
		void Begin_Pass(Point2D const & offset, int width, int height);

		// Forgets every area that rect touches.
		void Drop_Touching(Rect const & rect);

		// The entry of exactly this area, made empty when there was none. is_new says it was made now.
		KeptGround & Entry_Of(Rect const & area, bool & is_new);

	private:
		// The entry used last comes first.
		std::list<KeptGround> Entries;
		int Pass = 0;
};


struct KeptGroundStats
{
	int Uses;
	int Differences;
};

// With on, an area with a copy is drawn in full and compared with it, and a KEPT GROUND CHECK DIFFERENCE line names
// one that differs. OPENYR_KEPT_GROUND_CHECK=1 in the environment turns it on.
void Kept_Ground_Check_Set(bool on);
bool Kept_Ground_Is_Checked(void);
KeptGroundStats Kept_Ground_Stats(void);

// Copies the tile layer, depth buffer and alpha buffer of the entry's area into it.
void Kept_Ground_Fill(KeptGround & entry);

// Whether the copy can stand for the ground of its area: the light over it and the base of its depths are
// as they were, and the tile layer's emissive mask holds nothing there that drawing the ground would clear.
bool Kept_Ground_Is_Current(KeptGround const & entry);

// Puts the copy back into the tile layer and the depth buffer, or, while the check is on, compares it with what was drawn.
void Kept_Ground_Use(KeptGround const & entry);
