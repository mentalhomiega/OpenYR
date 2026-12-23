/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Feeds the map line helpers short lines, wrong lines, out-of-range sizes and indices, and file
// names of every length around the limit. Each case states what a valid or a broken input must
// give; the random pass checks that no line, however broken, ends the program. No engine code or
// game data is needed.

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>
#include <vector>

#include "mapparse.h"

namespace
{

int failures = 0;
std::vector<std::string> reports;

void Collect(char const * text)
{
	reports.push_back(text);
}

void Expect(char const * what, long long actual, long long wanted)
{
	if (actual != wanted) {
		std::printf("FAIL %s: got %lld, wanted %lld\n", what, actual, wanted);
		failures++;
	}
}

// The lines the readers actually see: the first field is taken by strtok(line), every later field by Next_Int.
void Check_Reader_Lines(void)
{
	struct Case {
		char const * Line;
		int Fields;
		int ExpectedReports;
	};
	Case const cases[] = {
		{"Americans,HTNK", 4, 4},
		{"Americans,HTNK,256", 3, 2},
		{"Americans,HTNK,256,10,20,0,Guard", 4, 0},
		{"", 4, 4},
		{",,,", 4, 4},
	};
	for (Case const & test : cases) {
		reports.clear();
		MapParse::Begin_Map("TEST.MAP", Collect);
		MapParse::Begin_Line("Units", "3");
		std::string line = test.Line;
		std::vector<char> buffer(line.begin(), line.end());
		buffer.push_back('\0');
		std::strtok(buffer.data(), ",");
		std::strtok(nullptr, ",");
		for (int field = 0; field < test.Fields; field++) {
			MapParse::Next_Int();
		}
		Expect(test.Line, (long long)reports.size(), test.ExpectedReports);
		if (!reports.empty()) {
			Expect("report names the map", reports[0].find("Map TEST.MAP [Units] 3: ") == 0, 1);
		}
	}
}

void Check_Fallback(void)
{
	MapParse::Begin_Map("TEST.MAP", Collect);
	char buffer[] = "A,B";
	std::strtok(buffer, ",");
	std::strtok(nullptr, ",");
	Expect("fallback is returned", MapParse::Next_Int(-1), -1);
	Expect("fallback is zero by default", MapParse::Next_Int(), 0);
}

void Check_Sizes(void)
{
	struct Case {
		int Width;
		int Height;
		bool Fits;
	};
	Case const cases[] = {
		{50, 50, true},
		{1, 1, true},
		{200, 200, true},
		{255, 255, true},
		{256, 255, true},
		{511, 0, false},
		{0, 0, false},
		{0, 50, false},
		{50, 0, false},
		{-1, 50, false},
		{50, -50, false},
		{300, 300, false},
		{600, 1, false},
		{511, 1, false},
		{1000000, 1000000, false},
		{2147483647, 1, false},
		{-2147483647 - 1, 5, false},
	};
	for (Case const & test : cases) {
		char name[64];
		std::snprintf(name, sizeof(name), "size %d x %d", test.Width, test.Height);
		Expect(name, MapParse::Size_Fits(test.Width, test.Height), test.Fits);
	}
}

void Check_Indices(void)
{
	reports.clear();
	MapParse::Begin_Map("TEST.MAP", Collect);
	MapParse::Begin_Line("Infantry", "0");
	Expect("sub-cell 0", MapParse::Index_Fits(0, 5, "sub-cell"), true);
	Expect("sub-cell 4", MapParse::Index_Fits(4, 5, "sub-cell"), true);
	Expect("no report for good indices", (long long)reports.size(), 0);
	Expect("sub-cell 5", MapParse::Index_Fits(5, 5, "sub-cell"), false);
	Expect("sub-cell -1", MapParse::Index_Fits(-1, 5, "sub-cell"), false);
	Expect("sub-cell huge", MapParse::Index_Fits(2147483647, 5, "sub-cell"), false);
	Expect("empty list", MapParse::Index_Fits(0, 0, "team type"), false);
	Expect("a report for each bad index", (long long)reports.size(), 4);
}

// A save name is listed when it fits the 32-byte entry; a longer one is refused whole.
void Check_Names(void)
{
	for (size_t length : {0, 1, 22, 30, 31, 32, 33, 40, 259, 5000}) {
		std::string const text(length, 'a');
		char entry[32];
		std::memset(entry, 'x', sizeof(entry));
		bool const fits = MapParse::Copy_Text(entry, sizeof(entry), text.c_str());
		char name[64];
		std::snprintf(name, sizeof(name), "name of %zu", length);
		Expect(name, fits, length < sizeof(entry));
		Expect("the entry is always ended", std::memchr(entry, '\0', sizeof(entry)) != nullptr, 1);
		Expect("the entry holds what fits", (long long)std::strlen(entry), (long long)(length < sizeof(entry) ? length : sizeof(entry) - 1));
	}
	char entry[8];
	Expect("a missing name is empty", MapParse::Copy_Text(entry, sizeof(entry), nullptr), true);
	Expect("a missing name leaves no text", (long long)std::strlen(entry), 0);

	// A variable name of the map's local flags holds 40 bytes.
	char variable[40];
	std::string const long_name(127, 'v');
	Expect("a 127-character variable name does not fit", MapParse::Copy_Text(variable, sizeof(variable), long_name.c_str()), false);
	Expect("the variable name is cut to the buffer", (long long)std::strlen(variable), 39);
}

bool Read_Tube(char const * text, MapParse::TubeLine & tube)
{
	std::vector<char> buffer(text, text + std::strlen(text) + 1);
	return(MapParse::Read_Tube(buffer.data(), 512, tube));
}

// A tunnel line gives its ends and steps, and a line that would lead a unit off the map or nowhere is refused with one report.
void Check_Tubes(void)
{
	MapParse::TubeLine tube;
	reports.clear();
	MapParse::Begin_Map("TEST.MAP", Collect);
	MapParse::Begin_Line("Tubes", "0");
	Expect("a good tunnel is read", Read_Tube("50,51,2,53,51,2,2,2,-1,-1", tube), true);
	Expect("entrance x", tube.EnterX, 50);
	Expect("entrance y", tube.EnterY, 51);
	Expect("entrance direction", tube.EnterDir, 2);
	Expect("exit x", tube.ExitX, 53);
	Expect("exit y", tube.ExitY, 51);
	Expect("steps", tube.StepCount, 3);
	Expect("last step", tube.Steps[2], 2);
	Expect("a tunnel without an end mark is read", Read_Tube("0,0,0,511,511,7", tube), true);
	Expect("its steps", tube.StepCount, 1);

	std::string endless = "50,50,2,60,50";
	for (int step = 0; step < 150; step++) {
		endless += ",2";
	}
	Expect("an endless tunnel is read", Read_Tube(endless.c_str(), tube), true);
	Expect("it is cut", tube.StepCount, MapParse::TUBE_STEP_MAX);
	Expect("no report for good tunnels", (long long)reports.size(), 0);

	for (char const * bad : {"50,50,0,30000,30000,0,-1", "50,50,0,60,512,0,-1", "-1,50,0,60,60,0,-1", "600,50,0,60,60,0,-1", "50,50,0,60,60,-1", "50,50,0,60,60", "50,50,0,60,60,0,8,-1", "50,50,0,60,60,-2,-1", ""}) {
		reports.clear();
		Expect(bad, Read_Tube(bad, tube), false);
		Expect("one report for a bad tunnel", (long long)reports.size(), 1);
	}
}

// Random lines of the characters a map holds, read for more fields than they have, must never
// stop the program, and every missing field must be reported once.
void Check_Random_Lines(void)
{
	std::mt19937 random(20261206);
	char const alphabet[] = ",,,0123456789-abcXYZ <>=";
	for (int round = 0; round < 20000; round++) {
		std::string line;
		int const length = (int)(random() % 40);
		for (int index = 0; index < length; index++) {
			line += alphabet[random() % (sizeof(alphabet) - 1)];
		}
		std::vector<char> buffer(line.begin(), line.end());
		buffer.push_back('\0');
		reports.clear();
		MapParse::Begin_Map("RANDOM.MAP", Collect);
		MapParse::Begin_Line("Units", "1");
		std::strtok(buffer.data(), ",");
		int fields = 0;
		for (char * field = std::strtok(nullptr, ","); field != nullptr; field = std::strtok(nullptr, ",")) {
			fields++;
		}
		// The list is used up now, so every further read reports and falls back.
		for (int more = 0; more < 6; more++) {
			Expect("a used-up list gives the fallback", MapParse::Next_Int(9), 9);
		}
		Expect("one report per missing field", (long long)reports.size(), 6);
		(void)fields;
	}
}

}

int main(void)
{
	Check_Reader_Lines();
	Check_Fallback();
	Check_Sizes();
	Check_Indices();
	Check_Names();
	Check_Tubes();
	Check_Random_Lines();

	if (failures == 0) {
		std::printf("mapparse: all checks passed\n");
		return(0);
	}
	std::printf("mapparse: %d checks failed\n", failures);
	return(1);
}
