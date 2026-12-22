/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Pins which release name the title menu shows and how the version text is laid out for a named
// build, a nightly and a dev build. Needs no game data.

#include "buildname.h"

#include <cstdio>
#include <string>

namespace {

int Failures = 0;

void Check(bool condition, char const * what)
{
	if (!condition) {
		Failures++;
		std::printf("FAIL: %s\n", what);
	}
}

void Check_Text(std::string const & got, char const * want, char const * what)
{
	if (got != want) {
		Failures++;
		std::printf("FAIL: %s: got \"%s\", want \"%s\"\n", what, got.c_str(), want);
	}
}

}


int main()
{
	Check_Text(Build_Label("beta35.2"), "Beta 35.2", "a hotfix build reads as a release name");
	Check_Text(Build_Label("beta35"), "Beta 35", "a first build has no hotfix part");
	Check_Text(Build_Label("  beta9 \r\n"), "Beta 9", "blanks around the name are dropped");
	Check_Text(Build_Label("e2e-test"), "e2e-test", "a name that is not a beta is kept as written");
	Check_Text(Build_Label(""), "", "no name stays empty");

	Check_Text(Build_Name_Choose("beta35.2", "beta34", "beta33"), "Beta 35.2", "the install record wins");
	Check_Text(Build_Name_Choose("", "beta34", "beta33"), "Beta 34", "the package file is next");
	Check_Text(Build_Name_Choose("", "", "beta33"), "Beta 33", "the baked name is last");
	Check_Text(Build_Name_Choose(" ", "", ""), "", "no source names the build");

	Check_Text(Build_File_Value("Build=beta35.2\r\nCommit=abc1234\r\n"), "beta35.2", "the build line of a package file");
	Check_Text(Build_File_Value("Commit=abc\nBuild = x\nBuild=beta7"), "beta7", "only a line that starts with Build= counts");
	Check_Text(Build_File_Value("Commit=abc\r\n"), "", "a file without a build line");

	Check_Text(Build_Display_Text("Beta 35.2", "", "Beta 35.1", "a1b2c3d", false, "x64"), "Beta 35.2 (a1b2c3d, x64)", "a named build");
	Check_Text(Build_Display_Text("Beta 35.2", "Nightly 2 after Beta 35", "Beta 35", "a1b2c3d", false, "x64"), "Beta 35.2 (a1b2c3d, x64)", "a name beats the nightly label");
	Check_Text(Build_Display_Text("", "Nightly 2 after Beta 35, 2026-12-06 10:00", "Beta 35", "a1b2c3d", true, "x64"),
		"Nightly 2 after Beta 35, 2026-12-06 10:00 (a1b2c3d, modified, x64)", "a nightly");
	Check_Text(Build_Display_Text("", "", "Beta 35.2", "a1b2c3d", false, "x64"), "Dev build after Beta 35.2 (a1b2c3d, x64)",
		"a dev build names the beta it came after");
	Check_Text(Build_Display_Text("", "", "", "a1b2c3d", false, "x64"), "Dev build (a1b2c3d, x64)", "a dev build with no beta tag says so");
	Check_Text(Build_Display_Text("", "", "", "unknown", false, "x64"), "Dev build (x64)", "a build without git leaves the commit out");
	Check_Text(Build_Title("Beta 35.2", "Nightly 2 after Beta 35", "Beta 35"), "Beta 35.2", "the title of a named build is its name");
	Check_Text(Build_Title("", "", "Beta 35"), "Dev build after Beta 35", "the title of a dev build names no commit");
	Check_Text(Build_Display_Text("", "", "", "unknown", true, "x64"), "Dev build (modified, x64)", "an unknown commit can still be modified");

	if (Failures != 0) {
		std::printf("%d failure(s)\n", Failures);
		return(1);
	}
	std::printf("buildname: all checks passed\n");
	return(0);
}
