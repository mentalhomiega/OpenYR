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
	std::string Radius;
	std::string Mark;
	std::string MarkOut;
	std::string MarkRadius;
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
	std::vector<UIHudBox> Fills;
	std::vector<UIHudBox> Solids;
	std::vector<UIHudBox> Wells;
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
	Rect Radar;		// The radar's box, which follows the map's shape and sets where the art puts its frame.

	bool operator==(UIHudPanelPlace const & other) const
	{
		return(Same(Shown, other.Shown) && Same(Laid, other.Laid) && std::equal(std::begin(Parts), std::end(Parts), std::begin(other.Parts))
			&& Frame == other.Frame && Tab == other.Tab && Side == other.Side && Opacity == other.Opacity && Art == other.Art && Same(Radar, other.Radar));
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
			UIHudPanelPlace place = {layout.Box(HUD_BUILD_PANEL), panel.Panel, {}, frame, Map.ActiveTab, Hud_Side_Pixel(), Options.SidebarOpacity};
			unsigned const moved = layout.Moved_Parts();
			std::span<HudElementId const> const parts = Hud_Panel_Parts();
			for (size_t index = 0; index < parts.size(); index++) {
				HudElementSettings const settings = layout.Applied_Settings(parts[index]);
				place.Parts[index] = {(moved & (1u << index)) != 0, layout.Docked(parts[index]), layout.Box(parts[index]), settings.Opacity, settings.Visible};
			}
			place.Art = Hud_Classic_Panel_Art() && moved == 0;
			place.Radar = panel.Radar;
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
			GlyphsSet = false;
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
			key.RegisterMember("radius", &UIHudKey::Radius);
			key.RegisterMember("mark", &UIHudKey::Mark);
			key.RegisterMember("mark_out", &UIHudKey::MarkOut);
			key.RegisterMember("mark_radius", &UIHudKey::MarkRadius);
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
				&& model.Bind("frames", &State.Frames)
				&& model.Bind("fills", &State.Fills)
				&& model.Bind("solids", &State.Solids)
				&& model.Bind("wells", &State.Wells)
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
				result.Height = std::to_string(edge(rect.Y + rect.Height, shown.Y, down, true) - top) + "px";
				result.Unit = UI_Hud_Pixels(1.0f, unit_of(part));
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
			auto key = [&](ShapeButtonClass const & button, char const * code) {
				UIHudKey entry;
				entry.Id = (int)button.ID;
				entry.Icon = Hud_Icon_File(code, "png");
				char sheet[64];
				for (int frame_index = 0; frame_index < 3; frame_index++) {
					std::snprintf(sheet, sizeof(sheet), "%d 0 %d %d", frame_index * button.Width, button.Width, button.Height);
					(frame_index == 0 ? entry.Up : frame_index == 1 ? entry.Down : entry.Dim) = sheet;
				}
				Rect const laid(button.X - panel.Panel.X, button.Y - panel.Panel.Y, button.Width, button.Height);
				int const part = Part_Of(panel, laid);
				float const key_unit = unit_of(part);
				entry.Box = box_in(laid, part);
				entry.Radius = UI_Hud_Pixels((float)HUD_ICON_RADIUS, key_unit);
				entry.Mark = UI_Hud_Pixels(2.0f, key_unit);
				entry.MarkOut = "-" + entry.Mark;
				entry.MarkRadius = UI_Hud_Pixels((float)HUD_ICON_RADIUS + 2.0f, key_unit);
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

			// Each frame is filled except where a part's well, picture or buttons stand. The frame of a part moved on its own
			// takes the part's look; a frame round parts left in the panel takes the panel's.
			Rect const grid = Grid_Part(panel);
			Rect const holes[] = {panel.Buttons, panel.Options, panel.Radar, panel.Credits, panel.PowerReadout, panel.Power, grid};
			std::span<HudElementId const> const parts = Hud_Panel_Parts();
			std::vector<UIHudBox> frame_boxes;
			std::vector<UIHudBox> fills;
			for (HudPanelFrame const & each : frames) {
				int const part = (each.Part == HUD_BUILD_PANEL) ? -1 : int(std::find(parts.begin(), parts.end(), each.Part) - parts.begin());
				Rect const band = each.Band - origin;
				frame_boxes.push_back(box_in(band, part));
				std::vector<Rect> inside;
				for (Rect const & hole : holes) {
					int const hole_part = Part_Of(panel, hole);
					if (hole_part >= 0 && (each.Parts & (1u << hole_part)) != 0) {
						inside.push_back(hole);
					}
				}
				for (Rect const & rest : Uncovered(Rect(band.X + 2, band.Y + 2, band.Width - 4, band.Height - 4), inside)) {
					fills.push_back(box_in(rest, part));
				}
			}

			RGBClass border;
			RGBClass shade;
			Hud_Frame_Colors(border, shade);
			int const alpha = std::clamp(Options.SidebarOpacity, 0, 100) * 255 / 100;
			float const readout_unit = unit_of(Part_Of(panel, panel.Readouts));

			std::vector<UIHudBox> wells = {box(panel.Credits), box(panel.PowerReadout)};
			UIHudBox art_box;
			art_box.Hidden = true;
			if (Placed.Art && Show_Art(panel)) {
				art_box = box_in(Rect(0, 0, panel.Panel.Width, panel.Panel.Height), -1);
				if (ArtPanel.Frame) {
					frame_boxes.clear();
					fills.clear();
				}
				if (ArtPanel.Wells) {
					wells.clear();
				}
			} else {
				Hud_Art_Set_Shown(false);
			}

			bool changed = Assign(State.Art, art_box, "art");
			changed |= Assign(State.Frames, frame_boxes, "frames");
			changed |= Assign(State.Fills, fills, "fills");
			changed |= Assign(State.Solids, std::vector<UIHudBox>{box(panel.Buttons), box(panel.Options)}, "solids");
			changed |= Assign(State.Wells, wells, "wells");
			changed |= Assign(State.Keys, keys, "keys");
			changed |= Assign(State.Tabs, tabs, "tabs");
			changed |= Assign(State.Radar, box(panel.Radar), "radar");
			changed |= Assign(State.PowerBar, box(panel.Power), "powerbar");
			changed |= Assign(State.Grid, box(grid), "grid");
			changed |= Assign(State.Credits, box(panel.Credits), "credits");
			changed |= Assign(State.CreditsGlyph, box(Glyph_Part(panel.Credits)), "credits_glyph");
			changed |= Assign(State.Power, box(panel.PowerReadout), "power");
			changed |= Assign(State.PowerGlyph, box(Glyph_Part(panel.PowerReadout)), "power_glyph");
			changed |= Assign(State.CreditsUp, box(Trend_Part(panel.Credits)), "credits_up");
			changed |= Assign(State.CreditsDown, box(Trend_Part(panel.Credits)), "credits_down");
			MarkUnit = readout_unit;
			changed |= Assign(State.CreditsFontSize, UI_Hud_Pixels((float)UI_Hud_Text_Height(TextPrintType(TPF_METAL12)), readout_unit), "credits_font_size");
			changed |= Assign(State.PowerFontSize, UI_Hud_Pixels((float)UI_Hud_Text_Height(TextPrintType(TPF_8POINT)), readout_unit), "power_font_size");
			changed |= Assign(State.Shadow, "shadow(" + UI_Hud_Pixels(1.0f, readout_unit) + " " + UI_Hud_Pixels(1.0f, readout_unit) + " #000000)", "shadow");
			changed |= Assign(State.Border, Css_Colour(border, 255), "border");
			changed |= Assign(State.Shade, Css_Colour(shade, 255), "shade");
			changed |= Assign(State.Fill, Css_Colour(Hud_Fill_Color(), alpha), "fill");
			changed |= Assign(State.Solid, Css_Colour(Hud_Fill_Color(), 255), "solid");
			changed |= Assign(State.WellFill, Css_Colour(Hud_Well_Color(), alpha), "well_fill");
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
			ArtPanel = Hud_Art_Panel(ArtSet, panel);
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
			long long const now = Monotonic_Milliseconds();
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

		// The cameo grid with the wells round its cameos, which reach one pixel left of and above the grid.
		static Rect Grid_Part(HudLayout const & panel)
		{
			return(Rect(panel.Grid.X - 1, panel.Grid.Y - 1, panel.Grid.Width + 1, panel.Grid.Height + 1));
		}

		// The arrow at the right end of the credits well while the count moves fast.
		static Rect Trend_Part(Rect const & well)
		{
			return(Rect(well.X + well.Width - 5 - HUD_GLYPH_WIDTH - 1, well.Y + (well.Height - HUD_GLYPH_HEIGHT) / 2, HUD_GLYPH_WIDTH + 1, HUD_GLYPH_HEIGHT + 1));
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

		// The readout symbols, the power one with its bar broken while the base is short of power.
		bool Show_Glyphs(void)
		{
			UIRmlSurfaceElementClass * credits = Surface_Element("credits-glyph");
			UIRmlSurfaceElementClass * power = Surface_Element("power-glyph");
			UIRmlSurfaceElementClass * up = Surface_Element("credits-up");
			UIRmlSurfaceElementClass * down = Surface_Element("credits-down");
			if (credits == nullptr || power == nullptr || up == nullptr || down == nullptr) {
				return(false);
			}
			for (UIRmlSurfaceElementClass * arrow : {up, down}) {
				HudGlyphType const glyph = arrow == up ? HUD_GLYPH_RISING : HUD_GLYPH_FALLING;
				arrow->Set_Stretched(true);
				arrow->Set_Image(HUD_GLYPH_WIDTH + 1, HUD_GLYPH_HEIGHT + 1, Hud_Glyph_Picture(glyph, Hud_Glyph_Color(glyph)));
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
		HudArtSet ArtSet;
		HudArtPanel ArtPanel;
		std::vector<ShapeButtonClass const *> KeyButtons;	// The gadget of each entry of State.Keys.
		// The radar is drawn at the size of its box on the screen, the power bar and the cameo grid at the panel's own size.
		UIHudPictureClass Pictures[3] = {{"radar", HudPictureType::PANEL, Radar_Screen_Picture}, {"powerbar", HudPictureType::PANEL_TRANSLUCENT}, {"grid", HudPictureType::PANEL_TRANSLUCENT}};
		Rect PartsShown[3];
		UIHudSurfaceWatchClass Watch;
		bool GlyphShort = false;
		bool GlyphsSet = false;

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
