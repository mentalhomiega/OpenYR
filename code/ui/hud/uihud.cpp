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

#include <iterator>
#include <string_view>


UIHudClass UIHud;


UIHudElementClass::UIHudElementClass(UIPresenterClass & presenter, char const * document, char const * model) :
	UIRmlViewClass(presenter, document, model)
{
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
		virtual void Execute(UIIntent const &) override {}
		virtual void Refresh(void) override {}
};


// Every element the HUD shows as a document, in the order they are put up.
struct UIHudEntry
{
	HudElementId Id;
	std::unique_ptr<UIHudElementClass> (*Make)(UIPresenterClass &);
};

constexpr UIHudEntry Entries[] = {
	{ HUD_TIMERS, UI_Hud_Make_Timers },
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
	bool const wanted = Options.HudFramework && Match_On_Screen();
	bool changed = false;
	UIHudFrameType const frame = wanted ? Current_Frame() : UIHudFrameType();
	HudLayoutClass layout(wanted ? Hud_Current_Input(true) : HudLayoutInput());

	for (size_t index = 0; index < std::size(Entries); index++) {
		UIHudSlot & slot = Slots[index];
		HudElementId const id = Entries[index].Id;
		char const * name = Hud_Element(id).Name;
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
	if (Changed) {
		Changed = false;
		Video_Mark_Overlay_Dirty();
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
