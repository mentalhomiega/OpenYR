/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.

// The banners of Phobos: a picture, a shape or a line of text that a trigger action puts on the screen ([BannerTypes]).

#pragma once

#include <algorithm>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

class CCINIClass;
class SaveStreamClass;
class Surface;


struct PhobosBannerType
{
	// Which part of the banner stands on its point.
	enum AnchorType : int {
		ANCHOR_START,
		ANCHOR_CENTER,
		ANCHOR_END,
	};

	// How CSF.VariableFormat puts the variable and the text together.
	enum NumberType : int {
		NUMBER_NONE,
		NUMBER_ALONE,
		NUMBER_BEFORE,
		NUMBER_AFTER,
	};

	std::string Name;
	std::string Picture;			// The first of the three that is there is shown.
	std::string Shape;
	std::string Label;
	std::string ShapePalette;
	std::optional<unsigned> Color;	// Packed as Player_Color_From_RGB does.
	bool HasBackground = false;
	NumberType Number = NUMBER_NONE;
	int Duration = -1;
	int Delay = -1;
	bool IsShapeRestarted = false;
	bool IsKeptOnScreen = true;
	AnchorType Across = ANCHOR_CENTER;
	AnchorType Down = ANCHOR_CENTER;

	void Read(CCINIClass const & ini);
	void Serialize(SaveStreamClass & stream);

	// Where a banner of this size starts along one side of a screen of this length, for a point in percent.
	static int Start_Of(int percent, int length, int size, AnchorType anchor, bool is_kept_on_screen)
	{
		int const start = (int)(percent / 100.0 * length) - (anchor == ANCHOR_CENTER ? size / 2 : anchor == ANCHOR_END ? size : 0);
		return(is_kept_on_screen ? std::clamp(start, 0, std::max(0, length - size)) : start);
	}
};


/*
 * A banner on the screen. It counts game frames, so it is the same on every machine at any frame rate.
 */
struct PhobosBanner
{
	int ID = 0;
	std::string Type;
	int X = 0;				// In percent of the map's view.
	int Y = 0;
	int Variable = 0;
	bool IsGlobalVariable = false;
	int Duration = -1;
	int Delay = -1;
	int ShapeFrame = 0;		// The frames shown so far; the drawing takes the rest of the division by the shape's count.
	bool IsShown = false;

	// Moves on by one game frame. The banner is shown for Duration frames and stays away for Delay frames, and so on; a
	// negative Duration shows it for good, and after a negative Delay it never comes back.
	void Advance(PhobosBannerType const & type)
	{
		ShapeFrame += IsShown;
		if (Duration == 0 && Delay != 0) {
			IsShown = false;
			Delay -= Delay > 0;
			return;
		}
		IsShown = true;
		if (Duration > 0) {
			Duration--;
		} else if (Duration == 0) {
			Duration = type.Duration;
			Delay = type.Delay;
			if (type.IsShapeRestarted) {
				ShapeFrame = 0;
			}
		}
	}
	void Serialize(SaveStreamClass & stream);
};


// Reads the types that [BannerTypes] lists, and adds the ones not seen before.
void Read_Banner_Types(CCINIClass const & ini, std::vector<PhobosBannerType> & types);

// Shows a banner of that type, in place of the one with the same ID.
void Show_Banner(int id, std::string_view type, int x, int y, int variable, bool is_global_variable);
void Remove_Banner(int id);

// Called once a game frame.
void Advance_Banners(void);

// Draws the banners over the map.
void Draw_Banners(Surface & surface);
