/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "simmath.h"

// The C runtime results the simulation depends on, pinned as bit patterns. With FMA3 off they are
// the same on every x64 CPU; a machine whose runtime took the FMA3 path could differ in the last bit.

static int Failures = 0;

static uint64_t Bits(double value)
{
	uint64_t bits;
	std::memcpy(&bits, &value, sizeof(bits));
	return bits;
}

static void Expect(char const * what, double value, uint64_t expected)
{
	bool const passed = Bits(value) == expected;
	std::printf("  %-28s %016llx %s\n", what, (unsigned long long)Bits(value), passed ? "ok" : "FAILED");
	if (!passed) {
		Failures++;
	}
}

int main()
{
	Sim_Math_Init();
	// The rounding mode the game runs in.
	unsigned int control = 0;
	_controlfp_s(&control, _RC_CHOP, _MCW_RC);

	double const pi = 3.14159265358979323846;
	volatile double v;

	v = 0.1;  Expect("sin(0.1)", std::sin(v), 0x3fb98eaecb8bcb2cull);
	v = 1.0;  Expect("sin(1)", std::sin(v), 0x3feaed548f090ceeull);
	v = 100.5; Expect("sin(100.5)", std::sin(v), 0xbf9fb3f833470ff0ull);
	v = 0.1;  Expect("cos(0.1)", std::cos(v), 0x3fefd712f9a817c0ull);
	v = 1.0;  Expect("cos(1)", std::cos(v), 0x3fe14a280fb5068bull);
	v = 100.5; Expect("cos(100.5)", std::cos(v), 0x3feffc12adaecec1ull);
	v = pi / 3; Expect("tan(pi/3)", std::tan(v), 0x3ffbb67ae8584ca8ull);
	v = 0.3;  Expect("atan(0.3)", std::atan(v), 0x3fd2a73a661eaf05ull);
	v = 7.25; Expect("atan(7.25)", std::atan(v), 0x3ff6f08f07435febull);
	v = -2.0; Expect("atan2(-2, 3)", std::atan2(v, 3.0), 0xbfe2d0ead6066395ull);
	v = 0.7;  Expect("asin(0.7)", std::asin(v), 0x3fe8d00e692afd95ull);
	v = 0.5;  Expect("exp(0.5)", std::exp(v), 0x3ffa61298e1e069bull);
	v = 12.0; Expect("log(12)", std::log(v), 0x4003e116bcd39e7cull);
	v = 2.5;  Expect("pow(2.5, 1.3)", std::pow(v, 1.3), 0x400a53e07b9d09edull);

	std::printf("%s\n", Failures ? "FAILED" : "all ok");
	return Failures ? 1 : 0;
}
