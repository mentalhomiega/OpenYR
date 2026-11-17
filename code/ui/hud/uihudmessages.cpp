/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The chat, EVA and trigger text at the top left of the map, and the chat line while it is typed (docs/INGAME_UI.md).
// The lines come from MessageListClass::Display_Lines, the list the old drawing prints; the list keeps the wrapping, the
// lifetimes and the keyboard input.

#include "always.h"

#include "ui/hud/uihudlines.h"

#include "globals.h"
#include "hud.h"
#include "msglist.h"
#include "playerdisplay.h"
#include "scheme.h"
#include "session.h"
#include "ui/screens/colorpick/uicolorpick.h"


namespace
{

// The font of the code-drawn messages.
constexpr TextPrintType FONT = (TextPrintType)(TPF_6PT_GRAD | TPF_USE_GRAD_PAL | TPF_FULLSHADOW);


class UIHudMessagesClass : public UIHudLinesClass
{
	public:
		explicit UIHudMessagesClass(UIPresenterClass & presenter) :
			UIHudLinesClass(presenter, HUD_MESSAGES, "hudmessages.rml", "hudmessages", FONT, HUD_MESSAGE_LINE_HEIGHT)
		{
		}

	protected:
		virtual std::vector<UIHudLine> Lines(void) override
		{
			std::vector<UIHudLine> rows;
			for (MessageLineType const & line : Session.Messages.Display_Lines()) {
				rows.push_back({line.Text, UI_Color_CSS(Scheme_Text_RGB(*ColorSchemes[line.Color]))});
			}
			return(rows);
		}
};

}


std::unique_ptr<UIHudElementClass> UI_Hud_Make_Messages(UIPresenterClass & presenter)
{
	return(std::make_unique<UIHudMessagesClass>(presenter));
}
