/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The label a replay shows at the top centre of the map (docs/INGAME_UI.md). The text is Replay_Label_Text, which the
// code-drawn label prints too.

#include "always.h"

#include "ui/hud/uihudlines.h"

#include "hud.h"
#include "playerdisplay.h"
#include "replay.h"
#include "scheme.h"
#include "ui/screens/colorpick/uicolorpick.h"


namespace
{

// The font of the code-drawn label.
constexpr TextPrintType FONT = (TextPrintType)(TPF_EFNT | TPF_NOSHADOW);
constexpr int LINE_HEIGHT = 10;


class UIHudReplayClass : public UIHudLinesClass
{
	public:
		explicit UIHudReplayClass(UIPresenterClass & presenter) :
			UIHudLinesClass(presenter, HUD_REPLAY_LABEL, "hudreplay.rml", "hudreplay", FONT, LINE_HEIGHT)
		{
		}

	protected:
		virtual std::vector<UIHudLine> Lines(void) override
		{
			return(std::vector<UIHudLine>{{Replay_Label_Text(), UI_Color_CSS(Scheme_Text_RGB(*Fetch_Scheme_By_Name("Yellow")))}});
		}
};

}


bool UI_Hud_Replay_Wanted(void)
{
	return(Replay_Is_Playing());
}


std::unique_ptr<UIHudElementClass> UI_Hud_Make_Replay(UIPresenterClass & presenter)
{
	return(std::make_unique<UIHudReplayClass>(presenter));
}
