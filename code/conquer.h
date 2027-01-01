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

#pragma once

#include "crate.hh"
#include "land.hh"
#include "rtti.hh"
#include "source.hh"
#include "speed.hh"
#include "theater.hh"
#include "vq.hh"

class ObjectClass;
class TechnoTypeClass;
class Cell;

#define TXT_NONE	0

void List_Copy(Cell const * source, int len, Cell * dest);
int Get_CD_Index (int cd_drive, int timeout);
int Owner_From_Name(char const * text);
CrateType Crate_From_Name(char const * name);
LandType Land_From_Name(char const * name);
SourceType Source_From_Name(char const * name);
VQType VQ_From_Name(char const * name);
char const * Name_From_Land(LandType land);
SpeedType Speed_From_Name(char const * name);
char const * Name_From_Speed(SpeedType Speed);

void Call_Back(void);
bool MapGen_Call_Back(void);
void IPX_Call_Back(void);
void Shake_The_Screen(int shakes);

void Unselect_All(void);
// Counts the calls of Unselect_All.
extern int SelectionClears;
// Set once a type select has run. Selecting a unit or clearing the selection resets it, so the next type select starts on screen.
extern bool TypeSelectCycle;
// While the type-select key is held, a click on one of the player's objects selects or unselects all of its type on screen.
// Returns false, with nothing done, when the key is up or the object is not the player's.
bool Type_Select_Click(ObjectClass * object, bool select);
TechnoTypeClass const * Fetch_Techno_Type(RTTIType type, int id);
unsigned int Disk_Space_Available(void);

void Emergency_Exit(void);

void Main_Game(int argc, char * argv[]);

void Special_Dialog(void);

#ifdef _DEBUG
extern void Go_Editor(bool flag);
#endif
