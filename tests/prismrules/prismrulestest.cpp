/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Holds the Ares prism network arithmetic to the PrismForwarding page of the Ares documentation: the roles,
// the limits with their [General] fallbacks, the damage of the firing shot and the staggered charge.
//
// Needs no game data.

#include "prismforward.h"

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


void Test_Roles(void)
{
	Check(PrismRules::Parse_Role("forward", PRISM_ROLE_DEFAULT) == PRISM_ROLE_FORWARD, "forward supports only");
	Check(PrismRules::Parse_Role("ATTACK", PRISM_ROLE_DEFAULT) == PRISM_ROLE_ATTACK, "attack is read in any case");
	Check(PrismRules::Parse_Role("yes", PRISM_ROLE_DEFAULT) == PRISM_ROLE_YES, "yes supports and fires");
	Check(PrismRules::Parse_Role("no", PRISM_ROLE_DEFAULT) == PRISM_ROLE_NO, "no takes no part");
	Check(PrismRules::Parse_Role("true", PRISM_ROLE_DEFAULT) == PRISM_ROLE_YES, "a value Get_Bool reads as true is yes");
	Check(PrismRules::Parse_Role("maybe", PRISM_ROLE_NO) == PRISM_ROLE_NO, "an unknown word keeps the role");
	Check(PrismRules::Parse_Role("", PRISM_ROLE_DEFAULT) == PRISM_ROLE_DEFAULT, "an empty value keeps the role");
	Check(PrismRules::Supports(PRISM_ROLE_YES) && PrismRules::Supports(PRISM_ROLE_FORWARD) && !PrismRules::Supports(PRISM_ROLE_ATTACK), "yes and forward support");
	Check(PrismRules::Fires(PRISM_ROLE_YES) && PrismRules::Fires(PRISM_ROLE_ATTACK) && !PrismRules::Fires(PRISM_ROLE_FORWARD), "yes and attack fire");
}


void Test_Limits(void)
{
	Check(PrismRules::Limit(INT_MIN, 8) == 8, "an unset limit takes [General] PrismSupportMax");
	Check(PrismRules::Limit(3, 8) == 3, "a set limit replaces it");
	Check(PrismRules::Within(7, 8) && !PrismRules::Within(8, 8), "a limit of 8 admits eight");
	Check(PrismRules::Within(1000, -1), "-1 places no limit");
	Check(!PrismRules::Within(0, 0), "a limit of 0 admits none");
}


void Test_Damage(void)
{
	Check(PrismRules::Network_Damage(100, 0, 0.0) == 100, "no network leaves the shot alone");
	Check(PrismRules::Network_Damage(100, 0, 3.0) == 400, "two towers at 150% make 400%");
	Check(PrismRules::Network_Damage(100, 20, 1.0) == 240, "DamageAdd counts before the multiplier");
	Check(PrismRules::Network_Damage(100, -150, 1.0) == -100, "a negative total heals");
	Check(PrismRules::Network_Damage(33, 0, 0.5) == 49, "the result is cut to a whole number");
}


void Test_Chain_Wait(void)
{
	// The page's example: ChargeDelay 2 and a chain of three towers behind the firing one.
	Check(PrismRules::Chain_Wait(3, 3, 2) == 0, "the farthest tower starts at once");
	Check(PrismRules::Chain_Wait(3, 2, 2) == 2, "the next one 2 frames later");
	Check(PrismRules::Chain_Wait(3, 1, 2) == 4, "the nearest 2 frames after that");
	Check(PrismRules::Chain_Wait(3, 0, 2) == 6, "the firing tower last");
	Check(PrismRules::Chain_Wait(2, 0, 0) == 2, "a ChargeDelay below 1 counts as 1");
	Check(PrismRules::Chain_Wait(0, 0, 1) == 0, "a lone tower waits for its own charge only");
}


void Test_Beam_Boost(void)
{
	// The default -2 gives the stock beams: 3 pixels, or 5 for a supported firing tower.
	Check(PrismRules::Beam_Boost(-2, 1, true, true) == 2, "a supported firing beam gains 2 by default");
	Check(PrismRules::Beam_Boost(-2, 0, true, false) == 0, "an unsupported firing beam gains nothing");
	Check(PrismRules::Beam_Boost(-2, 3, false, true) == 0, "a support beam gains nothing with a negative intensity");
	Check(PrismRules::Beam_Boost(-5, 1, true, true) == 5, "a negative intensity is the firing beam's gain");

	// Intensity 1 on a chain of three towers behind the firing one.
	Check(PrismRules::Beam_Boost(1, 0, false, true) == 0, "the farthest beam gains nothing");
	Check(PrismRules::Beam_Boost(1, 1, false, true) == 1, "the next one gains 1");
	Check(PrismRules::Beam_Boost(1, 2, false, true) == 2, "the nearest support beam gains 2");
	Check(PrismRules::Beam_Boost(1, 3, true, true) == 3, "the firing beam gains 3");
	Check(PrismRules::Beam_Boost(2, 3, true, true) == 6, "the gain scales with the intensity");
	Check(PrismRules::Beam_Boost(0, 3, true, true) == 0, "intensity 0 thickens nothing");
}

}


int main(void)
{
	Test_Roles();
	Test_Limits();
	Test_Damage();
	Test_Chain_Wait();
	Test_Beam_Boost();

	std::printf("%d of %d checks passed\n", Checked - Failures, Checked);
	return(Failures == 0 ? 0 : 1);
}
