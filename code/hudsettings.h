/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The registry rows of the HUD elements' settings, for the settings screen (docs/INGAME_UI.md, "HUD framework").

#pragma once

#include "hudlayout.h"
#include "settingregistry.h"

#include <span>

// The rows of the settings the element takes, with the labels the settings screen shows. Each row's section is the
// element's own, such as HudTimers, and its group is the element's label. An element that takes none has no rows.
std::span<Setting<HudElementSettings> const> Hud_Setting_Rows(HudElementId id);
