/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

// The game is a Windows program, and on Linux it runs on Wine or Proton. These say so for logs and reports, and for the
// few choices that must differ there. Prefer code that works on both; ask here only when none does.

#ifdef _WIN32
#include "win.h"

#include <cstdio>
#endif


// The layer's name, version and the system below it, such as "Wine 9.0 on Linux", or "" on Windows.
inline char const * Wine_Description(void)
{
#ifdef _WIN32
	static struct WineHost
	{
		char Text[96] = "";

		WineHost(void)
		{
			HMODULE const ntdll = GetModuleHandleA("ntdll.dll");
			if (ntdll == nullptr) {
				return;
			}
			// Wine alone exports these two from ntdll. A Wine set to hide itself exports neither.
			using VersionType = char const * (__cdecl *)(void);
			using HostType = void (__cdecl *)(char const ** system, char const ** release);
			VersionType const version = reinterpret_cast<VersionType>(GetProcAddress(ntdll, "wine_get_version"));
			if (version == nullptr) {
				return;
			}
			char const * system = nullptr;
			char const * release = nullptr;
			HostType const host = reinterpret_cast<HostType>(GetProcAddress(ntdll, "wine_get_host_version"));
			if (host != nullptr) {
				host(&system, &release);
			}
			std::snprintf(Text, sizeof(Text), "Wine %s%s%s", version(), system != nullptr ? " on " : "", system != nullptr ? system : "");
		}
	} const host;
	return(host.Text);
#else
	return("");
#endif
}


// True when the Windows system is Wine.
inline bool Running_On_Wine(void)
{
	return(Wine_Description()[0] != '\0');
}
