/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The build panel of the modern interface (docs/INGAME_UI.md, "HUD framework"). The document draws the frame, the wells,
// the button row, the credits and power readouts, the tabs and the scroll buttons. The radar, the power bar's pips and the
// cameos stay the game's own drawing on the sidebar surface and are shown through surface elements. The gadgets stay where Hud_Layout puts
// them; a click on one of the document's buttons reaches the game as that gadget's click. With HudSeparateParts, a part the
// player moved is drawn at its own place with a frame of its own (HudLayoutClass::Panel_Frames).

#include "always.h"

#include "ui/hud/uihud.h"

#include "_map.h"
#include "autotest.h"
#include "dbgprint.h"
#include "factory.h"
#include "globals.h"
#include "goptions.h"
#include "house.h"
#include "hudart.h"
#include "houstype.h"
#include "hud.h"
#include "monotonic.h"
#include "radar.h"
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

// A box of the document, in CSS lengths of window pixels, with the look of the part it belongs to: its stacking order, its
// opacity, whether it is hidden, and the length of one frame pixel at its scale.
struct UIHudBox
{
	std::string Left;
	std::string Top;
	std::string Width;
	std::string Height;
	std::string Z = "auto";
	std::string Opacity = "1";
	bool Hidden = false;
	std::string Unit;
	int PixelHeight = 0;	// The height in window pixels, for a picture asked for at that size.

	bool operator==(UIHudBox const &) const = default;
};


// A slot of the cameo grid: its well, and whether the shown strip has no cameo for it.
struct UIHudCell
{
	UIHudBox Box;
	bool Empty = false;

	bool operator==(UIHudCell const &) const = default;
};


// A button of the top row or a scroll button: Up, Down and Dim are the rectangles of the sheet's normal, pressed and
// disabled frames.
struct UIHudKey
{
	int Id = 0;
	std::string Code;		// The code of the icon's sheet, such as "SL" for sell, which names the element "key-SL".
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
	std::vector<UIHudBox> Frames;
	std::vector<UIHudBox> Wells;
	std::vector<UIHudCell> Cells;
	UIHudBox Header;
	UIHudBox Rail;
	UIHudBox Bezel;
	UIHudBox PowerWell;
	std::vector<UIHudKey> Keys;
	std::vector<UIHudTab> Tabs;
	UIHudBox Art;
	UIHudBox Radar;
	UIHudBox PowerBar;
	UIHudBox Grid;
	UIHudBox Credits;
	UIHudBox CreditsGlyph;
	UIHudBox Power;
	UIHudBox PowerGlyph;
	UIHudBox CreditsUp;
	UIHudBox CreditsDown;
	std::string CreditsText;
	std::string PowerText;
	bool Short = false;
	bool Observer = false;
	bool NoFunds = false;
	bool Steady = false;
	bool PowerPulse = false;
	bool CreditsPulse = false;
	bool PowerFlash = false;
	int Trend = 0;
	std::string PowerAlpha = "1";
	std::string CreditsAlpha = "1";
	std::string PowerMark;
	std::string CreditsMark;
	std::string RadarLabel;
	std::string CreditsIcon;
	std::string PowerIcon;
	std::string PowerShortIcon;
	std::string RisingIcon;
	std::string FallingIcon;
	bool ArtOn = false;
	std::string FontSize;
	std::string Border;
	std::string Shade;
	std::string Fill;
	std::string WellFill;
	std::string WellLine;
	std::string Ring;
	std::string Flash;
	std::string Shadow;
};


std::string Css_Colour(RGBClass const & colour, int alpha)
{
	char text[48];
	std::snprintf(text, sizeof(text), "rgba(%d,%d,%d,%d)", colour.Get_Red(), colour.Get_Green(), colour.Get_Blue(), std::clamp(alpha, 0, 255));
	return(text);
}


// How the screen shows one part of the panel: where the panel holds it and where it is shown, both in frame pixels, and its
// own opacity and visibility.
struct UIHudPartLook
{
	bool Moved = false;
	Rect Docked;
	Rect Shown;
	int Opacity = 100;
	bool Visible = true;

	bool operator==(UIHudPartLook const & other) const
	{
		return(Moved == other.Moved && Same(Docked, other.Docked) && Same(Shown, other.Shown) && Opacity == other.Opacity && Visible == other.Visible);
	}

	static bool Same(Rect const & one, Rect const & two)
	{
		return(one.X == two.X && one.Y == two.Y && one.Width == two.Width && one.Height == two.Height);
	}
};


// What the document's places and colours follow: the panel where the screen shows it and where it is laid out, its parts, the
// frame, the tab shown, the side's colour and the sidebar opacity.
struct UIHudPanelPlace
{
	Rect Shown;
	Rect Laid;
	UIHudPartLook Parts[HUD_PANEL_PARTS];
	UIHudFrameType Frame;
	int Tab = -1;
	int Side = 0;
	int Opacity = -1;
	bool Art = false;
	int Filled = 0;		// The cameo slots the shown tab fills, which the art keeps opaque.
	Rect Radar;		// The radar's box, which follows the map's shape and sets where the art puts its frame.

	bool operator==(UIHudPanelPlace const & other) const
	{
		return(Same(Shown, other.Shown) && Same(Laid, other.Laid) && std::equal(std::begin(Parts), std::end(Parts), std::begin(other.Parts))
			&& Frame == other.Frame && Tab == other.Tab && Side == other.Side && Opacity == other.Opacity && Art == other.Art && Filled == other.Filled && Same(Radar, other.Radar));
	}

	static bool Same(Rect const & one, Rect const & two)
	{
		return(one.X == two.X && one.Y == two.Y && one.Width == two.Width && one.Height == two.Height);
	}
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
			UIHudPanelPlace place = {layout.Box(HUD_BUILD_PANEL), panel.Panel, {}, frame, Map.ActiveTab, Hud_Side_Pixel(), Sidebar_Opacity_In_Force()};
			unsigned const moved = layout.Moved_Parts();
			std::span<HudElementId const> const parts = Hud_Panel_Parts();
			for (size_t index = 0; index < parts.size(); index++) {
				HudElementSettings const settings = layout.Applied_Settings(parts[index]);
				place.Parts[index] = {(moved & (1u << index)) != 0, layout.Docked(parts[index]), layout.Box(parts[index]), settings.Opacity, settings.Visible};
			}
			place.Art = Hud_Classic_Panel_Art() && moved == 0;
			place.Radar = panel.Radar;
			SidebarClass::StripClass const & strip = Map.Column[Map.ActiveTab];
			place.Filled = std::max(0, strip.BuildableCount - strip.TopIndex);
			bool changed = false;
			if (!(place == Placed)) {
				Placed = place;
				HudLayoutInput input = layout.Layout_Input();
				input.PlayerSettings = false;
				HudLayoutClass natural(input);
				changed |= Place(frame, panel, natural.Panel_Frames(moved), natural.Docked(HUD_BUILD_PANEL).Top_Left());
			}
			changed |= Refresh();
			return(changed);
		}

		// The radar, the power bar and the cameo grid as the sidebar surface holds them after the frame's drawing.
		virtual bool Drawn(void) override
		{
			HudLayout const panel = Hud_Layout();
			Rect const parts[] = {panel.Radar, panel.Power, Grid_Part(panel)};
			if (!std::equal(std::begin(parts), std::end(parts), std::begin(PartsShown))) {
				std::copy(std::begin(parts), std::end(parts), std::begin(PartsShown));
				Watch.Forget();
			}
			bool due = false;
			for (UIHudPictureClass & picture : Pictures) {
				due |= picture.Due();
			}
			if (Watch.Unchanged() && !due) {
				return(false);
			}
			bool changed = false;
			for (size_t index = 0; index < std::size(Pictures); index++) {
				changed |= Pictures[index].Show(parts[index]);
			}
			Watch.Record();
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
			for (UIHudPictureClass & picture : Pictures) {
				picture.Attach(Surface_Element(picture.Id));
			}
			Watch.Forget();
			CuesKnown = false;
			Placed = UIHudPanelPlace();
			ArtSet = HudArtSet();
			Hud_Art_Set_Shown(false);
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
			box.RegisterMember("z", &UIHudBox::Z);
			box.RegisterMember("opacity", &UIHudBox::Opacity);
			box.RegisterMember("hidden", &UIHudBox::Hidden);
			box.RegisterMember("unit", &UIHudBox::Unit);

			Rml::StructHandle<UIHudCell> cell = model.RegisterStruct<UIHudCell>();
			if (!cell) {
				return(false);
			}
			cell.RegisterMember("box", &UIHudCell::Box);
			cell.RegisterMember("empty", &UIHudCell::Empty);

			Rml::StructHandle<UIHudKey> key = model.RegisterStruct<UIHudKey>();
			if (!key) {
				return(false);
			}
			key.RegisterMember("id", &UIHudKey::Id);
			key.RegisterMember("code", &UIHudKey::Code);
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
				&& model.RegisterArray<std::vector<UIHudCell>>()
				&& model.RegisterArray<std::vector<UIHudKey>>()
				&& model.RegisterArray<std::vector<UIHudTab>>()
				&& model.Bind("frames", &State.Frames)
				&& model.Bind("wells", &State.Wells)
				&& model.Bind("cells", &State.Cells)
				&& model.Bind("header", &State.Header)
				&& model.Bind("rail", &State.Rail)
				&& model.Bind("bezel", &State.Bezel)
				&& model.Bind("power_well", &State.PowerWell)
				&& model.Bind("art_on", &State.ArtOn)
				&& model.Bind("keys", &State.Keys)
				&& model.Bind("tabs", &State.Tabs)
				&& model.Bind("art", &State.Art)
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
				&& model.Bind("credits_up", &State.CreditsUp)
				&& model.Bind("credits_down", &State.CreditsDown)
				&& model.Bind("nofunds", &State.NoFunds)
				&& model.Bind("steady", &State.Steady)
				&& model.Bind("power_pulse", &State.PowerPulse)
				&& model.Bind("credits_pulse", &State.CreditsPulse)
				&& model.Bind("power_flash", &State.PowerFlash)
				&& model.Bind("trend", &State.Trend)
				&& model.Bind("power_alpha", &State.PowerAlpha)
				&& model.Bind("credits_alpha", &State.CreditsAlpha)
				&& model.Bind("power_mark", &State.PowerMark)
				&& model.Bind("credits_mark", &State.CreditsMark)
				&& model.Bind("radar_label", &State.RadarLabel)
				&& model.Bind("credits_icon", &State.CreditsIcon)
				&& model.Bind("power_icon", &State.PowerIcon)
				&& model.Bind("power_short_icon", &State.PowerShortIcon)
				&& model.Bind("rising_icon", &State.RisingIcon)
				&& model.Bind("falling_icon", &State.FallingIcon)
				&& model.Bind("font_size", &State.FontSize)
				&& model.Bind("shadow", &State.Shadow)
				&& model.Bind("border", &State.Border)
				&& model.Bind("shade", &State.Shade)
				&& model.Bind("fill", &State.Fill)
				&& model.Bind("well_fill", &State.WellFill)
				&& model.Bind("well_line", &State.WellLine)
				&& model.Bind("ring", &State.Ring)
				&& model.Bind("flash", &State.Flash));
		}

	private:
		// The part of the panel whose rectangle holds the centre of a rectangle of the laid-out panel, or -1 for none.
		static int Part_Of(HudLayout const & panel, Rect const & rect)
		{
			Point2D const centre(rect.X + rect.Width / 2, rect.Y + rect.Height / 2);
			for (int index = 0; index < HUD_PANEL_PARTS; index++) {
				if (panel.Parts[index].Is_Point_Within(centre)) {
					return(index);
				}
			}
			return(-1);
		}

		// Places every part of the document and gives it its colours. Called when the panel or one of its parts moves, changes
		// size or look, or the panel shows another tab, or the side or the opacity changes. The frames are those of the panel
		// laid out at its natural place, whose top left corner is origin, as Panel_Frames gives them.
		bool Place(UIHudFrameType const & frame, HudLayout const & panel, std::vector<HudPanelFrame> const & frames, Point2D const & origin)
		{
			Rect const & shown = Placed.Shown;
			float const across = shown.Width / (float)std::max(1, panel.Panel.Width);
			float const down = shown.Height / (float)std::max(1, panel.Panel.Height);
			// The length of one frame pixel in window pixels, for the panel or for a part (an index of Hud_Panel_Parts, or -1 for
			// the panel itself) at the part's own scale.
			auto unit_of = [&](int part) {
				float const unit = across * frame.Scale;
				return((part >= 0 && Placed.Parts[part].Moved) ? unit * Placed.Parts[part].Shown.Width / (float)std::max(1, Placed.Parts[part].Docked.Width) : unit);
			};

			// A rectangle of the laid-out panel, in its own coordinates, where the document draws it: shown with the panel, then
			// with the part when the part is moved.
			auto box_in = [&](Rect const & rect, int part) {
				UIHudPartLook const * look = (part >= 0 && Placed.Parts[part].Moved) ? &Placed.Parts[part] : nullptr;
				auto edge = [&](int at, int start, float step, bool vertical) {
					float position = start + at * step;
					if (look != nullptr) {
						int const from = vertical ? look->Docked.Y : look->Docked.X;
						int const to = vertical ? look->Shown.Y : look->Shown.X;
						float const ratio = vertical ? look->Shown.Height / (float)std::max(1, look->Docked.Height) : look->Shown.Width / (float)std::max(1, look->Docked.Width);
						position = to + (position - from) * ratio;
					}
					return((int)std::lround(position * frame.Scale));
				};
				int const left = edge(rect.X, shown.X, across, false);
				int const top = edge(rect.Y, shown.Y, down, true);
				UIHudBox result;
				result.Left = std::to_string(left) + "px";
				result.Top = std::to_string(top) + "px";
				result.Width = std::to_string(edge(rect.X + rect.Width, shown.X, across, false) - left) + "px";
				result.PixelHeight = edge(rect.Y + rect.Height, shown.Y, down, true) - top;
				result.Height = std::to_string(result.PixelHeight) + "px";
				result.Unit = UI_Hud_Unit(unit_of(part));
				if (look != nullptr) {
					result.Z = std::to_string(part + 1);
				}
				if (part >= 0) {
					UIHudPartLook const & part_look = Placed.Parts[part];
					if (part_look.Opacity != 100) {
						result.Opacity = std::to_string(part_look.Opacity / 100.0f);
					}
					result.Hidden = !part_look.Visible;
				}
				return(result);
			};
			auto box = [&](Rect const & rect) {
				return(box_in(rect, Part_Of(panel, rect)));
			};
			UIHudBox art_box;
			art_box.Hidden = true;
			bool const art = Placed.Art && Show_Art(panel);
			if (art) {
				art_box = box_in(Rect(0, 0, panel.Panel.Width, panel.Panel.Height), -1);
			} else {
				Hud_Art_Set_Shown(false);
			}

			// A button shows its sheet resized to the button's height on the screen, so each of its pixels is a window pixel.
			auto key = [&](ShapeButtonClass const & button, char const * code) {
				UIHudKey entry;
				entry.Id = (int)button.ID;
				entry.Code = code;
				Rect const laid(button.X - panel.Panel.X, button.Y - panel.Panel.Y, button.Width, button.Height);
				int const part = Part_Of(panel, laid);
				entry.Box = box_in(laid, part);
				int const size = std::max(1, entry.Box.PixelHeight);
				entry.Icon = Hud_Icon_File(code, "png", ((art ? "-classic~H" : "~H") + std::to_string(size)).c_str());
				char sheet[64];
				for (int frame_index = 0; frame_index < 3; frame_index++) {
					std::snprintf(sheet, sizeof(sheet), "%d 0 %d %d", frame_index * size, size, size);
					(frame_index == 0 ? entry.Up : frame_index == 1 ? entry.Down : entry.Dim) = sheet;
				}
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

			// The frame of a part moved on its own takes the part's look; a frame round parts left in the panel takes the panel's.
			std::span<HudElementId const> const parts = Hud_Panel_Parts();
			std::vector<UIHudBox> frame_boxes;
			for (HudPanelFrame const & each : frames) {
				int const part = (each.Part == HUD_BUILD_PANEL) ? -1 : int(std::find(parts.begin(), parts.end(), each.Part) - parts.begin());
				frame_boxes.push_back(box_in(each.Band - origin, part));
			}

			std::vector<UIHudCell> cells;
			for (int slot = 0; slot < panel.Rows * HUD_GRID_COLUMNS; slot++) {
				cells.push_back({box(Cell_Part(panel, slot)), false});
			}

			RGBClass border;
			RGBClass shade;
			Hud_Frame_Colors(border, shade);
			int const alpha = std::clamp(Sidebar_Opacity_In_Force(), 0, 100) * 255 / 100;
			float const readout_unit = unit_of(Part_Of(panel, panel.Readouts));

			std::vector<UIHudBox> wells = {box(panel.Credits), box(panel.PowerReadout)};
			if (art && ArtPanel.Frame) {
				frame_boxes.clear();
			}
			if (art && ArtPanel.Wells) {
				wells.clear();
			}

			UIHudBox const credits_glyph = box(Glyph_Part(panel.Credits));
			UIHudBox const power_glyph = box(Glyph_Part(panel.PowerReadout));
			UIHudBox const trend = box(Trend_Part(panel.Credits));
			auto glyph = [](char const * name, UIHudBox const & at) {
				return("hudglyph-" + std::string(name) + "~H" + std::to_string(std::max(1, at.PixelHeight)) + ".png");
			};

			bool changed = Assign(State.Art, art_box, "art");
			changed |= Assign(State.ArtOn, art, "art_on");
			changed |= Assign(State.Frames, frame_boxes, "frames");
			changed |= Assign(State.Wells, wells, "wells");
			changed |= Assign(State.Cells, cells, "cells");
			changed |= Assign(State.Header, box(Hud_Header_Rect(panel)), "header");
			changed |= Assign(State.Rail, box(Grown(panel.Tabs, 1)), "rail");
			changed |= Assign(State.Bezel, box(Grown(panel.Radar, 2)), "bezel");
			changed |= Assign(State.PowerWell, box(panel.Power), "power_well");
			changed |= Assign(State.Keys, keys, "keys");
			changed |= Assign(State.Tabs, tabs, "tabs");
			changed |= Assign(State.Radar, box(panel.Radar), "radar");
			changed |= Assign(State.PowerBar, box(panel.Power), "powerbar");
			changed |= Assign(State.Grid, box(Grid_Part(panel)), "grid");
			changed |= Assign(State.Credits, box(panel.Credits), "credits");
			changed |= Assign(State.CreditsGlyph, credits_glyph, "credits_glyph");
			changed |= Assign(State.Power, box(panel.PowerReadout), "power");
			changed |= Assign(State.PowerGlyph, power_glyph, "power_glyph");
			changed |= Assign(State.CreditsUp, trend, "credits_up");
			changed |= Assign(State.CreditsDown, trend, "credits_down");
			changed |= Assign(State.CreditsIcon, glyph("credits", credits_glyph), "credits_icon");
			changed |= Assign(State.PowerIcon, glyph("power", power_glyph), "power_icon");
			changed |= Assign(State.PowerShortIcon, glyph("power-short", power_glyph), "power_short_icon");
			changed |= Assign(State.RisingIcon, glyph("up", trend), "rising_icon");
			changed |= Assign(State.FallingIcon, glyph("down", trend), "falling_icon");
			MarkUnit = readout_unit;
			changed |= Assign(State.FontSize, UI_Hud_Pixels((float)UI_Hud_Text_Height(TextPrintType(TPF_METAL12)), readout_unit), "font_size");
			changed |= Assign(State.Shadow, "shadow(" + UI_Hud_Pixels(1.0f, readout_unit) + " " + UI_Hud_Pixels(1.0f, readout_unit) + " #000000)", "shadow");
			changed |= Assign(State.Border, Css_Colour(border, 255), "border");
			changed |= Assign(State.Shade, Css_Colour(shade, 255), "shade");
			changed |= Assign(State.Fill, Css_Colour(Hud_Fill_Color(), alpha), "fill");
			changed |= Assign(State.WellFill, Css_Colour(Hud_Well_Color(), std::max(alpha, WELL_MIN_OPACITY * 255 / 100)), "well_fill");
			changed |= Assign(State.WellLine, Css_Colour(Hud_Well_Line_Color(), 255), "well_line");
			changed |= Assign(State.Ring, Css_Colour(Hud_Active_Color(), 255), "ring");
			changed |= Assign(State.Flash, Css_Colour(Hud_Flash_Color(), 255), "flash");

			// The pictures are sent again, at the opacity that may have changed.
			for (UIHudPictureClass & picture : Pictures) {
				picture.Resend();
			}
			Watch.Forget();
			return(changed);
		}

		// Composes the classic art for the panel and gives it to the document's art element. False when no piece of the side's art
		// was found, so that the code-drawn frames stay.
		bool Show_Art(HudLayout const & panel)
		{
			UIRmlSurfaceElementClass * element = Surface_Element("art");
			if (element == nullptr) {
				return(false);
			}
			if (ArtSet.Pieces.empty() || ArtSet.Archive != Hud_Art_Archive()) {
				ArtSet = Hud_Art_Load();
			}
			bool const any = std::any_of(ArtSet.Pieces.begin(), ArtSet.Pieces.end(), [](HudArtLoadedPiece const & piece) {return(piece.Found);});
			if (!any) {
				return(false);
			}
			SidebarClass::StripClass const & strip = Map.Column[Map.ActiveTab];
			ArtPanel = Hud_Art_Panel(ArtSet, panel, std::clamp(Sidebar_Opacity_In_Force(), 0, 100), std::max(0, strip.BuildableCount - strip.TopIndex));
			element->Set_Stretched(true);
			element->Set_Image(ArtPanel.Image.Width, ArtPanel.Image.Height, ArtPanel.Image.Rgba);
			Hud_Art_Set_Shown(true);
			return(true);
		}

		// Brings the buttons' and the tabs' states and the readouts up to date.
		bool Refresh(void)
		{
			bool keys = false;
			for (size_t index = 0; index < KeyButtons.size() && index < State.Keys.size(); index++) {
				ShapeButtonClass const & button = *KeyButtons[index];
				UIHudKey & key = State.Keys[index];
				bool const on = button.ReflectButtonState && button.IsOn;
				bool const disabled = button.Is_Disabled() || Cannot_Scroll(button);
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
			bool cells = false;
			SidebarClass::StripClass const & strip = Map.Column[Map.ActiveTab];
			for (size_t slot = 0; slot < State.Cells.size(); slot++) {
				bool const empty = (int)slot + strip.TopIndex >= strip.BuildableCount;
				cells = cells || State.Cells[slot].Empty != empty;
				State.Cells[slot].Empty = empty;
			}
			if (keys) {
				Dirty({"keys"});
			}
			if (tabs) {
				Dirty({"tabs"});
			}
			if (cells) {
				Dirty({"cells"});
			}

			bool const observer = PlayerPtr != NULL && PlayerPtr->IsObserver;
			int const drain = PlayerPtr != NULL ? PlayerPtr->Power_Drain() : 0;
			int const output = PlayerPtr != NULL ? PlayerPtr->Power_Output() : 0;
			bool const short_of_power = drain > output;
			char power[32];
			std::snprintf(power, sizeof(power), "%d / %d", drain, output);

			bool changed = keys || tabs || cells;
			changed |= Assign(State.CreditsText, observer ? Observer_Time(Map.Credits.Current) : std::to_string(Map.Credits.Current), "credits_text");
			changed |= Assign(State.PowerText, std::string(power), "power_text");
			changed |= Assign(State.Short, short_of_power, "short");
			changed |= Assign(State.Observer, observer, "observer");
			changed |= Refresh_Cues(observer, short_of_power);
			char const * const radar_label = Map.Is_Screen_Radar() ? Map.Screen_Well_Label() : nullptr;
			changed |= Assign(State.RadarLabel, std::string(radar_label != nullptr ? radar_label : ""), "radar_label");
			return(changed);
		}

		// The status cues (docs/INGAME_UI.md, "Status cues"): the power readout pulses while the base is short of power and
		// flashes when it goes short or recovers, the credits pulse while production waits for money, and an arrow shows while
		// the count moves fast. With ReduceMotion each pulse becomes a steady outline and there is no flash.
		bool Refresh_Cues(bool observer, bool short_of_power)
		{
			long long const now = RadarClockClass().Milliseconds();
			bool const steady = Options.ReduceMotion;
			if (CuesKnown && short_of_power != CueShort && !steady) {
				FlashUntil = now + CUE_FLASH_MS;
			}
			CueShort = short_of_power;
			CuesKnown = true;
			bool const flash = !steady && now < FlashUntil;
			bool const no_funds = !observer && Production_Waits_For_Money();

			// The arrow shows once the count is CUE_FAST_GAP away from the money and stays until the count reaches it.
			int trend = 0;
			if (!observer) {
				int const gap = Map.Credits.Credits - Map.Credits.Current;
				if (std::abs(gap) >= CUE_FAST_GAP) {
					trend = gap > 0 ? 1 : -1;
				} else if (gap != 0 && (gap > 0) == (State.Trend > 0)) {
					trend = State.Trend;
				}
			}

			float const pulse = Pulse(now);
			bool const power_pulse = short_of_power && !steady && !flash;
			bool const credits_pulse = no_funds && !steady;
			std::string const strong = UI_Hud_Pixels(2.0f, MarkUnit);
			std::string const thin = UI_Hud_Pixels(1.0f, MarkUnit);

			auto log = [](char const * cue, int before, int after) {
				if (before != after) {
					AUTOTEST_LOG("hudcue %s %d\n", cue, after);
				}
			};
			log("nofunds", State.NoFunds, no_funds);
			log("power-pulse", State.PowerPulse, power_pulse);
			log("credits-pulse", State.CreditsPulse, credits_pulse);
			log("power-flash", State.PowerFlash, flash);
			log("trend", State.Trend, trend);
			log("power-steady", !State.PowerMark.empty() && !State.PowerFlash, steady && short_of_power);
			log("credits-steady", !State.CreditsMark.empty(), steady && no_funds);

			bool changed = Assign(State.NoFunds, no_funds, "nofunds");
			changed |= Assign(State.Steady, steady, "steady");
			changed |= Assign(State.PowerPulse, power_pulse, "power_pulse");
			changed |= Assign(State.CreditsPulse, credits_pulse, "credits_pulse");
			changed |= Assign(State.PowerFlash, flash, "power_flash");
			changed |= Assign(State.Trend, trend, "trend");
			changed |= Assign(State.PowerAlpha, Alpha(State.Power.Opacity, power_pulse ? pulse : 1.0f), "power_alpha");
			changed |= Assign(State.CreditsAlpha, Alpha(State.Credits.Opacity, credits_pulse ? pulse : 1.0f), "credits_alpha");
			changed |= Assign(State.PowerMark, flash ? strong : (steady && short_of_power) ? thin : std::string(), "power_mark");
			changed |= Assign(State.CreditsMark, (steady && no_funds) ? thin : std::string(), "credits_mark");
			return(changed);
		}

		static bool Production_Waits_For_Money(void)
		{
			for (int index = 0; index < Factories.Count(); index++) {
				FactoryClass * factory = Factories[index];
				if (factory != NULL && factory->Get_House() == PlayerPtr && factory->Is_Waiting_For_Money()) {
					return(true);
				}
			}
			return(false);
		}

		// The brightness of a pulse at a time, from 0.45 to 1 and back once a CUE_PULSE_MS, in steps of 0.05 so that the
		// document changes about twenty times a second.
		static float Pulse(long long now)
		{
			double const phase = (now % CUE_PULSE_MS) / (double)CUE_PULSE_MS;
			double const wave = 0.5 + 0.5 * std::cos(phase * 2.0 * 3.14159265358979);
			return((float)(std::lround((0.45 + 0.55 * wave) * 20.0) / 20.0));
		}

		static std::string Alpha(std::string const & opacity, float pulse)
		{
			char text[16];
			std::snprintf(text, sizeof(text), "%.2f", std::strtof(opacity.c_str(), nullptr) * pulse);
			return(text);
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

		// Is the button a scroll button of the shown strip with nothing further to scroll to? It then shows its disabled
		// frame, while its gadget still takes the click and does nothing.
		static bool Cannot_Scroll(ShapeButtonClass const & button)
		{
			SidebarClass::StripClass const & strip = Map.Column[Map.ActiveTab];
			if (&button == &SidebarClass::StripClass::UpButton[Map.ActiveTab]) {
				return(strip.TopIndex <= 0);
			}
			if (&button == &SidebarClass::StripClass::DownButton[Map.ActiveTab]) {
				return(strip.TopIndex + Map.Max_Visible() >= strip.BuildableCount);
			}
			return(false);
		}

		// The cameo grid with the wells round its cameos, which reach one pixel left of and above the grid.
		static Rect Grid_Part(HudLayout const & panel)
		{
			return(Rect(panel.Grid.X - 1, panel.Grid.Y - 1, panel.Grid.Width + 1, panel.Grid.Height + 1));
		}

		// The well of a slot of the cameo grid: the cameo with a line of one pixel round it, as Draw_Build_Area lays it out.
		static Rect Cell_Part(HudLayout const & panel, int slot)
		{
			int const x = panel.Grid.X + (slot % HUD_GRID_COLUMNS) * SidebarClass::StripClass::Column_Step();
			int const y = panel.Grid.Y + (slot / HUD_GRID_COLUMNS) * SidebarClass::StripClass::OBJECT_HEIGHT;
			return(Rect(x - 1, y - 1, SidebarClass::StripClass::OBJECT_WIDTH - 2, SidebarClass::StripClass::OBJECT_HEIGHT));
		}

		static Rect Grown(Rect const & rect, int by)
		{
			return(Rect(rect.X - by, rect.Y - by, rect.Width + by * 2, rect.Height + by * 2));
		}

		// A readout's symbol, a square at the left end of its well, and the arrow at the right end of the credits well while
		// the count moves fast.
		static Rect Glyph_Part(Rect const & well)
		{
			return(Rect(well.X + GLYPH_INSET, well.Y + (well.Height - GLYPH_SIZE) / 2, GLYPH_SIZE, GLYPH_SIZE));
		}

		static Rect Trend_Part(Rect const & well)
		{
			return(Rect(well.X + well.Width - GLYPH_INSET - GLYPH_SIZE, well.Y + (well.Height - GLYPH_SIZE) / 2, GLYPH_SIZE, GLYPH_SIZE));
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

		UIHudPanelState State;
		UIHudPanelPlace Placed;
		HudArtSet ArtSet;
		HudArtPanel ArtPanel;
		std::vector<ShapeButtonClass const *> KeyButtons;	// The gadget of each entry of State.Keys.
		// The radar is drawn at the size of its box on the screen, the power bar and the cameo grid at the panel's own size.
		UIHudPictureClass Pictures[3] = {{"radar", HudPictureType::PANEL, Radar_Screen_Picture}, {"powerbar", HudPictureType::PANEL_CUTOUT}, {"grid", HudPictureType::PANEL_CUTOUT}};
		Rect PartsShown[3];
		UIHudSurfaceWatchClass Watch;

		static constexpr int GLYPH_SIZE = 12;	// The readout symbols' size in frame pixels, as tools/hudicons draws them.
		static constexpr int GLYPH_INSET = 4;
		// The least opacity of a well's fill, in percent, so the readouts keep their contrast over a clear panel.
		static constexpr int WELL_MIN_OPACITY = 70;

		static constexpr long long CUE_FLASH_MS = 450;
		static constexpr long long CUE_PULSE_MS = 1000;
		static constexpr int CUE_FAST_GAP = 50;
		float MarkUnit = 1.0f;			// One frame pixel of the readouts, in window pixels.
		bool CuesKnown = false;
		bool CueShort = false;
		long long FlashUntil = 0;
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
