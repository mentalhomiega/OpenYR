/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Holds the Ares tunnel network lookup and entry test to the rules ares-tags.md gives for TunnelTypes:
// names match without regard to case, a network admits an object while it has a place left under
// Passengers and the object's Size is at most MaxSize, and both default to 0.
//
// Needs no game data.

#include "tunnelnet.h"

#include <cstdio>

namespace {

int Failures = 0;
int Checked = 0;


void Check(bool passed, char const * what)
{
	Checked++;
	if (!passed) {
		Failures++;
		std::printf("FAILED: %s\n", what);
	}
}


void Test_Find(void)
{
	std::vector<TunnelTypeStruct> types(2);
	types[0].Name = "SovTunnel";
	types[1].Name = "Sewer";
	Check(TunnelNetworks::Find(types, "SovTunnel") == 0, "a listed name is found");
	Check(TunnelNetworks::Find(types, "sewer") == 1, "names match without regard to case");
	Check(TunnelNetworks::Find(types, "Sew") == -1, "a prefix of a name does not match");
	Check(TunnelNetworks::Find(types, "SewerX") == -1, "a longer name does not match");
	Check(TunnelNetworks::Find(types, nullptr) == -1, "no name matches nothing");
	Check(TunnelNetworks::Find(std::vector<TunnelTypeStruct>(), "Sewer") == -1, "no network is found in an empty list");
}


void Test_Admits(void)
{
	TunnelTypeStruct type;
	Check(!TunnelNetworks::Admits(type, 0, 1.0), "the defaults of 0 admit nothing");

	type.Passengers = 3;
	type.MaxSize = 2.0;
	Check(TunnelNetworks::Admits(type, 0, 1.0), "an empty network admits a small object");
	Check(TunnelNetworks::Admits(type, 2, 2.0), "an object of exactly MaxSize enters the last place");
	Check(!TunnelNetworks::Admits(type, 3, 1.0), "a full network admits nothing");
	Check(!TunnelNetworks::Admits(type, 0, 3.0), "an object larger than MaxSize is refused");
	Check(TunnelNetworks::Admits(type, 1, 0.0), "an object of size 0 enters");
}

}


int main(void)
{
	Test_Find();
	Test_Admits();

	std::printf("%d of %d checks passed\n", Checked - Failures, Checked);
	return(Failures == 0 ? 0 : 1);
}
