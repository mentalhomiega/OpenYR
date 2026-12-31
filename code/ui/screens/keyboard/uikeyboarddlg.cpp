/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "_command.h"
#include "_deploymentconfig.h"
#include "_ui.h"
#include "cdfile.h"
#include "command.h"
#include "deploymentconfig.h"
#include "globals.h"
#include "goptions.h"
#include "init.h"
#include "keybindings.h"
#include "keyboard.h"
#include "language/language.h"
#include "msgbox.h"
#include "ownrdraw.h"
#include "rawfile.h"
#include "ui/screens/keyboard/uikeyboard.h"
#include "ui/uienginehost.h"
#include "ui/uishell.h"
#include "ui/uiuserini.h"
#include "ui/uiview.h"
#include "vector.h"

#include <algorithm>


namespace
{

class UIKeyboardEngineServiceClass : public UIKeyboardServiceClass
{
	public:
		virtual std::string Key_Name(int key) override
		{
			return(Build_Hotkey_String((KeyNumType)key));
		}

		virtual bool Confirm(void) override
		{
			return(WWMessageBox()._Process(TXT_RESET_HOTKEYS, 1, TXT_YES, TXT_NO, TXT_NONE, false) == 0);
		}

		virtual std::vector<HotkeyEntry> Defaults(int scheme) override
		{
			return(Scheme_Hotkeys((KeyboardScheme)scheme));
		}

		virtual void Save(HotkeyFile const & keys, bool minimap_right_click) override
		{
			HotkeyBindings = keys.Entries;
			HotkeyScheme = keys.Scheme;
			HotkeyDoublePressMs = keys.DoublePressMs;
			HotkeyHoldMs = keys.HoldMs;
			Apply_Hotkeys();
			if (!Save_Hotkeys()) {
				UI_User_Ini_Tell_Unsaved(DeploymentConfig.KeyboardFile.c_str());
			}
			if (Options.MinimapRightClick != minimap_right_click) {
				Options.MinimapRightClick = minimap_right_click;
				Options.Save_Settings();
			}
		}

		virtual std::string Export(HotkeyFile const & keys) override
		{
			std::string const path = CDFileClass::Write_Path_For(UI_KEYBOARD_SHARED_FILE);
			if (RawFileClass(path.c_str()).Is_Available()) {
				std::string const question = std::string("Replace ") + UI_KEYBOARD_SHARED_FILE + "?";
				if (WWMessageBox()._Process(question.c_str(), 1, TXT_YES, TXT_NO, TXT_NONE, false) != 0) {
					return(std::string());
				}
			}
			return(Export_Hotkeys(path.c_str(), keys) ? "Exported to " + path : "The file could not be written: " + path);
		}

		virtual std::string Import(HotkeyFile & keys) override
		{
			return(Import_Hotkeys(CDFileClass::Write_Path_For(UI_KEYBOARD_SHARED_FILE).c_str(), keys));
		}
};

UIKeyboardEngineServiceClass _Service;

}


UIKeyboardServiceClass & UI_Keyboard_Service(void)
{
	return(_Service);
}


void UI_Keyboard_State(UIKeyboardState & state)
{
	state = UIKeyboardState();

	for (int index = 0; index < AllCommands.Count(); index++) {
		CommandClass const * command = AllCommands[index];
		if (!command->Is_Listed()) {
			continue;
		}

		UIHotkeyCommand entry;
		entry.Name = command->Get_Unique_Name();
		char const * display = command->Get_Display_Name();
		entry.Display = (display != NULL && display[0] != '\0') ? display : entry.Name;
		char const * description = command->Get_Description();
		entry.Description = (description != NULL) ? description : "";
		entry.Category = (int)Hotkey_Category_Of(entry.Name);
		// The cheats only work in debug mode, so they are only listed then.
		if (entry.Category == HOTKEY_CATEGORY_DEBUG && !Options.DebugMode) {
			continue;
		}
		state.Commands.push_back(entry);
	}
	std::stable_sort(state.Commands.begin(), state.Commands.end(), [](UIHotkeyCommand const & a, UIHotkeyCommand const & b) {
		return(a.Category < b.Category || (a.Category == b.Category && stricmp(a.Display.c_str(), b.Display.c_str()) < 0));
	});

	state.Categories.push_back("All");
	for (int category = 0; category < HOTKEY_CATEGORY_COUNT; category++) {
		if (category == HOTKEY_CATEGORY_DEBUG && !Options.DebugMode) {
			continue;
		}
		state.Categories.push_back(Hotkey_Category_Name((HotkeyCategory)category));
	}

	state.Bindings = HotkeyBindings;
	state.Scheme = (int)HotkeyScheme;
	state.DoublePressMs = HotkeyDoublePressMs;
	state.HoldMs = HotkeyHoldMs;
	state.MinimapRightClick = Options.MinimapRightClick;
}


std::unique_ptr<UIKeyboardPresenterClass> UI_Keyboard_New_Presenter(void)
{
	UIKeyboardState state;
	UI_Keyboard_State(state);
	return(std::make_unique<UIKeyboardPresenterClass>(UI_Keyboard_Service(), state));
}


void UI_Keyboard_Dialog(void)
{
	std::unique_ptr<UIKeyboardPresenterClass> presenter = UI_Keyboard_New_Presenter();
	std::unique_ptr<UIViewClass> view = UI_Keyboard_View(*presenter);

	UI_Run_Modal(*view);
}
