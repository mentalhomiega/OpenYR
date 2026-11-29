/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "rgb.h"

#include <optional>

class CCINIClass;


/*
 * The colors that [UISettings] of the UI file gives the controls of the dialogs (the Ares Color.* keys). A color the
 * file leaves out stays unset, and the control keeps the color its scheme gives it.
 */
struct UIDialogColorsType
{
	void Read(CCINIClass const & ini);

	std::optional<RGBClass> Border1;
	std::optional<RGBClass> Border2;
};
