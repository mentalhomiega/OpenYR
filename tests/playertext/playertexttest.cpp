/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Checks that the crash window, the start-up errors and the files' version details call the game OpenYR,
// not Tiberian Sun or OpenTS. An argument names another code folder to read.

#include <cstdio>
#include <fstream>
#include <string>

namespace {

int Failures = 0;
std::string CodeDirectory = CODE_DIRECTORY;


void Check_Line(char const * file, int number, std::string const & line)
{
	for (char const * name : { "Tiberian Sun", "\"OpenTS\"", "\"OpenTS ", "fatal error" }) {
		if (line.find(name) != std::string::npos) {
			std::printf("%s:%d names %s\n", file, number, name);
			Failures++;
		}
	}
}


// Checks the lines of a file that hold quoted text, or only those that also hold one of the keys.
void Check_File(char const * file, std::initializer_list<char const *> keys = {})
{
	std::ifstream stream(CodeDirectory + "/" + file);
	if (!stream) {
		std::printf("%s cannot be read\n", file);
		Failures++;
		return;
	}

	std::string line;
	for (int number = 1; std::getline(stream, line); number++) {
		std::size_t const start = line.find_first_not_of(" \t");
		if (start == std::string::npos || line[start] == '*' || line.compare(start, 2, "//") == 0 || line.compare(start, 2, "/*") == 0 || line.find('"') == std::string::npos) {
			continue;
		}
		bool wanted = keys.size() == 0;
		for (char const * key : keys) {
			wanted = wanted || line.find(key) != std::string::npos;
		}
		if (wanted) {
			Check_Line(file, number, line);
		}
	}
}

}


int main(int argc, char ** argv)
{
	if (argc > 1) {
		CodeDirectory = argv[1];
	}
	Check_File("except.rc");
	Check_File("except.cpp");
	Check_File("data.cpp");
	Check_File("startup.cpp");
	Check_File("Sun.rc", { "FileDescription", "ProductName" });
	Check_File("language/language.rc", { "TXT_SHORT_TITLE ", "TXT_VIDEO_ERROR ", "TXT_CRITICALLY_LOW ", "FileDescription", "ProductName" });

	std::printf("%s\n", Failures == 0 ? "all passed" : "FAILED");
	return(Failures == 0 ? 0 : 1);
}
