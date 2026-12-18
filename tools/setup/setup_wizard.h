/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "setup_core.h"

#include <string>
#include <vector>

namespace setup {

// What the command line and the setup executable provide to a run.
struct AppOptionsType
{
	bool Uninstall = false;
	bool Silent = false;
	bool Run = false;
	bool DeleteData = false;
	bool Desktop = true;
	bool DesktopKeep = false;
	bool Shortcuts = true;

	// Arguments the parser did not know. A silent or picture run refuses to start with any.
	std::vector<std::wstring> Unknown;

	std::wstring Yuri;
	std::wstring Folder;
	std::wstring LogFile;
	std::wstring ShotFolder;
	std::wstring PackageFolder;

	// This executable, the folder it sits in, and the byte count before its package.
	std::wstring Self;
	std::wstring SelfFolder;
	std::uint64_t StubBytes = 0;

	// The package the setup carries, or the folder given with /PAYLOAD=. Empty for an uninstall.
	std::vector<PayloadFileType> Files;
	bool HasPackage = false;

	// Set when this executable is the install's own uninstaller, so it removes itself once it is done.
	bool RunsFromInstall = false;
};

// Reads the command line. /NOSHORTCUTS clears Shortcuts, which every install and uninstall request below carries.
AppOptionsType Parse_Command_Line(int argc, wchar_t ** argv);

// The requests the wizard and the silent run hand to Install_Package and Uninstall_Package.
InstallType Install_Request(AppOptionsType const & options, std::wstring const & yuri, std::wstring const & folder, bool desktop);
UninstallType Uninstall_Request(AppOptionsType const & options, std::wstring const & folder, bool delete_data);

// Runs the window: the install or the uninstall wizard. Returns the process exit code.
int Run_Window(AppOptionsType & options);

// Starts a detached cmd that removes this uninstaller and its folder once this process has exited.
void Schedule_Self_Removal(std::wstring const & folder, std::wstring const & self);

// Appends a line to the log file named with /LOG=. An empty name writes nothing.
void Log_Line(std::wstring const & log_file, std::wstring const & line);

}
