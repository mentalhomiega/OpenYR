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
#include "csf.h"
#include "msgbox.h"
#include "ui/screens/stats/uistatspage.h"
#include "ui/uienginehost.h"
#include "ui/uishell.h"
#include "ui/uistats.h"
#include "ui/uiview.h"


void UI_Stats_Page_Dialog(void)
{
	while (true) {
		std::string const key = UI_Stats_Scope_Key();
		UIStatsPagePresenterClass presenter(UI_Stats_Page_Build(UI_Stats().Scope(key), UI_Stats_Scope_Name(), UI_Stats_Load_Notice()));
		std::unique_ptr<UIViewClass> view = UI_Stats_Page_View(presenter);

		UIResult const result = UIShell.Run_Modal(*view, UI_Service_Title);
		if (result != UI_RESULT_ACCEPTED || presenter.Choice != UI_STATS_PAGE_RESET) {
			return;
		}

		std::string const question = "Reset the statistics of " + UI_Stats_Scope_Name() + "? The figures on this page are forgotten and cannot be brought back.";
		std::string const yes = StringTable.Find_UTF8("GUI:Yes", "Yes");
		std::string const no = StringTable.Find_UTF8("GUI:No", "No");
		if (WWMessageBox()._Process(question.c_str(), 1, yes.c_str(), no.c_str(), NULL) == 0) {
			UI_Stats_Reset();
		}
	}
}
