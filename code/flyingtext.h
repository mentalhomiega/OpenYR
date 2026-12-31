/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "coord.h"
#include "point.h"

class CCINIClass;
class HouseClass;
class SaveStreamClass;
class TechnoClass;

// Shows text over a map position that rises and disappears after a little over a second of game time. The offset
// moves the text on the screen, in pixels from the position. The text is display only and is not saved.
void Add_Flying_Text(char const * text, Coord const & coord, int scheme, Point2D const & offset = Point2D(0, 0));

// Shows a credit change over a map position to the local player: green with a plus for a gain, red with a minus for a
// loss, as Phobos does. Nothing shows for zero, a position under shroud, a source that is hidden from the local player, or
// a money owner the houses list (PhobosRules::HOUSE_* flags, judged from the owner) leaves out.
void Add_Flying_Money(int amount, TechnoClass const * source, HouseClass const * owner, unsigned houses, Coord const & coord, Point2D const & offset = Point2D(0, 0));

// The three keys of one credit text (Phobos): the switch, <key>.Houses and <key>.Offset. A switch or houses list the
// section leaves out stays -1, which Shown and Allowed_Houses replace with the default they are given.
struct FlyingMoneyKeys
{
	int IsShown = -1;
	int Houses = -1;
	int OffsetX = 0;
	int OffsetY = 0;

	void Read(CCINIClass const & ini, char const * section, char const * key);
	bool Shown(bool fallback) const {return(IsShown < 0 ? fallback : IsShown != 0);}
	unsigned Allowed_Houses(unsigned fallback) const {return(Houses < 0 ? fallback : (unsigned)Houses);}
	Point2D Offset(void) const {return(Point2D(OffsetX, OffsetY));}
	void Serialize(SaveStreamClass & stream);
};

// Draws the texts still showing, except those over shroud; call it while the map's foreground is drawn.
void Draw_Flying_Texts(void);

// Writes each text and whether the shroud hides it, for the test scripts.
void Log_Flying_Texts(void);
