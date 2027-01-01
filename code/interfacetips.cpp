/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Adapted from Phobos (https://github.com/Phobos-developers/Phobos), src/Misc/PhobosToolTip.cpp, GPL-3.0-only.

#include "always.h"

#include "interfacetips.h"

#include "_rect.h"
#include "_rules.h"
#include "_uicontrol.h"
#include "boxblur.h"
#include "builtype.h"
#include "color.hh"
#include "csf.h"
#include "dsurface.h"
#include "factory.h"
#include "mainloop.h"
#include "globals.h"
#include "house.h"
#include "mapplate.h"
#include "phobosplayer.h"
#include "rules.h"
#include "side.h"
#include "super.h"
#include "suprtype.h"
#include "surface.h"
#include "techtype.h"
#include "uicontrol.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>


namespace {

std::string Clock_Text(int frames)
{
	int const seconds = Timer_Seconds(frames);
	char text[32];
	std::snprintf(text, sizeof(text), "%02d:%02d", seconds / 60, seconds % 60);
	return(text);
}


std::string Label_Text(std::string const & label, char const * fallback)
{
	return(label.empty() ? std::string(fallback) : StringTable.Find_UTF8(label.c_str(), ""));
}


// Puts numbers in the place of the %d of a text, in order.
std::string Filled(std::string text, std::initializer_list<int> values)
{
	size_t from = 0;
	for (int const value : values) {
		size_t const at = text.find("%d", from);
		if (at == std::string::npos) {
			break;
		}
		std::string const number = std::to_string(value);
		text.replace(at, 2, number);
		from = at + number.size();
	}
	return(text);
}


void Append_Word(std::string & line, std::string const & word)
{
	if (!word.empty()) {
		line += (line.empty() ? "" : " ") + word;
	}
}


void Blur_Box(Surface & surface, Rect const & wanted, double strength)
{
	Rect const box = Intersect(wanted, surface.Get_Rect());
	int const radius = (int)std::lround((std::sqrt(4 * strength * strength + 1) - 1) / 2);
	if (!box.Is_Valid() || radius < 1 || surface.Bytes_Per_Pixel() != 2) {
		return;
	}
	char * const pixels = (char *)surface.Lock();
	if (pixels == NULL) {
		return;
	}
	std::vector<float> channels[3];
	for (std::vector<float> & channel : channels) {
		channel.resize((size_t)box.Width * box.Height);
	}
	auto const row_at = [&](int y) {return((unsigned short *)(pixels + (box.Y + y) * surface.Stride()) + box.X);};
	for (int y = 0; y < box.Height; y++) {
		unsigned short const * const row = row_at(y);
		for (int x = 0; x < box.Width; x++) {
			RGBClass const color = DSurface::Deconstruct_Hicolor_Pixel(row[x]);
			size_t const at = (size_t)y * box.Width + x;
			channels[0][at] = (float)color.Get_Red();
			channels[1][at] = (float)color.Get_Green();
			channels[2][at] = (float)color.Get_Blue();
		}
	}
	for (std::vector<float> & channel : channels) {
		Blur_Channel(channel, box.Width, box.Height, radius);
	}
	for (int y = 0; y < box.Height; y++) {
		unsigned short * const row = row_at(y);
		for (int x = 0; x < box.Width; x++) {
			size_t const at = (size_t)y * box.Width + x;
			row[x] = (unsigned short)DSurface::Build_Hicolor_Pixel(RGBClass((int)channels[0][at], (int)channels[1][at], (int)channels[2][at]));
		}
	}
	surface.Unlock();
}

}


bool Extended_Tips_On(void)
{
	return(UIControls.ToolTipKeys.IsExtended);
}


bool Extended_Tips_Anchored(void)
{
	return(Extended_Tips_On() && UIControls.ToolTipKeys.IsAnchored && PhobosPlayer.IsToolTipDescriptions);
}


std::string Description_Lines(std::string const & label)
{
	if (!Extended_Tips_On() || !PhobosPlayer.IsToolTipDescriptions || label.empty()) {
		return(std::string());
	}
	std::string const text = StringTable.Find_UTF8(label.c_str(), "");
	return(text.empty() ? text : "\n" + text);
}


std::string Extended_Tip(TechnoTypeClass const & type)
{
	ToolTipInterfaceKeys const & labels = UIControls.ToolTipKeys;
	int const cost = type.Cost_Of(PlayerPtr);
	std::string line = (cost < 0 ? "+" : "") + Label_Text(labels.CostLabel, "$") + std::to_string(std::abs(cost));
	Append_Word(line, Label_Text(labels.TimeLabel, "") + Clock_Text(FactoryClass::Frames_For_Time(type.Time_To_Build_For(*PlayerPtr))));
	if (type.RTTI == RTTI_BUILDINGTYPE) {
		int const power = static_cast<BuildingTypeClass const &>(type).Power;
		if (power != 0) {
			Append_Word(line, Label_Text(labels.PowerLabel, "Power ") + (power > 0 ? "+" : "") + std::to_string(power));
		}
	}
	return(std::string(type.Full_Name()) + "\n" + line + Description_Lines(type.InterfaceKeys.Description));
}


std::string Super_Tip_Line(SuperWeaponTypeClass const & type)
{
	ToolTipInterfaceKeys const & labels = UIControls.ToolTipKeys;
	SuperClass const * const super = PlayerPtr->SuperWeapon[type.HeapID];
	std::string line;
	if (int const money = type.Keys.MoneyAmount; money != 0) {
		line = (money > 0 ? "+" : "") + Label_Text(labels.CostLabel, "$") + std::to_string(std::abs(money));
	}
	if (int const recharge = super->Get_Recharge_Time(); recharge >= TICKS_PER_SECOND) {
		Append_Word(line, Label_Text(labels.TimeLabel, "") + Clock_Text(recharge));
	}
	if (type.Keys.Shots > 0) {
		Append_Word(line, Filled(Label_Text(labels.ShotsFormat, "Shots: %d"), {type.Keys.Shots - super->Shots_Fired(), type.Keys.Shots}));
	}
	return(line);
}


std::string Extended_Tip(SuperWeaponTypeClass const & type)
{
	std::string const line = Super_Tip_Line(type);
	return(std::string(type.Full_Name()) + (line.empty() ? "" : "\n") + line + Description_Lines(type.InterfaceKeys.Description));
}


void Draw_Tip_Plate(Surface & surface, Rect const & box)
{
	static SideInterfaceKeys const none;
	SideClass const * const side = PlayerPtr != NULL ? PlayerPtr->Acted_Side() : NULL;
	SideInterfaceKeys const & keys = side != NULL ? side->InterfaceKeys : none;
	VisualInterfaceKeys const & rules = Rule->InterfaceKeys.Visual;
	std::optional<RGBClass> const color = keys.ToolTipColor ? keys.ToolTipColor : rules.ToolTipColor;
	int const opacity = std::clamp(keys.ToolTipOpacity.value_or(rules.ToolTipOpacity.value_or(100)), 0, 100);
	double const blur = keys.ToolTipBlur.value_or(rules.ToolTipBlur.value_or(0.0));

	if (opacity >= 100) {
		surface.Fill_Rect(box, color ? DSurface::Build_Hicolor_Pixel(*color) : TBLACK);
		return;
	}
	bool const is_held = Fill_Map_Plate(surface, box, color.value_or(RGBClass(0, 0, 0)), opacity, MapPlateType::TOOLTIP);
	if (is_held && blur > 0.0 && PhobosPlayer.IsToolTipBlur) {
		Blur_Box(surface, box, blur);
	}
}
