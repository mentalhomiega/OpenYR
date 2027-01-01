/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Adapted from Phobos (https://github.com/Phobos-developers/Phobos), src/Misc/PhobosToolTip.cpp, GPL-3.0-only.
#pragma once

#include "rect.h"

#include <string>

class SuperWeaponTypeClass;
class Surface;
class TechnoTypeClass;

// Does the mod replace the cameo tooltips by the longer ones ([ToolTips] ExtendedToolTips=yes)?
bool Extended_Tips_On(void);

// Do the longer tooltips stand at the left of the sidebar (AnchoredToolTips)?
bool Extended_Tips_Anchored(void);

// The longer tooltip of the classic sidebar: the name, then the cost, build time and power, then the description.
std::string Extended_Tip(TechnoTypeClass const & type);
std::string Extended_Tip(SuperWeaponTypeClass const & type);

// The description lines that UIDescription adds, each after a line break, or an empty text.
std::string Description_Lines(std::string const & label);

// The line of the longer tooltip of a superweapon below its name: cost, recharge time and the shots left.
std::string Super_Tip_Line(SuperWeaponTypeClass const & type);

// Fills the box of a classic tooltip in the color, opacity and blur that the player's side or the rules name. Without them it is
// the plain black box.
void Draw_Tip_Plate(Surface & surface, Rect const & box);
