/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "ccini.h"
#include "cdfile.h"
#include "dbgprint.h"
#include "language/language.h"
#include "msgbox.h"
#include "ui/uiuserfile.h"
#include "ui/uiuserini.h"


bool UI_User_Ini_Load(CCINIClass & ini, char const * name)
{
	ini.Clear();
	{
		CDFileClass file(name);
		if (!file.Is_Available()) {
			return(false);
		}
		if (ini.Load(file, false) != 0) {
			return(true);
		}
	}

	std::string const path = CDFileClass::Write_Path_For(name);
	std::string const aside = UI_User_File_Keep_Unreadable(path);
	DebugString("%s is no INI file%s%s\n", path.c_str(), aside.empty() ? "" : "; it is kept as ", aside.c_str());
	return(false);
}


bool UI_User_Ini_Save(CCINIClass const & ini, char const * name)
{
	return(ini.Save_Replacing(name, false));
}


void UI_User_Ini_Tell_Unsaved(char const * name)
{
	std::string const text = "This file could not be saved, so the changes last until the game closes:\n" + CDFileClass::Write_Path_For(name)
		+ "\nCheck that the folder can be written to and that the disk has space.";
	WWMessageBox().Process(text.c_str(), TXT_OK);
}
