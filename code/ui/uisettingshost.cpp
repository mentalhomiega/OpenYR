/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "ui/uisettingshost.h"

#include "settingregistry.h"

#include <algorithm>


std::vector<UISettingsTabEntry> UI_Settings_Tab_Bar(std::span<SettingPage const> pages, unsigned offered)
{
	std::vector<UISettingsTabEntry> const all = {
		{ UI_TAB_GAME, "game", "Game" },
		{ UI_TAB_DISPLAY, "display", "Display" },
		{ UI_TAB_GRAPHICS, "graphics", "Graphics" },
		{ UI_TAB_INTERFACE, "interface", "Interface" },
		{ UI_TAB_AUDIO, "audio", "Audio" },
		{ UI_TAB_KEYBOARD, "keyboard", "Keyboard" },
		{ UI_TAB_ACCESSIBILITY, "accessibility", "Accessibility" },
	};

	std::vector<UISettingsTabEntry> bar;
	for (UISettingsTabEntry const & entry : all) {
		if ((offered & UI_Tab_Bit(entry.Tab)) != 0) {
			bar.push_back(entry);
		}
	}
	for (int index = 0; index < (int)pages.size(); index++) {
		int const tab = UI_Settings_Declared_Tab(index);
		if ((offered & UI_Tab_Bit(tab)) != 0) {
			bar.push_back({ tab, pages[index].Id, pages[index].Label, pages[index].DebugOnly });
		}
	}
	if ((offered & UI_Tab_Bit(UI_TAB_MODS)) != 0) {
		bar.push_back({ UI_TAB_MODS, "mods", "Mods" });
	}
	return(bar);
}


UISettingsHostPresenterClass::UISettingsHostPresenterClass(std::vector<UISettingsPageClass> pages, std::vector<UIPresenterClass *> presenters, std::vector<UISettingsTabEntry> bar, UISettingsTab first, std::function<bool(void)> debug_on) :
	Pages(std::move(pages)),
	Presenters(std::move(presenters)),
	Bar(std::move(bar)),
	Debug_On(std::move(debug_on))
{
	unsigned offered = 0;
	for (UISettingsTabEntry const & entry : Bar) {
		offered |= UI_Tab_Bit(entry.Tab);
	}
	Offer_Tabs(offered);
	for (UIPresenterClass * presenter : Presenters) {
		presenter->Offer_Tabs(offered);
	}

	int const index = Index_Of(first);
	if (index >= 0) {
		Current = index;
	}
	if (!Pages.empty()) {
		Retab_Pages(Pages[Current].Tab);
	}
}


void UISettingsHostPresenterClass::Execute(UIIntent const & intent)
{
	(void)intent;
}


void UISettingsHostPresenterClass::Refresh(void)
{
	for (UIPresenterClass * presenter : Presenters) {
		presenter->Refresh();
	}
}


// Each page drains its own queue, so an intent typed on a page reaches that page's presenter. A tab request
// moves to the page at once; a page that ends the screen ends it for all of them.
void UISettingsHostPresenterClass::Drain(void)
{
	for (UIPresenterClass * presenter : Presenters) {
		if (Result.has_value()) {
			break;
		}
		presenter->Drain();

		if (presenter->Tab_Request != UI_TAB_NONE) {
			UISettingsTab const tab = presenter->Tab_Request;
			presenter->Tab_Request = UI_TAB_NONE;
			Show_Tab(tab);
		}
		if (presenter->Result.has_value() && !Result.has_value()) {
			Finish(presenter);
		}
	}

	// Debug mode switched on or off on the Game page shows or hides the Debug tab at once.
	if (Debug_On && Debug_On() != Debug_Shown && !Pages.empty()) {
		Retab_Pages(Pages[Current].Tab);
	}
}


void UISettingsHostPresenterClass::Enter_Current(void)
{
	if (Current >= 0 && Current < (int)Pages.size() && Pages[Current].Enter) {
		Pages[Current].Enter();
	}
}


void UISettingsHostPresenterClass::Show_Tab(UISettingsTab tab)
{
	int const next = Index_Of(tab);
	if (next < 0 || next == Current || (Load_Page && !Load_Page(*Pages[next].View))) {
		return;
	}

	Pages[Current].View->Hide();
	Current = next;
	Retab_Pages(tab);
	Enter_Current();
	Pages[Current].View->Sync();
	Pages[Current].View->Show(true);
}


int UISettingsHostPresenterClass::Index_Of(UISettingsTab tab) const
{
	int index = -1;
	for (int page = 0; page < (int)Pages.size(); page++) {
		if (Pages[page].Tab == tab) {
			index = page;
		}
	}
	return(index);
}


void UISettingsHostPresenterClass::Retab_Pages(UISettingsTab tab)
{
	Debug_Shown = !Debug_On || Debug_On();
	std::vector<UISettingsTabEntry> shown;
	for (UISettingsTabEntry const & entry : Bar) {
		if (Debug_Shown || !entry.DebugOnly) {
			shown.push_back(entry);
		}
	}
	for (UISettingsPageClass const & page : Pages) {
		page.View->Set_Tab((int)tab, shown);
	}
}


// The page that ended the screen has applied or dropped its own values already, so the others do the same.
void UISettingsHostPresenterClass::Finish(UIPresenterClass * source)
{
	bool const accepted = (*source->Result == UI_RESULT_ACCEPTED);
	UIIntent intent;
	intent.Name = accepted ? "ok" : "cancel";
	for (UIPresenterClass * presenter : Presenters) {
		if (presenter != source && !presenter->Result.has_value()) {
			presenter->Execute(intent);
		}
	}
	Result = source->Result;
}


UISettingsHostViewClass::UISettingsHostViewClass(UISettingsHostPresenterClass & presenter) :
	Host(presenter)
{
}


bool UISettingsHostViewClass::Prepare(UIShellClass & shell)
{
	Host.Load_Page = [this, &shell](UIViewClass & view) { return(Load(shell, view)); };
	return(Load(shell, Shown_View()));
}


bool UISettingsHostViewClass::Load(UIShellClass & shell, UIViewClass & view)
{
	if (std::find(Loaded.begin(), Loaded.end(), &view) != Loaded.end()) {
		return(true);
	}
	if (!view.Prepare(shell)) {
		view.Release();
		return(false);
	}
	Loaded.push_back(&view);
	return(true);
}


void UISettingsHostViewClass::Show(bool modal)
{
	Host.Enter_Current();
	Shown_View().Show(modal);
}


void UISettingsHostViewClass::Hide(void)
{
	Shown_View().Hide();
}


void UISettingsHostViewClass::Release(void)
{
	Host.Load_Page = nullptr;
	for (UIViewClass * view : Loaded) {
		view->Release();
	}
	Loaded.clear();
}


void UISettingsHostViewClass::Sync(void)
{
	Shown_View().Sync();
}


bool UISettingsHostViewClass::Is_Shown(void) const
{
	return(Shown_View().Is_Shown());
}


void UISettingsHostViewClass::Placed(void)
{
	Shown_View().Placed();
}


float UISettingsHostViewClass::Reveal_Width(void) const
{
	return(Shown_View().Reveal_Width());
}


void UISettingsHostViewClass::Reveal_To(float width)
{
	Shown_View().Reveal_To(width);
}


void UISettingsHostViewClass::Reveal_Done(void)
{
	Shown_View().Reveal_Done();
}


UIViewClass & UISettingsHostViewClass::Shown_View(void) const
{
	return(*Host.Pages_Of_Host()[Host.Current_Index()].View);
}
