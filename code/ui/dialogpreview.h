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

// Opens one of the dialogs a menu script cannot reach by itself (the "ui preview" step), filled with sample data, so a
// screenshot can show it. The name is one of: message, confirm, version, abort, desync, desync-wait, reconnect, reconnect-hide. A modal dialog
// returns when a later step closes it; reconnect stays on show until reconnect-hide. Returns false for an unknown name.
bool UI_Show_Sample_Dialog(std::string const & name);
