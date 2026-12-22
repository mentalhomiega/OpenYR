/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "armortypes.h"

#include "ccini.h"
#include "dbgprint.h"
#include "globals.h"
#include "numparse.h"

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <string>
#include <vector>


namespace {

struct DeclaredArmorType
{
	std::string Name;
	ArmorType Base;
	double Fraction;
};

std::vector<DeclaredArmorType> Declared;

}


int Armor_Type_Count(void)
{
	return(ARMOR_COUNT + (int)Declared.size());
}


bool Are_Ares_Rules(void)
{
	return(!Declared.empty());
}


char const * Armor_Type_Name(ArmorType armor)
{
	if (armor >= ARMOR_FIRST && armor < ARMOR_COUNT) {
		return(ArmorName[armor]);
	}
	int const index = (int)armor - ARMOR_COUNT;
	if (index >= 0 && index < (int)Declared.size()) {
		return(Declared[index].Name.c_str());
	}
	return(ArmorName[ARMOR_NONE]);
}


bool Find_Armor_Type(char const * name, ArmorType & armor)
{
	for (int index = ARMOR_FIRST; index < Armor_Type_Count(); index++) {
		if (stricmp(Armor_Type_Name(ArmorType(index)), name) == 0) {
			armor = ArmorType(index);
			return(true);
		}
	}
	return(false);
}


/// <summary>
/// Adds each armor type in [ArmorTypes] that is not known yet. An entry's value is either an
/// armor type declared before it, whose values the new one starts from, or a percentage or
/// fraction every warhead starts at. A value that is neither starts the new type at 100%.
/// </summary>
void Read_Armor_Types(CCINIClass const & ini)
{
	static char const * const SECTION = "ArmorTypes";
	int const count = ini.Entry_Count(SECTION);
	for (int index = 0; index < count; index++) {
		char const * name = ini.Get_Entry(SECTION, index);
		if (name == NULL || *name == '\0') {
			continue;
		}

		ArmorType known_armor = ARMOR_NONE;
		if (Find_Armor_Type(name, known_armor)) {
			continue;
		}

		char value[64] = "";
		ini.Get_String(SECTION, name, "", value, sizeof(value));

		DeclaredArmorType declared{name, ArmorType(-1), 1.0};
		if (strchr(value, '%') != NULL) {
			declared.Fraction = atoi(value) / 100.0;
		} else if (value[0] != '\0' && (isdigit((unsigned char)value[0]) || value[0] == '.')) {
			declared.Fraction = Parse_Nearest_Double(value, nullptr);
		} else if (!Find_Armor_Type(value, declared.Base)) {
			DebugString("[ArmorTypes] %s=%s names no armor type declared before it; it starts at 100%%.\n", name, value);
		}
		Declared.push_back(declared);
	}
}


std::string Armor_Types_To_Text(void)
{
	std::string text;
	for (DeclaredArmorType const & declared : Declared) {
		char numbers[64];
		std::snprintf(numbers, sizeof(numbers), "%d %.17g ", (int)declared.Base, declared.Fraction);
		text += numbers + declared.Name + "\n";
	}
	return(text);
}


void Armor_Types_From_Text(std::string const & text)
{
	Clear_Armor_Types();
	std::istringstream lines(text);
	std::string line;
	while (std::getline(lines, line)) {
		int base = -1;
		double fraction = 1.0;
		int name = 0;
		if (std::sscanf(line.c_str(), "%d %lf %n", &base, &fraction, &name) != 2 || name <= 0) {
			DebugString("The saved armor type \"%s\" does not parse; it counts as 100%%.\n", line.c_str());
			name = 0;
		}
		Declared.push_back({line.substr(name), ArmorType(base), fraction});
	}
}


void Clear_Armor_Types(void)
{
	Declared.clear();
}


bool Declared_Armor_Default(ArmorType armor, ArmorType & base, double & fraction)
{
	int const index = (int)armor - ARMOR_COUNT;
	if (index < 0 || index >= (int)Declared.size()) {
		return(false);
	}
	base = Declared[index].Base;
	fraction = Declared[index].Fraction;
	return(true);
}
