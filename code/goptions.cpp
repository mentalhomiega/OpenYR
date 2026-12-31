/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2025 Electronic Arts Inc.
 * Copyright 2026 OpenTS contributors
 *
 * Contains material derived from Electronic Arts source code.
 * Modified by OpenTS contributors, 2026.
 * EA's GPLv3 Section 7 additional terms and supplemental warranty
 * disclaimers apply; see LICENSE.md.
 ******************************************************************************/

/* $Header: /counterstrike/GOPTIONS.CPP 6     3/15/97 7:18p Steve_tall $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : OPTIONS.CPP                                                  *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : June 8, 1994                                                 *
 *                                                                                             *
 *                  Last Update : July 27, 1995 [JLB]                                          *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 *   OptionsClass::Process -- Handles all the options graphic interface.                       *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "always.h"

#include "goptions.h"

#include "_keyboar.h"
#include "_map.h"
#include "_xmouse.h"
#include "data.h"
#include "language/language.h"
#include "report/reportsend.h"
#include "restate.h"
#include "scenario.h"
#include "session.h"
#include "ui/screens/abort/uiabort.h"
#include "ui/screens/gameopt/uigameopt.h"


/// <summary>
/// Displays the in game options dialog.
/// This routine is used by the special dialog handler when the player calls up the options
/// screen. Which dialog appears depends on the kind of game in progress. Game input stays
/// locked out for as long as the dialog is up. The mission briefing is a window opened from
/// the menu in the modern menu style, and a page shown on the way out in the classic one.
/// </summary>
void Game_Options_Dialog(void)
{
	IgnoreInput = true;
	Keyboard->Clear();

	// The report window needs the screen to itself, and the menu it was opened from comes back after it. So does the modern
	// briefing; the original one leads back into the mission.
	UIGameOptionsChoice choice = UI_Game_Options_Dialog();
	while (choice == UI_GAME_OPTIONS_REPORT || (choice == UI_GAME_OPTIONS_BRIEFING && !Options.IsClassicMenus)) {
		if (choice == UI_GAME_OPTIONS_REPORT) {
			Report_Problem();
		} else {
			Restate_Mission(Scen);
		}
		choice = UI_Game_Options_Dialog();
	}

	switch (choice) {
		case UI_GAME_OPTIONS_CONTROLS:
			SpecialDialog = SDLG_SETTINGS;
			break;

		case UI_GAME_OPTIONS_ABORT:
			SpecialDialog = SDLG_ABORT;
			break;

		default:
			// Settings changed in game, such as a volume, are kept when the menu closes.
			Options.Save_Settings();
			break;
	}

	Keyboard->Clear();

	if (choice == UI_GAME_OPTIONS_BRIEFING) {
		Restate_Mission(Scen);
	}

	IgnoreInput = Scen->IsInputLocked;

	if (choice == UI_GAME_OPTIONS_LOAD) {
		if (MouseCursor->Is_Hidden() == false && Scen->IsInputLocked == 1) {
			Hide_Mouse();
		} else if (MouseCursor->Is_Hidden() == true && Scen->IsInputLocked == 0) {
			Show_Mouse();
		}
	}

	// A match against other machines went on drawing under the menu, and a whole redraw would hold every player up.
	if (Session.Type == GAME_NORMAL || Session.Type == GAME_SKIRMISH) {
		Map.Flag_To_Redraw(GS_REDRAW_ALL);
	}
}


int Network_Quality_Text_ID(NetTiming::ConnectionQuality quality)
{
	switch (quality) {
		case NetTiming::ConnectionQuality::Fast: return(TXT_BEST_CONNECTION);
		case NetTiming::ConnectionQuality::Normal: return(TXT_GOOD_CONNECTION);
		case NetTiming::ConnectionQuality::Poor: return(TXT_POOR_CONNECTION);
		case NetTiming::ConnectionQuality::Bad: return(TXT_WORST_CONNECTION);
	}
	return(TXT_WORST_CONNECTION);
}


/// <summary>
/// Displays the abort mission dialog and waits for an answer.
/// This routine is used by the special dialog handler when the player asks to abandon or
/// surrender the mission. It does not return until the player has settled on one of the
/// choices offered.
/// </summary>
/// <returns>What the player chose.</returns>
UIAbortChoice Abort_Dialog(void)
{
	return(UI_Abort_Dialog());
}
