/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "ui/uisettingrows.h"

// windowsx.h defines macros with the names of these RmlUi Element methods.
#ifdef GetFirstChild
#undef GetFirstChild
#undef GetNextSibling
#endif

#include <RmlUi/Core/DataModelHandle.h>
#include <RmlUi/Core/DataTypeRegister.h>

#include <map>
#include <string>

namespace Rml { class ElementDocument; }

// Registers UISettingRow and a list of rows in the model, for a page that binds more than one list.
bool UI_Rml_Setting_Rows_Register(Rml::DataModelConstructor & model);

// Registers UISettingRow in the model and binds the rows under the name given. The markup in ui/graphics.rml lists them.
bool UI_Rml_Setting_Rows_Bind(Rml::DataModelConstructor & model, char const * name, std::vector<UISettingRow> & rows);

// Keeps a drop-down's shown text with its chosen option. A row the presenter gives another value moves the option's
// selected attribute behind the drop-down's back, which leaves the old text showing, so a drop-down whose chosen option
// moved is told. seen remembers each drop-down's option by element id between calls.
void UI_Rml_Show_Selection(Rml::ElementDocument * document, std::string const & id, std::map<std::string, int> & seen);
