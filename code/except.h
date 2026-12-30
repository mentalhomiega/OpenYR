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

/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                     $Archive:: /Commando/Code/wwlib/Except.h                               $*
 *                                                                                             *
 *                      $Author:: Steve_t                                                     $*
 *                                                                                             *
 *                     $Modtime:: 2/07/02 12:28p                                              $*
 *                                                                                             *
 *                    $Revision:: 6                                                           $*
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#pragma once

#if defined(_WIN32)

#include "win.h"

#include <sal.h>

// Posted to the main window so that a requested test fault happens inside window procedure
// dispatch, which the operating system unwinds differently from an ordinary call.
#define WM_EXCEPTION_TEST (WM_APP + 0x54)

// Exception codes OpenTS raises itself. Routing an engine error through RaiseException rather
// than reporting it in place is what gives the handler a genuine machine context to dump: a
// terminate or pure call handler is entered with none.
#define EXCEPTION_OPENTS_FATAL				0xE0545301
#define EXCEPTION_OPENTS_TERMINATE			0xE0545302
#define EXCEPTION_OPENTS_PURECALL			0xE0545303
#define EXCEPTION_OPENTS_INVALID_PARAMETER	0xE0545304
#define EXCEPTION_OPENTS_STALL				0xE0545305

#else

#define _Printf_format_string_

#endif

void Install_Exception_Handler(void);

// The command line switch of the copy of the game that writes a minidump.
#define EXCEPTION_DUMP_WRITER_SWITCH " -DUMPWRITER="

// A stalled or crashed game starts a second copy of itself to write its minidump. In that copy this writes the file and ends the
// process; in any other it returns at once.
void Exception_Run_Dump_Writer(void);
void Exception_Register_Log_File(char const * path);
bool Describe_Code_Address(void const * address, char * buffer, unsigned size);

#if defined(_WIN32)

// Hooks for the hang watchdog. A stall is captured in this order: refresh the module table, open and
// capture the threads (stallcapture.h; the only time any thread is suspended, and it allocates nothing),
// write a report of raw addresses, then take the symbol lock, write the report again with symbols, and write
// the dump. Everything up to the raw report allocates no heap memory.
struct StallCaptureType;
void Exception_Refresh_Module_Table(void);
bool Exception_Stall_Lock(unsigned wait_milliseconds);
void Exception_Stall_Unlock(void);
bool Exception_Describe_Stall(StallCaptureType const * capture, ULONGLONG busy_milliseconds,
			ULONGLONG stalled_milliseconds, bool symbols, char * text, unsigned size);
bool Exception_Create_Stall_Folder(char * folder, unsigned folder_size);
bool Exception_Write_Stall_Report(char const * folder, char const * text, char const * status);
bool Exception_Write_Stall_Dump(char const * folder, char * status, unsigned status_size, DWORD * error);

#endif

void Exception_Set_Test_Mode(char const * mode);
void Exception_Run_Immediate_Test(void);
void Exception_Run_Post_Window_Test(void);
void Exception_Wndproc_Test_Fault(void);

void Fatal(_Printf_format_string_ char const * message, ...);
