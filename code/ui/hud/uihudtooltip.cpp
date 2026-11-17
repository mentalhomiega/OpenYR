/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The tooltip of the modern interface (docs/INGAME_UI.md). CCToolTip chooses the text and its box, by the Tip rule of the
// element under the pointer, and the tooltip manager keeps the timing; this document shows what they give.

#include "always.h"

#include "ui/hud/uihud.h"

#include "cctooltip.h"
#include "_tooltip.h"
#include "hud.h"
#include "playerdisplay.h"
#include "scheme.h"
#include "ui/screens/colorpick/uicolorpick.h"

#include <sstream>


namespace
{

// The font size as a share of the game font's line height, at which the document's face is no wider than the box
// the game measured for its own.
constexpr float TEXT_SIZE_RATIO = 0.8f;

// The model: the text's lines, and the CSS lengths and colors that place and draw them for the frame.
struct UIHudTooltipState
{
	bool Shown = false;
	std::vector<std::string> Rows;
	std::string Left;
	std::string Top;
	std::string Width;
	std::string Height;
	std::string TextLeft;
	std::string TextTop;
	std::string FontSize;
	std::string LineHeight;
	std::string Unit;		// One pixel of the game's frame: the width of the frame's lines.
	std::string Color;
	std::string Fill;
	std::string Border;
	std::string Shade;
};


std::vector<std::string> Split_Lines(char const * text)
{
	std::vector<std::string> lines;
	std::istringstream stream(text);
	std::string line;
	while (std::getline(stream, line)) {
		lines.push_back(line);
	}
	return(lines);
}


class UIHudTooltipClass : public UIHudElementClass
{
	public:
		explicit UIHudTooltipClass(UIPresenterClass & presenter) :
			UIHudElementClass(presenter, HUD_TOOLTIP, "hudtooltip.rml", "hudtooltip")
		{
		}

		virtual bool Update(UIHudFrameType const & frame, HudLayoutClass &) override
		{
			ToolTipText const * tip = ToolTips != nullptr ? ToolTips->Current_Text() : nullptr;
			bool changed = Assign(State.Shown, tip != nullptr, "shown");
			if (tip == nullptr) {
				return(changed | Assign(State.Rows, std::vector<std::string>(), "rows"));
			}

			// The frame is the one the old drawing makes: HUD_TIP_PADDING around the text, which stands 2 pixels in from it.
			float const scale = frame.Scale;
			std::vector<std::string> rows = Split_Lines(tip->Text);
			int const line = (tip->TextHeight - 3) / std::max<int>(1, (int)rows.size());
			RGBClass border;
			RGBClass shade;
			Hud_Frame_Colors(border, shade);

			changed |= Assign(State.Rows, rows, "rows");
			changed |= Assign(State.Left, UI_Hud_Pixels((float)tip->Pos.X, scale), "left");
			changed |= Assign(State.Top, UI_Hud_Pixels((float)tip->Pos.Y, scale), "top");
			changed |= Assign(State.Width, UI_Hud_Pixels((float)(tip->TextWidth + HUD_TIP_PADDING * 2), scale), "width");
			changed |= Assign(State.Height, UI_Hud_Pixels((float)(tip->TextHeight + HUD_TIP_PADDING), scale), "height");
			changed |= Assign(State.TextLeft, UI_Hud_Pixels((float)(HUD_TIP_PADDING + 2), scale), "text_left");
			changed |= Assign(State.TextTop, UI_Hud_Pixels((float)(HUD_TIP_PADDING / 2 + 1), scale), "text_top");
			changed |= Assign(State.FontSize, UI_Hud_Pixels(line * TEXT_SIZE_RATIO, scale), "font_size");
			changed |= Assign(State.LineHeight, UI_Hud_Pixels((float)line, scale), "line_height");
			changed |= Assign(State.Unit, UI_Hud_Pixels(1.0f, scale), "unit");
			changed |= Assign(State.Color, UI_Color_CSS(Scheme_Text_RGB(*Fetch_Scheme_By_Name("LightGrey"))), "color");
			changed |= Assign(State.Fill, UI_Color_CSS(Hud_Fill_Color()), "fill");
			changed |= Assign(State.Border, UI_Color_CSS(border), "border");
			changed |= Assign(State.Shade, UI_Color_CSS(shade), "shade");
			return(changed);
		}

	protected:
		virtual bool Bind(Rml::DataModelConstructor & model) override
		{
			return(model.RegisterArray<std::vector<std::string>>()
				&& model.Bind("shown", &State.Shown)
				&& model.Bind("rows", &State.Rows)
				&& model.Bind("left", &State.Left)
				&& model.Bind("top", &State.Top)
				&& model.Bind("width", &State.Width)
				&& model.Bind("height", &State.Height)
				&& model.Bind("text_left", &State.TextLeft)
				&& model.Bind("text_top", &State.TextTop)
				&& model.Bind("font_size", &State.FontSize)
				&& model.Bind("line_height", &State.LineHeight)
				&& model.Bind("unit", &State.Unit)
				&& model.Bind("color", &State.Color)
				&& model.Bind("fill", &State.Fill)
				&& model.Bind("border", &State.Border)
				&& model.Bind("shade", &State.Shade));
		}

	private:
		UIHudTooltipState State;
};

}


std::unique_ptr<UIHudElementClass> UI_Hud_Make_Tooltip(UIPresenterClass & presenter)
{
	return(std::make_unique<UIHudTooltipClass>(presenter));
}
