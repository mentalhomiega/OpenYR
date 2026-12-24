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

#include "_ui.h"
#include "bitfont.h"
#include "dialog.h"
#include "globals.h"
#include "hud.h"
#include "msglist.h"
#include "playerdisplay.h"
#include "scheme.h"
#include "session.h"
#include "superbar.h"
#include "ui/rml/rmlfontgame.h"
#include "ui/uishell.h"
#include "utf8.h"

// windowsx.h defines macros with the names of these RmlUi Element methods.
#undef GetFirstChild
#undef GetNextSibling

#include <RmlUi/Core/Element.h>
#include <RmlUi/Core/ElementDocument.h>
#include <RmlUi/Core/ElementUtilities.h>

#include <map>
#include <string>
#include <unordered_map>


namespace
{

// The font of the code-drawn messages.
constexpr TextPrintType FONT = (TextPrintType)(TPF_6PT_GRAD | TPF_USE_GRAD_PAL | TPF_FULLSHADOW);


// The family of the game's font enlarged smoothly to the height given, made the first time it is asked for, or an empty
// text where the game's font cannot be enlarged. The document engine draws a face at another size than its own without
// smoothing, which leaves the strokes of a size such as 150% uneven.
std::string const & Enlarged_Family(int pixels)
{
	static std::map<int, std::string> families;
	auto const found = families.find(pixels);
	if (found != families.end()) {
		return(found->second);
	}

	std::string family = "hud-game-" + std::to_string(pixels);
	BitFontClass const * font = dynamic_cast<BitFontClass const *>(Font_From_TPF(TPF_EFNT));
	UIRasterStrike strike;
	if (font == nullptr || !UI_Game_Font_Strike(*font, strike, family.c_str(), pixels) || !UIShell.Load_Game_Font(strike)) {
		family.clear();
	}
	return(families.emplace(pixels, std::move(family)).first->second);
}


class UIHudMessagesClass : public UIHudLinesClass
{
	public:
		explicit UIHudMessagesClass(UIPresenterClass & presenter) :
			UIHudLinesClass(presenter, HUD_MESSAGES, "hudmessages.rml", "hudmessages", FONT, HUD_MESSAGE_LINE_HEIGHT)
		{
			Shown = this;
		}

		virtual ~UIHudMessagesClass(void) override
		{
			if (Shown == this) {
				Shown = nullptr;
			}
		}

		float Char_Width(char32_t code)
		{
			Rml::Element * const measure = Document() != nullptr ? Document()->GetElementById("measure") : nullptr;
			if (measure == nullptr || Pixels <= 0) {
				return(0.0f);
			}
			// The widths belong to one face, which changes with the size, the interface style and the interface scale.
			if (measure->GetFontFaceHandle() != Face || WidthPixels != Pixels) {
				Face = measure->GetFontFaceHandle();
				WidthPixels = Pixels;
				Widths.clear();
			}
			if (Face == 0) {
				return(0.0f);
			}
			auto const found = Widths.find(code);
			if (found != Widths.end()) {
				return(found->second);
			}
			char encoded[UTF8::MAX_SEQUENCE + 1] = {};
			UTF8::Encode(code, encoded);
			float const width = (float)Rml::ElementUtilities::GetStringWidth(measure, encoded) * UI_Hud_Text_Height(FONT) / Pixels;
			Widths[code] = width;
			return(width);
		}

		// The element that is up, for UI_Hud_Message_Char_Width.
		static UIHudMessagesClass * Shown;

	protected:
		virtual std::vector<UIHudLine> Lines(void) override
		{
			std::vector<UIHudLine> rows;
			for (MessageLineType const & line : Session.Messages.Display_Lines()) {
				rows.push_back({line.Text, UI_Hud_Line_Color(Scheme_Text_RGB(*ColorSchemes[line.Color]))});
			}
			return(rows);
		}

		virtual int Text_Left(int x) override
		{
			return(Super_Bar_Text_Left(x));
		}

		virtual void Fit_Font(int pixels) override
		{
			Pixels = pixels;
			Rml::Element * const lines = Document()->GetElementById("lines");
			if (lines == nullptr) {
				return;
			}
			bool const uneven = Document()->IsClassSet("hud-classic") && pixels % UI_Hud_Text_Height(FONT) != 0;
			std::string const family = uneven ? Enlarged_Family(pixels) : std::string();
			if (family == Family) {
				return;
			}
			Family = family;
			if (family.empty()) {
				lines->RemoveProperty("font-family");
			} else {
				lines->SetProperty("font-family", family);
			}
		}

	private:
		std::string Family;		// The family set on the lines, empty while they take the document's.
		int Pixels = 0;			// The height the lines are set at, in window pixels.
		int WidthPixels = 0;	// The height and the face Widths was measured at.
		Rml::FontFaceHandle Face = 0;
		std::unordered_map<char32_t, float> Widths;
};

UIHudMessagesClass * UIHudMessagesClass::Shown = nullptr;

}


float UI_Hud_Message_Char_Width(char32_t code)
{
	return(UIHudMessagesClass::Shown != nullptr ? UIHudMessagesClass::Shown->Char_Width(code) : 0.0f);
}


std::unique_ptr<UIHudElementClass> UI_Hud_Make_Messages(UIPresenterClass & presenter)
{
	return(std::make_unique<UIHudMessagesClass>(presenter));
}
