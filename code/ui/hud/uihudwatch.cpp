/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The spectator interface (docs/INGAME_UI.md, "Spectator view"): the Options button, the page picker, the table of players, the
// match clock, the minimap with its menu, the values of the selection and the card. The radar stays the game's own drawing.

#include "always.h"

#include "ui/hud/uihud.h"

#include "_map.h"
#include "bsurface.h"
#include "cameopcx.h"
#include "conquer.h"
#include "globals.h"
#include "house.h"
#include "radar.h"
#include "replay.h"
#include "sidebar.h"
#include "superbarlayout.h"
#include "suprtype.h"
#include "techtype.h"
#include "ui/rml/rmlsurface.h"
#include "ui/rml/rmltexture.h"
#include "ui/screens/colorpick/uicolorpick.h"
#include "watchhud.h"
#include "watchstats.h"
#include "watchview.h"

#include <RmlUi/Core/Element.h>
#include <RmlUi/Core/ElementDocument.h>
#include <RmlUi/Core/Event.h>

#include <algorithm>
#include <cmath>


namespace
{

// The document reads these as it loads, before the first update fills them, and an empty length or colour is an error in it.
struct WatchBox
{
	std::string Left = "0px";
	std::string Top = "0px";
	std::string Width = "0px";
	std::string Height = "0px";

	bool operator==(WatchBox const &) const = default;
};


struct WatchHeading
{
	std::string Text;
	std::string Width;
	bool Centred = false;
	bool Leading = false;	// The heading of a list of pictures, set at the left of its room.

	bool operator==(WatchHeading const &) const = default;
};


struct WatchIcon
{
	std::string Source;		// Empty for an empty place.
	std::string Count;
	std::string Behind;
	std::string State;
	std::string Bar;		// The width of the bar's fill, or empty for no bar.
	std::string Width;

	bool operator==(WatchIcon const &) const = default;
};


struct WatchRow
{
	std::string Name;
	std::string Flag;
	std::string Color;		// The row's background.
	std::string Swatch;		// The player's colour as the map shows it.
	bool Defeated = false;
	bool Watched = false;
	std::vector<WatchHeading> Cells;
	std::vector<WatchIcon> Icons;
	std::string More;		// "+3" for the kinds that found no room.

	bool operator==(WatchRow const &) const = default;
};


struct WatchEntry
{
	int Value = 0;
	std::string Label;
	std::string Swatch;
	bool Chosen = false;

	bool operator==(WatchEntry const &) const = default;
};


struct WatchValue
{
	std::string Name;
	std::string Swatch;
	std::string Value;

	bool operator==(WatchValue const &) const = default;
};


struct WatchState
{
	std::string Unit = "1px";		// One frame pixel in window pixels, the em of the document.
	std::string Line = "1px";		// The same in whole window pixels, the em of the frames.
	std::string Fill = "transparent";
	std::string Face = "transparent";		// The fill of the buttons and the clock, under text on the bare map.
	std::string Solid = "transparent";		// The fill of the open menus, which stand over other text.
	std::string Border = "transparent";
	std::string Ring = "transparent";
	WatchBox Options;
	WatchBox Pages;
	WatchBox Table;
	WatchBox Clock;
	WatchBox Panel;
	WatchBox Radar;
	WatchBox Views;
	WatchBox Values;
	WatchBox Card;
	WatchBox Out;
	WatchBox Skip;
	std::vector<WatchEntry> SkipList;
	WatchBox Timeline;
	bool TimelineOn = false;
	std::string TimelineSide = "0px";
	std::string TimelineEnd;
	std::string TimelineAt = "0px";		// The marker's place on the track.
	std::string TimelineFar = "0px";	// How far the match has run.
	std::string TimelineGoal;	// Where a skip goes. Empty for none.
	std::string TimelineTip;	// The moment the mouse is over, and what the recording names there.
	std::string TimelineTipLeft = "0px";
	std::vector<WatchEntry> TimelineMarks;
	bool IsOut = false;
	std::string Page;
	std::string View;
	std::string ViewSwatch;
	bool PagesOpen = false;
	bool ViewsOpen = false;
	std::vector<WatchEntry> PageList;
	std::vector<WatchEntry> ViewList;
	bool ViewsScroll = false;
	std::string ViewThumbTop = "0px";
	std::string ViewThumbHeight = "0px";
	bool TableOn = false;
	std::vector<WatchHeading> Headings;
	std::string RowHeight = "0px";
	bool Tall = false;
	std::vector<WatchRow> Rows;
	bool Scrolls = false;
	std::string ThumbTop = "0px";
	std::string ThumbHeight = "0px";
	std::string Time;
	std::string Replay;
	std::string ReplayLeft = "0px";
	bool Selected = false;
	std::vector<WatchValue> Selection;
	WatchCard CardShown;
};


std::string Ems(int frames)
{
	return(std::to_string(frames) + "em");
}

std::string Color_Text(WatchRGB const & color)
{
	return(UI_Color_CSS(RGBClass(color.Red, color.Green, color.Blue)));
}


// The width of a tall picture, and of a full bar under it, in frame pixels.
constexpr int WATCH_TALL_PICTURE_WIDTH = 48;


// Draws the cameo a picture names: a type's, or with WATCH_POWER_SUFFIX a superweapon's.
bool Draw_Named_Cameo(Surface & sheet, std::string const & name)
{
	std::size_t const suffix = std::strlen(WATCH_POWER_SUFFIX);
	if (name.size() > suffix && name.compare(name.size() - suffix, suffix, WATCH_POWER_SUFFIX) == 0) {
		SuperWeaponType const id = SuperWeaponTypeClass::From_Name(name.substr(0, name.size() - suffix).c_str());
		return(id != SUPER_NONE && Draw_Super_Type_Cameo(sheet, *SuperWeaponTypes[id], Point2D(0, 0)));
	}
	TechnoTypeClass const * const type = TechnoTypeClass::From_Name(name.c_str());
	return(type != NULL && Draw_Type_Cameo(sheet, *type, Point2D(0, 0)));
}


// Makes the picture of a cameo for an <img> of a document.
bool Make_Cameo(std::string const & name, std::vector<unsigned char> & rgba, int & width, int & height)
{
	BSurface sheet(SUPERBAR_CAMEO_WIDTH, SUPERBAR_CAMEO_HEIGHT, 2);
	sheet.Fill_Rect(sheet.Get_Rect(), 0);
	if (!Draw_Named_Cameo(sheet, name)) {
		return(false);
	}
	std::vector<unsigned short> last;
	HudPictureRows rows;
	if (!Hud_Surface_Picture(&sheet, sheet.Get_Rect(), HudPictureType::CLASSIC, last, rgba, rows)) {
		return(false);
	}
	width = SUPERBAR_CAMEO_WIDTH;
	height = SUPERBAR_CAMEO_HEIGHT;
	return(true);
}


class UIHudWatchClass : public UIHudElementClass
{
	public:
		explicit UIHudWatchClass(UIPresenterClass & presenter) :
			UIHudElementClass(presenter, HUD_WATCH_PANEL, "hudwatch.rml", "hudwatch")
		{
			UI_Set_Image_Maker(WATCH_CAMEO_SUFFIX, Make_Cameo);
		}

		virtual bool Update(UIHudFrameType const & frame, HudLayoutClass & layout) override
		{
			float const scale = frame.Scale * layout.Applied_Settings(HUD_WATCH_PANEL).Scale / 100.0f;
			bool changed = Place(frame.Scale, scale, layout);
			changed |= Show_Menus();
			changed |= Show_Table();
			changed |= Assign(State.Time, Watch_Clock_Text(Watch_Clock_Seconds()), "time");
			changed |= Assign(State.Replay, Replay_Label_Text(), "replay");
			changed |= Show_Selection();
			changed |= Show_Timeline();
			return(changed);
		}

		virtual bool Drawn(void) override
		{
			bool const due = Radar.Due();
			if (Watch.Unchanged() && !due) {
				return(false);
			}
			bool const changed = Radar.Show(Hud_Layout().Radar);
			Watch.Record();
			return(changed);
		}

		virtual bool Handle(UIIntent const & intent) override
		{
			if (intent.Name == "options") {
				Hud_Press_Button(SidebarClass::OptionsButton.ID);
			} else if (intent.Name == "leave") {
				SpecialDialog = SDLG_ABORT;
			} else if (intent.Name == "skip") {
				Watch_Hud_Press_Skip((WatchSkip)intent.Value);
			} else if (intent.Name == "menu") {
				Watch_Hud_Toggle_Menu((WatchMenu)intent.Value);
			} else if (intent.Name == "page") {
				Watch_Hud_Set_Page((WatchPage)intent.Value);
			} else if (intent.Name == "view") {
				Watch_Set_View(intent.Value >= 0 && intent.Value < Houses.Count() ? Houses[intent.Value] : NULL);
				Watch_Hud_Toggle_Menu(WatchMenu::NONE);
			} else {
				return(false);
			}
			return(true);
		}

		// The marker of the timeline goes to a press on the track and follows the mouse, also off the track, until the button is up.
		virtual void ProcessEvent(Rml::Event & event) override
		{
			if (event.GetId() == Rml::EventId::Mouseup) {
				Watch_Timeline_Drop();
			} else if (event.GetId() == Rml::EventId::Mousedown && event.GetParameter<int>("button", 0) == 0 && event.GetTargetElement()->GetId() == "timeline-grab") {
				Watch_Timeline_Grab();
			}
			UIHudElementClass::ProcessEvent(event);
		}

		virtual void Note_Press(void) override
		{
			Watch_Hud_Note_Press(Point2D(Get_Mouse_X(), Get_Mouse_Y()));
		}

		// The wheel scrolls the table and the open list of views, and does not zoom the map from any part of the interface.
		virtual bool Take_Wheel(float delta) override
		{
			Point2D const at(Get_Mouse_X(), Get_Mouse_Y());
			if (!Hud_Takes_Click_At(at)) {
				return(false);
			}
			if (Hud_Drawn_Place(HUD_WATCH_TABLE).Box.Is_Point_Within(at)) {
				Watch_Hud_Scroll(delta > 0.0f ? -1 : 1);
			} else if (Watch_Hud_Menu() == WatchMenu::VIEWS && Hud_Drawn_Place(HUD_WATCH_VIEWS).Box.Is_Point_Within(at)) {
				Watch_Hud_Scroll_Views(delta > 0.0f ? -1 : 1);
			}
			return(true);
		}

	protected:
		virtual void Loaded(void) override
		{
			UIHudElementClass::Loaded();
			Document()->AddEventListener(Rml::EventId::Mouseup, this, true);
			Radar.Attach(Surface_Element(Radar.Id));
			Watch.Forget();
		}

		virtual bool Bind(Rml::DataModelConstructor & model) override
		{
			Rml::StructHandle<WatchBox> box = model.RegisterStruct<WatchBox>();
			Rml::StructHandle<WatchHeading> heading = model.RegisterStruct<WatchHeading>();
			Rml::StructHandle<WatchIcon> icon = model.RegisterStruct<WatchIcon>();
			Rml::StructHandle<WatchEntry> entry = model.RegisterStruct<WatchEntry>();
			Rml::StructHandle<WatchValue> value = model.RegisterStruct<WatchValue>();
			Rml::StructHandle<WatchCard> card = model.RegisterStruct<WatchCard>();
			if (!box || !heading || !icon || !entry || !value || !card) {
				return(false);
			}
			box.RegisterMember("left", &WatchBox::Left);
			box.RegisterMember("top", &WatchBox::Top);
			box.RegisterMember("width", &WatchBox::Width);
			box.RegisterMember("height", &WatchBox::Height);
			heading.RegisterMember("text", &WatchHeading::Text);
			heading.RegisterMember("width", &WatchHeading::Width);
			heading.RegisterMember("centred", &WatchHeading::Centred);
			heading.RegisterMember("leading", &WatchHeading::Leading);
			icon.RegisterMember("source", &WatchIcon::Source);
			icon.RegisterMember("count", &WatchIcon::Count);
			icon.RegisterMember("behind", &WatchIcon::Behind);
			icon.RegisterMember("state", &WatchIcon::State);
			icon.RegisterMember("bar", &WatchIcon::Bar);
			icon.RegisterMember("width", &WatchIcon::Width);
			entry.RegisterMember("value", &WatchEntry::Value);
			entry.RegisterMember("label", &WatchEntry::Label);
			entry.RegisterMember("swatch", &WatchEntry::Swatch);
			entry.RegisterMember("chosen", &WatchEntry::Chosen);
			value.RegisterMember("name", &WatchValue::Name);
			value.RegisterMember("swatch", &WatchValue::Swatch);
			value.RegisterMember("value", &WatchValue::Value);
			card.RegisterMember("name", &WatchCard::Name);
			card.RegisterMember("kind", &WatchCard::Kind);
			card.RegisterMember("owner", &WatchCard::Owner);
			card.RegisterMember("icon", &WatchCard::Icon);
			card.RegisterMember("cost", &WatchCard::Cost);
			card.RegisterMember("health", &WatchCard::Health);
			if (!model.RegisterArray<std::vector<WatchHeading>>() || !model.RegisterArray<std::vector<WatchIcon>>()
				|| !model.RegisterArray<std::vector<WatchEntry>>() || !model.RegisterArray<std::vector<WatchValue>>()) {
				return(false);
			}

			Rml::StructHandle<WatchRow> row = model.RegisterStruct<WatchRow>();
			if (!row) {
				return(false);
			}
			row.RegisterMember("name", &WatchRow::Name);
			row.RegisterMember("flag", &WatchRow::Flag);
			row.RegisterMember("color", &WatchRow::Color);
			row.RegisterMember("swatch", &WatchRow::Swatch);
			row.RegisterMember("defeated", &WatchRow::Defeated);
			row.RegisterMember("watched", &WatchRow::Watched);
			row.RegisterMember("cells", &WatchRow::Cells);
			row.RegisterMember("icons", &WatchRow::Icons);
			row.RegisterMember("more", &WatchRow::More);

			return(model.RegisterArray<std::vector<WatchRow>>()
				&& model.Bind("unit", &State.Unit)
				&& model.Bind("line", &State.Line)
				&& model.Bind("fill", &State.Fill)
				&& model.Bind("face", &State.Face)
				&& model.Bind("solid", &State.Solid)
				&& model.Bind("border", &State.Border)
				&& model.Bind("ring", &State.Ring)
				&& model.Bind("options", &State.Options)
				&& model.Bind("pages", &State.Pages)
				&& model.Bind("table", &State.Table)
				&& model.Bind("clock", &State.Clock)
				&& model.Bind("panel", &State.Panel)
				&& model.Bind("radar", &State.Radar)
				&& model.Bind("views", &State.Views)
				&& model.Bind("values", &State.Values)
				&& model.Bind("card", &State.Card)
				&& model.Bind("out", &State.Out)
				&& model.Bind("skip", &State.Skip)
				&& model.Bind("skip_list", &State.SkipList)
				&& model.Bind("timeline", &State.Timeline)
				&& model.Bind("timeline_on", &State.TimelineOn)
				&& model.Bind("timeline_side", &State.TimelineSide)
				&& model.Bind("timeline_end", &State.TimelineEnd)
				&& model.Bind("timeline_at", &State.TimelineAt)
				&& model.Bind("timeline_far", &State.TimelineFar)
				&& model.Bind("timeline_goal", &State.TimelineGoal)
				&& model.Bind("timeline_tip", &State.TimelineTip)
				&& model.Bind("timeline_tip_left", &State.TimelineTipLeft)
				&& model.Bind("timeline_marks", &State.TimelineMarks)
				&& model.Bind("is_out", &State.IsOut)
				&& model.Bind("page", &State.Page)
				&& model.Bind("view", &State.View)
				&& model.Bind("view_swatch", &State.ViewSwatch)
				&& model.Bind("pages_open", &State.PagesOpen)
				&& model.Bind("views_open", &State.ViewsOpen)
				&& model.Bind("page_list", &State.PageList)
				&& model.Bind("view_list", &State.ViewList)
				&& model.Bind("views_scroll", &State.ViewsScroll)
				&& model.Bind("view_thumb_top", &State.ViewThumbTop)
				&& model.Bind("view_thumb_height", &State.ViewThumbHeight)
				&& model.Bind("table_on", &State.TableOn)
				&& model.Bind("headings", &State.Headings)
				&& model.Bind("row_height", &State.RowHeight)
				&& model.Bind("tall", &State.Tall)
				&& model.Bind("rows", &State.Rows)
				&& model.Bind("scrolls", &State.Scrolls)
				&& model.Bind("thumb_top", &State.ThumbTop)
				&& model.Bind("thumb_height", &State.ThumbHeight)
				&& model.Bind("time", &State.Time)
				&& model.Bind("replay", &State.Replay)
				&& model.Bind("replay_left", &State.ReplayLeft)
				&& model.Bind("selected", &State.Selected)
				&& model.Bind("selection", &State.Selection)
				&& model.Bind("card_shown", &State.CardShown));
		}

	private:
		bool Place(float frame_scale, float scale, HudLayoutClass & layout)
		{
			auto box = [&](HudElementId id) {
				Rect const at = layout.Box(id);
				auto edge = [&](int position) {return((int)std::lround(position * frame_scale));};
				WatchBox result;
				result.Left = std::to_string(edge(at.X)) + "px";
				result.Top = std::to_string(edge(at.Y)) + "px";
				result.Width = std::to_string(edge(at.X + at.Width) - edge(at.X)) + "px";
				result.Height = std::to_string(edge(at.Y + at.Height) - edge(at.Y)) + "px";
				return(result);
			};
			RGBClass border;
			RGBClass shade;
			Hud_Frame_Colors(border, shade);
			char unit[24];
			std::snprintf(unit, sizeof(unit), "%.3fpx", scale);
			auto fill = [](int percent) {
				RGBClass const color = Hud_Fill_Color();
				char text[48];
				std::snprintf(text, sizeof(text), "rgba(%d,%d,%d,%d)", color.Get_Red(), color.Get_Green(), color.Get_Blue(), std::clamp(percent, 0, 100) * 255 / 100);
				return(std::string(text));
			};

			bool changed = Assign(State.Unit, std::string(unit), "unit");
			changed |= Assign(State.Line, UI_Hud_Unit(scale), "line");
			changed |= Assign(State.Fill, fill(Sidebar_Opacity_In_Force()), "fill");
			changed |= Assign(State.Face, fill(std::max(FACE_LEAST_OPACITY, Sidebar_Opacity_In_Force())), "face");
			changed |= Assign(State.Solid, fill(std::max(MENU_LEAST_OPACITY, Sidebar_Opacity_In_Force())), "solid");
			changed |= Assign(State.Border, UI_Color_CSS(border), "border");
			changed |= Assign(State.Ring, UI_Color_CSS(Hud_Active_Color()), "ring");
			changed |= Assign(State.Options, box(HUD_WATCH_OPTIONS), "options");
			changed |= Assign(State.Pages, box(HUD_WATCH_PAGES), "pages");
			changed |= Assign(State.Table, box(HUD_WATCH_TABLE), "table");
			changed |= Assign(State.Clock, box(HUD_WATCH_CLOCK), "clock");
			Rect const clock = layout.Box(HUD_WATCH_CLOCK);
			changed |= Assign(State.ReplayLeft, UI_Hud_Pixels((float)(clock.X + clock.Width + HUD_MARGIN), frame_scale), "replay_left");
			changed |= Assign(State.Panel, box(HUD_WATCH_PANEL), "panel");
			changed |= Assign(State.Radar, box(HUD_WATCH_RADAR), "radar");
			changed |= Assign(State.Views, box(HUD_WATCH_VIEWS), "views");
			changed |= Assign(State.Values, box(HUD_WATCH_VALUES), "values");
			changed |= Assign(State.Card, box(HUD_WATCH_CARD), "card");
			changed |= Assign(State.Out, box(HUD_WATCH_OUT), "out");
			changed |= Assign(State.IsOut, Is_Out_Of_Match(), "is_out");
			changed |= Assign(State.Skip, box(HUD_WATCH_SKIP), "skip");
			std::vector<WatchEntry> skips;
			for (WatchSkipButton const & button : Watch_Skip_Buttons()) {
				skips.push_back({(int)button.Skip, button.Label});
			}
			changed |= Assign(State.SkipList, skips, "skip_list");
			changed |= Assign(State.Timeline, box(HUD_WATCH_TIMELINE), "timeline");
			return(changed);
		}

		bool Show_Menus(void)
		{
			WatchPage const page = Watch_Hud_Page();
			std::vector<WatchEntry> pages;
			for (WatchPageType const & each : Watch_Pages()) {
				pages.push_back({(int)each.Page, each.Label, "", each.Page == page});
			}

			HouseClass const * const watched = Watched_House();
			std::vector<WatchEntry> views = {{-1, WHOLE_MAP, "", watched == NULL}};
			for (WatchPlayer const & player : Watch_Players()) {
				views.push_back({player.House->HeapID, player.Name, Color_Text(player.Color), player.House == watched});
			}
			WatchEntry const & chosen = *std::find_if(views.rbegin(), views.rend() - 1, [](WatchEntry const & view) {return(view.Chosen);});

			bool changed = Assign(State.Page, std::string(Watch_Page(page).Label), "page");
			changed |= Assign(State.View, chosen.Label, "view");
			changed |= Assign(State.ViewSwatch, chosen.Swatch, "view_swatch");
			changed |= Assign(State.PagesOpen, Watch_Hud_Menu() == WatchMenu::PAGES, "pages_open");
			changed |= Assign(State.ViewsOpen, Watch_Hud_Menu() == WatchMenu::VIEWS, "views_open");
			changed |= Assign(State.PageList, pages, "page_list");

			int const count = (int)views.size();
			int const rows = std::min(Watch_Hud_View_Rows(), count);
			int const top = Watch_Scrolled(Watch_Hud_Top_View(), 0, count, rows);
			int const track = rows * WATCH_MENU_ROW_HEIGHT;
			views = std::vector<WatchEntry>(views.begin() + top, views.begin() + top + rows);
			changed |= Assign(State.ViewList, views, "view_list");
			changed |= Assign(State.ViewsScroll, rows < count, "views_scroll");
			changed |= Assign(State.ViewThumbTop, Ems(track * top / count), "view_thumb_top");
			changed |= Assign(State.ViewThumbHeight, Ems(track * rows / count), "view_thumb_height");
			return(changed);
		}

		static WatchIcon Icon_Of(WatchPicture const & picture, int width)
		{
			std::string const bar = picture.Percent >= 0 ? Ems(WATCH_TALL_PICTURE_WIDTH * std::min(picture.Percent, 100) / 100) : "";
			return(WatchIcon{picture.Icon, picture.Count, picture.Behind, picture.State, bar, Ems(width)});
		}

		static WatchRow Row_Of(WatchPlayer const & player, WatchPageType const & page, int icons)
		{
			WatchRow row;
			row.Name = player.Name;
			row.Flag = player.Flag;
			row.Color = Color_Text(Watch_Row_Color(player.Color));
			row.Swatch = Color_Text(player.Color);
			row.Defeated = player.Defeated;
			row.Watched = player.House == Watched_House();
			for (WatchColumn const & column : page.Columns) {
				if (column.Picture != nullptr) {
					row.Icons.push_back(Icon_Of(column.Picture(player.Figures), column.Width));
				} else {
					row.Cells.push_back({column.Text(player.Figures), Ems(column.Width)});
				}
			}
			if (page.Pictures != nullptr) {
				std::vector<WatchPicture> const pictures = page.Pictures(player.Figures);
				int const shown = std::min(icons, (int)pictures.size());
				for (int index = 0; index < shown; index++) {
					row.Icons.push_back(Icon_Of(pictures[index], page.PictureWidth));
				}
				row.More = shown < (int)pictures.size() ? "+" + std::to_string(pictures.size() - shown) : "";
			}
			return(row);
		}

		bool Show_Table(void)
		{
			WatchPageType const & page = Watch_Page(Watch_Hud_Page());
			WatchTableSize const & size = Watch_Hud_Table();
			std::vector<WatchPlayer> const & players = Watch_Players();
			int const top = Watch_Hud_Top_Row();

			std::vector<WatchHeading> headings;
			for (WatchColumn const & column : page.Columns) {
				headings.push_back({column.Heading, Ems(column.Width), column.Picture != nullptr});
			}
			if (page.PicturesHeading != nullptr) {
				headings.push_back({page.PicturesHeading, Ems(size.Icons * page.PictureWidth), false, true});
			}
			std::vector<WatchRow> rows;
			for (int index = top; index < std::min(top + size.Rows, (int)players.size()); index++) {
				rows.push_back(Row_Of(players[index], page, size.Icons));
			}

			int const track = size.Rows * size.RowHeight;
			int const count = std::max(1, (int)players.size());
			bool changed = Assign(State.TableOn, size.Height > 0, "table_on");
			changed |= Assign(State.Headings, headings, "headings");
			changed |= Assign(State.RowHeight, Ems(size.RowHeight), "row_height");
			changed |= Assign(State.Tall, page.Tall, "tall");
			changed |= Assign(State.Rows, rows, "rows");
			changed |= Assign(State.Scrolls, size.Scrolls, "scrolls");
			changed |= Assign(State.ThumbTop, Ems(track * top / count), "thumb_top");
			changed |= Assign(State.ThumbHeight, Ems(track * std::min(size.Rows, count) / count), "thumb_height");
			return(changed);
		}

		bool Show_Selection(void)
		{
			std::vector<WatchValue> values;
			for (WatchSelectedValue const & value : Watch_Selected_Values()) {
				values.push_back({value.Name, Color_Text(value.Color), Watch_Money_Text(value.Value)});
			}
			bool changed = Assign(State.Selected, !values.empty(), "selected");
			changed |= Assign(State.Selection, values, "selection");
			changed |= Assign(State.CardShown, Watch_Selected_Card(), "card_shown");
			return(changed);
		}

		bool Show_Timeline(void)
		{
			int const track = Watch_Hud_Input().TimelineWidth - WATCH_TIMELINE_SIDE * 2;
			bool changed = Assign(State.TimelineOn, track > 0, "timeline_on");
			if (track <= 0) {
				return(changed);
			}

			int const end = std::max(1, Replay_End_Seconds());
			auto place = [&](int seconds) {return((int)((long long)std::clamp(seconds, 0, end) * track / end));};
			int const held = Watch_Timeline_Held();
			int const pointed = held >= 0 ? held : Watch_Timeline_Pointed();
			int const goal = Replay_Skip_Target_Seconds();
			std::string tip = pointed >= 0 ? Watch_Clock_Text(pointed) : "";
			std::vector<WatchEntry> marks;
			for (ReplayMarkType const & mark : Replay_Marks()) {
				marks.push_back({mark.Seconds, Ems(place(mark.Seconds))});
				if (pointed >= 0 && std::abs(place(mark.Seconds) - place(pointed)) <= MARK_REACH) {
					tip = Watch_Clock_Text(mark.Seconds) + " " + mark.Text;
				}
			}
			changed |= Assign(State.TimelineSide, Ems(WATCH_TIMELINE_SIDE), "timeline_side");
			changed |= Assign(State.TimelineEnd, Watch_Clock_Text(end), "timeline_end");
			changed |= Assign(State.TimelineAt, Ems(place(held >= 0 ? held : Replay_Match_Seconds())), "timeline_at");
			changed |= Assign(State.TimelineFar, Ems(place(Replay_Furthest_Seconds())), "timeline_far");
			changed |= Assign(State.TimelineGoal, goal >= 0 ? Ems(place(goal)) : "", "timeline_goal");
			changed |= Assign(State.TimelineTip, tip, "timeline_tip");
			changed |= Assign(State.TimelineTipLeft, Ems(place(std::max(pointed, 0))), "timeline_tip_left");
			changed |= Assign(State.TimelineMarks, marks, "timeline_marks");
			return(changed);
		}

		static constexpr int MARK_REACH = 5;			// How near the mouse has to be to a mark to show its text.
		static constexpr char const * WHOLE_MAP = "Whole map";
		static constexpr int FACE_LEAST_OPACITY = 70;	// As the wells of the build panel.
		static constexpr int MENU_LEAST_OPACITY = 92;

		WatchState State;
		UIHudPictureClass Radar{"radar", HudPictureType::PANEL, Radar_Screen_Picture};
		UIHudSurfaceWatchClass Watch;
};

}


std::unique_ptr<UIHudElementClass> UI_Hud_Make_Watch(UIPresenterClass & presenter)
{
	return(std::make_unique<UIHudWatchClass>(presenter));
}
