/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The name the title menu and the reports give the running build, such as "Beta 35.2 (a1b2c3d, x64)".
// docs/LAUNCHER.md describes where the name comes from.

#pragma once

#include <string>


// The release name for a build name from the install record or the package: "beta35.2" gives
// "Beta 35.2". Any other name is returned as written, and an empty name stays empty.
std::string Build_Label(std::string const & name);

// The first non-empty label among the install record's build, the package file's build and the
// build name baked in at build time, in that order. Empty when none names the build.
std::string Build_Name_Choose(std::string const & installed, std::string const & packaged, std::string const & baked);

// The first non-empty of the release name, the nightly label and "Dev build after <base>", which is
// "Dev build" when the base beta is empty.
std::string Build_Title(std::string const & name, std::string const & nightly, std::string const & base);

// The text the title menu shows. A named build reads "Beta 35.2 (a1b2c3d, x64)". Without a name,
// a nightly reads "<nightly label> (a1b2c3d, x64)" and any other build reads
// "Dev build after <base> (a1b2c3d, x64)", or "Dev build (a1b2c3d, x64)" when the base beta is empty.
// The commit is left out when it is "unknown", and ", modified" follows it for an edited tree.
std::string Build_Display_Text(std::string const & name, std::string const & nightly, std::string const & base,
	std::string const & commit, bool modified, std::string const & arch);

// The "Build=" line of an OPENYR-BUILD.txt, which has no section. Empty when there is none.
std::string Build_File_Value(std::string const & text);

#if defined(_WIN32)

// The build the running OpenYRGame.exe was installed or unpacked as, named by the install record beside it,
// then by an OPENYR-BUILD.txt beside it, then by the name baked in at build time. Read once; empty for
// a dev build.
std::string Build_Name_Running(void);

// The folder that holds OpenYRGame.exe, without a trailing separator.
std::wstring Game_Folder(void);

// The "Build=" value of the install record (openyr-install.ini) in the folder; empty without a record.
std::wstring Install_Record_Build(std::wstring const & folder);

#endif
