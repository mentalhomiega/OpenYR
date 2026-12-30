/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.

#include "always.h"

#include "flyingtext.h"

#include "_surface.h"
#include "_map.h"
#include "convert.h"
#include "dbgprint.h"
#include "autotest.h"
#include "ccini.h"
#include "house.h"
#include "map.h"
#include "phobostarget.h"
#include "savestream.h"
#include "techno.h"
#include "_rect.h"
#include "_tactica.h"
#include "vector.h"
#include "ftimer.h"
#include "globals.h"
#include "scheme.h"
#include "tactical.h"
#include "dialog.h"

#include <cstdio>
#include <string>
#include <vector>


namespace {

// How many game frames a text shows for, and how many it takes to rise one pixel.
int const LIFETIME = 75;
int const FRAMES_PER_PIXEL = 2;

struct FlyingText
{
	std::string Text;
	Coord Where;
	Point2D Offset;
	int Scheme;
	int Start;
};

std::vector<FlyingText> Texts;

// Text over ground the view has not explored would give away what stands there.
bool Is_In_View(FlyingText const & text)
{
	return(!Map.Is_Shrouded(text.Where));
}

}


void Add_Flying_Text(char const * text, Coord const & coord, int scheme, Point2D const & offset)
{
	Texts.push_back(FlyingText{text, coord, offset, scheme, Frame});
}


void Add_Flying_Money(int amount, TechnoClass const * source, HouseClass const * owner, unsigned houses, Coord const & coord, Point2D const & offset)
{
	if (amount == 0 || PlayerPtr == NULL || Map.Is_Shrouded(coord) || !Phobos_House_Allowed(houses, owner, PlayerPtr)) {
		return;
	}
	if (source != NULL && source->Visual_Character(false, PlayerPtr) == VISUAL_HIDDEN) {
		return;
	}
	int const scheme = Fetch_Scheme_Index_By_Name(amount > 0 ? "Green" : "Red", NUM_INTENSITY_LEVELS);
	if (scheme < 0) {
		return;
	}
	char text[32];
	snprintf(text, sizeof(text), "%c$%d", amount > 0 ? '+' : '-', amount > 0 ? amount : -amount);
	Add_Flying_Text(text, coord, scheme, offset);
	AUTOTEST_LOG("floating text frame %d %s at cell %d,%d offset %d,%d\n", Frame, text, coord.As_Cell().X, coord.As_Cell().Y, offset.X, offset.Y);
}


void FlyingMoneyKeys::Read(CCINIClass const & ini, char const * section, char const * key)
{
	std::string const houses_key = std::string(key) + ".Houses";
	std::string const offset_key = std::string(key) + ".Offset";
	if (ini.Is_Present(section, key)) {
		IsShown = ini.Get_Bool(section, key, false) ? 1 : 0;
	}
	if (ini.Is_Present(section, houses_key.c_str())) {
		Houses = (int)Get_Affected_Houses(ini, section, houses_key.c_str(), PhobosRules::HOUSE_ALL);
	}
	Point2D const offset = ini.Get_Point(section, offset_key.c_str(), Offset());
	OffsetX = offset.X;
	OffsetY = offset.Y;
}


void FlyingMoneyKeys::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(IsShown);
	stream.Serialize(Houses);
	stream.Serialize(OffsetX);
	stream.Serialize(OffsetY);
}


void Log_Flying_Texts(void)
{
	for (FlyingText const & text : Texts) {
		if (Frame - text.Start <= LIFETIME) {
			DebugString("AUTOTEST flyingtexts %s at cell %d,%d %s\n", text.Text.c_str(), text.Where.As_Cell().X, text.Where.As_Cell().Y, Is_In_View(text) ? "shows" : "is under the shroud");
		}
	}
}


void Draw_Flying_Texts(void)
{
	if (TacticalMap == NULL) {
		return;
	}
	for (size_t index = 0; index < Texts.size();) {
		FlyingText const & text = Texts[index];
		int const age = Frame - text.Start;
		if (age < 0 || age > LIFETIME) {
			Texts.erase(Texts.begin() + index);
			continue;
		}
		Point2D pixel;
		if (Is_In_View(text) && TacticalMap->Coord_To_Pixel(text.Where, pixel) && text.Scheme >= 0 && text.Scheme < ColorSchemes.Count()) {
			pixel += text.Offset;
			pixel.Y -= age / FRAMES_PER_PIXEL;
			Simple_Text_Print(text.Text.c_str(), *LogicalSurface, TacticalRect, pixel, ColorSchemes[text.Scheme], 0, (TextPrintType)(TPF_CENTER | TPF_EFNT | TPF_FULLSHADOW), 1);
		}
		index++;
	}
}
