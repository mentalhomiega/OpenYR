/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// A HUD element that shows a few lines of text (docs/INGAME_UI.md): the superweapon timers and the frame-rate counts.
// Each is a subclass that gives the lines; the document, the placement and the look are shared.

#pragma once

#include "ui/hud/uihud.h"

#include <string>
#include <vector>


// The CSS color of a line of text in the scheme's color. The classic style shows it as the code-drawn text does, as the
// frame's pixel holds it (Hud_Frame_Color).
std::string UI_Hud_Line_Color(RGBClass const & rgb);


// One line of text and its color.
struct UIHudLine
{
	std::string Text;
	std::string Color;		// A CSS color.
	bool Dark = false;		// Whether the text needs the solid plate to stand out over light ground.

	bool operator==(UIHudLine const &) const = default;
};


// A line of text in a scheme's color, on the plate that color needs.
UIHudLine UI_Hud_Line(std::string text, RGBClass const & rgb);


// The model of ui/hudlines.rml: the lines from the top down, and the CSS lengths that place and size them for the frame.
// FontSize is the height of a line of text and LineHeight the step from one line to the next.
struct UIHudLinesState
{
	std::vector<UIHudLine> Rows;
	// A document reads its model once as it loads, before the first Update, so every length starts as valid CSS.
	std::string FontSize = "1px";
	std::string LineHeight = "1px";
	std::string Left = "auto";
	std::string Right = "auto";
	std::string Top = "auto";
	std::string Bottom = "auto";
	std::string Width = "auto";		// "auto", or the element's width when its text is centred in it.
};


class UIHudLinesClass : public UIHudElementClass
{
	public:
		// The document, which uses ui/hudlines.rcss, and its data model, whose name is the document's own: a context holds
		// one model of each name. The text is as high as the font of the print style the code-drawn lines use (see
		// UI_Hud_Text_Height), and the lines step LineHeight pixels of the game's frame.
		UIHudLinesClass(UIPresenterClass & presenter, HudElementId id, char const * document, char const * model, TextPrintType font, int line_height);

		// Places the lines at the element's anchor: held to the edges its rules hold it to, so a list held by its bottom
		// edge grows up from it, and one held by its right edge has its text right aligned. An element held by its centre
		// is as wide as its box and has its text centred.
		virtual bool Update(UIHudFrameType const & frame, HudLayoutClass & layout) override;

	protected:
		virtual bool Bind(Rml::DataModelConstructor & model) override;

		// The lines to show now, the top one first.
		virtual std::vector<UIHudLine> Lines(void) = 0;

		// The column, in frame pixels, the lines start from when the layout anchors them at x.
		virtual int Text_Left(int x) {return(x);}

		// Called with the height the lines are about to be set at, in window pixels, for a subclass that needs a face made for it.
		virtual void Fit_Font(int pixels) {}

	private:
		TextPrintType Font;
		int LineHeight;
		UIHudLinesState State;
};
