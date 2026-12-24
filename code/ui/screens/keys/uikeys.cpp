/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "ui/screens/keys/uikeys.h"

#include "keybindings.h"
#include "ui/rml/rmlview.h"
#include "ui/screens/keyboard/uikeyboard.h"

#include <utility>


std::vector<UIKeysRow> UI_Keys_Rows(UIKeyboardState const & keyboard)
{
	std::vector<UIKeysRow> rows;
	int group = -1;
	for (UIHotkeyRow const & command : keyboard.Rows) {
		if (command.Slot0.empty() && command.Slot1.empty()) {
			continue;
		}
		int const category = keyboard.Commands[command.Command].Category;
		if (category != group) {
			group = category;
			rows.push_back({Hotkey_Category_Name((HotkeyCategory)category), "", "", true});
		}
		rows.push_back({command.Name, command.Slot0, command.Slot1, false});
	}
	return(rows);
}


UIKeysPresenterClass::UIKeysPresenterClass(std::vector<UIKeysRow> rows) :
	Rows(std::move(rows))
{
}


void UIKeysPresenterClass::Execute(UIIntent const & intent)
{
	if (intent.Name == "close" || intent.Name == "ok" || intent.Name == "cancel") {
		Result = UI_RESULT_ACCEPTED;
	}
}


namespace
{

class UIKeysViewClass : public UIRmlViewClass
{
	public:
		explicit UIKeysViewClass(UIKeysPresenterClass & presenter) :
			UIRmlViewClass(presenter, "keys.rml", "keys"),
			Data(presenter)
		{
		}

		// The bindings cannot change while the window is up.
		virtual void Sync(void) override {}

	protected:
		virtual bool Bind(Rml::DataModelConstructor & model) override
		{
			Rml::StructHandle<UIKeysRow> row = model.RegisterStruct<UIKeysRow>();
			if (!row) {
				return(false);
			}
			row.RegisterMember("name", &UIKeysRow::Name);
			row.RegisterMember("primary", &UIKeysRow::Primary);
			row.RegisterMember("secondary", &UIKeysRow::Secondary);
			row.RegisterMember("heading", &UIKeysRow::Heading);
			return(model.RegisterArray<std::vector<UIKeysRow>>() && model.Bind("rows", &Data.Rows));
		}

	private:
		UIKeysPresenterClass & Data;
};

}


std::unique_ptr<UIViewClass> UI_Keys_View(UIKeysPresenterClass & presenter)
{
	return(std::make_unique<UIKeysViewClass>(presenter));
}
