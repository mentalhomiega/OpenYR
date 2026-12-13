/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "nativepaint.h"

#include <functional>
#include <map>
#include <string>
#include <vector>


// The pieces of the loading screen that the modern menu style draws at the screen's own resolution, in the Bracket look of the menus:
// a campaign mission's title bar and progress strip, a match's player rows with their bars and flags, and the text in them.
// The text is the game font's, enlarged by PixelScale so it stays sharp, and the flags are the game's own pictures, enlarged by a
// whole number so that every pixel of them is a square.
// The layout around them is drawn at 800x600 and enlarged, so these pieces are painted over it after each enlargement. They are
// given in layout pixels and drawn in screen pixels.
class LoadNativeUI
{
	public:
		// Which faction's colours the pieces take, as in the three menu tints.
		enum class Tint {Allied, Soviet, Yuri};

		// Prints one line of text in the game font as a picture as high as the font, solid where the letters are.
		using TextPrinter = std::function<PixelScale::Image(std::string const &)>;

		// What is drawn natively: the title bar, strip, rows and bars with their text, and the flags.
		void Begin(Tint tint, bool bars, bool flags, Point2D const & origin, Point2D const & shown, Point2D const & layout, TextPrinter printer);
		void Reset(void);

		bool Draws_Bars(void) const {return(Bars);}
		bool Draws_Flags(void) const {return(Flags);}
		bool Is_Enabled(void) const {return(Bars || Flags);}
		Tint Shown_Tint(void) const {return(Faction);}

		// A campaign's title bar and the message printed in it from text_at, and the strip that holds the progress track and its box.
		void Set_Title(Rect const & title, Point2D const & text_at, std::string const & message, NativePaint::Colour const & colour);
		void Set_Strip(Rect const & strip, Rect const & track);

		// One player's row of a match: the plate behind it, the progress track, the flag's picture and where its top left corner
		// goes (an empty picture leaves the flag to the caller), the box the name is printed in from its top left corner, and
		// the player's colour.
		void Add_Row(Rect const & plate, Rect const & track, Point2D const & flag_at, PixelScale::Image flag, Rect const & name, std::string const & text, NativePaint::Colour const & colour);

		// How far the scenario has been read, from 0 to 1, for the campaign's bar (row 0) or a match's row.
		void Set_Fraction(int row, double fraction);

		// Paints the pieces that touch the layout area given, over the hidden surface.
		void Draw(Surface & dest, Rect const & layout_area);

		// One line for the autotests: the style, the tint and the rectangles at the screen's resolution.
		std::string Describe(void) const;

		// The part of the screen, in screen pixels, a layout rectangle covers.
		Rect To_Screen(Rect const & layout) const;

	private:
		struct Row {
			Rect Plate;
			Rect Track;
			Point2D FlagAt;
			PixelScale::Image Flag;
			PixelScale::Image FlagShown;
			Rect Name;
			std::string Text;
			NativePaint::Colour Colour;
			double Fraction = 0.0;
		};

		struct Palette {
			NativePaint::Colour Ink;
			NativePaint::Colour Panel;
			NativePaint::Colour Edge;
			NativePaint::Colour EdgeDim;
			NativePaint::Colour Face;
			NativePaint::Colour Accent;
			NativePaint::Colour AccentStrong;
			NativePaint::Colour Text;
			NativePaint::Colour Track;
		};

		Palette Colours(void) const;
		float Scale(void) const {return(Shown.X > 0 && LayoutSize.X > 0 ? (float)Shown.X / LayoutSize.X : 1.0f);}
		float Pixels(float layout_length) const {return(layout_length * Scale());}
		void Draw_Title(NativePaint::Painter & painter, Rect const & clip);
		void Draw_Strip(NativePaint::Painter & painter, Rect const & clip);
		void Draw_Row(NativePaint::Painter & painter, Rect const & clip, Row & row);
		void Draw_Track(NativePaint::Painter & painter, Rect const & clip, Rect const & track, NativePaint::Colour const & edge, NativePaint::Colour const & lit_top, NativePaint::Colour const & lit_bottom, int segments, double fraction);
		int Flag_Times(void) const;
		Rect Flag_Box(Row const & row) const;
		PixelScale::Image const & Printed(std::string const & text);
		void Print(NativePaint::Painter & painter, Rect const & clip, Point2D const & at, std::string const & text, NativePaint::Colour const & colour);

		bool Bars = false;
		bool Flags = false;
		Tint Faction = Tint::Allied;
		Point2D Origin;
		Point2D Shown;
		Point2D LayoutSize;
		TextPrinter Printer;

		bool HasTitle = false;
		Rect TitleBox;
		Point2D TitleTextAt;
		std::string TitleText;
		NativePaint::Colour TitleColour;

		bool HasStrip = false;
		Rect StripBox;
		Rect StripTrack;
		double CampaignFraction = 0.0;

		std::vector<Row> Rows;
		std::map<std::string, PixelScale::Image> Texts;
};
