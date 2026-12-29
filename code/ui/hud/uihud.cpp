/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "ui/hud/uihud.h"

#include "_ui.h"
#include "bitfont.h"
#include "debugconsole.h"
#include "debugmode.h"
#include "dbgprint.h"
#include "dialog.h"
#include "globals.h"
#include "goptions.h"
#include "perfstat.h"
#include "scenario.h"
#include "shellmap.h"
#include "surface.h"
#include "ui/rml/rmlfontgame.h"
#include "ui/rml/rmlsurface.h"
#include "ui/uishell.h"
#include "video.h"
#include "watchhud.h"
#include "watchstats.h"
#include "watchview.h"

// windowsx.h defines macros with the names of these RmlUi Element methods.
#undef GetFirstChild
#undef GetNextSibling

#include <RmlUi/Core/Element.h>
#include <RmlUi/Core/ElementDocument.h>

#include <algorithm>
#include <cmath>
#include <iterator>
#include <string_view>


UIHudClass UIHud;


std::string UI_Hud_Pixels(float frames, float scale)
{
	return(std::to_string((int)std::lround(frames * scale)) + "px");
}


std::string UI_Hud_Unit(float scale)
{
	return(std::to_string(std::max(1, (int)std::ceil(scale - 0.5f))) + "px");
}


int UI_Hud_Text_Height(TextPrintType font)
{
	return(Font_From_TPF(font)->Get_Height());
}


UIHudElementClass::UIHudElementClass(UIPresenterClass & presenter, HudElementId id, char const * document, char const * model) :
	UIRmlViewClass(presenter, document, model),
	ElementId(id)
{
}


bool UIHudElementClass::Takes_Pointer(void) const
{
	return(Hud_Element(ElementId).TakesClicks && LookVisible);
}


void UIHudElementClass::Loaded(void)
{
	Document()->SetClass("hud", true);
}


bool UIHudElementClass::Assign_Box(std::string & left, std::string & top, std::string & width, std::string & height, Rect const & box, float scale)
{
	auto edge = [&](int start, int length) {
		return((int)std::lround((double)(start + length) * scale) - (int)std::lround((double)start * scale));
	};
	bool changed = Assign(left, UI_Hud_Pixels((float)box.X, scale), "left");
	changed |= Assign(top, UI_Hud_Pixels((float)box.Y, scale), "top");
	changed |= Assign(width, std::to_string(edge(box.X, box.Width)) + "px", "width");
	changed |= Assign(height, std::to_string(edge(box.Y, box.Height)) + "px", "height");
	return(changed);
}


UIRmlSurfaceElementClass * UIHudElementClass::Surface_Element(char const * id)
{
	return(rmlui_dynamic_cast<UIRmlSurfaceElementClass *>(Document()->GetElementById(id)));
}


void UIHudPictureClass::Attach(UIRmlSurfaceElementClass * surface)
{
	Element = surface;
	Last.clear();
	ScreenSent = false;
	if (Element != nullptr) {
		Element->Set_Stretched(true);
	}
}


UIHudPictureClass::~UIHudPictureClass(void)
{
	if (Screen != nullptr) {
		Screen(0, 0);
	}
}


bool UIHudPictureClass::Due(void)
{
	if (Screen == nullptr) {
		return(false);
	}
	Surface * source = nullptr;
	if (Element != nullptr) {
		Rml::Vector2f const size = Element->GetBox().GetSize();
		source = Screen((int)std::lround(size.x), (int)std::lround(size.y));
	}
	bool const due = source != ScreenSource || (source != nullptr && (!ScreenSent || Hud_Surface_Changes(source) != ScreenSeen));
	ScreenSource = source;
	return(due);
}


bool UIHudPictureClass::Show(Rect const & part)
{
	if (ScreenSource == nullptr) {
		ScreenSent = false;
		return(Show_From(*Source, part));
	}
	if (ScreenSent && Hud_Surface_Changes(ScreenSource) == ScreenSeen) {
		return(false);
	}
	bool const shown = Show_From(ScreenSource, ScreenSource->Get_Rect());
	ScreenSent = true;
	ScreenSeen = Hud_Surface_Changes(ScreenSource);
	return(shown);
}


bool UIHudPictureClass::Show_From(Surface * source, Rect const & part)
{
	HudPictureRows rows;
	if (Element == nullptr || !Hud_Surface_Picture(source, part, Type, Last, Rgba, rows)) {
		return(false);
	}
	Element->Update_Rows(part.Width, part.Height, Rgba, rows.First, rows.End);
	return(true);
}


bool UIHudElementClass::Set_Font(bool bitmap)
{
	if (Document()->IsClassSet("hud-classic") == bitmap && Document()->IsClassSet("hud-modern") != bitmap) {
		return(false);
	}
	Document()->SetClass("hud-classic", bitmap);
	Document()->SetClass("hud-modern", !bitmap);
	return(true);
}


void UIHudElementClass::Raise(void)
{
	Document()->PullToFront();
}


void UIHudElementClass::Show(bool)
{
	Document()->Show(Rml::ModalFlag::None, Rml::FocusFlag::None);
}


bool UIHudElementClass::Set_Look(bool visible, int opacity)
{
	if (visible == LookVisible && opacity == LookOpacity) {
		return(false);
	}
	LookVisible = visible;
	LookOpacity = opacity;
	Document()->SetProperty(Rml::PropertyId::Visibility, Rml::Property(visible ? Rml::Style::Visibility::Visible : Rml::Style::Visibility::Hidden));
	Document()->SetProperty(Rml::PropertyId::Opacity, Rml::Property(opacity / 100.0f, Rml::Unit::NUMBER));
	return(true);
}


namespace
{

class UIHudPresenterClass : public UIPresenterClass
{
	public:
		virtual void Execute(UIIntent const & intent) override {UIHud.Execute(intent);}
		virtual void Refresh(void) override {}
};


// Every element the HUD shows as a document, in the order they are put up. An element is up in an interface style where it
// is shown and not drawn by old code; one with a Wanted function only while that returns true. The spectator's document and
// the tooltip that stands over it do not need HudFramework.
struct UIHudEntry
{
	HudElementId Id;
	std::unique_ptr<UIHudElementClass> (*Make)(UIPresenterClass &);
	bool (*Wanted)(void);
};

constexpr UIHudEntry Entries[] = {
	// The classic strip comes first, so that the timers stand over it as they were drawn over the old strip.
	{ HUD_COMMAND_BAR, UI_Hud_Make_Command_Strip, UI_Hud_Command_Strip_Wanted },
	{ HUD_TIMERS, UI_Hud_Make_Timers, nullptr },
	{ HUD_MESSAGES, UI_Hud_Make_Messages, nullptr },
	{ HUD_REPLAY_LABEL, UI_Hud_Make_Replay, UI_Hud_Replay_Wanted },
	{ HUD_FPS, UI_Hud_Make_Fps, UI_Hud_Fps_Wanted },
	{ HUD_COMMAND_BAR, UI_Hud_Make_Command_Bar, UI_Hud_Command_Bar_Wanted },
	{ HUD_BUILD_PANEL, UI_Hud_Make_Panel, UI_Hud_Panel_Wanted },
	{ HUD_SIDEBAR, UI_Hud_Make_Sidebar, UI_Hud_Panel_Wanted },
	{ HUD_CREDITS, UI_Hud_Make_Credits, UI_Hud_Credits_Wanted },
	{ HUD_WATCH_PANEL, UI_Hud_Make_Watch, UI_Hud_Panel_Wanted },
	{ HUD_TOOLTIP, UI_Hud_Make_Tooltip, nullptr },
};

struct UIHudSlot
{
	std::unique_ptr<UIHudElementClass> Element;
	bool Shown = false;
	bool Failed = false;
};

UIHudPresenterClass Presenter;
UIHudSlot Slots[std::size(Entries)];

// The debug console window, up while Debug_Console_Open() holds. It is not an entry of the table: the player places it.
UIHudSlot ConsoleSlot;
bool GameFontReady = false;

// Gives the document engine the game's bitmap font, once, so that the classic interface style's documents print in the
// glyphs the code-drawn HUD does. False when the game has no such font (the older fonts of the pre-Yuri data).
bool Game_Font_Ready(void)
{
	if (!GameFontReady) {
		BitFontClass const * font = dynamic_cast<BitFontClass const *>(Font_From_TPF(TPF_EFNT));
		UIRasterStrike strike;
		if (font == nullptr || !UI_Game_Font_Strike(*font, strike)) {
			return(false);
		}
		GameFontReady = UIShell.Load_Game_Font(strike);
		if (GameFontReady) {
			DebugString("UIHud: game font loaded, %d pixels high\n", strike.Height);
		}
	}
	return(GameFontReady);
}


int SuspendDepth = 0;

// A match is on screen: the game runs, it is not the title menu's battle, and no full-screen screen has suspended the HUD.
bool Match_On_Screen(void)
{
	return(GameActive && !Shellmap_Running() && SuspendDepth == 0);
}


// The game's state may be read: a scenario is in play and none is being started, loaded or torn down. A load takes the
// scenario out of play before it replaces the houses, objects and map, and a start or end does the same around its work, yet
// each of their progress steps lets the interface run. The documents then read nothing: they come down for a loading screen
// and otherwise keep what they last showed.
bool Game_State_Readable(void)
{
	return(ScenarioActive && ScenarioInit == 0);
}


UIHudFrameType Current_Frame(void)
{
	VideoScaleInfo const & scale = Video_Get_Scale_Info();
	UIHudFrameType frame;
	frame.Width = scale.DestWidth;
	frame.Height = scale.DestHeight;
	frame.Scale = (float)scale.ScaleX;
	return(frame);
}


// Puts the debug console window up or takes it down for the console's state, and updates it. Returns true when its document
// changed.
bool Update_Console(HudLayoutClass & layout)
{
	if (!Debug_Mode_Active()) {
		Debug_Console_Close();
	}
	if (!Match_On_Screen() || !Debug_Console_Open()) {
		bool const hidden = ConsoleSlot.Shown;
		if (hidden) {
			UIShell.Hide_Hud(*ConsoleSlot.Element);
			DebugString("UIHud: debug console hidden\n");
		}
		ConsoleSlot = UIHudSlot();
		return(hidden);
	}

	Presenter.Drain();
	bool changed = false;
	if (!ConsoleSlot.Shown && !ConsoleSlot.Failed) {
		ConsoleSlot.Element = UI_Hud_Make_Debug_Console(Presenter);
		ConsoleSlot.Shown = UIShell.Show_Hud(*ConsoleSlot.Element);
		ConsoleSlot.Failed = !ConsoleSlot.Shown;
		DebugString(ConsoleSlot.Shown ? "UIHud: debug console shown\n" : "UIHud: debug console could not be shown\n");
		changed = ConsoleSlot.Shown;
		if (ConsoleSlot.Shown) {
			ConsoleSlot.Element->Raise();
		}
	}
	if (ConsoleSlot.Shown) {
		bool const bitmap_font = !Hud_Current_Input(true).Modern && Game_Font_Ready();
		changed |= ConsoleSlot.Element->Set_Font(bitmap_font);
		changed |= ConsoleSlot.Element->Update(Current_Frame(), layout);
	}
	return(changed);
}

}


void UIHudClass::Update(void)
{
	if (Match_On_Screen() && !Game_State_Readable()) {
		// A loading screen covers the match, so what the match before it showed comes down.
		if (Scen->IsReadingScenario && Shown_Count() > 0) {
			DebugString("UIHud: %d documents hidden for the loading screen\n", Shown_Count());
			Hide_All();
			Video_Mark_Overlay_Dirty();
		}
		return;
	}
	if (Match_On_Screen()) {
		Classic_View_Follow_Sidebar();
	}
	Watch_View_Update();
	Watch_Stats_Update();
	Watch_Hud_Update();
	bool const framework = Hud_Framework_On() && Match_On_Screen();
	bool const watching = Match_On_Screen() && Spectator_View_On();
	// The code draws the messages at one size only, so any other Message Size puts the message document up.
	bool const messages = Match_On_Screen() && Hud_Message_Size_Percent() != 100;
	bool const on = framework || watching || messages;
	bool changed = false;
	UIHudFrameType const frame = on ? Current_Frame() : UIHudFrameType();
	HudLayoutClass layout(on ? Hud_Current_Input(framework) : HudLayoutInput());
	bool bitmap_font = false;
	if (on) {
		Presenter.Drain();
		bitmap_font = !layout.Layout_Input().Modern && Game_Font_Ready();
	}

	for (size_t index = 0; index < std::size(Entries); index++) {
		UIHudSlot & slot = Slots[index];
		HudElementId const id = Entries[index].Id;
		char const * name = Hud_Element(id).Name;
		bool const wanted = (framework || (watching && (Hud_Element(id).Audience == HudAudience::SPECTATOR || id == HUD_TOOLTIP)) || (messages && id == HUD_MESSAGES))
			&& Hud_Kind(id, layout.Layout_Input().Modern) != HudKind::OLD
			&& Hud_Placement_Rule(id, layout.Layout_Input().Modern).Place != HudPlace::ABSENT && layout.Is_For_Viewer(id)
			&& (Entries[index].Wanted == nullptr || Entries[index].Wanted());
		if (!wanted) {
			if (slot.Shown) {
				UIShell.Hide_Hud(*slot.Element);
				DebugString("UIHud: %s hidden\n", name);
			}
			slot = UIHudSlot();
			continue;
		}

		if (!slot.Shown && !slot.Failed) {
			slot.Element = Entries[index].Make(Presenter);
			slot.Shown = UIShell.Show_Hud(*slot.Element);
			slot.Failed = !slot.Shown;
			DebugString(slot.Shown ? "UIHud: %s shown\n" : "UIHud: %s could not be shown\n", name);
			changed |= slot.Shown;

			// A document shown later stands over the earlier ones, so the table's later entries are raised over this one.
			for (size_t later = index + 1; slot.Shown && later < std::size(Entries); later++) {
				if (Slots[later].Shown) {
					Slots[later].Element->Raise();
				}
			}
		}
		if (slot.Shown) {
			// The look includes the parents' own: the classic credits fade and hide with the sidebar.
			HudElementSettings const look = layout.Look(id);
			changed |= slot.Element->Set_Font(bitmap_font);
			changed |= slot.Element->Set_Look(look.Visible, look.Opacity);
			changed |= slot.Element->Update(frame, layout);
		}
	}
	changed |= Update_Console(layout);
	if (changed) {
		Perf_Count(PERF_COUNT_HUD_CHANGES);
		Changed = true;
	}
}


int UIHudClass::Shown_Count(void) const
{
	int count = 0;
	for (UIHudSlot const & slot : Slots) {
		count += slot.Shown ? 1 : 0;
	}
	return(count);
}


std::vector<UIHudPart> UIHudClass::Debug_Console_Parts(void) const
{
	std::vector<UIHudPart> parts;
	if (!ConsoleSlot.Shown) {
		return(parts);
	}
	float const scale = Current_Frame().Scale;
	std::vector<Rml::Element *> pending{ConsoleSlot.Element->Document()};
	while (!pending.empty()) {
		Rml::Element * element = pending.back();
		pending.pop_back();
		for (int child = 0; child < element->GetNumChildren(); child++) {
			pending.push_back(element->GetChild(child));
		}
		Rml::Vector2f const size = element->GetBox().GetSize(Rml::BoxArea::Border);
		if (!element->GetId().empty() && size.x > 0.0f && size.y > 0.0f && element->IsVisible(true)) {
			Rml::Vector2f const at = element->GetAbsoluteOffset(Rml::BoxArea::Border);
			parts.push_back(UIHudPart{element->GetId(), Rect((int)std::lround(at.x / scale), (int)std::lround(at.y / scale), (int)std::lround(size.x / scale), (int)std::lround(size.y / scale))});
		}
	}
	return(parts);
}


bool UIHudClass::Is_Suspended(void) const
{
	return(SuspendDepth > 0);
}


void UIHudClass::Suspend(bool suspended)
{
	SuspendDepth = std::max(0, SuspendDepth + (suspended ? 1 : -1));
	Update();
	Video_Mark_Overlay_Dirty();
}


void UIHudClass::Present_Changes(void)
{
	for (UIHudSlot const & slot : Slots) {
		if (slot.Shown && slot.Element->Drawn()) {
			Perf_Count(PERF_COUNT_HUD_CHANGES);
			Changed = true;
		}
	}
	if (Changed) {
		Changed = false;
		Video_Mark_Overlay_Dirty();
	}
}


void UIHudClass::Execute(UIIntent const & intent)
{
	if (Match_On_Screen() && !Game_State_Readable()) {
		return;
	}
	for (UIHudSlot const & slot : Slots) {
		if (slot.Shown && slot.Element->Handle(intent)) {
			return;
		}
	}
	if (ConsoleSlot.Shown) {
		ConsoleSlot.Element->Handle(intent);
	}
}


bool UIHudClass::Replaces(char const * name) const
{
	for (size_t index = 0; index < std::size(Entries); index++) {
		if (Slots[index].Shown && std::string_view(Hud_Element(Entries[index].Id).Name) == name) {
			return(true);
		}
	}
	return(false);
}


void UIHudClass::Hide_All(void)
{
	for (UIHudSlot & slot : Slots) {
		if (slot.Shown) {
			UIShell.Hide_Hud(*slot.Element);
		}
		slot = UIHudSlot();
	}
	if (ConsoleSlot.Shown) {
		UIShell.Hide_Hud(*ConsoleSlot.Element);
	}
	ConsoleSlot = UIHudSlot();
}


void UIHudClass::Shutdown(void)
{
	Hide_All();
	GameFontReady = false;
}
