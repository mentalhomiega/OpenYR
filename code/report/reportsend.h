/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// [Options] ReportUpload=never turns all of it off. A missing or empty ReportURL= uses the default receiver.

#pragma once


// Asks about the crash and hang folders the player has not answered for, then
// starts sending whatever is waiting. Called once, before the first menu.
void Report_Startup(void);

// Notes the out-of-sync report this seat just wrote, to ask about once the
// match is over.
void Report_Note_Desync(char const * sync_path);

// Puts this run's log, its out-of-sync files and its crash and freeze files in one zip in the user folder's Reports
// folder, copies that file to the clipboard and tells the player how to hand it over. Nothing is sent.
void Report_Save_For_Player(void);

// Asks about an out-of-sync report noted during the match that just ended,
// and about any hang the watchdog caught during it, then sends.
void Report_After_Match(void);

// Whether the reports the player chose to send have arrived or failed, and he has not been told.
bool Report_Result_Waiting(void);

// Tells the player whether the reports he chose to send arrived, or where they are kept. Says nothing
// while no result waits.
void Report_Tell_Result(void);
