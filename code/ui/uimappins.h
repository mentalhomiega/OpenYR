/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The numbered start pins a lobby draws over a map's preview: where each start lies on the picture, and what each pin shows
// (free, or taken by a player in that player's colour).

#pragma once

#include <string>
#include <vector>

namespace Rml { class DataModelConstructor; }


/// Where a numbered start lies on the preview, as fractions of the picture (0 is the left or top edge).
struct UIMapPinSpot
{
	int Number = 0;     // The start's number as the lobby counts it, from 1.
	float X = 0.0f;
	float Y = 0.0f;
};


/// One pin as the lobby's markup reads it.
struct UIMapPin
{
	int Number = 0;
	/// The pin's place over the picture, as the percentages the markup's style takes ("37.5%").
	std::string Left;
	std::string Top;
	bool Taken = false;
	/// The pin's fill and the label colour that reads on it: the player's colour for a taken pin, a dark see-through fill for a free one.
	std::string Color;
	std::string TextColor;
	/// The hover text and the tip line's text: "Start 3: free" or "Start 3: Name".
	std::string Tip;
	/// The start's position in the lobby's list of starts, for a click that assigns it; -1 when none is.
	int Choice = -1;
};


/// Where a start waypoint lies on the preview of a map whose [Map] section has the size and local size given. A cell is
/// counted from the left and top of the map; the local size is the part of the map the preview shows.
UIMapPinSpot UI_Map_Pin_Spot(int number, int cell_x, int cell_y, int map_width, int local_x, int local_y, int local_width, int local_height);

/// A pin for a spot: free when occupant is empty, otherwise taken by that player in the colour given (a CSS colour).
UIMapPin UI_Map_Pin_Make(UIMapPinSpot const & spot, std::string const & occupant, std::string const & color);

/// Registers UIMapPin with a data model so markup can read its fields; false when RmlUi refuses.
bool UI_Register_Map_Pin(Rml::DataModelConstructor & model);
