/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "ui/uimappins.h"


#include <RmlUi/Core/DataModelHandle.h>
#include <algorithm>
#include <cmath>
#include <cstdio>


namespace
{

std::string Percent(float fraction)
{
	char text[24];
	std::snprintf(text, sizeof(text), "%.2f%%", std::clamp(fraction, 0.0f, 1.0f) * 100.0f);
	return(text);
}


// Black or white, whichever reads better on the colour, by WCAG contrast.
std::string Label_On(std::string const & css)
{
	unsigned int red = 0;
	unsigned int green = 0;
	unsigned int blue = 0;
	if (std::sscanf(css.c_str(), "#%2x%2x%2x", &red, &green, &blue) != 3) {
		return("#ffffff");
	}
	auto const linear = [](unsigned int value) {
		double const channel = value / 255.0;
		return(channel <= 0.03928 ? channel / 12.92 : std::pow((channel + 0.055) / 1.055, 2.4));
	};
	double const luminance = 0.2126 * linear(red) + 0.7152 * linear(green) + 0.0722 * linear(blue);
	return((luminance + 0.05) / 0.05 >= 1.05 / (luminance + 0.05) ? "#000000" : "#ffffff");
}

}


UIMapPinSpot UI_Map_Pin_Spot(int number, int cell_x, int cell_y, int map_width, int local_x, int local_y, int local_width, int local_height)
{
	// The cell's place on the map's isometric grid, in half tiles, then the cell's centre in whole tiles from the picture's corner.
	int const across = cell_x - cell_y + map_width - 1;
	int const down = cell_x + cell_y - map_width - 1;

	UIMapPinSpot spot;
	spot.Number = number;
	spot.X = local_width > 0 ? ((across + 1) / 2.0f - local_x) / local_width : 0.5f;
	spot.Y = local_height > 0 ? ((down + 1) / 2.0f - local_y) / local_height : 0.5f;
	return(spot);
}


UIMapPin UI_Map_Pin_Make(UIMapPinSpot const & spot, std::string const & occupant, std::string const & color)
{
	UIMapPin pin;
	pin.Number = spot.Number;
	pin.Left = Percent(spot.X);
	pin.Top = Percent(spot.Y);
	pin.Taken = !occupant.empty();
	pin.Tip = "Start " + std::to_string(spot.Number) + (pin.Taken ? ": " + occupant : ": free");
	// A free pin is a dark, see-through disc with white text; its look is the stylesheet's, so these only keep the markup's
	// style values valid.
	pin.Color = pin.Taken ? color : "#141414c0";
	pin.TextColor = pin.Taken ? Label_On(color) : "#ffffff";
	return(pin);
}


bool UI_Register_Map_Pin(Rml::DataModelConstructor & model)
{
	Rml::StructHandle<UIMapPin> pin = model.RegisterStruct<UIMapPin>();
	if (!pin) {
		return(false);
	}
	pin.RegisterMember("number", &UIMapPin::Number);
	pin.RegisterMember("left", &UIMapPin::Left);
	pin.RegisterMember("top", &UIMapPin::Top);
	pin.RegisterMember("taken", &UIMapPin::Taken);
	pin.RegisterMember("color", &UIMapPin::Color);
	pin.RegisterMember("textcolor", &UIMapPin::TextColor);
	pin.RegisterMember("tip", &UIMapPin::Tip);
	pin.RegisterMember("choice", &UIMapPin::Choice);
	return(true);
}
