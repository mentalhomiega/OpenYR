/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "autotestgate.h"

#include <cstdio>
#include <fstream>
#include <set>
#include <sstream>
#include <string>

namespace {

int Failures = 0;

void Check(bool condition, char const * what)
{
	std::printf("%-64s %s\n", what, condition ? "ok" : "FAILED");
	if (!condition) {
		Failures++;
	}
}


// The step names in Step_Handlers: each table line starts with {"name", after two tabs.
std::set<std::string> Registered_Steps(void)
{
	std::set<std::string> names;
	std::ifstream file(AUTOTEST_SOURCE);
	std::string line;
	bool inside = false;
	while (std::getline(file, line)) {
		if (line.find("Step_Handlers(void)") != std::string::npos && line.rfind("static", 0) == 0) {
			inside = true;
		} else if (inside && line.find("return(handlers)") != std::string::npos) {
			break;
		} else if (inside && line.rfind("\t\t{\"", 0) == 0) {
			std::size_t const end = line.find('"', 4);
			names.insert(line.substr(4, end - 4));
		}
	}
	return(names);
}


void Test_Every_Registered_Step_Is_Classified(void)
{
	std::set<std::string> const names = Registered_Steps();
	Check(names.size() > 400, "the registered steps were found in autotest.cpp");
	std::string missing;
	for (std::string const & name : names) {
		AutoTestStepClass step_class;
		if (!AutoTest_Step_Class(name, step_class)) {
			missing += " " + name;
		}
	}
	Check(missing.empty(), "every registered step has a class");
	if (!missing.empty()) {
		std::printf("  unclassified:%s\n", missing.c_str());
	}
}


void Test_Gate(void)
{
	Check(AutoTest_Step_Refused("enemy", true, false), "enemy is refused in a network game");
	Check(AutoTest_Step_Refused("hurtat", true, false), "hurtat is refused in a network game");
	Check(AutoTest_Step_Refused("census", true, false), "census is refused in a network game");
	Check(!AutoTest_Step_Refused("enemy", true, true), "enemy runs when every player runs the harness");
	Check(!AutoTest_Step_Refused("enemy", false, false), "enemy runs outside a network game");
	Check(!AutoTest_Step_Refused("view", true, false), "view runs in a network game");
	Check(!AutoTest_Step_Refused("move", true, false), "move (an event step) runs in a network game");
	Check(AutoTest_Step_Refused("invented_step", true, false), "a step in no list is refused in a network game");
	Check(!AutoTest_Step_Refused("invented_step", false, false), "a step in no list runs outside a network game");
}

}

int main()
{
	Test_Every_Registered_Step_Is_Classified();
	Test_Gate();
	std::printf("%s\n", Failures == 0 ? "all passed" : "FAILURES");
	return(Failures == 0 ? 0 : 1);
}
