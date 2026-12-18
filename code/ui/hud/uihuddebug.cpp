/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The debug console window (docs/INGAME_UI.md, "Debug console"). The document draws the view that debugconsole.cpp builds and
// queues the clicks; this element places the window, lets the title bar drag it and keeps it on the screen.

#include "always.h"

#include "ui/hud/uihud.h"

#include "_xmouse.h"
#include "bsurface.h"
#include "debugconsole.h"
#include "debugmode.h"
#include "house.h"
#include "hud.h"
#include "rgb.h"
#include "ui/screens/colorpick/uicolorpick.h"

// windowsx.h defines macros with the names of these RmlUi Element methods.
#undef GetFirstChild
#undef GetNextSibling

#include <RmlUi/Core/Element.h>
#include <RmlUi/Core/ElementDocument.h>
#include <RmlUi/Core/Event.h>

#include <algorithm>
#include <cmath>
#include <cstring>


namespace
{

// The window's size in the game's frame pixels.
constexpr int WINDOW_WIDTH = 460;
constexpr int WINDOW_HEIGHT = 440;

struct UIHudDebugState
{
	std::vector<DebugViewTab> Tabs;
	std::vector<DebugViewGroup> Groups;
	std::string Active;
	DebugViewList List;
	std::string Question;
	std::string Credits;
	std::string Left;
	std::string Top;
	std::string Width;
	std::string Height;
	std::string Unit;
	std::string Text;
	std::string TextBig;
	std::string TextSmall;
	std::string Fill;
	std::string Border;
	std::string Well;
	std::string Caption;
	float FillOpacity = 1.0f;
};


// The credits as the sidebar prints them: a dollar sign and thousands separators.
std::string Credits_Text(int credits)
{
	std::string digits = std::to_string(credits < 0 ? -credits : credits);
	for (int at = (int)digits.size() - 3; at > 0; at -= 3) {
		digits.insert(at, ",");
	}
	return((credits < 0 ? "-$" : "$") + digits);
}


class UIHudDebugClass : public UIHudElementClass
{
	public:
		// The window is not an entry of the HUD element table: it places itself, so its id only names the kind of document.
		explicit UIHudDebugClass(UIPresenterClass & presenter) :
			UIHudElementClass(presenter, HUD_GAME_MENUS, "huddebug.rml", "huddebug")
		{
		}

		virtual bool Update(UIHudFrameType const & frame, HudLayoutClass &) override
		{
			// Every length of the document is a whole number of its unit, so the window is as many frame pixels wide as that unit
			// makes it, which is more than WINDOW_WIDTH when the interface scale is not a whole number.
			float const scale = frame.Scale;
			int const unit = std::max(1, (int)std::ceil(scale - 0.5f));
			int const window_width = (int)std::ceil(WINDOW_WIDTH * unit / scale);
			int const window_height = (int)std::ceil(WINDOW_HEIGHT * unit / scale);
			int const frame_width = (int)std::lround(frame.Width / scale);
			int const frame_height = (int)std::lround(frame.Height / scale);

			int x;
			int y;
			Debug_Console_Place(x, y);
			if (Dragging) {
				x = Get_Mouse_X() - GrabX;
				y = Get_Mouse_Y() - GrabY;
			} else if (x < 0) {
				x = (frame_width - window_width) / 2;
				y = (frame_height - window_height) / 2;
			}
			x = std::clamp(x, 0, std::max(0, frame_width - window_width));
			y = std::clamp(y, 0, std::max(0, frame_height - window_height));
			Debug_Console_Move(x, y);
			Debug_Console_Set_Cover(x, y, window_width, window_height);

			DebugView const view = Debug_Console_View();
			RGBClass border;
			RGBClass shade;
			Hud_Frame_Colors(border, shade);
			bool const classic = Document()->IsClassSet("hud-classic");
			int const base = UI_Hud_Text_Height(TPF_EFNT);

			bool changed = Assign(State.Tabs, view.Tabs, "tabs");
			changed |= Assign(State.Groups, view.Groups, "groups");
			changed |= Assign(State.Active, view.Active, "active");
			changed |= Assign(State.List, view.List, "list");
			changed |= Assign(State.Question, view.Question, "question");
			changed |= Assign(State.Credits, PlayerPtr != NULL ? Credits_Text(PlayerPtr->Credits) : std::string(), "credits");
			changed |= Assign(State.Left, UI_Hud_Pixels((float)x, scale), "left");
			changed |= Assign(State.Top, UI_Hud_Pixels((float)y, scale), "top");
			changed |= Assign(State.Width, UI_Hud_Pixels((float)WINDOW_WIDTH, (float)unit), "width");
			changed |= Assign(State.Height, UI_Hud_Pixels((float)WINDOW_HEIGHT, (float)unit), "height");
			changed |= Assign(State.Unit, UI_Hud_Pixels(1.0f, (float)unit), "unit");
			changed |= Assign(State.Text, UI_Hud_Pixels(classic ? (float)base : 13.0f, (float)unit), "text");
			changed |= Assign(State.TextBig, UI_Hud_Pixels(classic ? (float)base : 17.0f, (float)unit), "text_big");
			changed |= Assign(State.TextSmall, UI_Hud_Pixels(classic ? (float)base : 11.0f, (float)unit), "text_small");
			changed |= Assign(State.Fill, UI_Color_CSS(Hud_Fill_Color()), "fill");
			changed |= Assign(State.Border, UI_Color_CSS(border), "border");
			changed |= Assign(State.Well, UI_Color_CSS(Hud_Well_Color()), "well");
			changed |= Assign(State.Caption, UI_Color_CSS(Hud_Active_Color()), "caption");
			changed |= Assign(State.FillOpacity, std::max(0.6f, Sidebar_Opacity_In_Force() / 100.0f), "fill_opacity");
			changed |= Show_Cameos(view.List);
			return(changed);
		}

		virtual bool Handle(UIIntent const & intent) override
		{
			return(Debug_Console_Act(intent.Name, intent.Value, intent.Text));
		}

		virtual bool Takes_Pointer(void) const override
		{
			return(true);
		}

	protected:
		virtual bool Bind(Rml::DataModelConstructor & model) override
		{
			Rml::StructHandle<DebugViewTab> tab = model.RegisterStruct<DebugViewTab>();
			Rml::StructHandle<DebugViewChoice> choice = model.RegisterStruct<DebugViewChoice>();
			if (!tab || !choice) {
				return(false);
			}
			tab.RegisterMember("index", &DebugViewTab::Index);
			tab.RegisterMember("label", &DebugViewTab::Label);
			tab.RegisterMember("active", &DebugViewTab::Active);
			choice.RegisterMember("value", &DebugViewChoice::Value);
			choice.RegisterMember("label", &DebugViewChoice::Label);
			choice.RegisterMember("on", &DebugViewChoice::On);
			model.RegisterArray<std::vector<DebugViewChoice>>();

			Rml::StructHandle<DebugViewItem> item = model.RegisterStruct<DebugViewItem>();
			if (!item) {
				return(false);
			}
			item.RegisterMember("id", &DebugViewItem::Id);
			item.RegisterMember("label", &DebugViewItem::Label);
			item.RegisterMember("tip", &DebugViewItem::Tip);
			item.RegisterMember("kind", &DebugViewItem::Kind);
			item.RegisterMember("state", &DebugViewItem::State);
			item.RegisterMember("on", &DebugViewItem::On);
			item.RegisterMember("wide", &DebugViewItem::Wide);
			item.RegisterMember("asking", &DebugViewItem::Asking);
			item.RegisterMember("presets", &DebugViewItem::Presets);
			item.RegisterMember("stepper", &DebugViewItem::Stepper);
			item.RegisterMember("value", &DebugViewItem::Value);
			item.RegisterMember("value_text", &DebugViewItem::ValueText);
			item.RegisterMember("choices", &DebugViewItem::Choices);
			model.RegisterArray<std::vector<DebugViewItem>>();

			Rml::StructHandle<DebugViewRow> row = model.RegisterStruct<DebugViewRow>();
			Rml::StructHandle<DebugViewList> list = model.RegisterStruct<DebugViewList>();
			if (!row || !list) {
				return(false);
			}
			row.RegisterMember("id", &DebugViewRow::Id);
			row.RegisterMember("slot", &DebugViewRow::Slot);
			row.RegisterMember("label", &DebugViewRow::Label);
			row.RegisterMember("detail", &DebugViewRow::Detail);
			row.RegisterMember("stop_build", &DebugViewRow::StopBuild);
			row.RegisterMember("stop_attack", &DebugViewRow::StopAttack);
			model.RegisterArray<std::vector<DebugViewRow>>();
			list.RegisterMember("shown", &DebugViewList::Shown);
			list.RegisterMember("title", &DebugViewList::Title);
			list.RegisterMember("rows", &DebugViewList::Rows);
			list.RegisterMember("page_text", &DebugViewList::PageText);
			list.RegisterMember("count", &DebugViewList::Count);
			list.RegisterMember("paged", &DebugViewList::Paged);
			list.RegisterMember("ai", &DebugViewList::Ai);
			list.RegisterMember("empty", &DebugViewList::Empty);
			list.RegisterMember("searchable", &DebugViewList::Searchable);
			list.RegisterMember("search", &DebugViewList::Search);
			list.RegisterMember("typing", &DebugViewList::Typing);

			Rml::StructHandle<DebugViewGroup> group = model.RegisterStruct<DebugViewGroup>();
			if (!group) {
				return(false);
			}
			group.RegisterMember("title", &DebugViewGroup::Title);
			group.RegisterMember("items", &DebugViewGroup::Items);

			return(model.RegisterArray<std::vector<DebugViewTab>>()
				&& model.RegisterArray<std::vector<DebugViewGroup>>()
				&& model.Bind("tabs", &State.Tabs)
				&& model.Bind("groups", &State.Groups)
				&& model.Bind("list", &State.List)
				&& model.Bind("active", &State.Active)
				&& model.Bind("question", &State.Question)
				&& model.Bind("credits", &State.Credits)
				&& model.Bind("left", &State.Left)
				&& model.Bind("top", &State.Top)
				&& model.Bind("width", &State.Width)
				&& model.Bind("height", &State.Height)
				&& model.Bind("unit", &State.Unit)
				&& model.Bind("text", &State.Text)
				&& model.Bind("text_big", &State.TextBig)
				&& model.Bind("text_small", &State.TextSmall)
				&& model.Bind("fill", &State.Fill)
				&& model.Bind("border", &State.Border)
				&& model.Bind("well", &State.Well)
				&& model.Bind("caption", &State.Caption)
				&& model.Bind("fill_opacity", &State.FillOpacity));
		}

		virtual void Loaded(void) override
		{
			UIHudElementClass::Loaded();
			Document()->AddEventListener(Rml::EventId::Mouseup, this, true);
			for (UIHudPictureClass & picture : Pictures) {
				picture.Attach(Surface_Element(picture.Id));
			}
			Drawn.clear();
		}

		// A press on the title bar, outside its buttons, starts a drag that the mouse's place carries until the button is let go.
		virtual void ProcessEvent(Rml::Event & event) override
		{
			if (event.GetId() == Rml::EventId::Mouseup) {
				Dragging = false;
			} else if (event.GetId() == Rml::EventId::Mousedown && event.GetParameter<int>("button", 0) == 0 && On_Title_Bar(event.GetTargetElement())) {
				int x;
				int y;
				Debug_Console_Place(x, y);
				GrabX = Get_Mouse_X() - x;
				GrabY = Get_Mouse_Y() - y;
				Dragging = true;
			}
			UIHudElementClass::ProcessEvent(event);
		}

	private:
		// Draws the cameos of the shown page on the sheet and sends each to its element when it changed. True when any was sent.
		bool Show_Cameos(DebugViewList const & list)
		{
			std::vector<int> ids;
			for (DebugViewRow const & row : list.Rows) {
				ids.push_back(row.Id);
			}
			DebugTab const tab = Debug_Console_Tab();
			if (ids != Drawn || tab != DrawnTab) {
				Drawn = ids;
				DrawnTab = tab;
				Settle = 4;
				{
					SurfaceLock lock(Sheet);
					unsigned char * pixels = lock.As<unsigned char>();
					if (pixels != NULL) {
						std::memset(pixels, 0, (size_t)Sheet.Stride() * Sheet.Get_Height());
					}
				}
				for (DebugViewRow const & row : list.Rows) {
					Debug_List_Draw(tab, row.Id, Sheet, Point2D(0, row.Slot * DEBUG_CAMEO_HEIGHT));
				}
			}
			bool sent = false;
			// The elements of a page that just came show only after the document has laid them out, so the first frames send again.
			bool const resend = Settle > 0;
			Settle = std::max(0, Settle - 1);
			for (DebugViewRow const & row : list.Rows) {
				if (resend) {
					Pictures[row.Slot].Resend();
				}
				sent |= Pictures[row.Slot].Show(Rect(0, row.Slot * DEBUG_CAMEO_HEIGHT, DEBUG_CAMEO_WIDTH, DEBUG_CAMEO_HEIGHT));
			}
			return(sent);
		}

		bool On_Title_Bar(Rml::Element * element) const
		{
			bool bar = false;
			for (; element != nullptr && element != Document(); element = element->GetParentNode()) {
				if (element->GetId() == "close" || element->GetId() == "credits") {
					return(false);
				}
				bar = bar || element->GetId() == "titlebar";
			}
			return(bar);
		}

		UIHudDebugState State;
		BSurface Sheet{DEBUG_CAMEO_WIDTH, DEBUG_CAMEO_HEIGHT * DEBUG_LIST_SLOTS, 2};
		Surface * SheetPointer = &Sheet;
#define DEBUG_CAMEO(id) {id, HudPictureType::CLASSIC, &SheetPointer}
		UIHudPictureClass Pictures[DEBUG_LIST_SLOTS] = {DEBUG_CAMEO("cam0"), DEBUG_CAMEO("cam1"), DEBUG_CAMEO("cam2"), DEBUG_CAMEO("cam3"), DEBUG_CAMEO("cam4"), DEBUG_CAMEO("cam5"), DEBUG_CAMEO("cam6"), DEBUG_CAMEO("cam7")};
#undef DEBUG_CAMEO
		std::vector<int> Drawn;
		int Settle = 0;
		DebugTab DrawnTab = DebugTab::COUNT;
		bool Dragging = false;
		int GrabX = 0;
		int GrabY = 0;
};

}


std::unique_ptr<UIHudElementClass> UI_Hud_Make_Debug_Console(UIPresenterClass & presenter)
{
	return(std::make_unique<UIHudDebugClass>(presenter));
}
