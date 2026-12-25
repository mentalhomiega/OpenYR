/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The lines of text of the HUD's text elements (docs/INGAME_UI.md).

#include "always.h"

#include "ui/hud/uihudlines.h"

#include "hud.h"
#include "ui/screens/colorpick/uicolorpick.h"
#include "watchtable.h"

#include <cmath>
#include <utility>


std::string UI_Hud_Line_Color(RGBClass const & rgb)
{
	return(UI_Color_CSS(Modern_Interface() ? rgb : Hud_Frame_Color(rgb)));
}


UIHudLine UI_Hud_Line(std::string text, RGBClass const & rgb)
{
	// Snow, the lightest ground of the game, under the see-through plate of ui/hudlines.rcss.
	constexpr WatchRGB LIGHT_GROUND_PLATE = {75, 78, 86};
	// The least contrast that large text needs (WCAG 2, level AA).
	constexpr double LEAST_CONTRAST = 3.0;

	double const contrast = Watch_White_Contrast(LIGHT_GROUND_PLATE) / Watch_White_Contrast({rgb.Get_Red(), rgb.Get_Green(), rgb.Get_Blue()});
	return(UIHudLine{std::move(text), UI_Hud_Line_Color(rgb), contrast < LEAST_CONTRAST});
}


UIHudLinesClass::UIHudLinesClass(UIPresenterClass & presenter, HudElementId id, char const * document, char const * model, TextPrintType font, int line_height) :
	UIHudElementClass(presenter, id, document, model),
	Font(font),
	LineHeight(line_height)
{
}


bool UIHudLinesClass::Update(UIHudFrameType const & frame, HudLayoutClass & layout)
{
	bool changed = Assign(State.Rows, Lines(), "rows");

	HudLayoutInput const & input = layout.Layout_Input();
	HudPlacementRule const & rule = Hud_Placement_Rule(Id(), input.Modern);
	bool const right = rule.X.Edge == HudEdge::END;
	bool const bottom = rule.Y.Edge == HudEdge::END;
	bool const centre = rule.X.Edge == HudEdge::CENTER;
	Rect const box = layout.Box(Id());
	int const x = centre ? box.X : Text_Left(layout.Anchor(Id(), false));
	int const y = layout.Anchor(Id(), true);
	float const size = frame.Scale * (layout.Applied_Settings(Id()).Scale / 100.0f);
	std::string const none = "auto";

	Fit_Font((int)std::lround(UI_Hud_Text_Height(Font) * size));
	changed |= Assign(State.FontSize, UI_Hud_Pixels((float)UI_Hud_Text_Height(Font), size), "font_size");
	changed |= Assign(State.LineHeight, UI_Hud_Pixels((float)LineHeight, size), "line_height");
	changed |= Assign(State.Left, right ? none : UI_Hud_Pixels((float)x, frame.Scale), "left");
	changed |= Assign(State.Right, right ? UI_Hud_Pixels((float)(input.Width - x), frame.Scale) : none, "right");
	changed |= Assign(State.Width, centre ? UI_Hud_Pixels((float)box.Width, frame.Scale) : none, "width");
	changed |= Assign(State.Top, bottom ? none : UI_Hud_Pixels((float)y, frame.Scale), "top");
	changed |= Assign(State.Bottom, bottom ? UI_Hud_Pixels((float)(input.Height - y), frame.Scale) : none, "bottom");
	return(changed);
}


bool UIHudLinesClass::Bind(Rml::DataModelConstructor & model)
{
	Rml::StructHandle<UIHudLine> row = model.RegisterStruct<UIHudLine>();
	if (!row) {
		return(false);
	}
	row.RegisterMember("text", &UIHudLine::Text);
	row.RegisterMember("color", &UIHudLine::Color);
	row.RegisterMember("dark", &UIHudLine::Dark);

	return(model.RegisterArray<std::vector<UIHudLine>>()
		&& model.Bind("rows", &State.Rows)
		&& model.Bind("font_size", &State.FontSize)
		&& model.Bind("line_height", &State.LineHeight)
		&& model.Bind("left", &State.Left)
		&& model.Bind("right", &State.Right)
		&& model.Bind("width", &State.Width)
		&& model.Bind("top", &State.Top)
		&& model.Bind("bottom", &State.Bottom));
}
