/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "_ui.h"
#include "ui/screens/waitbox/uiwaitbox.h"
#include "ui/rml/rmlview.h"

#include <RmlUi/Core/Context.h>
#include <RmlUi/Core/ElementDocument.h>
#include "ui/uishell.h"
#include "ui/uiview.h"


UIWaitBoxClass::UIWaitBoxClass(void) = default;


UIWaitBoxClass::~UIWaitBoxClass(void)
{
	Hide();
}


bool UIWaitBoxClass::Show(char const * text, bool bar, bool clear, bool caption, bool game_font)
{
	Hide();

	Presenter = std::make_unique<UIWaitBoxPresenterClass>((text != NULL) ? text : "", bar);
	Presenter->Clear = clear;
	Presenter->Caption = caption;
	Presenter->GameFont = game_font;
	View = UI_Wait_Box_View(*Presenter);

	if (!UIShell.Show_Modeless(*View)) {
		View.reset();
		Presenter.reset();
		return(false);
	}
	return(true);
}


void UIWaitBoxClass::Set_Text(char const * text)
{
	if (View != nullptr) {
		Presenter->Text = (text != NULL) ? text : "";
		View->Sync();
		UIShell.Refresh();
	}
}


void UIWaitBoxClass::Set_Fraction(double fraction)
{
	if (View != nullptr) {
		Presenter->Set_Fraction(fraction);
		View->Sync();
		UIShell.Refresh();
	}
}


void UIWaitBoxClass::Set_Step(char const * text, double fraction)
{
	if (View != nullptr) {
		Presenter->Text = (text != NULL) ? text : "";
		Presenter->Set_Fraction(fraction);
		View->Sync();
		UIShell.Refresh();
	}
}


void UIWaitBoxClass::Hide(void)
{
	if (View != nullptr) {
		UIShell.Hide_Modeless(*View);
		View.reset();
		Presenter.reset();
	}
}


bool UIWaitBoxClass::Is_Shown(void) const
{
	return(View != nullptr);
}


/// <summary>
/// Measures the box's panel against the window, for a test that checks where the notice sits.
/// </summary>
/// <param name="top">Set to the window row the panel starts on.</param>
/// <param name="bottom">Set to the window row below the panel's last.</param>
/// <param name="height">Set to the window's height in rows.</param>
/// <param name="bar">Set to whether the panel holds a progress bar.</param>
/// <returns>bool; Is the box shown with a panel?</returns>
bool UIWaitBoxClass::Panel_Rows(int & top, int & bottom, int & height, bool & bar) const
{
	Rml::ElementDocument * document = (View != nullptr) ? View->Document() : nullptr;
	Rml::Element * panel = (document != nullptr) ? document->GetElementById("reveal") : nullptr;
	if (panel == nullptr || document->GetContext() == nullptr) {
		return(false);
	}

	top = (int)panel->GetAbsoluteOffset(Rml::BoxArea::Border).y;
	bottom = top + (int)panel->GetBox().GetSize(Rml::BoxArea::Border).y;
	height = document->GetContext()->GetDimensions().y;
	Rml::Element * progress = document->GetElementById("bar");
	bar = progress != nullptr && progress->IsVisible();
	return(true);
}
