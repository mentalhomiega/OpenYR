/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "options.h"
#include "settingregistry.h"

#include <span>


// The RA2MD.INI settings declared in optionsettings.cpp, in the order they are read and written.
std::span<Setting<OptionsClass> const> Option_Settings(void);

// The key a graphics preset gives the Graphics page's Modern interface switch, which the page draws by hand.
constexpr char const * MODERN_INTERFACE_ROW = "ModernInterface";

// The preset choices of the settings pages, each over rows declared in Option_Settings and, on the Graphics page,
// MODERN_INTERFACE_ROW.
std::span<SettingPresetChoice const> Option_Setting_Presets(void);

// The settings pages built from those rows alone, in the order of their tabs. The Graphics page is not one: its own screen shows its rows.
std::span<SettingPage const> Option_Setting_Pages(void);

// A width or height of the screen or the window as the settings file gives it, -1 being the desktop's, or fallback when it is
// below smallest or no screen can have it.
int Setting_Screen_Size(int size, int smallest, int fallback);
