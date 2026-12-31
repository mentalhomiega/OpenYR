/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Holds a save collected in parts to the bytes of one pass over them: the pointers are numbered from 1 in the order the whole
// save first meets them, whichever thread collects a part and however many there are.

#include "saveparts.h"

#include <cstdio>
#include <cstring>
#include <vector>

namespace {

int Failures = 0;


void Check(bool condition, char const * what)
{
	std::printf("%-76s %s\n", what, condition ? "ok" : "FAILED");
	if (!condition) {
		Failures++;
	}
}


// What a section of the game writes: a value, then the number of a pointer, and so on.
struct Section
{
	std::vector<void const *> Pointers;
};


char Objects[5000];


std::vector<Section> Make_Sections(int count)
{
	std::vector<Section> sections(count);
	unsigned int value = 1;
	for (int index = 0; index < count; index++) {
		// Sections of different sizes, one in five of them without a pointer, that share most of their objects.
		int const pointers = index % 5 == 0 ? 0 : 40 * index;
		for (int pointer = 0; pointer < pointers; pointer++) {
			value = value * 1664525u + 1013904223u;
			sections[index].Pointers.push_back(&Objects[(value >> 16) % sizeof(Objects)]);
		}
	}
	return(sections);
}


template<class T>
void Append(std::vector<unsigned char> & bytes, T value)
{
	unsigned char const * const from = reinterpret_cast<unsigned char const *>(&value);
	bytes.insert(bytes.end(), from, from + sizeof(value));
}


std::vector<unsigned char> In_One_Pass(std::vector<Section> const & sections)
{
	std::vector<unsigned char> bytes;
	PointerIDTable table;
	for (Section const & section : sections) {
		Append(bytes, (unsigned short)section.Pointers.size());
		for (void const * pointer : section.Pointers) {
			Append(bytes, table.ID_Of(pointer));
			Append(bytes, (unsigned char)0xEE);
		}
	}
	return(bytes);
}


void Add_Sections(SavePartsClass & parts, std::vector<Section> const & sections)
{
	for (Section const & section : sections) {
		parts.Add([&section](SavePartClass & part, PointerIDTable & table) {
			Append(part.Bytes, (unsigned short)section.Pointers.size());
			for (void const * pointer : section.Pointers) {
				Append(part.Bytes, part.Number(table, pointer, part.Bytes.size()));
				Append(part.Bytes, (unsigned char)0xEE);
			}
			return(true);
		});
	}
}


void Check_Same_Bytes(void)
{
	std::vector<Section> const sections = Make_Sections(60);
	std::vector<unsigned char> const whole = In_One_Pass(sections);

	bool same = true;
	bool sized = true;
	for (int helpers = 0; helpers <= 6; helpers += 2) {
		SavePartsClass parts;
		// The same object collects one save after another.
		for (int turn = 0; turn < 3; turn++) {
			Add_Sections(parts, sections);
			same = parts.Collect(helpers) && same;
			sized = parts.Size() == whole.size() && parts.Size_Of(0) == sizeof(unsigned short) && sized;
			std::vector<unsigned char> joined;
			parts.Join(joined);
			same = joined == whole && same;
		}
	}
	Check(same, "the parts join to the bytes of one pass");
	Check(sized, "the size is known before they are joined");

	std::vector<unsigned char> joined = {1, 2, 3};
	SavePartsClass parts;
	Add_Sections(parts, sections);
	parts.Collect(2);
	parts.Join(joined);
	Check(joined.size() == whole.size() + 3 && joined[2] == 3 && std::memcmp(joined.data() + 3, whole.data(), whole.size()) == 0, "they go behind what the content holds");
}


void Check_Slices(void)
{
	std::vector<Section> sections = Make_Sections(60);
	std::vector<unsigned char> const whole = In_One_Pass(sections);
	auto const now = std::chrono::steady_clock::time_point::min();

	SavePartsClass alone;
	Add_Sections(alone, sections);
	int slices = 0;
	bool good = true;
	for (; !alone.Is_Collected(); slices++) {
		good = alone.Collect(0, now) && good;
	}
	std::vector<unsigned char> joined;
	alone.Join(joined);
	Check(good && slices == 60 && joined == whole, "a slice without time collects one part, and the slices make the same bytes");

	bool same = true;
	for (int helpers = 1; helpers <= 5; helpers++) {
		SavePartsClass parts;
		Add_Sections(parts, sections);
		for (slices = 0; !parts.Is_Collected(); slices++) {
			good = parts.Collect(helpers, now) && good;
		}
		same = slices <= 60 && slices >= 60 / (helpers + 1) && same;
		joined.clear();
		parts.Join(joined);
		same = joined == whole && same;
	}
	Check(good && same, "and so do the slices of several threads");

	SavePartsClass rest;
	Add_Sections(rest, sections);
	rest.Collect(0, now);
	good = !rest.Is_Collected() && rest.Collect(3) && rest.Is_Collected();
	joined.clear();
	rest.Join(joined);
	Check(good && joined == whole, "what is left can be collected at once");
}


void Check_Failure(void)
{
	SavePartsClass parts;
	for (int index = 0; index < 20; index++) {
		parts.Add([index](SavePartClass &, PointerIDTable &) {return(index != 7);});
	}
	Check(!parts.Collect(3), "a part that fails fails the save");

	parts.Add([](SavePartClass &, PointerIDTable &) -> bool {throw std::bad_alloc();});
	Check(!parts.Collect(3), "a part that finds no memory fails the save");

	SavePartsClass later;
	for (int index = 0; index < 20; index++) {
		later.Add([index](SavePartClass &, PointerIDTable &) {return(index != 7);});
	}
	int slices = 0;
	while (!later.Is_Collected()) {
		later.Collect(0, std::chrono::steady_clock::time_point::min());
		slices++;
	}
	Check(slices == 8 && !later.Collect(0), "a slice that fails ends the save");
}

}


int main(void)
{
	Check_Same_Bytes();
	Check_Slices();
	Check_Failure();
	std::printf("%d failures\n", Failures);
	return(Failures == 0 ? 0 : 1);
}
