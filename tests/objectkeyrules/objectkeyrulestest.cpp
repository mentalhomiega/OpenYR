/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Holds the decisions in objectkeyrules.h to what the manual pages describe.
//
// Needs no game data.

#include "objectkeyrules.h"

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


void Test_Survivors(void)
{
	Check(ObjectKeyRules::Rank_Index(false, false) == 0, "a rookie is rank 0");
	Check(ObjectKeyRules::Rank_Index(true, false) == 1, "a veteran is rank 1");
	Check(ObjectKeyRules::Rank_Index(true, true) == 2, "an elite object that is also flagged veteran is rank 2");

	Check(ObjectKeyRules::Pilot_Escape_Fraction(-1, 0.5) == 0.5, "a negative pilot chance uses CrewEscape");
	Check(ObjectKeyRules::Pilot_Escape_Fraction(0, 0.5) == 0.0, "a pilot chance of 0 never escapes");
	Check(ObjectKeyRules::Pilot_Escape_Fraction(75, 0.5) == 0.75, "75 percent is 0.75");
	Check(ObjectKeyRules::Pilot_Escape_Fraction(400, 0.5) == 1.0, "a pilot chance above 100 is 100 percent");

	Check(ObjectKeyRules::Pilot_Count(-1, true) == 1, "a unit that stock rules let crew out gets one pilot");
	Check(ObjectKeyRules::Pilot_Count(-1, false) == 0, "a transport gets no pilot by default");
	Check(ObjectKeyRules::Pilot_Count(3, false) == 3, "Survivor.Pilots lifts the transport rule");
	Check(ObjectKeyRules::Pilot_Count(0, true) == 0, "Survivor.Pilots=0 leaves none");

	Check(ObjectKeyRules::Pilots_Killed_After_Theft(0, 0) == 0, "a thief without VehicleThief.KillPilots kills nobody");
	Check(ObjectKeyRules::Pilots_Killed_After_Theft(1, 2) == 3, "a second theft adds to the pilots already killed");
	Check(ObjectKeyRules::Pilots_Killed_After_Theft(1, -1) == -1, "VehicleThief.KillPilots=-1 kills them all");
	Check(ObjectKeyRules::Pilots_Killed_After_Theft(-1, 2) == -1, "all stay killed after a later theft");
	Check(ObjectKeyRules::Pilots_Left(3, 0) == 3, "no killed pilot leaves the count alone");
	Check(ObjectKeyRules::Pilots_Left(3, 2) == 1, "two killed pilots leave one of three");
	Check(ObjectKeyRules::Pilots_Left(1, 4) == 0, "more killed pilots than there are leave none");
	Check(ObjectKeyRules::Pilots_Left(3, -1) == 0, "all killed leaves none");

	Check(ObjectKeyRules::Passenger_Survives(-1, 99), "an unset chance leaves the stock rule alone");
	Check(!ObjectKeyRules::Passenger_Survives(0, 0), "a chance of 0 kills every passenger");
	Check(ObjectKeyRules::Passenger_Survives(100, 99), "a chance of 100 saves every passenger");
	Check(ObjectKeyRules::Passenger_Survives(50, 49) && !ObjectKeyRules::Passenger_Survives(50, 50), "a chance of 50 saves rolls below 50");
}


void Test_None_Text(void)
{
	Check(ObjectKeyRules::Names_Nothing("none"), "none names nothing");
	Check(ObjectKeyRules::Names_Nothing("NONE"), "none is read in any case");
	Check(!ObjectKeyRules::Names_Nothing(""), "an empty text is not none");
	Check(!ObjectKeyRules::Names_Nothing("nonexistent"), "a longer word is not none");
}


void Test_Factory_Owners(void)
{
	std::vector<std::string> const list = ObjectKeyRules::Split_List(" Americans ,Russians,, French");
	Check(list.size() == 3, "a list drops empty entries");
	Check(list[0] == "Americans" && list[1] == "Russians" && list[2] == "French", "a list drops the spaces around each name");
	Check(ObjectKeyRules::Split_List("").empty(), "an empty text names nothing");
	Check(ObjectKeyRules::Names_Contain(list, "russians"), "a name is found in any case");
	Check(!ObjectKeyRules::Names_Contain(list, "Koreans"), "a name that is not listed is not found");

	std::vector<std::string> const none;
	std::vector<std::string> const american = {"Americans"};
	std::vector<std::string> const russian = {"Russians"};
	std::vector<std::string> const both = {"Americans", "Russians"};
	Check(ObjectKeyRules::Factory_Owners_Allow(none, none, none), "no lists allow a house with no factory");
	Check(!ObjectKeyRules::Factory_Owners_Allow(american, none, none), "an owner list needs a factory");
	Check(ObjectKeyRules::Factory_Owners_Allow(american, none, american), "a factory of a listed country allows the type");
	Check(!ObjectKeyRules::Factory_Owners_Allow(american, none, russian), "a factory of an unlisted country does not");
	Check(ObjectKeyRules::Factory_Owners_Allow(american, none, both), "one factory of a listed country is enough");
	Check(!ObjectKeyRules::Factory_Owners_Allow(none, american, american), "a house with only forbidden factories is refused");
	Check(ObjectKeyRules::Factory_Owners_Allow(none, american, both), "a factory of another country allows the type");
	Check(ObjectKeyRules::Factory_Owners_Allow(none, american, none), "a house with no factory is left to the other rules");
}


void Test_Converted_Strength(void)
{
	Check(ObjectKeyRules::Converted_Strength(150, 300, 400) == 200, "half of 300 becomes half of 400");
	Check(ObjectKeyRules::Converted_Strength(300, 300, 400) == 400, "full strength stays full");
	Check(ObjectKeyRules::Converted_Strength(1, 1000, 100) == 1, "a living object keeps at least 1 strength");
	Check(ObjectKeyRules::Converted_Strength(0, 300, 400) == 0, "a dead object stays at 0");
	Check(ObjectKeyRules::Converted_Strength(100, 0, 400) == 100, "a type with no maximum leaves the strength alone");
	Check(ObjectKeyRules::Converted_Strength(2000000000, 2000000000, 2000000000) == 2000000000, "a large strength does not overflow");
}


void Test_Spy_Effects(void)
{
	Check(ObjectKeyRules::Spy_Money_Taken(10000, 0.5, 0) == 5000, "a share alone takes that share");
	Check(ObjectKeyRules::Spy_Money_Taken(10000, 0.0, 1500) == 1500, "an amount alone takes that amount");
	Check(ObjectKeyRules::Spy_Money_Taken(10000, 0.5, 1500) == 1500, "both keys take the smaller, here the amount");
	Check(ObjectKeyRules::Spy_Money_Taken(1000, 0.5, 1500) == 500, "both keys take the smaller, here the share");
	Check(ObjectKeyRules::Spy_Money_Taken(800, 0.0, 1500) == 800, "the theft never exceeds the money");
	Check(ObjectKeyRules::Spy_Money_Taken(0, 0.5, 100) == 0, "a victim with no money loses none");
	Check(ObjectKeyRules::Spy_Money_Taken(10000, 0.0, 0) == 0, "no keys take nothing");

	Check(ObjectKeyRules::Stolen_Tech_Mask({3, 5}) == 0x28u, "indexes 3 and 5 are bits 3 and 5");
	Check(ObjectKeyRules::Stolen_Tech_Mask({31}) == 0x80000000u, "index 31 is the top bit");
	Check(ObjectKeyRules::Stolen_Tech_Mask({-1, 32, 100}) == 0, "indexes outside 0 to 31 are ignored");
	Check(ObjectKeyRules::Stolen_Techs_Satisfied(0, {}), "a type that requires none is satisfied");
	Check(ObjectKeyRules::Stolen_Techs_Satisfied(0x28u, {3, 5}), "all the required kinds stolen satisfies it");
	Check(!ObjectKeyRules::Stolen_Techs_Satisfied(0x08u, {3, 5}), "one missing kind does not");
	Check(ObjectKeyRules::Stolen_Techs_Satisfied(0x1F8u, {3, 5}), "extra stolen kinds do no harm");
}

void Test_Passengers(void)
{
	Check(ObjectKeyRules::Passenger_Allowed("E1", {}, {}), "no lists admit everyone");
	Check(ObjectKeyRules::Passenger_Allowed("e1", {"E1", "E2"}, {}), "an allowed name is admitted whatever its case");
	Check(!ObjectKeyRules::Passenger_Allowed("ENGINEER", {"E1", "E2"}, {}), "a name outside a non-empty allowed list is refused");
	Check(!ObjectKeyRules::Passenger_Allowed("E1", {}, {"E1"}), "a disallowed name is refused");
	Check(!ObjectKeyRules::Passenger_Allowed("E1", {"E1"}, {"E1"}), "disallowed wins over allowed");
	Check(ObjectKeyRules::Passenger_Allowed("E2", {}, {"E1"}), "a name outside the disallowed list is admitted");
}


void Test_Payload_And_Ammo(void)
{
	std::vector<int> counts = ObjectKeyRules::Payload_Counts(3, {});
	Check(counts.size() == 3 && counts[0] == 1 && counts[2] == 1, "no counts make every entry one");
	counts = ObjectKeyRules::Payload_Counts(3, {2, 4});
	Check(counts[0] == 2 && counts[1] == 4 && counts[2] == 4, "the last count repeats for the entries after it");
	counts = ObjectKeyRules::Payload_Counts(1, {5, 6, 7});
	Check(counts.size() == 1 && counts[0] == 5, "extra counts are ignored");

	Check(ObjectKeyRules::No_Ammo_Weapon_Active(1, 3, 0, 0), "a type out of ammunition uses its NoAmmoWeapon");
	Check(!ObjectKeyRules::No_Ammo_Weapon_Active(1, 3, 1, 0), "a type with ammunition left does not");
	Check(ObjectKeyRules::No_Ammo_Weapon_Active(1, 3, 1, 1), "NoAmmoAmount raises the threshold");
	Check(!ObjectKeyRules::No_Ammo_Weapon_Active(-1, 3, 0, 0), "without NoAmmoWeapon nothing changes");
	Check(!ObjectKeyRules::No_Ammo_Weapon_Active(1, -1, -1, 0), "unlimited ammunition never switches weapons");
}


void Test_Selection_And_Triplets(void)
{
	std::vector<bool> kept = ObjectKeyRules::Selection_Kept({true, false, true});
	Check(!kept[0] && kept[1] && !kept[2], "low priority objects drop out when a normal one was caught");
	kept = ObjectKeyRules::Selection_Kept({true, true});
	Check(kept[0] && kept[1], "low priority objects stay when nothing else was caught");
	kept = ObjectKeyRules::Selection_Kept({false, false});
	Check(kept[0] && kept[1], "normal objects always stay");

	int values[3] = {7, 7, 7};
	Check(ObjectKeyRules::Parse_Triplet("64, 0,96", values) && values[0] == 64 && values[1] == 0 && values[2] == 96, "decimal triplets parse");
	Check(ObjectKeyRules::Parse_Triplet("40h,0h,60h", values) && values[0] == 64 && values[1] == 0 && values[2] == 96, "hexadecimal triplets parse");
	Check(ObjectKeyRules::Parse_Triplet("-5,0,1", values) && values[0] == -5, "negative values parse");
	Check(!ObjectKeyRules::Parse_Triplet("1,2", values) && values[0] == -5, "a short list reports failure and leaves the result");
}


void Test_EMP_Recover_Mission(void)
{
	Check(ObjectKeyRules::Takes_EMP_Recover_Mission(true, false, false, false), "a computer player's object takes the mission");
	Check(!ObjectKeyRules::Takes_EMP_Recover_Mission(false, false, false, false), "without the key the mission stays, as stock");
	Check(!ObjectKeyRules::Takes_EMP_Recover_Mission(true, true, false, false), "a human player's object keeps its mission");
	Check(!ObjectKeyRules::Takes_EMP_Recover_Mission(true, false, true, false), "a harvester goes back to harvesting");
	Check(!ObjectKeyRules::Takes_EMP_Recover_Mission(true, false, false, true), "an unloading object keeps unloading");
}


void Test_Shut_Down(void)
{
	Check(!ObjectKeyRules::Shut_Down(false, false, false, false, false, false, false), "an object with none of the keys works");
	Check(ObjectKeyRules::Shut_Down(true, false, false, false, false, false, false), "a PoweredUnit vehicle without its structure stops");
	Check(!ObjectKeyRules::Shut_Down(true, false, true, false, false, false, false), "a PoweredUnit vehicle in a structure keeps working");
	Check(!ObjectKeyRules::Shut_Down(true, true, false, false, false, false, false), "a PoweredUnit vehicle with its structure works");
	Check(ObjectKeyRules::Shut_Down(false, false, false, true, false, false, false), "a PoweredBy vehicle without a listed structure stops");
	Check(!ObjectKeyRules::Shut_Down(false, false, false, true, true, false, false), "a PoweredBy vehicle with one listed structure works");
	Check(ObjectKeyRules::Shut_Down(false, false, false, false, false, true, false), "an object without its operator stops");
	Check(!ObjectKeyRules::Shut_Down(false, false, false, false, false, true, true), "an object with its operator works");
	Check(ObjectKeyRules::Shut_Down(false, false, false, true, true, true, false), "power alone does not replace the operator");

	Check(ObjectKeyRules::Operator_Present(true, 1, 0), "_ANY_ takes any passenger");
	Check(!ObjectKeyRules::Operator_Present(true, 0, 0), "_ANY_ still needs a passenger");
	Check(!ObjectKeyRules::Operator_Present(false, 2, 0), "a list needs a passenger of a listed type");
	Check(ObjectKeyRules::Operator_Present(false, 2, 1), "one listed passenger is enough");
}


void Test_Cloning_Facility(void)
{
	Check(ObjectKeyRules::Cloning_Facility_Copies(true, false, false, false, true), "a land facility copies a land vehicle");
	Check(ObjectKeyRules::Cloning_Facility_Copies(true, false, true, true, true), "a naval facility copies a ship");
	Check(!ObjectKeyRules::Cloning_Facility_Copies(true, false, true, false, true), "a naval facility skips a land vehicle");
	Check(!ObjectKeyRules::Cloning_Facility_Copies(true, true, false, false, true), "a structure with Factory set copies nothing");
	Check(!ObjectKeyRules::Cloning_Facility_Copies(true, false, false, false, false), "Cloneable=no is never copied");
	Check(!ObjectKeyRules::Cloning_Facility_Copies(false, false, false, false, true), "a structure without the key copies nothing");
}

}


void Test_Culling(void)
{
	double const red = 0.25;
	double const yellow = 0.5;
	Check(ObjectKeyRules::Culling_Health_Reached(0.25, 0, red, yellow), "0 culls at the red level");
	Check(!ObjectKeyRules::Culling_Health_Reached(0.3, 0, red, yellow), "0 spares a yellow victim");
	Check(ObjectKeyRules::Culling_Health_Reached(0.5, -1, red, yellow), "-1 culls at the yellow level");
	Check(ObjectKeyRules::Culling_Health_Reached(0.1, -1, red, yellow), "-1 culls a red victim too");
	Check(!ObjectKeyRules::Culling_Health_Reached(0.6, -1, red, yellow), "-1 spares a green victim");
	Check(ObjectKeyRules::Culling_Health_Reached(1.0, -2, red, yellow), "-2 culls at any health");
	Check(ObjectKeyRules::Culling_Health_Reached(0.39, 40, red, yellow), "40 culls below 40%");
	Check(!ObjectKeyRules::Culling_Health_Reached(0.4, 40, red, yellow), "40 spares a victim at 40%");
	Check(!ObjectKeyRules::Culling_Health_Reached(1.0, 250, red, yellow), "a threshold above 100 counts as 100");
	Check(ObjectKeyRules::Culling_Health_Reached(0.99, 250, red, yellow), "100 culls any damaged victim");

	Check(!ObjectKeyRules::Culling_Needs_Roll(100), "a chance of 100 needs no roll");
	Check(!ObjectKeyRules::Culling_Needs_Roll(0), "a chance of 0 needs no roll");
	Check(!ObjectKeyRules::Culling_Needs_Roll(-5), "a negative chance needs no roll");
	Check(ObjectKeyRules::Culling_Needs_Roll(70), "a chance of 70 is rolled");
}


void Test_Weighted_Pick(void)
{
	std::vector<int> const even = {1, 1, 1};
	Check(ObjectKeyRules::Weight_Total(even) == 3, "three weights of 1 make 3");
	bool same = true;
	for (int roll = 0; roll < 3; roll++) {
		same = same && ObjectKeyRules::Weighted_Index(even, roll) == roll;
	}
	Check(same, "with every weight 1 the roll is the choice");

	std::vector<int> const weighted = {2, 0, 1};
	Check(ObjectKeyRules::Weight_Total(weighted) == 3, "a weight of 0 adds nothing");
	Check(ObjectKeyRules::Weighted_Index(weighted, 0) == 0 && ObjectKeyRules::Weighted_Index(weighted, 1) == 0, "a weight of 2 takes two rolls");
	Check(ObjectKeyRules::Weighted_Index(weighted, 2) == 2, "a weight of 0 is skipped");
	Check(ObjectKeyRules::Weighted_Index(weighted, 3) == -1, "a roll past the total picks nothing");
	Check(ObjectKeyRules::Weight_Total({0, -4}) == 0, "negative weights count as 0");
}


void Test_Rubble_Strength(void)
{
	Check(ObjectKeyRules::Rubble_Strength(0, 500) == 500, "0, the default, gives full strength");
	Check(ObjectKeyRules::Rubble_Strength(300, 500) == 300, "a positive value is used as written");
	Check(ObjectKeyRules::Rubble_Strength(500, 500) == 500, "full strength itself is used as written");
	Check(ObjectKeyRules::Rubble_Strength(501, 500) == 500, "a value over full strength gives full strength");
	Check(ObjectKeyRules::Rubble_Strength(-1, 500) == 5, "-1 is 1% of full strength");
	Check(ObjectKeyRules::Rubble_Strength(-50, 500) == 250, "-50 is half of full strength");
	Check(ObjectKeyRules::Rubble_Strength(-99, 500) == 495, "-99 is 99% of full strength");
	Check(ObjectKeyRules::Rubble_Strength(-1, 50) == 1, "a percentage keeps at least 1 point");
	Check(ObjectKeyRules::Rubble_Strength(-100, 500) == 500, "-100 gives full strength");
}


int main(void)
{
	Test_Survivors();
	Test_None_Text();
	Test_Factory_Owners();
	Test_Converted_Strength();
	Test_Spy_Effects();
	Test_Passengers();
	Test_Payload_And_Ammo();
	Test_Selection_And_Triplets();
	Test_EMP_Recover_Mission();
	Test_Shut_Down();
	Test_Cloning_Facility();
	Test_Culling();
	Test_Weighted_Pick();
	Test_Rubble_Strength();

	std::printf("%d of %d checks passed\n", Checked - Failures, Checked);
	return(Failures == 0 ? 0 : 1);
}
