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
#include "dbgprint.h"
#include "globals.h"
#include "goptions.h"
#include "perfstat.h"
#include "shellmap.h"
#include "ui/uishell.h"
#include "video.h"

// windowsx.h defines macros with the names of these RmlUi Element methods.
#undef GetFirstChild
#undef GetNextSibling

#include <RmlUi/Core/ElementDocument.h>

#include <cmath>
#include <iterator>
#include <string_view>


UIHudClass UIHud;


std::string UI_Hud_Pixels(float frames, float scale)
{
	return(std::to_string((int)std::lround(frames * scale)) + "px");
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


// Every element the HUD shows as a document, in the order they are put up. An element with a Wanted function is up
// only while it returns true.
struct UIHudEntry
{
	HudElementId Id;
	std::unique_ptr<UIHudElementClass> (*Make)(UIPresenterClass &);
	bool (*Wanted)(void);
};

constexpr UIHudEntry Entries[] = {
	{ HUD_TIMERS, UI_Hud_Make_Timers, nullptr },
	{ HUD_FPS, UI_Hud_Make_Fps, UI_Hud_Fps_Wanted },
	{ HUD_COMMAND_BAR, UI_Hud_Make_Command_Bar, UI_Hud_Command_Bar_Wanted },
	{ HUD_BUILD_PANEL, UI_Hud_Make_Panel, UI_Hud_Panel_Wanted },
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

// A match is on screen: the game runs and it is not the title menu's battle.
bool Match_On_Screen(void)
{
	return(GameActive && !Shellmap_Running());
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

}


void UIHudClass::Update(void)
{
	bool const on = Options.HudFramework && Match_On_Screen();
	bool changed = false;
	UIHudFrameType const frame = on ? Current_Frame() : UIHudFrameType();
	HudLayoutClass layout(on ? Hud_Current_Input(true) : HudLayoutInput());
	if (on) {
		Presenter.Drain();
	}

	for (size_t index = 0; index < std::size(Entries); index++) {
		UIHudSlot & slot = Slots[index];
		HudElementId const id = Entries[index].Id;
		char const * name = Hud_Element(id).Name;
		bool const wanted = on && Hud_Kind(id, layout.Layout_Input().Modern) == HudKind::DOCUMENT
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
		}
		if (slot.Shown) {
			HudElementSettings const look = layout.Applied_Settings(id);
			changed |= slot.Element->Set_Look(look.Visible, look.Opacity);
			changed |= slot.Element->Update(frame, layout);
		}
	}
	if (changed) {
		Perf_Count(PERF_COUNT_HUD_CHANGES);
		Changed = true;
	}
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
	for (UIHudSlot const & slot : Slots) {
		if (slot.Shown && slot.Element->Handle(intent)) {
			return;
		}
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


void UIHudClass::Shutdown(void)
{
	for (UIHudSlot & slot : Slots) {
		if (slot.Shown) {
			UIShell.Hide_Hud(*slot.Element);
		}
		slot = UIHudSlot();
	}
}
