/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <algorithm>


/*
 * The size of the campaign list screen, in the screen's own units, which depends on numbers only, so a test can run it on
 * its own. The screen's list is 84 units high and its dialog 243.
 */
namespace CampaignListRules
{
	constexpr int ROW_HEIGHT = 14;
	constexpr int LIST_BORDER = 2;
	constexpr int STOCK_LIST_HEIGHT = 84;
	constexpr int STOCK_DIALOG_HEIGHT = 243;
	constexpr int SUMMARY_HEIGHT = 54;
	constexpr int MIN_ROWS = 3;

	// The rows the list shows with CampaignListSize (Ares): at least 3, and at most 14 while the summary is shown or 18
	// without it. A size of 0 stands for a file that does not set it.
	inline int Rows(int requested, bool show_summary)
	{
		return(std::clamp(requested, MIN_ROWS, show_summary ? 14 : 18));
	}

	// The height of the list for that many rows, or the screen's own height for a size of 0.
	inline int List_Height(int requested, bool show_summary)
	{
		return(requested <= 0 ? STOCK_LIST_HEIGHT : Rows(requested, show_summary) * ROW_HEIGHT + LIST_BORDER);
	}

	// The height of the dialog around a list of that height, with room under the difficulty for a campaign's summary
	// when one is shown.
	inline int Dialog_Height(int list_height, bool summary_room)
	{
		return(STOCK_DIALOG_HEIGHT + (list_height - STOCK_LIST_HEIGHT) + (summary_room ? SUMMARY_HEIGHT : 0));
	}
}
