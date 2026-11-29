/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "strutil.h"

#include <string_view>


// Loading screen text colours that depend on names only, so a test can run them on its own.
namespace LoadScreenRules {

	// The colour scheme Ares gives a campaign mission's loading text by the first three letters of its ID, ignoring case.
	inline char const * Ares_Campaign_Scheme(std::string_view mission_id)
	{
		if (Starts_With_No_Case(mission_id, "SOV")) {
			return("SovietLoad");
		}
		if (Starts_With_No_Case(mission_id, "YUR")) {
			return("YuriLoad");
		}
		if (Starts_With_No_Case(mission_id, "TUT")) {
			return("LightGrey");
		}
		return("AlliedLoad");
	}

	// The scheme for the Yuri side's loading text under Ares rules: YuriLoad, or Purple when [Colors] has no YuriLoad.
	inline char const * Yuri_Load_Scheme(bool has_yuri_load)
	{
		return(has_yuri_load ? "YuriLoad" : "Purple");
	}

}
