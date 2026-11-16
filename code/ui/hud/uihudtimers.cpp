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

#include "ui/hud/uihud.h"

#include "_tactica.h"
#include "globals.h"
#include "playerdisplay.h"
#include "scheme.h"
#include "tactical.h"
#include "ui/screens/colorpick/uicolorpick.h"

#include <cmath>


namespace
{

struct UIHudTimerRow
{
	std::string Text;
	std::string Color;

	bool operator==(UIHudTimerRow const &) const = default;
};


// The model: the rows from the top line down, and the CSS lengths that place and size them for the frame.
struct UIHudTimersState
{
	std::vector<UIHudTimerRow> Rows;
	std::string FontSize;
	std::string LineHeight;
	std::string Left;
	std::string Right;
	std::string Bottom;
};


std::string Pixels(float frames, float scale)
{
	return(std::to_string((int)std::lround(frames * scale)) + "px");
}


// The font size, in pixels of the game's frame, that fits the 16 pixel line the code-drawn timers use.
constexpr float TEXT_SIZE = 13.0f;


class UIHudTimersClass : public UIHudElementClass
{
	public:
		explicit UIHudTimersClass(UIPresenterClass & presenter) :
			UIHudElementClass(presenter, "hudtimers.rml", "hudtimers")
		{
		}

		virtual bool Update(UIHudFrameType const & frame) override
		{
			bool changed = false;

			// The document lists the top line first, and the game's list starts with the lowest.
			std::vector<UIHudTimerRow> rows;
			if (TacticalMap != nullptr) {
				std::vector<Tactical::SuperTimerLine> const lines = TacticalMap->Super_Timer_Lines();
				for (auto line = lines.rbegin(); line != lines.rend(); ++line) {
					rows.push_back({line->Text, UI_Color_CSS(Scheme_Text_RGB(*line->Scheme))});
				}
			}
			changed |= Assign(State.Rows, rows, "rows");

			Tactical::SuperTimerLayout const layout = Tactical::Super_Timer_Layout();
			changed |= Assign(State.FontSize, Pixels(TEXT_SIZE, frame.Scale), "font_size");
			changed |= Assign(State.LineHeight, Pixels((float)layout.LineHeight, frame.Scale), "line_height");
			changed |= Assign(State.Left, layout.Right ? std::string("auto") : Pixels((float)layout.Inset, frame.Scale), "left");
			changed |= Assign(State.Right, layout.Right ? Pixels((float)layout.Inset, frame.Scale) : std::string("auto"), "right");
			changed |= Assign(State.Bottom, Pixels((float)layout.Bottom, frame.Scale), "bottom");
			return(changed);
		}

	protected:
		virtual bool Bind(Rml::DataModelConstructor & model) override
		{
			Rml::StructHandle<UIHudTimerRow> row = model.RegisterStruct<UIHudTimerRow>();
			if (!row) {
				return(false);
			}
			row.RegisterMember("text", &UIHudTimerRow::Text);
			row.RegisterMember("color", &UIHudTimerRow::Color);

			return(model.RegisterArray<std::vector<UIHudTimerRow>>()
				&& model.Bind("rows", &State.Rows)
				&& model.Bind("font_size", &State.FontSize)
				&& model.Bind("line_height", &State.LineHeight)
				&& model.Bind("left", &State.Left)
				&& model.Bind("right", &State.Right)
				&& model.Bind("bottom", &State.Bottom));
		}

	private:
		UIHudTimersState State;
};

}


std::unique_ptr<UIHudElementClass> UI_Hud_Make_Timers(UIPresenterClass & presenter)
{
	return(std::make_unique<UIHudTimersClass>(presenter));
}
