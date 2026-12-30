/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Holds the save stream to its contract: a block collects the same bytes as single writes do, whatever the sizes and
// wherever the buffer has to grow, a length patched later lands where it belongs, and a failed or loading stream stays out
// of a block. Pointers are numbered from 1 in the order they are first met, also when a save is collected in parts.
//
// Needs no game data.

#include "always.h"

#include "pointerids.h"
#include "saveparts.h"
#include "savestream.h"

#include <cstdio>
#include <cstring>
#include <unordered_map>
#include <vector>


unsigned int ExpectedGameVersion = 7;
SwizzleManagerClass Swizzler;

static PointerIDTable IDTable;

SwizzleManagerClass::SwizzleManagerClass(void) {}
void SwizzleManagerClass::Begin_Save(void) {IDTable.Restart();}
bool SwizzleManagerClass::Has_Own_ID(void const * pointer) {return(pointer == nullptr);}
SwizzleIDType SwizzleManagerClass::ID_Of(void const * pointer) {return(IDTable.ID_Of(pointer));}
void SwizzleManagerClass::Swizzle(void **, SwizzleIDType, char const *, SwizzleIDType, char const *, char const *, unsigned int, bool) {}


namespace {

int Checked = 0;
int Failures = 0;

void Check(bool passed, char const * what)
{
	Checked++;
	if (!passed) {
		Failures++;
		std::printf("FAILED: %s\n", what);
	}
}


// Writes the same mix of members whichever way the stream collects them.
void Write_Members(SaveStreamClass & stream, int rounds)
{
	static char targets[50 * 16];
	std::vector<unsigned char> bulk(200000);
	for (std::size_t index = 0; index < bulk.size(); index++) {
		bulk[index] = (unsigned char)(index * 7 + index / 251);
	}

	for (int round = 0; round < rounds; round++) {
		unsigned int const at = stream.Offset();
		unsigned int length = 0;
		stream.Serialize(length);

		bool flag = round % 3 == 0;
		short small = (short)(round * 31);
		double wide = round / 7.0;
		std::string text(round % 40, 'x');
		AbstractClass * pointer = round % 4 == 0 ? nullptr : (AbstractClass *)&targets[round % 50 * 16];
		int a = round;
		int b = -round;
		stream.Serialize(flag);
		stream.Serialize(small);
		stream.Serialize(wide);
		stream.Serialize(text);
		stream.Serialize(pointer);
		stream.Serialize_Group(pointer, a, small, b);
		stream.Serialize_Bytes(bulk.data(), 0);
		if (round % 97 == 0) {
			stream.Serialize_Bytes(bulk.data() + round % 11, (int)bulk.size() - 11 - round);
		}

		length = stream.Offset() - at;
		stream.Overwrite_Bytes(at, &length, sizeof(length));
	}
}


void Check_Block(void)
{
	for (std::size_t const room : {(std::size_t)0, (std::size_t)100000, (std::size_t)4000000}) {
		std::vector<unsigned char> plain = {1, 2, 3};
		std::vector<unsigned char> block = plain;

		Swizzler.Begin_Save();
		{
			SaveStreamClass stream(plain, SaveStreamClass::MODE_SAVE);
			Write_Members(stream, 3000);
		}

		Swizzler.Begin_Save();
		SaveStreamClass stream(block, SaveStreamClass::MODE_SAVE);
		stream.Begin_Block(room);
		Write_Members(stream, 3000);
		unsigned int const offset = stream.Offset();
		unsigned int const size = stream.Size();
		stream.End_Block();

		Check(!stream.Was_Error(), "a block is written without a failure");
		Check(block == plain, "a block holds the bytes single writes give");
		Check(offset == plain.size() && size == plain.size(), "a block tells how far it has come");

		int after = 5;
		stream.Serialize(after);
		Check(block.size() == plain.size() + sizeof(after), "a stream goes on after its block");
	}
}


void Check_Parts(void)
{
	std::vector<unsigned char> plain;
	Swizzler.Begin_Save();
	{
		SaveStreamClass stream(plain, SaveStreamClass::MODE_SAVE);
		for (int rounds : {200, 1, 500, 90}) {
			Write_Members(stream, rounds);
		}
	}

	SavePartsClass parts;
	for (int rounds : {200, 1, 500, 90}) {
		parts.Add([rounds](SavePartClass & part, PointerIDTable & table) {
			SaveStreamClass stream(part.Bytes, SaveStreamClass::MODE_SAVE);
			stream.Number_For_Part(part, table);
			stream.Begin_Block(rounds == 500 ? 100000 : 0);
			Write_Members(stream, rounds);
			return(!stream.Was_Error());
		});
	}
	// Write_Members keeps its targets in static memory, which each thread only reads.
	bool const collected = parts.Collect(3);
	std::vector<unsigned char> joined;
	parts.Join(joined);
	Check(collected && joined == plain, "streams that each collect a part make the bytes of one stream");
}


void Check_Scope(void)
{
	std::vector<unsigned char> buffer;
	int value = 9;
	{
		SaveStreamClass stream(buffer, SaveStreamClass::MODE_SAVE);
		stream.Begin_Block(1000);
		stream.Serialize(value);
	}
	Check(buffer.size() == sizeof(value), "a stream that ends takes the spare bytes of its block away");
}


void Check_Failure(void)
{
	std::vector<unsigned char> buffer;
	int value = 9;
	SaveStreamClass stream(buffer, SaveStreamClass::MODE_SAVE);
	stream.Begin_Block(1000);
	stream.Serialize(value);
	stream.Serialize_Bytes(&value, -1);
	Check(stream.Was_Error(), "a negative length fails a block");
	stream.Serialize(value);
	AbstractClass * pointer = nullptr;
	stream.Serialize_Group(pointer, value);
	stream.End_Block();
	Check(buffer.size() == sizeof(value), "nothing is written after a failure");

	std::vector<unsigned char> other;
	SaveStreamClass patched(other, SaveStreamClass::MODE_SAVE);
	patched.Begin_Block(1000);
	patched.Serialize(value);
	patched.Overwrite_Bytes(2, &value, sizeof(value));
	Check(patched.Was_Error(), "a patch past the written bytes fails, though the block has room there");
}


void Check_Load(void)
{
	std::vector<unsigned char> buffer;
	int value = 0x01020304;
	{
		SaveStreamClass stream(buffer, SaveStreamClass::MODE_SAVE);
		stream.Begin_Block(0);
		stream.Serialize(value);
	}
	SaveStreamClass stream(buffer, SaveStreamClass::MODE_LOAD);
	stream.Begin_Block(1000);
	int back = 0;
	stream.Serialize(back);
	Check(back == value && stream.Offset() == sizeof(value) && !stream.Was_Error(), "a load ignores a block and reads the value");
	stream.Serialize(back);
	Check(stream.Was_Error(), "a load past the end fails");
}


void Check_Trace(void)
{
	std::vector<unsigned char> buffer;
	std::vector<SaveTraceEntry> trace;
	int value = 3;
	SaveStreamClass stream(buffer, SaveStreamClass::MODE_SAVE);
	stream.Begin_Block(0);
	stream.Serialize(value);
	stream.Set_Trace(&trace);
	stream.Serialize(value);
	stream.Serialize(value);
	Check(trace.size() == 2 && trace[1].Offset == 2 * sizeof(value) && buffer.size() == 3 * sizeof(value), "a trace ends the block and sees every later write");
}


void Check_IDs(void)
{
	static char objects[400000];
	PointerIDTable table;
	for (int save = 0; save < 3; save++) {
		std::unordered_map<void const *, std::uint32_t> expected;
		bool same = true;
		unsigned int random = 12345 + save;
		for (int index = 0; index < 600000; index++) {
			random = random * 1103515245 + 12345;
			void const * const pointer = &objects[(random >> 8) % 25000 * 16 + save];
			std::uint32_t const id = expected.emplace(pointer, (std::uint32_t)expected.size() + 1).first->second;
			same = same && table.ID_Of(pointer) == id;
		}
		for (std::size_t index = 0; index < sizeof(objects); index++) {
			std::uint32_t const id = expected.emplace(&objects[index], (std::uint32_t)expected.size() + 1).first->second;
			same = same && table.ID_Of(&objects[index]) == id;
		}
		Check(same, "pointers are numbered in the order they are first met, past the table's first size");
		table.Restart();
	}
	Check(table.ID_Of(&objects[5]) == 1, "a new save numbers from 1");
}

} // namespace


int main(void)
{
	Check_Block();
	Check_Parts();
	Check_Scope();
	Check_Failure();
	Check_Load();
	Check_Trace();
	Check_IDs();

	std::printf("%-52s %s\n", "Save stream", Failures == 0 ? "ok" : "FAILED");
	std::printf("checked %d cases, %d mismatches\n", Checked, Failures);

	return(Failures == 0 ? 0 : 1);
}
