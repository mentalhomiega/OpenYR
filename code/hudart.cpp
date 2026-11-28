/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "hudart.h"

#include "dbgprint.h"
#include "globals.h"
#include "init.h"
#include "mixfile.h"
#include "palette.h"
#include "shapeset.h"
#include "side.h"
#include "sidebar.h"
#include "ui/hud/uihud.h"

#include <cstring>


namespace
{

// The sidebar shapes are 168 pixels wide: SIDE2 is one row of cameo slots, with a rail at each end and a slot as large as a
// cell of the cameo grid; SIDE1 and ADDON hold the top and the bottom of the column, and CREDITS the credits bar. The parts
// below are the pixels of those shapes that fit the modern panel's margins and wells.
constexpr HudArtPieceType Pieces[] = {
	{"interior", "SIDE2.SHP", {54, 25, 1, 1}, HudArtFit::FLAT, {}},
	{"frame-left", "SIDE2.SHP", {0, 0, 6, 50}, HudArtFit::TILE, {}},
	{"frame-right", "SIDE2.SHP", {160, 0, 8, 50}, HudArtFit::TILE, {}},
	{"frame-top", "SIDE1.SHP", {0, 0, 168, 6}, HudArtFit::NINE, {12, 0, 12, 0}},
	{"frame-bottom", "SIDE1.SHP", {0, 0, 168, 6}, HudArtFit::NINE, {12, 0, 12, 0}, true},
	{"radar-frame", "SIDE2.SHP", {22, 0, 64, 50}, HudArtFit::NINE, {4, 4, 4, 4}},
	{"readout-well", "CREDITS.SHP", {0, 0, 168, 16}, HudArtFit::NINE, {7, 4, 7, 4}},
	{"button-row", "CREDITS.SHP", {0, 0, 168, 16}, HudArtFit::NINE, {7, 4, 7, 4}},
	{"cameo-slot", "SIDE2.SHP", {22, 0, 64, 50}, HudArtFit::TILE, {}},
	{"command-bar", "BTTNBKGD.SHP", {0, 0, 52, 32}, HudArtFit::NINE, {0, 4, 0, 4}},
};

bool Shown = false;

// How far outside the radar's box its frame of art reaches: the bevel of the cameo slot it is cut from.
constexpr int RADAR_FRAME = 3;

// The width of the bevel at the edge of a well, a slot or the button strip, which stays opaque when the background fades.
constexpr int ART_TRIM = 3;


// Frame 0 of the shape as RGBA, as large as the shape's own size, with palette index 0 transparent.
HudArtImage Decode(ShapeSet const & shape, PaletteClass const & palette)
{
	HudArtImage image = Hud_Art_Blank(shape.Get_Width(), shape.Get_Height());
	Rect const rect = shape.Get_Rect(0);
	unsigned char const * data = (unsigned char const *)shape.Get_Data(0);
	if (data == NULL || image.Empty() || rect.X < 0 || rect.Y < 0 || rect.X + rect.Width > image.Width || rect.Y + rect.Height > image.Height) {
		return(Hud_Art_Blank(0, 0));
	}

	bool const rle = shape.Is_RLE_Compressed(0);
	for (int line = 0; line < rect.Height; line++) {
		unsigned char index_row[1024] = {};
		if (rect.Width > (int)sizeof(index_row)) {
			return(Hud_Art_Blank(0, 0));
		}
		if (!rle) {
			std::memcpy(index_row, data, (size_t)rect.Width);
			data += rect.Width;
		} else {
			unsigned short length = 0;
			std::memcpy(&length, data, sizeof(length));
			unsigned char const * run = data + sizeof(length);
			unsigned char const * end = data + length;
			int column = 0;
			while (run < end && column < rect.Width) {
				if (*run == 0) {
					column += run + 1 < end ? run[1] : rect.Width;
					run += 2;
				} else {
					index_row[column++] = *run++;
				}
			}
			data = end;
		}
		for (int column = 0; column < rect.Width; column++) {
			if (index_row[column] != 0) {
				RGBClass const & colour = palette[index_row[column]];
				std::uint8_t * pixel = image.Pixel(rect.X + column, rect.Y + line);
				pixel[0] = (std::uint8_t)colour.Get_Red();
				pixel[1] = (std::uint8_t)colour.Get_Green();
				pixel[2] = (std::uint8_t)colour.Get_Blue();
				pixel[3] = 255;
			}
		}
	}
	return(image);
}


HudArtLoadedPiece const * Find(HudArtSet const & set, char const * name)
{
	for (HudArtLoadedPiece const & piece : set.Pieces) {
		if (std::strcmp(piece.Type->Name, name) == 0) {
			return(piece.Found ? &piece : nullptr);
		}
	}
	return(nullptr);
}


HudArtRect Rect_Of(Rect const & rect)
{
	return(HudArtRect{rect.X, rect.Y, rect.Width, rect.Height});
}


// Draws the piece over the area by its fit.
void Draw(HudArtImage & dest, HudArtRect const & area, HudArtLoadedPiece const & piece)
{
	HudArtPieceType const & type = *piece.Type;
	switch (type.Fit) {
		case HudArtFit::FLAT: {
			std::uint8_t const * pixel = piece.Source.Pixel(type.Part.X, type.Part.Y);
			Hud_Art_Fill(dest, area, pixel[0], pixel[1], pixel[2]);
			break;
		}
		case HudArtFit::TILE:
			Hud_Art_Tile(dest, area, piece.Source, type.Part);
			break;
		case HudArtFit::NINE:
			Hud_Art_Nine_Slice(dest, area, piece.Source, type.Part, type.Insets);
			break;
	}
}

}


std::vector<HudArtFallback> const & Hud_Art_Fallbacks(void)
{
	static std::vector<HudArtFallback> const _fallbacks = {
		{"buttons", "The classic buttons are larger than the panel's, so the row's buttons are our own icons drawn in the classic look."},
		{"tabs", "The classic tab buttons are 27 pixels tall with their own icons, against the panel's 50, so the tabs are our own icons drawn in the classic look."},
		{"scroll-arrows", "The classic scroll buttons are 46 pixels wide, wider than the panel's, so the arrows are our own icons drawn in the classic look."},
		{"power-bar", "The bar is the game's own pips (POWERP.SHP), which cover its whole box."},
	};
	return(_fallbacks);
}


int Hud_Art_Archive(void)
{
	SideType const side = Prepared_Side();
	return(side >= 0 && side < Sides.Count() ? Sides[side]->Sidebar_Archive_Number() : 0);
}


HudArtSet Hud_Art_Load(void)
{
	HudArtSet set;
	set.Archive = Hud_Art_Archive();

	void const * six_bit = MixFileClass::Retrieve("SIDEBAR.PAL");
	PaletteClass const palette = six_bit != NULL ? Widen_Six_Bit_Palette(six_bit) : PaletteClass();
	for (HudArtPieceType const & type : Pieces) {
		HudArtLoadedPiece piece;
		piece.Type = &type;
		ShapeSet const * shape = (ShapeSet const *)MixFileClass::Retrieve(type.File);
		if (shape != NULL && six_bit != NULL) {
			piece.Source = Decode(*shape, palette);
			piece.Found = Hud_Art_Holds(piece.Source, type.Part);
			if (piece.Found && type.Flipped) {
				Hud_Art_Flip(piece.Source, type.Part);
			}
		}
		set.Pieces.push_back(std::move(piece));
	}
	return(set);
}


HudArtPanel Hud_Art_Panel(HudArtSet const & set, HudLayout const & layout, int opacity, int filled_slots)
{
	HudArtPanel result;
	result.Image = Hud_Art_Blank(layout.Panel.Width, layout.Panel.Height);
	HudArtRect const whole = {0, 0, result.Image.Width, result.Image.Height};

	char const * const frame_names[] = {"interior", "frame-left", "frame-right", "frame-top", "frame-bottom"};
	result.Frame = true;
	for (char const * name : frame_names) {
		result.Frame = result.Frame && Find(set, name) != nullptr;
	}
	if (result.Frame) {
		int const width = whole.Width;
		int const height = whole.Height;
		HudArtLoadedPiece const & left = *Find(set, "frame-left");
		HudArtLoadedPiece const & right = *Find(set, "frame-right");
		HudArtLoadedPiece const & top = *Find(set, "frame-top");
		HudArtLoadedPiece const & bottom = *Find(set, "frame-bottom");
		Draw(result.Image, whole, *Find(set, "interior"));
		Hud_Art_Fade(result.Image, whole, 0, opacity);
		if (HudArtLoadedPiece const * row = Find(set, "button-row")) {
			HudArtRect const strip = Rect_Of(Hud_Header_Rect(layout));
			Draw(result.Image, strip, *row);
			Hud_Art_Fade(result.Image, strip, ART_TRIM, opacity);
		}
		Draw(result.Image, {0, 0, left.Type->Part.Width, height}, left);
		Draw(result.Image, {width - right.Type->Part.Width, 0, right.Type->Part.Width, height}, right);
		Draw(result.Image, {0, 0, width, top.Type->Part.Height}, top);
		Draw(result.Image, {0, height - bottom.Type->Part.Height, width, bottom.Type->Part.Height}, bottom);
	}

	if (HudArtLoadedPiece const * radar = Find(set, "radar-frame")) {
		HudArtRect area = Rect_Of(layout.Radar);
		area = {area.X - RADAR_FRAME, area.Y - RADAR_FRAME, area.Width + RADAR_FRAME * 2, area.Height + RADAR_FRAME * 2};
		Draw(result.Image, area, *radar);
	}

	if (HudArtLoadedPiece const * well = Find(set, "readout-well")) {
		for (Rect const & box : {layout.Credits, layout.PowerReadout}) {
			Draw(result.Image, Rect_Of(box), *well);
			Hud_Art_Fade(result.Image, Rect_Of(box), ART_TRIM, opacity);
		}
		result.Wells = true;
	}

	if (HudArtLoadedPiece const * slot = Find(set, "cameo-slot")) {
		for (int row = 0; row < layout.Rows; row++) {
			for (int column = 0; column < HUD_GRID_COLUMNS; column++) {
				int const x = layout.Grid.X + column * SidebarClass::StripClass::Column_Step();
				int const y = layout.Grid.Y + row * SidebarClass::StripClass::OBJECT_HEIGHT;
				HudArtRect const cell = {x, y, slot->Type->Part.Width, slot->Type->Part.Height};
				Draw(result.Image, cell, *slot);
				if (row * HUD_GRID_COLUMNS + column >= filled_slots) {
					Hud_Art_Fade(result.Image, cell, ART_TRIM, opacity);
				}
			}
		}
	}
	return(result);
}


HudArtImage Hud_Art_Command_Bar(HudArtSet const & set, int width, int height)
{
	HudArtLoadedPiece const * plate = Find(set, "command-bar");
	if (plate == nullptr) {
		return(Hud_Art_Blank(0, 0));
	}
	HudArtImage image = Hud_Art_Blank(width, height);
	Draw(image, {0, 0, width, height}, *plate);
	return(image);
}


void Hud_Art_Log(HudArtSet const & set)
{
	static char const * const fits[] = {"flat", "tile", "nine-slice"};
	for (HudArtLoadedPiece const & piece : set.Pieces) {
		HudArtPieceType const & type = *piece.Type;
		if (piece.Found) {
			DebugString("AUTOTEST hudart piece %s %s frame 0 part %d,%d %dx%d %s\n", type.Name, type.File, type.Part.X, type.Part.Y, type.Part.Width, type.Part.Height, fits[(int)type.Fit]);
		} else {
			DebugString("AUTOTEST hudart piece %s %s missing, code-drawn\n", type.Name, type.File);
		}
	}
	for (HudArtFallback const & fallback : Hud_Art_Fallbacks()) {
		DebugString("AUTOTEST hudart fallback %s\n", fallback.Name);
	}
}


void Hud_Art_Set_Shown(bool shown)
{
	Shown = shown;
}


bool Hud_Art_Shown(void)
{
	return(Shown && UIHud.Replaces("build-panel"));
}
