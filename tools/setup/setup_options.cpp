/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "setup_wizard.h"

#include <cwchar>

namespace setup {

namespace {

// Matches a switch such as /YR= without regard to case, returning what follows it.
bool Switch_Value(std::wstring const & arg, wchar_t const * name, std::wstring & value)
{
	std::wstring const prefix = name;
	if (arg.size() < prefix.size() || _wcsnicmp(arg.c_str(), prefix.c_str(), prefix.size()) != 0) {
		return(false);
	}

	value = arg.substr(prefix.size());
	return(true);
}

}


AppOptionsType Parse_Command_Line(int argc, wchar_t ** argv)
{
	AppOptionsType options;

	for (int index = 1; argv != nullptr && index < argc; index++) {
		std::wstring arg = argv[index];
		if (!arg.empty() && (arg[0] == L'/' || arg[0] == L'-')) {
			arg.erase(0, 1);
		}

		std::wstring value;
		if (_wcsicmp(arg.c_str(), L"S") == 0) {
			options.Silent = true;
		} else if (_wcsicmp(arg.c_str(), L"UNINSTALL") == 0) {
			options.Uninstall = true;
		} else if (_wcsicmp(arg.c_str(), L"RUN") == 0) {
			options.Run = true;
		} else if (_wcsicmp(arg.c_str(), L"DELETEDATA") == 0) {
			options.DeleteData = true;
		} else if (_wcsicmp(arg.c_str(), L"NOSHORTCUTS") == 0) {
			options.Shortcuts = false;
		} else if (Switch_Value(arg, L"DESKTOP=", value)) {
			options.Desktop = value != L"0";
			options.DesktopKeep = _wcsicmp(value.c_str(), L"keep") == 0;
		} else if (Switch_Value(arg, L"YR=", value)) {
			options.Yuri = value;
		} else if (Switch_Value(arg, L"DIR=", value)) {
			options.Folder = value;
		} else if (Switch_Value(arg, L"LOG=", value)) {
			options.LogFile = value;
		} else if (Switch_Value(arg, L"SHOTDIR=", value)) {
			options.ShotFolder = value;
		} else if (Switch_Value(arg, L"PAYLOAD=", value)) {
			options.PackageFolder = value;
		} else {
			options.Unknown.push_back(argv[index]);
		}
	}

	// A picture run only draws the pages, so it never writes shortcuts or the Apps & Features entry.
	if (!options.ShotFolder.empty()) {
		options.Shortcuts = false;
	}

	return(options);
}


InstallType Install_Request(AppOptionsType const & options, std::wstring const & yuri, std::wstring const & folder, bool desktop)
{
	InstallType request;
	request.Yuri = yuri;
	request.Folder = folder;
	request.Desktop = desktop;
	request.Shortcuts = options.Shortcuts;
	request.UninstallerSource = options.Self;
	request.UninstallerBytes = options.StubBytes;
	return(request);
}


UninstallType Uninstall_Request(AppOptionsType const & options, std::wstring const & folder, bool delete_data)
{
	UninstallType request;
	request.Folder = folder;
	request.DeleteData = delete_data;
	request.Shortcuts = options.Shortcuts;
	return(request);
}

}
