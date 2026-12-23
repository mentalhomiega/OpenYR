/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "ui/screens/credits/uicredits.h"
#include "ui/uienginehost.h"
#include "ui/uitheme.h"
#include "ui/uiview.h"

#include <fstream>
#include <iterator>


bool UI_Credits_Dialog(bool original, bool enabled)
{
	std::ifstream file(UI_Theme_Base_Directory() + "credits.ini", std::ios::binary);
	std::string const text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

	std::vector<UICreditsRow> rows = UI_Credits_Parse(text);
	if (rows.empty()) {
		rows.push_back(UICreditsRow{"OpenYR", true, false});
	}

	UICreditsPresenterClass presenter(std::move(rows));
	presenter.Original = original;
	presenter.OriginalEnabled = enabled;
	std::unique_ptr<UIViewClass> view = UI_Credits_View(presenter);
	UI_Run_Modal(*view);
	return(presenter.PlayOriginal);
}
