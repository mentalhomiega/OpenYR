/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <optional>

#include "ccini.h"
#include "crc.h"


/*
 * Reading and checking keys that keep apart "not set" from every value, because what applies then comes from somewhere else.
 */
namespace OptionalKeys
{
	inline void Read(CCINIClass const & ini, char const * section, char const * entry, std::optional<bool> & value)
	{
		if (ini.Is_Present(section, entry)) {
			value = ini.Get_Bool(section, entry, value.value_or(false));
		}
	}

	inline void Read(CCINIClass const & ini, char const * section, char const * entry, std::optional<int> & value)
	{
		if (ini.Is_Present(section, entry)) {
			value = ini.Get_Int(section, entry, value.value_or(0));
		}
	}

	// For the check of the rules in a network game: only a key that is set takes part, so rules without it keep their value.
	template<class T>
	void Add(CRCEngine & crc, std::optional<T> const & value)
	{
		if (value) crc(*value);
	}
}
