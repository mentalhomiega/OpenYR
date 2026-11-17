/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The superweapon and mission timers (docs/INGAME_UI.md). The lines come from Tactical::Super_Timer_Lines, the same list
// the code-drawn timers print.

#include "always.h"

#include "ui/hud/uihudlines.h"

#include "_tactica.h"
#include "globals.h"
#include "hud.h"
#include "playerdisplay.h"
#include "scheme.h"
#include "tactical.h"
#include "ui/screens/colorpick/uicolorpick.h"


namespace
{

// The font of the code-drawn timers.
constexpr TextPrintType FONT = (TextPrintType)(TPF_EFNT | TPF_FULLSHADOW);


class UIHudTimersClass : public UIHudLinesClass
{
	public:
		explicit UIHudTimersClass(UIPresenterClass & presenter) :
			UIHudLinesClass(presenter, HUD_TIMERS, "hudtimers.rml", "hudtimers", FONT, HUD_TIMER_LINE_HEIGHT)
		{
		}

	protected:
		virtual std::vector<UIHudLine> Lines(void) override
		{
			// The document lists the top line first, and the game's list starts with the lowest.
			std::vector<UIHudLine> rows;
			if (TacticalMap != nullptr) {
				std::vector<Tactical::SuperTimerLine> const lines = TacticalMap->Super_Timer_Lines();
				for (auto line = lines.rbegin(); line != lines.rend(); ++line) {
					rows.push_back({line->Text, UI_Color_CSS(Scheme_Text_RGB(*line->Scheme))});
				}
			}
			return(rows);
		}
};

}


std::unique_ptr<UIHudElementClass> UI_Hud_Make_Timers(UIPresenterClass & presenter)
{
	return(std::make_unique<UIHudTimersClass>(presenter));
}
