/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "playercolor.h"

#include <cstdint>
#include <string>
#include <vector>

// Side of the hue and saturation square, in pixels.
#define UI_COLOR_FIELD_SIZE 128

// Side of the hue and saturation square as ui/colorpick.rcss lays it out, in dp. The marker is placed with it.
#define UI_COLOR_FIELD_DP 136

// A preset as the picker lists it. Value is the preset's index in Player_Color_Preset_At.
// TextColor is the label color that reads on Color: black on a light swatch, white otherwise.
// Taken is set while another seat has the preset's color or a free color clashes with it. Caption is the text the button
// shows: the label, with "(in use)" added for a color another seat has and "(too close)" for one that clashes with a seat's
// color. The spaces inside the brackets are unbreakable.
struct UIColorPresetOption
{
	std::string Label;
	int Value = 0;
	std::string Color;
	std::string TextColor = "#ffffff";
	bool Taken = false;
	std::string Caption;
	// Set when the caption is long enough to need a second line on a swatch.
	bool Wraps = false;
};

// One step of the remap ramp preview, as a CSS color.
struct UIColorRampStep
{
	std::string Color;
};

// One player's color as another lobby row sees it, for the duplicate check.
struct UIColorPickRival
{
	RGBClass Color;
	bool Custom = false;
};

// The working state of the picker. Custom is zero while the choice is a stock color at Seat.
struct UIColorPickState
{
	bool Open = false;
	int Row = 0;
	int Seat = 0;
	int Hue = 0;
	int Saturation = 0;
	int Value = PLAYER_COLOR_MIN_VALUE;
	unsigned int Custom = 0;
	// The inline style that places the marker over the chosen hue and saturation, in dp.
	std::string MarkerStyle = "left: 0dp; top: 0dp";
	std::string Swatch = "#000000";
	// The chosen color as numbers, for a player who cannot rely on the swatch: RGB with its hex form, then
	// hue, saturation and brightness. Nearest names the closest of the eight standard lobby colors.
	std::string ReadRGB;
	std::string ReadHSV;
	std::string Nearest;
	// The sixteen steps of the remap ramp that units are drawn with, lightest first.
	std::vector<UIColorRampStep> Ramp;
	std::string Notice;
	// Whether the row may leave its color to the game, with the picker's Random button (the intent pickrandom).
	bool CanRandom = false;
	std::vector<UIColorPresetOption> Presets;
	int Generation = 0;
};

RGBClass UI_Stock_Color_RGB(int index);
int UI_Stock_Color_Count(void);
std::string UI_Stock_Color_Name(int index);
std::string UI_Color_CSS(RGBClass const & rgb);
std::string UI_Color_Readable(std::string const & css);
RGBClass UI_Color_Pick_Color(UIColorPickState const & state);
std::string UI_Color_Name(std::string const & stock_label, unsigned int custom);
std::string UI_Color_Button_Name(std::string const & stock_label, unsigned int custom);
void UI_Color_Pick_Build_Presets(UIColorPickState & state);
void UI_Color_Pick_Open(UIColorPickState & state, int row, unsigned int custom, int seat, std::vector<UIColorPickRival> const & rivals);
void UI_Color_Pick_Mark_Taken(UIColorPickState & state, std::vector<UIColorPickRival> const & rivals);
void UI_Color_Pick_Field(UIColorPickState & state, int x, int y);
void UI_Color_Pick_Value(UIColorPickState & state, int value);
void UI_Color_Pick_Preset(UIColorPickState & state, int index);
// Applies a picker intent that the skirmish and net lobby screens share. Returns false, changing nothing, for any
// other name. A field, value or preset pick is ignored while the picker is closed. A cancel closes it, and so does the
// screen's own "cancel", which Escape queues, while the picker is open.
bool UI_Color_Pick_Intent(UIColorPickState & state, std::string const & name, int value, std::string const & text);
bool UI_Color_Pick_Clashes(UIColorPickState const & state, std::vector<UIColorPickRival> const & rivals);
std::vector<std::uint8_t> UI_Color_Pick_Pixels(UIColorPickState const & state);
