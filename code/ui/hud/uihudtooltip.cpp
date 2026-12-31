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
#include "ui/hud/uihudlines.h"

#include "cctooltip.h"
#include "_tooltip.h"
#include "hud.h"
#include "playerdisplay.h"
#include "scheme.h"
#include "tab.h"
#include "ui/screens/colorpick/uicolorpick.h"

#include <sstream>


namespace
{

// The model: the text's lines, and the CSS lengths and colors that place and draw them for the frame.
// The document reads them as it loads, before the first update fills them, so none starts empty.
struct UIHudTooltipState
{
	bool Shown = false;
	std::vector<std::string> Rows;
	std::string Left = "0px";
	std::string Top = "0px";
	std::string Width = "0px";
	std::string Height = "0px";
	std::string TextLeft = "0px";
	std::string TextTop = "0px";
	std::string Hang = "0px";		// How far the lines after the first start left of the first.
	std::string FontSize = "1px";
	std::string Unit = "1px";		// One pixel of the game's frame: the width of the frame's lines.
	std::string Color = "transparent";
	std::string Fill = "transparent";
	std::string Border = "transparent";
	std::string Shade = "transparent";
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

		virtual bool Update(UIHudFrameType const & frame, HudLayoutClass & layout) override
		{
			ToolTipText const * tip = ToolTips != nullptr ? ToolTips->Current() : nullptr;
			bool changed = Assign(State.Shown, tip != nullptr, "shown");
			if (tip == nullptr) {
				return(changed | Assign(State.Rows, std::vector<std::string>(), "rows"));
			}

			// The frame and the text stand where the old drawing put them, in the old drawing's colors.
			float scale = frame.Scale;
			Rect box(tip->Pos.X, tip->Pos.Y, tip->TextWidth, tip->TextHeight);
			Point2D text_at(2, 1);
			int hang = 0;
			RGBClass border;
			RGBClass fill;
			RGBClass shade;
			RGBClass text;
			if (layout.Layout_Input().Modern) {
				// HUD_TIP_PADDING around the text, which stands 2 pixels in from the frame.
				box.Width += HUD_TIP_PADDING * 2;
				box.Height += HUD_TIP_PADDING;
				text_at = Point2D(HUD_TIP_PADDING + 2, HUD_TIP_PADDING / 2 + 1);
				Hud_Frame_Colors(border, shade);
				fill = Hud_Fill_Color();
				text = Scheme_Text_RGB(*Fetch_Scheme_By_Name("LightGrey"));
			} else {
				// A black box in a one pixel border. The old print starts each line after the first at the box's edge.
				hang = -text_at.X;

				// A tooltip of the sidebar is placed in the sidebar's own pixels, and one of a command strip button in the strip's,
				// so it moves and scales with them; one across the sidebar's edge was never drawn.
				bool const on_strip = TabClass::Is_Command_Button_Id(ToolTips->Current_Region()->ID);
				bool const on_sidebar = box.X >= Sidebar_Screen_X();
				bool const across = !on_sidebar && !on_strip && box.X + box.Width > Sidebar_Screen_X();
				if (across) {
					return(changed | Assign(State.Shown, false, "shown"));
				}
				if (on_sidebar || on_strip) {
					Rect const shown = Hud_Tooltip_Shown_Rect(ToolTips->Current_Region()->ID, box);
					scale *= (float)shown.Width / std::max(1, box.Width);
					box.X = shown.X;
					box.Y = shown.Y;
				}
				ColorScheme * scheme;
				CCToolTip::Classic_Colors(border, scheme);
				border = Hud_Frame_Color(border);
				text = Scheme_Text_RGB(*scheme);
				shade = fill;
			}

			std::vector<std::string> rows = Split_Lines(tip->Text);
			changed |= Assign(State.Rows, rows, "rows");
			changed |= Assign(State.Left, UI_Hud_Pixels((float)box.X, frame.Scale), "left");
			changed |= Assign(State.Top, UI_Hud_Pixels((float)box.Y, frame.Scale), "top");
			changed |= Assign(State.Width, UI_Hud_Pixels((float)box.Width, scale), "width");
			changed |= Assign(State.Height, UI_Hud_Pixels((float)box.Height, scale), "height");
			changed |= Assign(State.TextLeft, UI_Hud_Pixels((float)text_at.X, scale), "text_left");
			changed |= Assign(State.TextTop, UI_Hud_Pixels((float)text_at.Y, scale), "text_top");
			changed |= Assign(State.Hang, UI_Hud_Pixels((float)hang, scale), "hang");
			changed |= Assign(State.FontSize, UI_Hud_Pixels((float)UI_Hud_Text_Height(ToolTips->Text_Style()), scale), "font_size");
			changed |= Assign(State.Unit, UI_Hud_Pixels(1.0f, scale), "unit");
			changed |= Assign(State.Color, UI_Hud_Line_Color(text), "color");
			changed |= Assign(State.Fill, UI_Color_CSS(fill), "fill");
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
				&& model.Bind("hang", &State.Hang)
				&& model.Bind("font_size", &State.FontSize)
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
