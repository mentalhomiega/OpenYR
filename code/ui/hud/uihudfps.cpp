/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The ShowFPS counts (docs/INGAME_UI.md). The texts come from Hud_Frame_Rate_Lines, the same list the code-drawn counts print.

#include "always.h"

#include "ui/hud/uihudlines.h"

#include "globals.h"
#include "goptions.h"
#include "hud.h"
#include "playerdisplay.h"
#include "scheme.h"
#include "ui/screens/colorpick/uicolorpick.h"


namespace
{

// The font size, in pixels of the game's frame, that fits the 10 pixel line the code-drawn counts use.
constexpr float TEXT_SIZE = 9.0f;
constexpr int LINE_HEIGHT = 10;


class UIHudFpsClass : public UIHudLinesClass
{
	public:
		explicit UIHudFpsClass(UIPresenterClass & presenter) :
			UIHudLinesClass(presenter, HUD_FPS, "hudfps.rml", "hudfps", TEXT_SIZE, LINE_HEIGHT)
		{
		}

	protected:
		virtual std::vector<UIHudLine> Lines(void) override
		{
			std::string const color = UI_Color_CSS(Scheme_Text_RGB(*Fetch_Scheme_By_Name("Grey")));
			std::vector<UIHudLine> rows;
			for (std::string const & text : Hud_Frame_Rate_Lines()) {
				rows.push_back({text, color});
			}
			return(rows);
		}
};

}


bool UI_Hud_Fps_Wanted(void)
{
	return(Options.ShowFPS);
}


std::unique_ptr<UIHudElementClass> UI_Hud_Make_Fps(UIPresenterClass & presenter)
{
	return(std::make_unique<UIHudFpsClass>(presenter));
}
