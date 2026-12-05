/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Holds the campaign list sizes in campaignlistrules.h to what the manual pages describe: the rows CampaignListSize
// allows with and without the summary, and the heights that follow from them.
//
// Needs no game data.

#include "campaignlistrules.h"

#include <cstdio>

namespace {

int Failures = 0;
int Checked = 0;


void Check(bool passed, char const * what)
{
	Checked++;
	if (!passed) {
		Failures++;
		std::printf("FAILED: %s\n", what);
	}
}


void Test_Rows(void)
{
	Check(CampaignListRules::Rows(7, true) == 7, "a size inside the limits is kept");
	Check(CampaignListRules::Rows(1, true) == 3, "a size below 3 is raised to 3");
	Check(CampaignListRules::Rows(30, true) == 14, "a size above 14 is held to 14 while the summary is shown");
	Check(CampaignListRules::Rows(30, false) == 18, "a size above 18 is held to 18 without the summary");
	Check(CampaignListRules::Rows(16, false) == 16, "16 rows fit without the summary");
	Check(CampaignListRules::Rows(16, true) == 14, "16 rows do not fit with the summary");
}


void Test_Heights(void)
{
	Check(CampaignListRules::List_Height(0, true) == 84, "an unset size keeps the screen's own list");
	Check(CampaignListRules::List_Height(7, true) == 100, "seven rows of 14 and a border of 2");
	Check(CampaignListRules::Dialog_Height(84, false) == 243, "the screen's own list keeps the screen's own dialog");
	Check(CampaignListRules::Dialog_Height(100, false) == 259, "a taller list makes the dialog as much taller");
	Check(CampaignListRules::Dialog_Height(84, true) == 297, "room for the summary adds its height");
}

}


int main(void)
{
	Test_Rows();
	Test_Heights();

	std::printf("%d of %d checks passed\n", Checked - Failures, Checked);
	return(Failures == 0 ? 0 : 1);
}
