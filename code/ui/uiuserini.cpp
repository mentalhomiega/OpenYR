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
#include "ui/uiuserini.h"


bool UI_User_Ini_Load(CCINIClass & ini, char const * name)
{
	ini.Clear();
	CDFileClass file(name);
	return(file.Is_Available() && ini.Load(file, false) != 0);
}


bool UI_User_Ini_Save(CCINIClass const & ini, char const * name)
{
	return(ini.Save_Replacing(name, false));
}
