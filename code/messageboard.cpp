/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Adapted from Phobos (https://github.com/Phobos-developers/Phobos), src/Misc/MessageColumn.cpp, GPL-3.0-only.

#include "always.h"

#include "messageboard.h"

#include "_map.h"
#include "_rect.h"
#include "_rules.h"
#include "_timer.h"
#include "_xmouse.h"
#include "cctooltip.h"
#include "color.hh"
#include "dbgprint.h"
#include "debug.h"
#include "dialog.h"
#include "dsurface.h"
#include "gadget.h"
#include "globals.h"
#include "mapplate.h"
#include "phobosplayer.h"
#include "rules.h"
#include "scenario.h"
#include "scheme.h"
#include "surface.h"
#include "viewzoom.h"
#include "voc.h"
#include "wwfont.h"

#include <algorithm>
#include <string>
#include <vector>


namespace {

TextPrintType const STYLE = TextPrintType(TPF_6PT_GRAD | TPF_USE_GRAD_PAL | TPF_FULLSHADOW);
int const LINE_HEIGHT = 18;
int const MINIMUM_RECORDS = 4;
int const TEXT_INSET = 6;
int const SCROLLBAR_WIDTH = 4;

struct ShownLine
{
	std::string Text;
	int Ends;	// The TickCount after which the line goes, or 0 for never.
};

std::vector<ShownLine> Lines;
Rect Board(0, 0, 0, 0);
bool IsOpen = false;
bool IsGadgetAdded = false;
int Scroll = 0;		// The kept lines below the last one shown.


class BoardGadgetClass : public GadgetClass
{
	public:
		BoardGadgetClass(void) : GadgetClass(0, 0, 1, 1, LEFTUP|LEFTPRESS|RIGHTPRESS) {}

	private:
		virtual int Clicked_On(KeyNumType & key, unsigned flags, int x, int y) override
		{
			flags &= Flags;
			if (flags == 0 || !Board.Is_Point_Within(Point2D(x, y))) {
				return(false);
			}
			Map.Override_Mouse_Shape(MOUSE_NORMAL, false);
			if (flags & (LEFTPRESS | RIGHTPRESS)) {
				Message_Board_Toggle();
				key = KN_NONE;
			}
			return(true);
		}
};


BoardGadgetClass & Gadget(void)
{
	static BoardGadgetClass gadget;
	return(gadget);
}


// The width of the board: two thirds of the map area.
int Board_Width(void)
{
	int const width = Uncovered_Map_Area().Width;
	return(width - width / 6 * 2);
}


int Most_Lines(int wanted, int least)
{
	int const fitting = (ScreenTacticalRect.Height - ScreenTacticalRect.Height / 8) / LINE_HEIGHT - 1;
	return(std::clamp(wanted, least, std::max(least, fitting)));
}


int Record_Lines(void)
{
	return(Most_Lines(PhobosPlayer.MessageRecords, MINIMUM_RECORDS));
}


int Highest_Scroll(void)
{
	return(std::max(0, (int)Scen->MessageRecords.size() - Record_Lines()));
}


// Splits a text into lines that fit the board, at its line breaks and at spaces.
std::vector<std::string> Wrapped(std::string const & text)
{
	FontClass * const font = Font_From_TPF(STYLE);
	int const width = Board_Width() - TEXT_INSET * 2 - SCROLLBAR_WIDTH;
	std::vector<std::string> lines;
	std::string line;
	size_t at = 0;
	while (at < text.size()) {
		size_t const end = std::min(text.find_first_of(" \n", at), text.size());
		std::string const word = text.substr(at, end - at);
		std::string const longer = line.empty() ? word : line + " " + word;
		if (!line.empty() && font->String_Pixel_Width(longer.c_str()) > width) {
			lines.push_back(line);
			line = word;
		} else {
			line = longer;
		}
		if (end < text.size() && text[end] == '\n') {
			lines.push_back(line);
			line.clear();
		}
		at = end + 1;
	}
	if (!line.empty()) {
		lines.push_back(line);
	}
	std::erase(lines, std::string());
	return(lines);
}


bool Is_Hovered(void)
{
	return(Board.Is_Valid() && MouseCursor != NULL && Board.Is_Point_Within(MouseCursor->Get_Mouse_Point()));
}


void Draw_Line(Surface & surface, std::string const & text, int y)
{
	RGBClass border;
	ColorScheme * scheme;
	CCToolTip::Classic_Colors(border, scheme);
	Fancy_Text_Print(text.c_str(), surface, Board, Point2D(TEXT_INSET, y), scheme, TBLACK, STYLE);
}

}


bool Message_Board_Add(char const * text, int lifetime)
{
	if (!PhobosPlayer.IsMessageInCenter || text == NULL) {
		return(false);
	}
	for (std::string const & line : Wrapped(text)) {
		Lines.push_back({line, lifetime < 0 ? 0 : TickCount + lifetime});
		Scen->MessageRecords.push_back(line);
		if (IsOpen && Scroll > 0) {
			Scroll++;
		}
	}
	int const most = Most_Lines(PhobosPlayer.MessageLabels, 1);
	if ((int)Lines.size() > most) {
		Lines.erase(Lines.begin(), Lines.end() - most);
	}
	Sound_Effect(Rule->IncomingMessage);
	Map.Flag_To_Redraw();
	return(true);
}


void Message_Board_Service(void)
{
	if (Lines.empty() || IsOpen || (PhobosPlayer.IsMessageHover && Is_Hovered())) {
		return;
	}
	if (std::erase_if(Lines, [](ShownLine const & line) {return(line.Ends != 0 && TickCount > line.Ends);}) > 0) {
		Map.Flag_To_Redraw();
	}
}


void Message_Board_Draw(Surface & surface)
{
	int const count = IsOpen ? Record_Lines() : (int)Lines.size();
	if (!PhobosPlayer.IsMessageInCenter || Scen == NULL || count == 0) {
		Board = Rect(0, 0, 0, 0);
	} else {
		int const bottom = ScreenTacticalRect.Y + ScreenTacticalRect.Height - ScreenTacticalRect.Height / 8;
		Board = Rect(Uncovered_Map_Area().X + Uncovered_Map_Area().Width / 6, bottom - count * LINE_HEIGHT, Board_Width(), count * LINE_HEIGHT);
	}
	Gadget().X = Board.X;
	Gadget().Y = Board.Y;
	Gadget().Width = Board.Width;
	Gadget().Height = Board.Height;
	if (!Board.Is_Valid()) {
		return;
	}

	// The plate is darker while the pointer holds the lines, and while the list is open.
	int const opacity = std::clamp(PhobosPlayer.MessageOpacity, 0, 100);
	bool const is_held = IsOpen || (PhobosPlayer.IsMessageHover && Is_Hovered());
	Fill_Map_Plate(surface, Board, RGBClass(0, 0, 0), is_held ? std::max(opacity, 75) : opacity, MapPlateType::MESSAGES);

	if (!IsOpen) {
		for (int index = 0; index < count; index++) {
			Draw_Line(surface, Lines[index].Text, index * LINE_HEIGHT + 2);
		}
		return;
	}

	std::vector<std::string> const & kept = Scen->MessageRecords;
	int const highest = Highest_Scroll();
	Scroll = std::clamp(Scroll, 0, highest);
	int const first = highest - Scroll;
	for (int index = 0; index < count && first + index < (int)kept.size(); index++) {
		Draw_Line(surface, kept[first + index], index * LINE_HEIGHT + 2);
	}
	if (highest > 0) {
		int const length = std::max(LINE_HEIGHT, Board.Height * count / (int)kept.size());
		int const top = (Board.Height - length) * first / highest;
		RGBClass border;
		ColorScheme * scheme;
		CCToolTip::Classic_Colors(border, scheme);
		surface.Fill_Rect(Rect(Board.X + Board.Width - SCROLLBAR_WIDTH, Board.Y + top, SCROLLBAR_WIDTH, length), DSurface::Build_Hicolor_Pixel(border));
	}
}


void Message_Board_Toggle(void)
{
	if (!PhobosPlayer.IsMessageInCenter) {
		return;
	}
	IsOpen = !IsOpen;
	Scroll = 0;
	Map.Flag_To_Redraw();
}


void Message_Board_Close(void)
{
	if (IsOpen) {
		Message_Board_Toggle();
	}
}


bool Message_Board_Wheel(Point2D const & point, int lines)
{
	if (!IsOpen || !Message_Board_Blocks_Point(point)) {
		return(false);
	}
	Scroll = std::clamp(Scroll + lines, 0, Highest_Scroll());
	Map.Flag_To_Redraw();
	return(true);
}


bool Message_Board_Blocks_Point(Point2D const & point)
{
	return(Board.Is_Valid() && Board.Is_Point_Within(point));
}


void Message_Board_Activate(bool on)
{
	if (on) {
		Gadget().Zap();
		Map.Add_A_Button(Gadget());
		IsGadgetAdded = true;
	} else if (IsGadgetAdded) {
		Map.Remove_A_Button(Gadget());
		IsGadgetAdded = false;
	}
}


void Message_Board_Clear(void)
{
	Lines.clear();
	IsOpen = false;
	Scroll = 0;
	if (Scen != NULL) {
		Scen->MessageRecords.clear();
	}
}


void Message_Board_Log(void)
{
	DebugString("message board: %d shown, %d kept, open %d, scroll %d, box %d,%d %dx%d\n", (int)Lines.size(), (int)Scen->MessageRecords.size(), (int)IsOpen, Scroll, Board.X, Board.Y, Board.Width, Board.Height);
	for (ShownLine const & line : Lines) {
		DebugString("message board: %s\n", line.Text.c_str());
	}
}
