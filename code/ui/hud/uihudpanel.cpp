/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The build panel of the modern interface (docs/INGAME_UI.md, "HUD framework"). The document draws the frame, the button
// row, the credits and power readouts, the tabs and the scroll buttons. The radar, the power bar and the cameo grid stay the
// game's own drawing on the sidebar surface and are shown through surface elements. The gadgets stay where Hud_Layout puts
// them; a click on one of the document's buttons reaches the game as that gadget's click.

#include "always.h"

#include "ui/hud/uihud.h"

#include "_map.h"
#include "globals.h"
#include "goptions.h"
#include "house.h"
#include "houstype.h"
#include "hud.h"
#include "rgb.h"
#include "sidebar.h"
#include "ui/rml/rmlsurface.h"

// windowsx.h defines macros with the names of these RmlUi Element methods.
#undef GetFirstChild
#undef GetNextSibling

#include <RmlUi/Core/ElementDocument.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <span>


namespace
{

// A box of the document, in CSS lengths of window pixels.
struct UIHudBox
{
	std::string Left;
	std::string Top;
	std::string Width;
	std::string Height;

	bool operator==(UIHudBox const &) const = default;
};


// A button of the top row or a scroll button: Up, Down and Dim are the rectangles of the sheet's normal, pressed and
// disabled frames.
struct UIHudKey
{
	int Id = 0;
	std::string Icon;
	std::string Up;
	std::string Down;
	std::string Dim;
	UIHudBox Box;
	bool On = false;
	bool Disabled = false;

	bool operator==(UIHudKey const &) const = default;
};


struct UIHudTab
{
	UIHudKey Key;
	bool Active = false;
	bool Flash = false;

	bool operator==(UIHudTab const &) const = default;
};


struct UIHudPanelState
{
	UIHudBox Frame;
	std::vector<UIHudBox> Fills;
	std::vector<UIHudBox> Solids;
	std::vector<UIHudBox> Wells;
	std::vector<UIHudKey> Keys;
	std::vector<UIHudTab> Tabs;
	UIHudBox Radar;
	UIHudBox PowerBar;
	UIHudBox Grid;
	UIHudBox Credits;
	UIHudBox CreditsGlyph;
	UIHudBox Power;
	UIHudBox PowerGlyph;
	std::string CreditsText;
	std::string PowerText;
	bool Short = false;
	bool Observer = false;
	std::string Unit;
	std::string Mark;
	std::string MarkOut;
	std::string Radius;
	std::string MarkRadius;
	std::string CreditsFontSize;
	std::string PowerFontSize;
	std::string Border;
	std::string Shade;
	std::string Fill;
	std::string Solid;
	std::string WellFill;
	std::string WellLine;
	std::string Ring;
	std::string Flash;
	std::string Shadow;
};


// The parts of area that none of the holes cover, as rectangles that do not overlap.
std::vector<Rect> Uncovered(Rect const & area, std::span<Rect const> holes)
{
	std::vector<int> cuts = {area.Y, area.Y + area.Height};
	for (Rect const & hole : holes) {
		cuts.push_back(std::clamp(hole.Y, area.Y, area.Y + area.Height));
		cuts.push_back(std::clamp(hole.Y + hole.Height, area.Y, area.Y + area.Height));
	}
	std::sort(cuts.begin(), cuts.end());
	cuts.erase(std::unique(cuts.begin(), cuts.end()), cuts.end());

	std::vector<Rect> parts;
	for (size_t band = 0; band + 1 < cuts.size(); band++) {
		int const top = cuts[band];
		int const bottom = cuts[band + 1];
		std::vector<std::pair<int, int>> covered;
		for (Rect const & hole : holes) {
			if (hole.Y <= top && hole.Y + hole.Height >= bottom) {
				covered.push_back({hole.X, hole.X + hole.Width});
			}
		}
		std::sort(covered.begin(), covered.end());
		int x = area.X;
		for (auto const & [left, right] : covered) {
			if (left > x) {
				parts.push_back(Rect(x, top, std::min(left, area.X + area.Width) - x, bottom - top));
			}
			x = std::max(x, right);
		}
		if (x < area.X + area.Width) {
			parts.push_back(Rect(x, top, area.X + area.Width - x, bottom - top));
		}
	}
	return(parts);
}


std::string Css_Colour(RGBClass const & colour, int alpha)
{
	char text[48];
	std::snprintf(text, sizeof(text), "rgba(%d,%d,%d,%d)", colour.Get_Red(), colour.Get_Green(), colour.Get_Blue(), std::clamp(alpha, 0, 255));
	return(text);
}


// What the document's places and colours follow: the panel where the screen shows it and where it is laid out, the frame, the
// tab shown, the side's colour and the sidebar opacity.
struct UIHudPanelPlace
{
	Rect Shown;
	Rect Laid;
	UIHudFrameType Frame;
	int Tab = -1;
	int Side = 0;
	int Opacity = -1;

	bool operator==(UIHudPanelPlace const & other) const
	{
		return(Same(Shown, other.Shown) && Same(Laid, other.Laid) && Frame == other.Frame && Tab == other.Tab && Side == other.Side
			&& Opacity == other.Opacity);
	}

	static bool Same(Rect const & one, Rect const & two)
	{
		return(one.X == two.X && one.Y == two.Y && one.Width == two.Width && one.Height == two.Height);
	}
};


// A picture of a part of the sidebar surface, sent to its surface element when the part changes.
struct UIHudPicture
{
	char const * Id;
	bool Translucent;
	UIRmlSurfaceElementClass * Element = nullptr;
	std::vector<unsigned short> Last;
};


class UIHudPanelClass : public UIHudElementClass
{
	public:
		explicit UIHudPanelClass(UIPresenterClass & presenter) :
			UIHudElementClass(presenter, HUD_BUILD_PANEL, "hudpanel.rml", "hudpanel")
		{
		}

		virtual bool Update(UIHudFrameType const & frame, HudLayoutClass & layout) override
		{
			HudLayout const panel = Hud_Layout();
			UIHudPanelPlace const place = {layout.Box(HUD_BUILD_PANEL), panel.Panel, frame, Map.ActiveTab, Hud_Side_Pixel(), Options.SidebarOpacity};
			bool changed = false;
			if (!(place == Placed)) {
				Placed = place;
				changed |= Place(frame, panel);
			}
			changed |= Refresh();
			return(changed);
		}

		// The radar, the power bar and the cameo grid as the sidebar surface holds them after the frame's drawing.
		virtual bool Drawn(void) override
		{
			HudLayout const panel = Hud_Layout();
			Rect const parts[] = {panel.Radar, panel.Power, Grid_Part(panel)};
			bool changed = false;
			for (size_t index = 0; index < std::size(Pictures); index++) {
				UIHudPicture & picture = Pictures[index];
				std::vector<std::uint8_t> rgba;
				if (picture.Element != nullptr && Hud_Panel_Picture(parts[index], picture.Translucent, picture.Last, rgba)) {
					picture.Element->Set_Image(parts[index].Width, parts[index].Height, std::move(rgba));
					changed = true;
				}
			}
			return(changed);
		}

		// A click on a button or a tab reaches the game as the gadget's own click, unless the button is disabled.
		virtual bool Handle(UIIntent const & intent) override
		{
			if (intent.Name != "press") {
				return(false);
			}
			for (SidebarClass::PanelIcon const & icon : SidebarClass::Panel_Icons()) {
				if ((int)icon.Button->ID == intent.Value && !icon.Button->Is_Disabled()) {
					Hud_Press_Button(icon.Button->ID);
					break;
				}
			}
			return(true);
		}

	protected:
		virtual void Loaded(void) override
		{
			UIHudElementClass::Loaded();
			for (UIHudPicture & picture : Pictures) {
				picture.Element = Surface(picture.Id);
				if (picture.Element != nullptr) {
					picture.Element->Set_Stretched(true);
				}
			}
			GlyphsSet = false;
			Placed = UIHudPanelPlace();
		}

		virtual bool Bind(Rml::DataModelConstructor & model) override
		{
			Rml::StructHandle<UIHudBox> box = model.RegisterStruct<UIHudBox>();
			if (!box) {
				return(false);
			}
			box.RegisterMember("left", &UIHudBox::Left);
			box.RegisterMember("top", &UIHudBox::Top);
			box.RegisterMember("width", &UIHudBox::Width);
			box.RegisterMember("height", &UIHudBox::Height);

			Rml::StructHandle<UIHudKey> key = model.RegisterStruct<UIHudKey>();
			if (!key) {
				return(false);
			}
			key.RegisterMember("id", &UIHudKey::Id);
			key.RegisterMember("icon", &UIHudKey::Icon);
			key.RegisterMember("up", &UIHudKey::Up);
			key.RegisterMember("down", &UIHudKey::Down);
			key.RegisterMember("dim", &UIHudKey::Dim);
			key.RegisterMember("box", &UIHudKey::Box);
			key.RegisterMember("on", &UIHudKey::On);
			key.RegisterMember("disabled", &UIHudKey::Disabled);

			Rml::StructHandle<UIHudTab> tab = model.RegisterStruct<UIHudTab>();
			if (!tab) {
				return(false);
			}
			tab.RegisterMember("key", &UIHudTab::Key);
			tab.RegisterMember("active", &UIHudTab::Active);
			tab.RegisterMember("flash", &UIHudTab::Flash);

			return(model.RegisterArray<std::vector<UIHudBox>>()
				&& model.RegisterArray<std::vector<UIHudKey>>()
				&& model.RegisterArray<std::vector<UIHudTab>>()
				&& model.Bind("frame", &State.Frame)
				&& model.Bind("fills", &State.Fills)
				&& model.Bind("solids", &State.Solids)
				&& model.Bind("wells", &State.Wells)
				&& model.Bind("keys", &State.Keys)
				&& model.Bind("tabs", &State.Tabs)
				&& model.Bind("radar", &State.Radar)
				&& model.Bind("powerbar", &State.PowerBar)
				&& model.Bind("grid", &State.Grid)
				&& model.Bind("credits", &State.Credits)
				&& model.Bind("credits_glyph", &State.CreditsGlyph)
				&& model.Bind("power", &State.Power)
				&& model.Bind("power_glyph", &State.PowerGlyph)
				&& model.Bind("credits_text", &State.CreditsText)
				&& model.Bind("power_text", &State.PowerText)
				&& model.Bind("short", &State.Short)
				&& model.Bind("observer", &State.Observer)
				&& model.Bind("unit", &State.Unit)
				&& model.Bind("mark", &State.Mark)
				&& model.Bind("mark_out", &State.MarkOut)
				&& model.Bind("radius", &State.Radius)
				&& model.Bind("mark_radius", &State.MarkRadius)
				&& model.Bind("credits_font_size", &State.CreditsFontSize)
				&& model.Bind("power_font_size", &State.PowerFontSize)
				&& model.Bind("shadow", &State.Shadow)
				&& model.Bind("border", &State.Border)
				&& model.Bind("shade", &State.Shade)
				&& model.Bind("fill", &State.Fill)
				&& model.Bind("solid", &State.Solid)
				&& model.Bind("well_fill", &State.WellFill)
				&& model.Bind("well_line", &State.WellLine)
				&& model.Bind("ring", &State.Ring)
				&& model.Bind("flash", &State.Flash));
		}

	private:
		// Places every part of the document and gives it its colours. Called when the panel moves, changes size or shows
		// another tab, or the side or the opacity changes.
		bool Place(UIHudFrameType const & frame, HudLayout const & panel)
		{
			Rect const & shown = Placed.Shown;
			float const across = shown.Width / (float)std::max(1, panel.Panel.Width);
			float const down = shown.Height / (float)std::max(1, panel.Panel.Height);

			// A rectangle of the laid-out panel, in its own coordinates, where the document draws it.
			auto box = [&](Rect const & part) {
				auto edge = [&](int at, int start, float step) {
					return((int)std::lround((start + at * step) * frame.Scale));
				};
				int const left = edge(part.X, shown.X, across);
				int const top = edge(part.Y, shown.Y, down);
				UIHudBox result;
				result.Left = std::to_string(left) + "px";
				result.Top = std::to_string(top) + "px";
				result.Width = std::to_string(edge(part.X + part.Width, shown.X, across) - left) + "px";
				result.Height = std::to_string(edge(part.Y + part.Height, shown.Y, down) - top) + "px";
				return(result);
			};
			auto key = [&](ShapeButtonClass const & button, char const * code) {
				UIHudKey entry;
				entry.Id = (int)button.ID;
				entry.Icon = Hud_Icon_File(code, "png");
				char sheet[64];
				for (int frame_index = 0; frame_index < 3; frame_index++) {
					std::snprintf(sheet, sizeof(sheet), "%d 0 %d %d", frame_index * button.Width, button.Width, button.Height);
					(frame_index == 0 ? entry.Up : frame_index == 1 ? entry.Down : entry.Dim) = sheet;
				}
				entry.Box = box(Rect(button.X - panel.Panel.X, button.Y - panel.Panel.Y, button.Width, button.Height));
				return(entry);
			};

			std::vector<UIHudKey> keys;
			std::vector<UIHudTab> tabs;
			KeyButtons.clear();
			for (SidebarClass::PanelIcon const & icon : SidebarClass::Panel_Icons()) {
				if (Tab_Index(*icon.Button) >= 0) {
					UIHudTab entry;
					entry.Key = key(*icon.Button, icon.Code.c_str());
					tabs.push_back(entry);
				} else if (Shows(*icon.Button)) {
					keys.push_back(key(*icon.Button, icon.Code.c_str()));
					KeyButtons.push_back(icon.Button);
				}
			}

			Rect const grid = Grid_Part(panel);
			Rect const holes[] = {panel.Buttons, panel.Options, panel.Radar, panel.Credits, panel.PowerReadout, panel.Power, grid};
			std::vector<UIHudBox> fills;
			for (Rect const & part : Uncovered(Rect(2, 2, panel.Panel.Width - 4, panel.Panel.Height - 4), holes)) {
				fills.push_back(box(part));
			}

			float const unit = across * frame.Scale;
			RGBClass border;
			RGBClass shade;
			Hud_Frame_Colors(border, shade);
			int const alpha = std::clamp(Options.SidebarOpacity, 0, 100) * 255 / 100;

			bool changed = Assign(State.Frame, box(Rect(0, 0, panel.Panel.Width, panel.Panel.Height)), "frame");
			changed |= Assign(State.Fills, fills, "fills");
			changed |= Assign(State.Solids, std::vector<UIHudBox>{box(panel.Buttons), box(panel.Options)}, "solids");
			changed |= Assign(State.Wells, std::vector<UIHudBox>{box(panel.Credits), box(panel.PowerReadout)}, "wells");
			changed |= Assign(State.Keys, keys, "keys");
			changed |= Assign(State.Tabs, tabs, "tabs");
			changed |= Assign(State.Radar, box(panel.Radar), "radar");
			changed |= Assign(State.PowerBar, box(panel.Power), "powerbar");
			changed |= Assign(State.Grid, box(grid), "grid");
			changed |= Assign(State.Credits, box(panel.Credits), "credits");
			changed |= Assign(State.CreditsGlyph, box(Glyph_Part(panel.Credits)), "credits_glyph");
			changed |= Assign(State.Power, box(panel.PowerReadout), "power");
			changed |= Assign(State.PowerGlyph, box(Glyph_Part(panel.PowerReadout)), "power_glyph");
			changed |= Assign(State.Unit, UI_Hud_Pixels(1.0f, unit), "unit");
			changed |= Assign(State.Mark, UI_Hud_Pixels(2.0f, unit), "mark");
			changed |= Assign(State.MarkOut, "-" + UI_Hud_Pixels(2.0f, unit), "mark_out");
			changed |= Assign(State.Radius, UI_Hud_Pixels((float)HUD_ICON_RADIUS, unit), "radius");
			changed |= Assign(State.MarkRadius, UI_Hud_Pixels((float)HUD_ICON_RADIUS + 2.0f, unit), "mark_radius");
			changed |= Assign(State.CreditsFontSize, UI_Hud_Pixels((float)UI_Hud_Text_Height(TextPrintType(TPF_METAL12)), unit), "credits_font_size");
			changed |= Assign(State.PowerFontSize, UI_Hud_Pixels((float)UI_Hud_Text_Height(TextPrintType(TPF_8POINT)), unit), "power_font_size");
			changed |= Assign(State.Shadow, "shadow(" + UI_Hud_Pixels(1.0f, unit) + " " + UI_Hud_Pixels(1.0f, unit) + " #000000)", "shadow");
			changed |= Assign(State.Border, Css_Colour(border, 255), "border");
			changed |= Assign(State.Shade, Css_Colour(shade, 255), "shade");
			changed |= Assign(State.Fill, Css_Colour(Hud_Fill_Color(), alpha), "fill");
			changed |= Assign(State.Solid, Css_Colour(Hud_Fill_Color(), 255), "solid");
			changed |= Assign(State.WellFill, Css_Colour(Hud_Well_Color(), alpha), "well_fill");
			changed |= Assign(State.WellLine, Css_Colour(Hud_Well_Line_Color(), 255), "well_line");
			changed |= Assign(State.Ring, Css_Colour(Hud_Active_Color(), 255), "ring");
			changed |= Assign(State.Flash, Css_Colour(Hud_Flash_Color(), 255), "flash");

			// The pictures are sent again, at the opacity that may have changed.
			for (UIHudPicture & picture : Pictures) {
				picture.Last.clear();
			}
			return(changed);
		}

		// Brings the buttons' and the tabs' states and the readouts up to date.
		bool Refresh(void)
		{
			bool keys = false;
			for (size_t index = 0; index < KeyButtons.size() && index < State.Keys.size(); index++) {
				ShapeButtonClass const & button = *KeyButtons[index];
				UIHudKey & key = State.Keys[index];
				bool const on = button.ReflectButtonState && button.IsOn;
				bool const disabled = button.Is_Disabled();
				keys = keys || key.On != on || key.Disabled != disabled;
				key.On = on;
				key.Disabled = disabled;
			}
			bool tabs = false;
			for (size_t index = 0; index < State.Tabs.size(); index++) {
				UIHudTab & tab = State.Tabs[index];
				bool const empty = Map.Column[index].BuildableCount == 0;
				bool const active = (int)index == Map.ActiveTab;
				bool const flash = (SidebarClass::Tab_Flash_Mask() & (1u << index)) != 0;
				tabs = tabs || tab.Key.Disabled != empty || tab.Active != active || tab.Flash != flash;
				tab.Key.Disabled = empty;
				tab.Active = active;
				tab.Flash = flash;
			}
			if (keys) {
				Dirty({"keys"});
			}
			if (tabs) {
				Dirty({"tabs"});
			}

			bool const observer = PlayerPtr != NULL && PlayerPtr->IsObserver;
			int const drain = PlayerPtr != NULL ? PlayerPtr->Power_Drain() : 0;
			int const output = PlayerPtr != NULL ? PlayerPtr->Power_Output() : 0;
			bool const short_of_power = drain > output;
			char power[32];
			std::snprintf(power, sizeof(power), "%d / %d", drain, output);

			bool changed = keys || tabs;
			changed |= Assign(State.CreditsText, observer ? Observer_Time(Map.Credits.Current) : std::to_string(Map.Credits.Current), "credits_text");
			changed |= Assign(State.PowerText, std::string(power), "power_text");
			changed |= Assign(State.Short, short_of_power, "short");
			changed |= Assign(State.Observer, observer, "observer");
			if (short_of_power != GlyphShort || !GlyphsSet) {
				GlyphShort = short_of_power;
				changed |= Show_Glyphs();
			}
			return(changed);
		}

		static int Tab_Index(ShapeButtonClass const & button)
		{
			for (int index = 0; index < SidebarClass::COLUMNS; index++) {
				if (&button == &SidebarClass::TabButton[index]) {
					return(index);
				}
			}
			return(-1);
		}

		// The top row's buttons and the shown strip's scroll buttons that the panel shows now.
		static bool Shows(ShapeButtonClass const & button)
		{
			if (&button == &SidebarClass::OptionsButton) {
				return(true);
			}
			if (&button == &SidebarClass::StripClass::UpButton[Map.ActiveTab] || &button == &SidebarClass::StripClass::DownButton[Map.ActiveTab]) {
				return(true);
			}
			std::vector<ShapeButtonClass *> const modes = SidebarClass::Panel_Mode_Buttons();
			return(std::find(modes.begin(), modes.end(), &button) != modes.end());
		}

		// The cameo grid with the wells round its cameos, which reach one pixel left of and above the grid.
		static Rect Grid_Part(HudLayout const & panel)
		{
			return(Rect(panel.Grid.X - 1, panel.Grid.Y - 1, panel.Grid.Width + 1, panel.Grid.Height + 1));
		}

		// Where Draw_Hud_Glyph puts a readout's symbol in its well.
		static Rect Glyph_Part(Rect const & well)
		{
			return(Rect(well.X + 5, well.Y + (well.Height - HUD_GLYPH_HEIGHT) / 2, HUD_GLYPH_WIDTH + 1, HUD_GLYPH_HEIGHT + 1));
		}

		static std::string Observer_Time(int seconds)
		{
			char text[32];
			if (seconds >= 3600) {
				std::snprintf(text, sizeof(text), "%d:%02d:%02d", seconds / 3600, (seconds / 60) % 60, seconds % 60);
			} else {
				std::snprintf(text, sizeof(text), "%d:%02d", (seconds / 60) % 60, seconds % 60);
			}
			return(text);
		}

		UIRmlSurfaceElementClass * Surface(char const * id)
		{
			return(rmlui_dynamic_cast<UIRmlSurfaceElementClass *>(Document()->GetElementById(id)));
		}

		// The readout symbols, the power one with its bar broken while the base is short of power.
		bool Show_Glyphs(void)
		{
			UIRmlSurfaceElementClass * credits = Surface("credits-glyph");
			UIRmlSurfaceElementClass * power = Surface("power-glyph");
			if (credits == nullptr || power == nullptr) {
				return(false);
			}
			credits->Set_Stretched(true);
			power->Set_Stretched(true);
			HudGlyphType const bolt = GlyphShort ? HUD_GLYPH_POWER_SHORT : HUD_GLYPH_POWER;
			credits->Set_Image(HUD_GLYPH_WIDTH + 1, HUD_GLYPH_HEIGHT + 1, Hud_Glyph_Picture(HUD_GLYPH_CREDITS, Hud_Glyph_Color(HUD_GLYPH_CREDITS)));
			power->Set_Image(HUD_GLYPH_WIDTH + 1, HUD_GLYPH_HEIGHT + 1, Hud_Glyph_Picture(bolt, Hud_Glyph_Color(bolt)));
			GlyphsSet = true;
			return(true);
		}

		UIHudPanelState State;
		UIHudPanelPlace Placed;
		std::vector<ShapeButtonClass const *> KeyButtons;	// The gadget of each entry of State.Keys.
		UIHudPicture Pictures[3] = {{"radar", false}, {"powerbar", true}, {"grid", true}};
		bool GlyphShort = false;
		bool GlyphsSet = false;
};

}


bool UI_Hud_Panel_Wanted(void)
{
	return(Map.IsSidebarActive && ScenarioActive);
}


std::unique_ptr<UIHudElementClass> UI_Hud_Make_Panel(UIPresenterClass & presenter)
{
	return(std::make_unique<UIHudPanelClass>(presenter));
}
