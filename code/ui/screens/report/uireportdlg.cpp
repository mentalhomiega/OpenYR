/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "ui/screens/report/uireport.h"
#include "ui/uienginehost.h"
#include "ui/uiview.h"

#include <utility>


void UI_Report_Dialog(UIReportState state, UIReportServiceClass & service)
{
	UIReportPresenterClass presenter(std::move(state), service);
	std::unique_ptr<UIViewClass> view = UI_Report_View(presenter);
	UI_Run_Modal(*view);
}
