/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Holds the Phobos decisions in phobosrules.h to what the manual pages describe.
//
// Needs no game data.

#include "phobosrules.h"

#include <cstdio>
#include <vector>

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


void Test_Burst_Delay(void)
{
	int const one[] = {10};
	Check(PhobosRules::Burst_Delay(one, 1, 1) == 10, "one delay applies after the first shot");
	Check(PhobosRules::Burst_Delay(one, 1, 4) == 10, "the last delay repeats for later shots");
	Check(PhobosRules::Burst_Delay(one, 1, 0) == 0, "a list gives no wait before the first shot");

	int const list[] = {2, -1, 7};
	Check(PhobosRules::Burst_Delay(list, 3, 1) == 2, "the first entry follows the first shot");
	Check(PhobosRules::Burst_Delay(list, 3, 2) == -1, "a negative entry keeps the stock delay for its shot");
	Check(PhobosRules::Burst_Delay(list, 3, 3) == 7, "the third entry follows the third shot");
	Check(PhobosRules::Burst_Delay(list, 3, 9) == 7, "a shot beyond the list uses the last entry");

	Check(PhobosRules::Burst_Delay(nullptr, 0, 1) == -1, "an empty list keeps the stock delay");

	int const zero[] = {0};
	Check(PhobosRules::Burst_Delay(zero, 1, 1) == 0, "a delay of 0 is kept");
}


void Test_Affected_Lists(void)
{
	using namespace PhobosRules;
	bool ok = false;
	Check(Parse_Flags("units, Infantry", TARGET_NAMES, ok) == (TARGET_UNITS | TARGET_INFANTRY) && ok, "a target list joins its names, in any case");
	Check(Parse_Flags("all", TARGET_NAMES, ok) == TARGET_ALL, "all names every target");
	Check(Parse_Flags("none", TARGET_NAMES, ok) == TARGET_NONE && ok, "none names nothing");
	Check(Parse_Flags("land,tanks", TARGET_NAMES, ok) == TARGET_LAND && !ok, "an unknown name adds nothing and is reported");
	Check(Parse_Flags("team", HOUSE_NAMES, ok) == (HOUSE_OWNER | HOUSE_ALLIES), "team is the owner and its allies");
	Check(Parse_Flags("others", HOUSE_NAMES, ok) == (HOUSE_ALLIES | HOUSE_ENEMIES), "others is allies and enemies");
	Check(Parse_Flags("self,enemy", HOUSE_NAMES, ok) == (HOUSE_OWNER | HOUSE_ENEMIES), "self and enemy are aliases");
}


void Test_Target_Filters(void)
{
	using namespace PhobosRules;
	unsigned const units_infantry = TARGET_UNITS | TARGET_INFANTRY;
	Check(!Cell_Allowed(units_infantry, false, false, true), "a list without empty refuses an empty cell");
	Check(Cell_Allowed(units_infantry, true, false, true), "a list without land or water allows an occupied cell");
	Check(Cell_Allowed(units_infantry, true, true, true), "a list without land or water allows an occupied water cell");
	Check(!Cell_Allowed(TARGET_LAND | TARGET_UNITS, true, true, true), "land alone refuses a water cell");
	Check(Cell_Allowed(TARGET_WATER | TARGET_EMPTY, false, true, true), "water and empty allow an empty water cell");
	Check(!Cell_Allowed(TARGET_NONE, true, false, false), "none refuses every cell");

	Check(Techno_Allowed(units_infantry, KIND_INFANTRY, false), "infantry is allowed by infantry");
	Check(!Techno_Allowed(units_infantry, KIND_BUILDING, false), "a structure needs buildings");
	Check(Techno_Allowed(units_infantry, KIND_AIRCRAFT, false), "an aircraft counts as a unit");
	Check(!Techno_Allowed(units_infantry, KIND_AIRCRAFT, true), "an aircraft counted apart needs aircraft");
	Check(!Techno_Allowed(TARGET_LAND, KIND_UNIT, false), "a list of cells only refuses every object");

	Check(House_Allowed(HOUSE_ENEMIES, false, false, false), "enemies allows an enemy");
	Check(!House_Allowed(HOUSE_ENEMIES, false, false, true), "enemies refuses an ally");
	Check(!House_Allowed(HOUSE_ENEMIES, true, false, true), "enemies refuses the owner");
	Check(House_Allowed(HOUSE_NEUTRAL, false, true, true), "neutral allows a neutral house even when allied");
	Check(House_Allowed(HOUSE_ENEMIES, false, true, false), "a neutral enemy is still an enemy");
	Check(House_Allowed(HOUSE_OWNER, true, true, true), "owner allows the owner");
}



void Test_Set_Or(void)
{
	using namespace PhobosRules;
	Check(Set_Or(-1, true) && !Set_Or(-1, false), "an unset switch takes the fallback");
	Check(Set_Or(1, false) && !Set_Or(0, true), "a set switch overrides the fallback");
}


void Test_Capture_Allowed(void)
{
	using namespace PhobosRules;
	Check(Capture_Allowed(1, 1, 2, false, false) && !Capture_Allowed(2, 1, 2, false, false), "a unit fits only in a free slot");
	Check(Capture_Allowed(1, 1, 1, false, true), "a one-slot controller that lets go may take another unit");
	Check(Capture_Allowed(2, 2, 2, false, true) && !Capture_Allowed(0, 3, 2, false, true), "letting go makes room only up to the slots there are");
	Check(!Capture_Allowed(0, 1, 0, false, true), "a controller with no slots takes nothing");
	Check(Capture_Allowed(9, 3, 2, true, false), "an infinite controller takes any unit");
}


void Test_Extra_Warhead_Lists(void)
{
	using namespace PhobosRules;
	int const damages[] = {50, 20};
	Check(List_Entry<int>(damages, 0, 99) == 50 && List_Entry<int>(damages, 1, 99) == 20, "each place takes its entry");
	Check(List_Entry<int>(damages, 5, 99) == 20, "a place beyond the list takes the last entry");
	Check(List_Entry<int>(std::span<int const>(), 0, 99) == 99, "an empty list takes the fallback");

	int const weights[] = {0, 3, 1};
	Check(Weight_Sum(weights) == 4, "the weights add up");
	Check(Weighted_Index(weights, 0) == 1 && Weighted_Index(weights, 2) == 1 && Weighted_Index(weights, 3) == 2, "a draw lands on the weight that covers it");
	Check(Weighted_Index(weights, 4) == -1 && Weighted_Index(weights, -1) == -1, "a draw out of range picks nothing");
	int const none[] = {0, 0};
	Check(Weight_Sum(none) == 0 && Weighted_Index(none, 0) == -1, "zero weights pick nothing");
}


void Test_Area_Fire_Target(void)
{
	using namespace PhobosRules;
	bool ok = false;
	Check(Parse_Choice("Random", AREA_FIRE_TARGET_NAMES, AREA_FIRE_BASE, ok) == AREA_FIRE_RANDOM && ok, "random is read in any case");
	Check(Parse_Choice("self", AREA_FIRE_TARGET_NAMES, AREA_FIRE_BASE, ok) == AREA_FIRE_SELF && ok, "self is read");
	Check(Parse_Choice("cell", AREA_FIRE_TARGET_NAMES, AREA_FIRE_BASE, ok) == AREA_FIRE_BASE && !ok, "an unknown target keeps base");
}


void Test_AutoDeath(void)
{
	using namespace PhobosRules;
	bool ok = false;
	Check(Parse_Choice(" Consumer ", POWER_STATE_NAMES, POWER_STATE_NONE, ok) == POWER_STATE_LOW && ok, "consumer is low power");
	Check(Parse_Choice("brownout", POWER_STATE_NAMES, POWER_STATE_FULL, ok) == POWER_STATE_FULL && !ok, "an unknown state keeps the fallback");

	Check(Power_State_Kills(POWER_STATE_LOW, true) && !Power_State_Kills(POWER_STATE_LOW, false), "low kills only in low power");
	Check(Power_State_Kills(POWER_STATE_FULL, false) && !Power_State_Kills(POWER_STATE_FULL, true), "full kills only in full power");
	Check(!Power_State_Kills(POWER_STATE_NONE, true), "none never kills");

	Check(Money_Kills(500, 500, -1) && !Money_Kills(501, 500, -1), "Max alone kills at or below it");
	Check(Money_Kills(500, -1, 500) && !Money_Kills(499, -1, 500), "Min alone kills at or above it");
	Check(Money_Kills(300, 500, 100) && !Money_Kills(600, 500, 100), "both kill inside the range");
	Check(!Money_Kills(300, 100, 500), "a Min above Max never kills");
	Check(!Money_Kills(0, -1, -1), "no limits never kill");

	Check(Exist_Kills(1, 3, true) && !Exist_Kills(0, 3, true), "TechnosExist.Any kills when one type exists");
	Check(Exist_Kills(3, 3, false) && !Exist_Kills(2, 3, false), "TechnosExist without Any needs every type");
	Check(Dont_Exist_Kills(0, 2, false) && !Dont_Exist_Kills(1, 2, false), "TechnosDontExist without Any needs every type gone");
	Check(Dont_Exist_Kills(1, 2, true) && !Dont_Exist_Kills(2, 2, true), "TechnosDontExist.Any kills when one type is gone");
	Check(!Exist_Kills(0, 0, true) && !Dont_Exist_Kills(0, 0, false), "an empty list never kills");

	Check(Owner_Change_Kills(true, true, true, true), "both directions kill on any change");
	Check(Owner_Change_Kills(true, false, true, false) && !Owner_Change_Kills(true, false, false, true), "HumanToComputer alone kills only that way");
	Check(!Owner_Change_Kills(true, false, true, true), "HumanToComputer alone ignores a change between humans");
	Check(Owner_Change_Kills(false, true, false, true), "ComputerToHuman alone kills that way");
	Check(!Owner_Change_Kills(false, false, true, false), "neither direction never kills");
}


void Test_Shield_Numbers(void)
{
	using namespace PhobosRules;

	Check(Shield_Amount(0.0, 400) == 0, "0 heals nothing");
	Check(Shield_Amount(0.25, 400) == 100, "a fraction is a share of the full strength");
	Check(Shield_Amount(1.0, 400) == 400, "1 is the full strength");
	Check(Shield_Amount(0.005, 300) == 2, "a share rounds to the nearest point");
	Check(Shield_Amount(-0.1, 400) == -40, "a negative share drains");
	Check(Shield_Amount(1.1, 400) == 1, "a value above 1 is that many points");
	Check(Shield_Amount(25.9, 400) == 25, "an absolute value drops its fraction");

	Check(Saturating_Multiply(INT_MIN, 1.0) == INT_MIN && Saturating_Multiply(INT_MAX, 2.0) == INT_MAX, "a product stays inside an int");
	Check(Saturating_Multiply(100, 1.5) == 150 && Saturating_Multiply(7, 0.5) == 3, "a product drops its fraction");

	FrameTimer timer;
	Check(!timer.Has_Started() && !timer.Completed(0), "a new timer has not started");
	timer.Start(100, 30);
	Check(timer.In_Progress(129) && !timer.Completed(129) && timer.Completed(130), "a timer completes after its frames");
	timer.Pause(110);
	Check(!timer.In_Progress(200) && timer.Time_Left(200) == 20 && timer.Has_Started(), "a paused timer keeps its frames");
	timer.Resume(300);
	Check(timer.Time_Left(310) == 10 && timer.Completed(320), "a resumed timer counts on from where it stopped");
	timer.Stop();
	Check(!timer.Has_Started(), "a stopped timer has not started");
	timer.Resume(400);
	Check(timer.Completed(400), "a stopped timer that resumes completes at once");
}


void Test_Shield_Hits(void)
{
	using namespace PhobosRules;

	ShieldHit hit;
	hit.Damage = 100;
	hit.ArmorDamage = 50;
	hit.Strength = 200;
	hit.MaxStrength = 200;
	hit.ShieldVersus = 0.5;
	ShieldHitResult result = Shield_Take_Hit(hit);
	Check(result.Strength == 150 && result.Passed == 0 && !result.IsBroken, "the shield takes the hit after its armor");

	hit.PassPercent = 0.25;
	result = Shield_Take_Hit(hit);
	Check(result.Strength == 150 && result.Passed == 25, "PassPercent of the damage before armor reaches the object");

	hit.PassPercent = 0.0;
	hit.AbsorbPercent = 0.5;
	result = Shield_Take_Hit(hit);
	Check(result.Strength == 175 && result.Taken == 25 && result.Passed == 0, "AbsorbPercent scales the shield's share");

	hit.AbsorbPercent = 1.0;
	hit.Strength = 30;
	result = Shield_Take_Hit(hit);
	Check(result.IsBroken && result.Strength == 0 && result.Passed == 40, "a broken shield passes on what was left, before armor");

	hit.IsAbsorbOverDamage = true;
	result = Shield_Take_Hit(hit);
	Check(result.IsBroken && result.Passed == 0, "AbsorbOverDamage keeps what is left");

	hit.IsAbsorbOverDamage = false;
	hit.Strength = 50;
	result = Shield_Take_Hit(hit);
	Check(result.IsBroken && result.Passed == 0, "a hit of exactly the shield's strength breaks it and passes nothing");

	hit.Strength = 200;
	hit.Maximum = 20;
	result = Shield_Take_Hit(hit);
	Check(result.Strength == 180 && result.Taken == 20, "ReceivedDamage.Maximum caps the shield's damage");

	hit.Maximum = INT_MAX;
	hit.Minimum = 60;
	hit.ArmorDamage = 0;
	result = Shield_Take_Hit(hit);
	Check(result.Strength == 140 && result.Taken == 60, "ReceivedDamage.Minimum raises it");

	hit.Minimum = INT_MIN;
	hit.Strength = 30;
	hit.ArmorDamage = 50;
	hit.ArmorMultiplier = 2.0;
	result = Shield_Take_Hit(hit);
	Check(result.Passed == 80, "the left-over damage is multiplied back by the armor multiplier");

	ShieldHit heal;
	heal.Damage = -40;
	heal.ArmorDamage = -40;
	heal.Strength = 100;
	heal.MaxStrength = 120;
	result = Shield_Take_Hit(heal);
	Check(result.Strength == 120 && result.Passed == 0, "healing fills a damaged shield up to its strength and stops there");

	heal.Strength = 120;
	result = Shield_Take_Hit(heal);
	Check(result.Strength == 120 && result.Passed == -40, "a full shield passes healing on");

	heal.TechnoVersus = -1.0;
	result = Shield_Take_Hit(heal);
	Check(result.Passed == 0, "healing that the object's armor would turn into damage is dropped");

	ShieldHit none;
	none.Damage = 100;
	none.Strength = 100;
	none.MaxStrength = 100;
	result = Shield_Take_Hit(none);
	Check(result.Strength == 100 && result.Passed == 0, "a hit the shield armor stops does nothing to the object");
}


void Test_Laser_Trail_Segments(void)
{
	using namespace PhobosRules;

	Check(!Trail_Segment_Due(128, 0, 0, 128) && Trail_Segment_Due(129, 0, 0, 128), "a segment is due past SegmentLength, not at it");
	Check(Trail_Segment_Due(80, 80, 80, 128), "the length is measured in three dimensions");
	Check(Trail_Segment_Due(0, 0, -200, 128), "a climb or fall counts toward the length");
	Check(Trail_Segment_Due(100000, 100000, 0, 128), "a long jump does not overflow");

	Check(Trail_Segment_Drawn(0, 0, false), "a due segment is drawn without IgnoreVertical");
	Check(!Trail_Segment_Drawn(16, -16, true), "IgnoreVertical hides a segment that moved 16 leptons or less across the ground");
	Check(Trail_Segment_Drawn(-17, 0, true) && Trail_Segment_Drawn(0, 17, true), "IgnoreVertical draws one that moved further on either axis");

	Check(LASER_TRAIL_DRAW_NAMES[0].Value == LASER_TRAIL_LASER && LASER_TRAIL_DRAW_NAMES[2].Value == LASER_TRAIL_RADBEAM, "DrawType names map to their kinds");
}


void Test_Interception(void)
{
	using namespace PhobosRules;

	Check(In_Guard_Range(1024LL * 1024, 1024, 0) && !In_Guard_Range(1025LL * 1025, 1024, 0), "the guard range includes its edge");
	Check(!In_Guard_Range(255LL * 255, 1024, 256) && In_Guard_Range(256LL * 256, 1024, 256), "the minimum range keeps out nearer projectiles");
	Check(!In_Guard_Range(1, 0, 0) && In_Guard_Range(0, 0, 0), "a guard range of 0 reaches only the interceptor's own point");
	Check(In_Guard_Range(46341LL * 46341, 46341, 0), "a long range does not overflow");

	Check(Intercepted_Strength(100, 30, 1.0) == 70, "a hit takes its damage from the projectile's strength");
	Check(Intercepted_Strength(100, 30, 0.5) == 85, "Verses scales the hit");
	Check(Intercepted_Strength(100, 33, 0.5) == 84, "the scaled hit drops its fraction");
	Check(Intercepted_Strength(10, 30, 1.0) == 0, "strength stops at 0");
}


void Test_Critical_Hits(void)
{
	using namespace PhobosRules;

	Check(Crit_Roll_Lands(0.25, 0.25) && !Crit_Roll_Lands(0.25, 0.2500001), "a roll lands up to the chance itself");
	Check(Crit_Roll_Lands(1.0, 1.0), "a chance of 1 always lands");

	Check(Crit_Chance_For_Firer(0.5, false, 2.0) == 0.5, "VeteranCritChance needs the CRITCHANCE ability");
	Check(Crit_Chance_For_Firer(0.25, true, 2.0) == 0.5, "the ability multiplies the chance");
	Check(Crit_Chance_For_Firer(0.25, true, -1.0) == 0.0, "a negative multiplier cancels the chance");

	Check(Health_In_Threshold(1.0, 0.0, 1.0) && Health_In_Threshold(0.01, 0.0, 1.0), "the default limits allow any living object");
	Check(!Health_In_Threshold(0.5, 0.5, 1.0) && Health_In_Threshold(0.51, 0.5, 1.0), "AffectsAbovePercent leaves out its own value");
	Check(Health_In_Threshold(0.5, 0.0, 0.5) && !Health_In_Threshold(0.51, 0.0, 0.5), "AffectsBelowPercent includes its own value");
	Check(!Health_In_Threshold(0.0, 0.5, 0.6) && Health_In_Threshold(0.0, 0.0, 0.6), "an object without health passes only an AffectsAbovePercent of 0 or less");

	Check(Crit_Damage(100, false, 1.5) == 100 && Crit_Damage(100, true, 1.5) == 150, "firepower applies only when asked");
	Check(Crit_Damage(15, true, 1.1) == 16 && Crit_Damage(10, true, 0.25) == 2, "the multiplied damage drops its fraction");
}


void Test_Attached_Effect_Rules(void)
{
	using namespace PhobosRules;

	Check(Health_In_Threshold(0.5, -1.0, 1.0) && !Health_In_Threshold(0.5, 0.5, 1.0), "the lower health bound leaves out its own value");
	Check(Health_In_Threshold(0.0, 0.0, 1.0) && !Health_In_Threshold(0.0, 0.1, 1.0), "no health left passes a lower bound of 0");
	Check(!Health_In_Threshold(0.5, -1.0, -1.0), "an unset upper health bound of -1 never passes");

	bool ok = true;
	Check(Parse_Flags("move, firing", DISCARD_NAMES, ok) == (DISCARD_MOVE | DISCARD_FIRING) && ok, "DiscardOn joins its conditions");
	Check(Parse_Flags("drain,inrange,outofrange,harvesting,mission,landtype,sequence", DISCARD_NAMES, ok)
		== (DISCARD_DRAIN | DISCARD_INRANGE | DISCARD_OUTOFRANGE | DISCARD_HARVESTING | DISCARD_MISSION | DISCARD_LANDTYPE | DISCARD_SEQUENCE) && ok, "every DiscardOn condition has a name");

	std::vector<int> const sequences = {3, 7};
	Check(Sequence_Discards(sequences, true, -1, 3) && !Sequence_Discards(sequences, true, 3, 4), "an immediate sequence discard needs a listed sequence now");
	Check(!Sequence_Discards(sequences, false, -1, 3) && !Sequence_Discards(sequences, false, 3, 3), "a sequence discard waits while the listed sequence plays");
	Check(Sequence_Discards(sequences, false, 3, 4) && !Sequence_Discards(sequences, false, 4, 3), "a sequence discard comes when a listed sequence ends");
	Check(Range_Discards(true, false, 512, 512) && !Range_Discards(true, false, 513, 512), "inrange includes the weapon's own range");
	Check(Range_Discards(false, true, 512, 512) && !Range_Discards(false, true, 511, 512), "outofrange includes the weapon's own range");
	Check(Range_Discards(false, true, 0, -1) && !Range_Discards(true, false, 0, -1), "with no weapon only outofrange ends an effect");

	Check(Passenger_Deletion_Time(false, 0, 1.0, -1, 100, true, 3) == 300 && Passenger_Deletion_Time(false, 0, 1.0, -1, 100, false, 3) == 100,
		"the deletion rate is multiplied by a size above 1 only with SizeMultiply");
	Check(Passenger_Deletion_Time(true, 800, 0.5, -1, 100, true, 3) == 400 && Passenger_Deletion_Time(true, 800, 0.5, 250, 100, true, 3) == 250,
		"the cost-based deletion time ignores size and is capped");

	std::vector<int> const forced = {2, -1, 1};
	std::vector<int> const decision = {512, 1024, 2048};
	Check(Force_In_Range_Choice(forced, decision, 512) == 2, "the first in-range weapon is forced, its own range included");
	Check(Force_In_Range_Choice(forced, decision, 800) == -1, "a -1 entry in range keeps the usual weapon");
	Check(Force_In_Range_Choice(forced, decision, 2000) == 1, "a later entry is forced when the earlier ones do not reach");
	Check(Force_In_Range_Choice(forced, decision, 3000) == -1, "out of every range nothing is forced");
	Check(Parse_Flags("all", EXPIRE_TRIGGER_NAMES, ok) == EXPIRE_ON_ALL, "all expire triggers");
	Check(Parse_Choice("PausedTemporal", EFFECT_ANIM_ACTION_NAMES, EFFECT_ANIM_HIDES, ok) == EFFECT_ANIM_PAUSED_TEMPORAL && ok, "an animation action is read by name");

	Check(Effect_Duration(100, false, 2.0, false, 2.0) == 100, "the duration stays without the Apply switches");
	Check(Effect_Duration(100, true, 1.5, false, 2.0) == 150, "firepower lengthens the duration");
	Check(Effect_Duration(100, false, 1.0, true, 2.0) == 50, "armor shortens the duration");
	Check(Effect_Duration(100, true, 1.5, true, 4.0) == 37, "firepower applies before armor, each dropping its fraction");
	Check(Effect_Duration(-1, true, 2.0, true, 2.0) == -1, "an endless duration stays endless");
	Check(Effect_Duration(100, true, -1.0, false, 1.0) == 0, "a negative firepower gives no duration");
	Check(Effect_Duration(100, false, 1.0, true, 0.0) == 100, "an armor multiplier of 0 leaves the duration");

	Check(Cumulative_Choice(2, -1, 2, -1, false) == EFFECT_ATTACH_ADD, "no limit adds another instance");
	Check(Cumulative_Choice(3, 3, 1, -1, false) == EFFECT_ATTACH_REFRESH_ONE, "at Cumulative.MaxCount one instance is refreshed");
	Check(Cumulative_Choice(1, 3, 1, 1, true) == EFFECT_ATTACH_REFRESH_ALL, "at the source limit RefreshAll refreshes them all");
	Check(Cumulative_Choice(1, 3, 0, 1, false) == EFFECT_ATTACH_ADD, "the source limit counts only that source");

	Check(Refresh_Restarts(100, 50, false) && !Refresh_Restarts(50, 100, false), "a shorter attach keeps the longer remaining time");
	Check(Refresh_Restarts(50, 100, true), "ReplaceLongerDuration always restarts");
	Check(Refresh_Restarts(100, 100, false), "an equal duration restarts");

	Check(Ammo_In_Bounds(3, -1, -1) && Ammo_In_Bounds(0, 0, 0) && !Ammo_In_Bounds(1, 0, 0), "ammo bounds of -1 are unset");
	Check(Ammo_In_Bounds(5, 2, -1) && !Ammo_In_Bounds(1, 2, -1), "the minimum ammo bound includes its own value");

	std::vector<int> const none;
	std::vector<int> const minimums = {2, 3};
	std::vector<int> const maximums = {4};
	Check(Effect_Count_Matches(1, none, none, 0) && !Effect_Count_Matches(0, none, none, 0), "a cumulative requirement without counts needs one instance");
	Check(!Effect_Count_Matches(1, minimums, none, 0) && Effect_Count_Matches(2, minimums, none, 0), "the minimum count includes its own value");
	Check(!Effect_Count_Matches(2, minimums, none, 5) && Effect_Count_Matches(3, minimums, none, 5), "types past the end of the count list use its last entry");
	Check(Effect_Count_Matches(4, none, maximums, 1) && !Effect_Count_Matches(5, none, maximums, 1), "the maximum count includes its own value");

	double const multipliers[] = {1.5, 0.5};
	Check(Effect_Weapon_Range(1024, multipliers, 0.0) == 768, "range multipliers apply in turn");
	Check(Effect_Weapon_Range(1024, {}, 1.5) == 1408, "extra range is in cells");
	double const negative[] = {-2.0};
	Check(Effect_Weapon_Range(1024, negative, 1.0) == 256, "a negative multiplier counts as 0");
	Check(Effect_Weapon_Range(256, {}, -3.0) == 0, "the range never drops below 0");
}

}


int main(void)
{
	Test_Burst_Delay();
	Test_Affected_Lists();
	Test_Target_Filters();
	Test_Set_Or();
	Test_Area_Fire_Target();
	Test_Capture_Allowed();
	Test_Extra_Warhead_Lists();
	Test_AutoDeath();
	Test_Shield_Numbers();
	Test_Shield_Hits();
	Test_Laser_Trail_Segments();
	Test_Interception();
	Test_Critical_Hits();
	Test_Attached_Effect_Rules();

	std::printf("%d of %d checks passed\n", Checked - Failures, Checked);
	return(Failures == 0 ? 0 : 1);
}
