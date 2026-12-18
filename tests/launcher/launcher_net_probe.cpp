/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Runs the launcher's real download and feed code on one address and prints what happened, for
// launcher_net_e2e.ps1. The script sets OPENYR_TEST_LOOPBACK_HTTP=1 and serves the address from this machine.
//
//   launcher_net_probe download <url> <file> [resume | cancel=<ms>]
//   launcher_net_probe feed <url>
//
// Output lines: the network log, then RESULT=ok or RESULT=fail, ERROR=<text>, BYTES=<size of the file or the text>.

#include <windows.h>
#include <shellapi.h>

#include <string>

#include "launcher_system.h"

int wmain(int argc, wchar_t ** argv)
{
	if (argc < 3) {
		return 2;
	}

	launcher::Set_Network_Log([](std::wstring const & line) { launcher::Write_Stdout(L"LOG " + line); });

	std::wstring const mode = argv[1];
	std::wstring error;
	bool ok = false;
	std::uint64_t bytes = 0;

	if (mode == L"download" && argc >= 4) {
		launcher::DownloadOptionsType options;
		options.Resume = argc >= 5 && std::wstring(argv[4]) == L"resume";
		if (argc >= 5 && std::wstring(argv[4]).rfind(L"cancel=", 0) == 0) {
			ULONGLONG const stop_at = GetTickCount64() + std::stoul(std::wstring(argv[4]).substr(7));
			options.Cancelled = [stop_at]() { return GetTickCount64() >= stop_at; };
		}
		ok = launcher::Download_To_File(argv[2], argv[3], options, [](std::uint64_t, std::uint64_t) {}, error);
		WIN32_FILE_ATTRIBUTE_DATA info{};
		if (GetFileAttributesExW(argv[3], GetFileExInfoStandard, &info)) {
			bytes = (static_cast<std::uint64_t>(info.nFileSizeHigh) << 32) | info.nFileSizeLow;
		}
	} else if (mode == L"feed") {
		std::string body;
		ok = launcher::Fetch_Text(argv[2], body, error);
		bytes = body.size();
	} else {
		return 2;
	}

	launcher::Write_Stdout(std::wstring(L"RESULT=") + (ok ? L"ok" : L"fail"));
	launcher::Write_Stdout(L"ERROR=" + error);
	launcher::Write_Stdout(L"BYTES=" + std::to_wstring(bytes));
	return ok ? 0 : 1;
}
