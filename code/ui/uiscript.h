/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <string>

namespace Rml
{
	class Context;
}

// Queues one step of a scripted walk through the menus; autotest scripts give them as "ui" lines.
void UIScript_Add(std::string const & command, std::string const & argument);

// True while menu steps are still waiting to run.
bool UIScript_Pending(void);

// Carries out the menu steps that are due; the shell calls it once per tick.
void UIScript_Tick(Rml::Context * context);

// Logs the texts of the HUD documents on show, then how many documents and texts that was.
void UIScript_Log_Hud_Texts(void);

// Logs the classes of the elements with these ids (separated by spaces) in the documents on show, or that none has the id.
void UIScript_Log_Hud_Classes(std::string const & ids);
// Logs the font of the text of each HUD document element with one of those ids: its family, weight and size in window pixels,
// where the text starts in the element and the element's box.
void UIScript_Log_Hud_Fonts(std::string const & ids);

// Carries out the steps that make sense while a movie or the credits fill the screen: wait, shot, quit and
// "key escape", which ends them. It returns true when they should stop.
bool UIScript_Fullscreen_Tick(void);
