/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "ui/uiscreen.h"

#include <vector>

class UIPresenterClass;
class UIShellClass;


class UIViewClass
{
	public:
		virtual ~UIViewClass(void) = default;

		virtual bool Prepare(UIShellClass & shell) = 0;
		virtual void Show(bool modal) = 0;
		virtual void Hide(void) = 0;
		virtual void Release(void) = 0;
		virtual void Sync(void) = 0;
		virtual bool Is_Shown(void) const = 0;
		virtual void Placed(void) {}

		// Does the view, shown beside the game, take the pointer where something of it is under the pointer?
		virtual bool Takes_Pointer(void) const { return(false); }

		// A mouse button went down anywhere in the window while the view is shown beside the game.
		virtual void Note_Press(void) {}

		// Turns the wheel over the view, shown beside the game. True when the view took it, so the game does not.
		virtual bool Take_Wheel(float delta) { (void)delta; return(false); }

		virtual float Reveal_Width(void) const { return(0.0f); }
		virtual void Reveal_To(float width) { (void)width; }
		virtual void Reveal_Done(void) {}

		virtual UIPresenterClass & Presenter(void) const = 0;
		// Makes the view one page of a tabbed Settings screen: the tab bar holds the offered tabs given, in their order,
		// and lights the tab (a UISettingsTab value). Views that are not tab pages ignore it.
		virtual void Set_Tab(int tab, std::vector<UISettingsTabEntry> const & bar) { (void)tab; (void)bar; }
		virtual char const * Name(void) const = 0;
};
