/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Checks the registry of shape memory (shapememory.h): an address inside a registered range has that range's serial,
// a retire ends it and moves the generation, and a range registered over memory that was never retired replaces the
// old one. Needs no game data.

#include "shapememory.h"

#include <cstdio>

namespace {

int Failures = 0;


void Check(bool condition, char const * what)
{
	std::printf("%-72s %s\n", what, condition ? "ok" : "FAILED");
	Failures += condition ? 0 : 1;
}

}


int main(void)
{
	static char block[256];
	static char other[64];

	Check(Shape_Memory_Serial(block) == 0, "memory that was never registered has no serial");

	unsigned const generation = Shape_Memory_Generation();
	Shape_Memory_Register(block + 16, 100);
	unsigned const serial = Shape_Memory_Serial(block + 16);
	Check(serial != 0, "the first byte of a registered range has a serial");
	Check(Shape_Memory_Serial(block + 115) == serial, "the last byte has the same serial");
	Check(Shape_Memory_Serial(block + 15) == 0 && Shape_Memory_Serial(block + 116) == 0, "the bytes around the range have none");
	Check(Shape_Memory_Generation() == generation, "registering moves no generation");

	Shape_Memory_Register(other, sizeof(other));
	Check(Shape_Memory_Serial(other + 5) != 0 && Shape_Memory_Serial(other + 5) != serial, "a second range has its own serial");
	Check(Shape_Memory_Serial(block + 50) == serial, "the first range keeps its serial");

	Shape_Memory_Retire(block + 17);
	Check(Shape_Memory_Generation() == generation && Shape_Memory_Serial(block + 50) == serial, "a retire of an address that starts no range does nothing");

	Shape_Memory_Retire(block + 16);
	Check(Shape_Memory_Serial(block + 50) == 0, "a retired range has no serial");
	Check(Shape_Memory_Generation() != generation, "a retire moves the generation");

	Shape_Memory_Register(block + 16, 100);
	Check(Shape_Memory_Serial(block + 50) != 0 && Shape_Memory_Serial(block + 50) != serial, "the same memory registered again has a new serial");

	unsigned const before = Shape_Memory_Generation();
	unsigned const replaced = Shape_Memory_Serial(block + 50);
	Shape_Memory_Register(block + 100, 100);
	Check(Shape_Memory_Serial(block + 50) == 0, "a range registered over part of another ends the other");
	Check(Shape_Memory_Serial(block + 110) != 0 && Shape_Memory_Serial(block + 110) != replaced, "the new range has a new serial");
	Check(Shape_Memory_Generation() != before, "ending the other range moves the generation");

	Shape_Memory_Register(NULL, 10);
	Shape_Memory_Register(block, 0);
	Check(Shape_Memory_Serial(block) == 0, "an empty range registers nothing");

	std::printf("%d failures\n", Failures);
	return(Failures == 0 ? 0 : 1);
}
