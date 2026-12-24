/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// [Options] ReportUpload=never sends nothing and asks nothing. A missing or empty ReportURL= uses the built-in receivers.

#pragma once


// Asks about the crash and hang folders the player has not answered for, then
// starts sending whatever is waiting. Called once, before the first menu.
void Report_Startup(void);

// Whether the settings let a report be sent at all, asked about or not.
bool Report_Is_Offered(void);

// Notes the out-of-sync report this seat just wrote, to ask about once the
// match is over.
void Report_Note_Desync(char const * sync_path);

// Shows the report window for this run's log, its out-of-sync files and its crash and freeze files. The player says what
// went wrong and sends the zip, copies it or opens its folder. Returns when he closes the window.
void Report_Problem(void);

// Asks about an out-of-sync report noted during the match that just ended,
// and about any hang the watchdog caught during it, then sends.
void Report_After_Match(void);

// Whether the reports the player chose to send have arrived or failed, and he has not been told.
bool Report_Result_Waiting(void);

// Shows whether the reports he chose to send arrived, unless their own window told him. Copy and Open Folder there give
// the zips that did not. Shows nothing while no result waits.
void Report_Tell_Result(void);
