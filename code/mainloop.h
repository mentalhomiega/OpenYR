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
 ***                            Confidential - Westwood Studios                              ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Commando                                                     *
 *                                                                                             *
 *                     $Archive:: /Commando/Code/Commando/mainloop.h                          $*
 *                                                                                             *
 *                      $Author:: Denzil_l                                                    $*
 *                                                                                             *
 *                     $Modtime:: 10/18/01 6:21p                                              $*
 *                                                                                             *
 *                    $Revision:: 4                                                           $*
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#pragma once

#include "keyboard.h"

bool Main_Loop(void);
void Rounding_Test_Set(char const * mode);
double Game_Frame_Milliseconds(void);
double Pacing_Target_Milliseconds(void);
// Lengthens every network game frame of this copy, for an autotest; 0 restores it.
void Pacing_Set_Extra(double milliseconds);
void Pacing_Probe_Start(void);
void Pacing_Probe_Report(char const * name);
void Keyboard_Process(KeyNumType & input);
void Remember_Render_Coords(void);
void Render_While_Waiting(void);
void Multiplayer_Debug_Print(bool noframecheck);
