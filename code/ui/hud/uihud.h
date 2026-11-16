/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "hudlayout.h"
#include "ui/rml/rmlview.h"

#include <memory>
#include <string>
#include <vector>


// The picture the HUD is laid out for: its size in window pixels, and how many window pixels one pixel of the
// game's own frame covers (the interface scale). A document sizes its text and margins from Scale so that it
// matches what the code-drawn HUD draws at the same screen size.
struct UIHudFrameType
{
	int Width = 0;
	int Height = 0;
	float Scale = 1.0f;

	bool operator==(UIHudFrameType const &) const = default;
};


// One HUD element: an RmlUi document and the data model it shows. Adding an element means writing a subclass that
// binds its data, listing it in the Entries table of uihud.cpp, and writing the document. The element is also an entry
// of the HUD element table (hudlayout.h), which places it.
class UIHudElementClass : public UIRmlViewClass
{
	public:
		UIHudElementClass(UIPresenterClass & presenter, char const * document, char const * model);

		// Reads the game and sets the model variables whose value changed, placing the document where the layout puts
		// the element. Returns true when any changed, which is the only thing that makes the overlay draw again.
		virtual bool Update(UIHudFrameType const & frame, HudLayoutClass & layout) = 0;

		// Shows or hides the document and sets its opacity in percent. Returns true when either changed.
		bool Set_Look(bool visible, int opacity);

		// A HUD document never takes the keyboard focus from the game.
		virtual void Show(bool modal) override;
		virtual void Sync(void) override {}

	protected:
		virtual void Loaded(void) override;

		// Stores value in field and marks the model variable changed, unless it holds that value already.
		template<class T>
		bool Assign(T & field, T const & value, char const * variable)
		{
			if (field == value) {
				return(false);
			}
			field = value;
			Dirty({variable});
			return(true);
		}

	private:
		bool LookVisible = true;
		int LookOpacity = 100;
};


class UIHudClass
{
	public:
		// Shows or hides the elements for the state of the game, and updates their data. Called before each interface
		// pass.
		void Update(void);

		// Marks the overlay changed when an element's value changed since the last call. The draw calls it, so the
		// present that shows the change is the draw's own. A mark made earlier in the frame lets the message pump
		// present the old picture first, and that extra present waits for the display.
		void Present_Changes(void);

		// Is the element's document up, so that the code that drew the same thing leaves it out?
		bool Replaces(char const * name) const;

		void Shutdown(void);

	private:
		bool Changed = false;
};

extern UIHudClass UIHud;

std::unique_ptr<UIHudElementClass> UI_Hud_Make_Timers(UIPresenterClass & presenter);
