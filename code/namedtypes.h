/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "ccini.h"
#include "savestream.h"
#include "strutil.h"

#include <string>
#include <vector>


/*
 * The types of one kind that a list section declares and other keys name, held by value and referred to by their
 * number in the list, as the Phobos shield and laser trail types are. T needs a std::string Name, a constructor
 * from a name, a default constructor, Read_INI(CCINIClass const &) and Serialize(SaveStreamClass &).
 */
template<class T>
class NamedTypeList
{
	public:
		int Count(void) const {return((int)Types.size());}

		// The type with the number, or null for -1 or a number out of range.
		T const * Get(int index) const
		{
			return(index >= 0 && index < (int)Types.size() ? &Types[index] : nullptr);
		}

		// The number of the type with the name, ignoring case, or -1 when none has it. With add, a name no type has gets
		// a new type with default keys. An empty name, "none" or "<none>" gives -1 either way.
		int Find(char const * name, bool add)
		{
			if (name == nullptr || *name == '\0' || stricmp(name, "none") == 0 || stricmp(name, "<none>") == 0) {
				return(-1);
			}
			for (int index = 0; index < (int)Types.size(); index++) {
				if (stricmp(Types[index].Name.c_str(), name) == 0) {
					return(index);
				}
			}
			if (!add) {
				return(-1);
			}
			Types.emplace_back(name);
			return((int)Types.size() - 1);
		}
		int Find_Or_Add(char const * name) {return(Find(name, true));}

		// Reads one type name as its number, or returns fallback when the key is absent or empty. Without add, a name
		// no type has gives -1.
		int Get_One(CCINIClass const & ini, char const * section, char const * entry, int fallback, bool add = true)
		{
			std::string const value = ini.Get_String(section, entry);
			return(value.empty() ? fallback : Find(value.c_str(), add));
		}

		// Reads a list of type names as their numbers, or returns fallback when the key is absent or empty. Without
		// add, names no type has are dropped.
		std::vector<int> Get_List(CCINIClass const & ini, char const * section, char const * entry, std::vector<int> const & fallback, bool add = true)
		{
			std::string const value = ini.Get_String(section, entry);
			if (value.empty()) {
				return(fallback);
			}
			std::vector<int> list;
			for (std::string const & name : Split_List(value, ',', TRIM_SPACE_TAB, true)) {
				int const index = Find(name.c_str(), add);
				if (index >= 0) {
					list.push_back(index);
				}
			}
			return(list);
		}

		// Adds the types the list section names, so keys read after it can name them.
		void Declare(CCINIClass const & ini, char const * list_section)
		{
			int const count = ini.Entry_Count(list_section);
			for (int index = 0; index < count; index++) {
				char const * const entry = ini.Get_Entry(list_section, index);
				if (entry != nullptr) {
					Find_Or_Add(ini.Get_String(list_section, entry).c_str());
				}
			}
		}

		// Reads the section of every known type that the file holds.
		void Read_All(CCINIClass const & ini)
		{
			for (T & type : Types) {
				type.Read_INI(ini);
			}
		}

		void Clear(void) {Types.clear();}
		void Serialize(SaveStreamClass & stream) {stream.Serialize(Types);}

	private:
		std::vector<T> Types;
};
