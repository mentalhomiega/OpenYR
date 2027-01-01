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

#include "objectdisplayrules.h"
#include "phobosdrawrules.h"
#include "phobosbanner.h"
#include "phobosrules.h"

#include <climits>
#include <cstdio>
#include <string>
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


void Test_Drawing_Keys(void)
{
	using namespace PhobosDrawRules;
	Check(Pip_Order({}, 5) == std::vector<int>{0, 2, 3, 1, 4}, "gems go last by default and a new kind after them");
	Check(Pip_Order({1, 1, 9, 0}, 4) == std::vector<int>{1, 0, 2, 3}, "a double and an unknown kind are left out of the pip order");
	Check(Pip_Row(5, {2, 1, 0, 0}, {}, {}, 0) == std::vector<int>{2, 2, 5, 0, 0}, "ore is yellow and gems are blue");
	Check(Pip_Row(4, {2, 3}, {1, 0}, {7}, 9) == std::vector<int>{5, 5, 5, 7}, "a full row ends at its last pip");
	Check(Pip_Row(3, {1, 0}, {}, {7}, 9) == std::vector<int>{7, 9, 9}, "the empty frame fills the row");
	Check(Wrapped_Ammo_Frame(0, 3, 4, 7, 14) == 17 && Wrapped_Ammo_Frame(1, 3, 4, 7, 14) == 16, "a column shows the fullest row it reaches");
	Check(Wrapped_Ammo_Frame(2, 3, 4, 1, 20) == 20, "a column without a shot shows the first frame");
	Check(!Is_Disguise_Shown(0x47) && Is_Disguise_Shown(0x48) && Is_Disguise_Shown(0x77) && !Is_Disguise_Shown(0x78), "a blinking disguise shows for 48 frames");
	Check(Disguise_Shimmer(0x40) == 25 && Disguise_Shimmer(0x46) == 50 && Disguise_Shimmer(0x60) == 0, "a disguise shimmers as it changes");

	Check(Turret_Of_Shot(0, 2, 2) == 0 && Turret_Of_Shot(1, 2, 2) == 0 && Turret_Of_Shot(2, 2, 2) == 1 && Turret_Of_Shot(5, 2, 2) == 2 && Turret_Of_Shot(6, 2, 2) == 0, "each turret fires its share of the burst");
	Check(Turret_Of_Shot(5, 0, 2) == 0, "without BurstPerTurret the vehicle's own turret fires");
	Check(Barrel_Of_Shot(3, 1, 1) == 3 && Barrel_Of_Shot(4, 1, 1) == 0, "the barrels of all turrets take turns");
	Check(Forward_Lean(32, 0) == 8 && Forward_Lean(-32, 0) == -8 && Forward_Lean(1000, 0) == 32 && Forward_Lean(1, 0) == 0, "a speed of 32 leans a jumpjet by a sixteenth of a circle, and a quarter is the most");
	Check(Sideways_Lean(32, 32767) == 8 && Sideways_Lean(16, -16384) == -2 && Sideways_Lean(32, 0) == 0, "a turn leans it sideways by its speed");
	Check(Shadow_Scale(0.5, 1.0, 0.0) == 0.5 && Shadow_Scale(0.5, 2.0, 0.0) == 0.25 && Shadow_Scale(0.5, 2.0, 0.4) == 0.4 && Shadow_Scale(3.0, 1.0, 0.0) == 1.0, "a shadow shrinks with the height down to the least scale");
}


void Test_Object_Numbers(void)
{
	using namespace ObjectDisplayRules;
	Check(Text(150, 300, FormatType{}) == "150/300", "a number shows its maximum");
	Check(Text(150, 300, FormatType{false, false, true}) == "150", "HideMaxValue leaves the maximum out");
	Check(Text(100, 300, FormatType{false, true, true}) == "33%", "a percentage drops its fraction");
	Check(Text(75, 300, FormatType{true, true, false}) == "1:15", "a timer counts minutes and seconds");
	Check(Text(3725, 9999, FormatType{true, false, false}) == "1:02:05", "a timer over an hour has three parts");
	int value = 7;
	int maximum = 100;
	Scale(15, value, maximum);
	Check(value == 1 && maximum == 6, "a small value stays at least 1 when it is divided");
	value = 0;
	Scale(15, value, maximum);
	Check(value == 0 && maximum == 1, "a maximum stays at least 1 when it is divided");
	Check(Condition(0.51, 0.5, 0.25) == 0 && Condition(0.5, 0.5, 0.25) == 1 && Condition(0.25, 0.5, 0.25) == 2, "a condition starts at its ratio");
	Check(Digit_Frame('7', 2) == 27 && Digit_Frame('/', 1) == 32 && Digit_Frame('%', 0) == 31 && Digit_Frame(':', 2) == 35 && Digit_Frame('x', 0) == -1, "each condition has digits and signs of its own");
	Check(Share_Frame(0.5, 11) == 5 && Share_Frame(2.0, 11) == 10, "a share picks a frame of the file");
	Place const soldier = Foot_Place(true, 2, 0);
	Place const vehicle = Foot_Place(false, 0, 2);
	Check(soldier.X == 10 && soldier.Y == -27 && vehicle.X == -16 && vehicle.Y == 23, "the anchors of a soldier and a vehicle");
	Place const bottom = Structure_Place(CORNER_BOTTOM, 2, 3, 24);
	Check(bottom.X == 0 && bottom.Y == 30 + 44 + 24, "the bottom corner of a structure");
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


// The frames in which a banner of that Duration and Delay is on the screen, one letter a frame.
std::string Banner_Frames(int duration, int delay, int frames, PhobosBanner & banner)
{
	PhobosBannerType type;
	type.Duration = duration;
	type.Delay = delay;
	type.IsShapeRestarted = banner.ID != 0;
	banner.Duration = duration;
	banner.Delay = delay;
	std::string shown;
	for (int frame = 0; frame < frames; frame++) {
		banner.Advance(type);
		shown += banner.IsShown ? '#' : '.';
	}
	return(shown);
}


void Test_Banners(void)
{
	PhobosBanner banner;
	Check(Banner_Frames(-1, -1, 6, banner) == "######" && banner.ShapeFrame == 5, "a banner without a duration stays");
	banner = PhobosBanner();
	Check(Banner_Frames(3, -1, 6, banner) == "###...", "a banner without a delay goes for good");
	banner = PhobosBanner();
	Check(Banner_Frames(2, 3, 10, banner) == "##...###..", "a banner comes back after its delay");
	Check(banner.ShapeFrame == 5, "the shape goes on where it stopped");
	banner = PhobosBanner();
	banner.ID = 1;
	Banner_Frames(2, 3, 6, banner);
	Check(banner.ShapeFrame == 0, "SHP.RefreshAfterDelay starts the shape again");

	Check(PhobosBannerType::Start_Of(50, 800, 100, PhobosBannerType::ANCHOR_CENTER, true) == 350, "a banner stands on its middle");
	Check(PhobosBannerType::Start_Of(50, 800, 100, PhobosBannerType::ANCHOR_END, true) == 300, "a banner stands on its right side");
	Check(PhobosBannerType::Start_Of(100, 800, 100, PhobosBannerType::ANCHOR_START, true) == 700, "ClampToScreen keeps a banner in view");
	Check(PhobosBannerType::Start_Of(100, 800, 100, PhobosBannerType::ANCHOR_START, false) == 800, "without ClampToScreen a banner may stand outside");
	Check(PhobosBannerType::Start_Of(0, 80, 100, PhobosBannerType::ANCHOR_START, true) == 0, "a banner wider than the view starts at its edge");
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


void Test_Engineer_Repaired(void)
{
	using namespace PhobosRules;
	Check(Engineer_Repaired(100, 1000, 0, 0) == 1000, "an engineer repairs everything by default");
	Check(Engineer_Repaired(100, 1000, 250, 0) == 350, "a positive amount adds points");
	Check(Engineer_Repaired(100, 1000, 0, -25) == 350, "a negative amount adds a percentage");
	Check(Engineer_Repaired(100, 1000, 300, -25) == 350, "the lesser amount counts");
	Check(Engineer_Repaired(900, 1000, 250, -25) == 1000, "the result stops at the full strength");
}


void Test_Turret_Frames(void)
{
	using namespace PhobosRules;
	TurretFramesType frames;
	TurretAnimType anim;
	Check(frames.Is_Default() && anim.Frame(frames, 7, false, true) == 7, "a turret shows one frame for each facing by default");
	anim.Start_Firing(frames, false);
	Check(anim.FiringFrame == -1, "a turret without firing frames starts none");

	frames.Idle = 2;
	frames.LowPowerIdle = 1;
	frames.Firing = 3;
	frames.IdleRate = 2;
	Check(anim.Frame(frames, 5, false, true) == 10 && anim.Frame(frames, 5, false, true) == 10 && anim.Frame(frames, 5, false, true) == 11, "idle frames change at IdleRate");
	Check(anim.Frame(frames, 5, true, false) == 64 + 5, "the low power block follows the idle one");
	anim.Start_Firing(frames, false);
	Check(anim.Frame(frames, 5, false, true) == 96 + 15 && anim.Frame(frames, 5, false, true) == 96 + 16 && anim.Frame(frames, 5, false, true) == 96 + 17, "the firing block runs once");
	Check(anim.FiringFrame == -1 && anim.Frame(frames, 5, false, true) == 10, "the idle frames start anew after the shot");
}


void Test_Damaged_Output(void)
{
	using namespace PhobosRules;
	Check(Damaged_Output(200, 1.0, 0.5) == 100, "output follows health by default");
	Check(Damaged_Output(200, 0.0, 0.5) == 200, "a factor of 0 keeps the full output");
	Check(Damaged_Output(200, 0.5, 0.5) == 150, "half the output follows health");
	Check(Damaged_Output(200, 2.0, 0.25) == 0, "the output does not go below 0");
}


void Test_Superweapon_Rolls(void)
{
	using namespace PhobosRules;
	int const weights[] = {0, 3, 1};
	Check(Dice_Index(weights, 0.0) == 1 && Dice_Index(weights, 0.74) == 1 && Dice_Index(weights, 0.75) == 2, "a throw lands on the weight that covers it");
	Check(Dice_Index(weights, 1.0) == -1, "a throw of 1 picks nothing");
	int const none[] = {0, 0};
	Check(Dice_Index(none, 0.0) == -1, "weights of 0 pick nothing");

	int throws = 0;
	auto const half = [&throws] {throws++; return(0.5);};
	std::vector<std::vector<int>> const lists = {{0, 0, 1}, {1}};
	Check(Weighted_Rolls({}, {}, 3, half).empty() && throws == 0, "no weights, no throw");
	Check(Weighted_Rolls({}, lists, 3, half) == std::vector<int>{2} && throws == 1, "without chances there is one sure roll");
	std::vector<double> const chances = {1.0, 0.4, 0.5};
	throws = 0;
	Check(Weighted_Rolls(chances, lists, 3, half) == (std::vector<int>{2, 0}) && throws == 3, "each roll throws once, and the last list serves the rolls past it");
	Check(Weighted_Rolls(chances, lists, 2, half) == std::vector<int>{0}, "a pick past the end of the list is dropped");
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
	Check(!timer.Is_Ticking() && !timer.Completed(400), "a stopped timer stays stopped when resumed");
	timer.Start(500, 10);
	timer.Pause(510);
	timer.Resume(600);
	Check(timer.Completed(600), "a timer paused with no time left completes when resumed");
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


void Test_Shield_Drawing(void)
{
	using namespace PhobosRules;

	Check(Shield_Condition(100, 100, 0.5, 0.25) == 0 && Shield_Condition(51, 100, 0.5, 0.25) == 0, "a shield above the yellow share is green");
	Check(Shield_Condition(50, 100, 0.5, 0.25) == 1 && Shield_Condition(26, 100, 0.5, 0.25) == 1, "a shield at the yellow share is yellow");
	Check(Shield_Condition(25, 100, 0.5, 0.25) == 2 && Shield_Condition(0, 100, 0.5, 0.25) == 2, "a shield at the red share is red");

	PipFrames const none;
	PipFrames one;
	one.Green = 7;
	PipFrames three;
	three.Green = 1;
	three.Yellow = 2;
	three.Red = 3;
	Check(Shield_Pip_Frame(none, none, 0, 16) == 16 && Shield_Pip_Frame(none, none, 2, 5) == 5, "no frame set gives the built-in frame");
	Check(Shield_Pip_Frame(one, none, 0, 16) == 7 && Shield_Pip_Frame(one, none, 1, 16) == 7 && Shield_Pip_Frame(one, none, 2, 16) == 7, "one frame serves every condition");
	Check(Shield_Pip_Frame(three, none, 0, 16) == 1 && Shield_Pip_Frame(three, none, 1, 16) == 2 && Shield_Pip_Frame(three, none, 2, 16) == 3, "three frames follow the condition");
	Check(Shield_Pip_Frame(none, three, 1, 16) == 2, "a type that sets no frame follows the global frames");
	Check(Shield_Pip_Frame(one, three, 2, 16) == 7, "a type that sets a frame ignores the global frames");
	PipFrames partial;
	partial.Green = 4;
	partial.Red = 9;
	Check(Shield_Pip_Frame(partial, none, 1, 16) == 4 && Shield_Pip_Frame(partial, none, 2, 16) == 9, "an unset yellow frame takes the green one");

	Check(Shield_Pip_Count(false, 50, 100, 17) == 0, "a shield that is down fills no pips");
	Check(Shield_Pip_Count(true, 100, 100, 17) == 17 && Shield_Pip_Count(true, 50, 100, 17) == 9, "a share of the length rounds to the nearest pip");
	Check(Shield_Pip_Count(true, 1, 1000, 17) == 1, "a shield with strength fills at least one pip");
	Check(Shield_Pip_Count(true, 500, 100, 8) == 8, "the fill never passes the length");

	Check(Shield_Border_Frame(4, false) == 2 && Shield_Border_Frame(4, true) == 3, "a full sheet uses its third and fourth frames");
	Check(Shield_Border_Frame(2, false) == 0 && Shield_Border_Frame(2, true) == 1, "a short sheet uses its first and second frames");

	Check(Condition_Entry(10, 20, 30, 0, -1) == 10 && Condition_Entry(10, 20, 30, 1, -1) == 20 && Condition_Entry(10, 20, 30, 2, -1) == 30, "each condition picks its own entry");
	Check(Condition_Entry(10, -1, 30, 1, -1) == 10, "an unset yellow entry takes the green one");
	Check(Condition_Entry(10, 20, -1, 2, -1) == 20, "an unset red entry takes the yellow one");
	Check(Condition_Entry(10, -1, -1, 2, -1) == 10, "an unset red and yellow entry take the green one");
}


void Test_Shield_Modifiers(void)
{
	using namespace PhobosRules;

	Check(Shield_Transfer_Strength(50, 100, 300) == 150, "a shield keeps its share of the new maximum");
	Check(Shield_Transfer_Strength(1, 3, 2) == 1 && Shield_Transfer_Strength(1, 100, 10) == 0, "the transferred strength rounds to the nearest point");
	Check(Shield_Transfer_Strength(0, 100, 300) == 0, "a shield that is down stays down");

	Check(Rescale_Frames(100, 200, 400) == 200 && Rescale_Frames(100, 400, 200) == 50, "a timer keeps its share of the new rate");
	Check(Rescale_Frames(100, 0, 200) == 100, "a timer paced by no rate keeps its time");
	Check(Rescale_Frames(100, 200, 0) == 0, "an instant rate completes the timer");
}


void Test_Tint_Rules(void)
{
	using namespace PhobosRules;

	TintAmount const none;
	Check(none.Is_Empty() && Tint_Of(0, 0, 0, 0.0).Is_Empty(), "no colour and no intensity is no tint");
	TintAmount const red = Tint_Of(255, 0, 0, 0.0);
	Check(red.Red == 248 && red.Green == 0 && red.Blue == 0, "a channel is cut to the bits the palette keeps");
	TintAmount const green = Tint_Of(0, 255, 0, 0.0);
	Check(green.Green == 252, "green keeps six bits");
	Check(Tint_Of(-5, 300, 8, 0.0).Red == 0 && Tint_Of(-5, 300, 8, 0.0).Green == 252 && Tint_Of(-5, 300, 8, 0.0).Blue == 8, "channels are held between 0 and 255");
	Check(Tint_Of(0, 0, 0, 0.5).Intensity == 500 && Tint_Of(0, 0, 0, -0.25).Intensity == -250, "intensity is in thousandths");

	TintAmount total;
	Tint_Combine(total, Tint_Of(0x10, 0x00, 0x08, 0.5));
	Tint_Combine(total, Tint_Of(0x08, 0x20, 0x08, 0.25));
	Check(total.Red == 0x18 && total.Green == 0x20 && total.Blue == 0x08, "colours combine bit by bit");
	Check(total.Intensity == 750, "intensities add");

	Check(Tinted_Brightness(1000, 500) == 1500 && Tinted_Brightness(1000, -400) == 600, "intensity moves the brightness");
	Check(Tinted_Brightness(1500, 900) == 2000 && Tinted_Brightness(200, -900) == 0, "the brightness stays between 0 and 2000");
}


void Test_Cumulative_Animations(void)
{
	using namespace PhobosRules;

	Check(Cumulative_Anim_Index(1, 1, 3) == 0 && Cumulative_Anim_Index(2, 1, 3) == 1 && Cumulative_Anim_Index(3, 1, 3) == 2, "each instance steps to the next animation");
	Check(Cumulative_Anim_Index(9, 1, 3) == 2, "the last animation serves beyond the list");
	Check(Cumulative_Anim_Index(1, 2, 3) == 0 && Cumulative_Anim_Index(2, 2, 3) == 0 && Cumulative_Anim_Index(3, 2, 3) == 1 && Cumulative_Anim_Index(5, 2, 3) == 2, "a count increment steps the list on every few instances");
	Check(Cumulative_Anim_Index(2, 0, 3) == 1 && Cumulative_Anim_Index(2, -4, 3) == 1, "an increment below 1 counts as 1");
	Check(Cumulative_Anim_Index(0, 1, 3) == 0, "no active instance uses the first animation");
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


void Test_Ammo_Limits(void)
{
	using namespace PhobosRules;
	Check(Ammo_In_Limits(3, -1, -1), "no limit holds nothing back");
	Check(Ammo_In_Limits(0, -1, 0) && !Ammo_In_Limits(1, -1, 0), "the most ammunition for a change");
	Check(Ammo_In_Limits(5, 5, -1) && !Ammo_In_Limits(4, 5, -1), "the least ammunition for a change");
	Check(Ammo_In_Limits(3, 2, 4) && !Ammo_In_Limits(1, 2, 4) && !Ammo_In_Limits(5, 2, 4), "ammunition between two limits");
}


void Test_Turn_Between(void)
{
	using namespace PhobosRules;
	Check(Turn_Between(0x4000, 0x4000) == 0, "no turn");
	Check(Turn_Between(0x1000, 0xF000) == 0x2000 && Turn_Between(0xF000, 0x1000) == 0x2000, "the shorter way around past north");
	Check(Turn_Between(0x8000, 0) == 0x8000, "half a turn is the most");
	Check(Turn_Between(-0x4000, 0x4000) == 0x8000, "a direction below zero");
}


void Test_Burst_Part_Delay(void)
{
	using namespace PhobosRules;
	Check(Burst_Part_Delay(2, 4, 100, 1.0) == 50, "half a burst takes half of the delay");
	Check(Burst_Part_Delay(1, 3, 100, 1.0) == 33, "the part is rounded down");
	Check(Burst_Part_Delay(1, 2, 100, 0.5) == 25, "a faster firer waits less");
}


void Test_Eaten_Ore(void)
{
	using namespace PhobosRules;
	Check(Eaten_Ore_Value(12, 25, 1.0, 0, 0.25) == 300, "twelve units of ore at their price");
	Check(Eaten_Ore_Value(5, 25, 1.5, 0, 0.25) == 188, "a multiplier rounds to the nearest credit");
	Check(Eaten_Ore_Value(12, 25, 1.0, 2, 0.25) == 450, "two purifiers add half");
	Check(Eaten_Ore_Value(0, 25, 1.0, 2, 0.25) == 0, "no ore is worth nothing");
}


void Test_Build_Group(void)
{
	using namespace PhobosRules;
	BuildGroupMember const shared[] = {{2, 0, true}, {1, 0, false}};
	int const four[] = {4};
	int const three[] = {3};
	Check(!Build_Group(shared, four, 1, false, false).IsReached, "three of four leave room for one");
	Check(Build_Group(shared, three, 1, false, false).IsReached, "the members count together");
	Check(Build_Group(shared, three, 1, false, false).Removed == 0, "an empty queue loses nothing");
	Check(Build_Group(shared, four, 2, false, false).IsReached, "a type that counts twice needs room for two");

	BuildGroupMember const ordered[] = {{2, 2, true}, {1, 0, false}};
	Check(Build_Group(ordered, four, 1, false, false).Removed == 1, "the orders above the limit leave the queue");

	BuildGroupMember const other[] = {{1, 2, false}};
	Check(Build_Group(other, three, 1, false, false).IsReached, "orders count toward the limit");
	Check(Build_Group(other, three, 1, false, false).Removed == 0, "orders of another type do not stop the queue");
	Check(Build_Group(other, three, 1, false, true).Removed == -1, "orders of another type stop the queue when the key says so");

	BuildGroupMember const each[] = {{4, 0, false}, {0, 0, false}};
	int const limits[] = {4, 1};
	Check(!Build_Group(each, limits, 1, false, false).IsReached, "one member at its limit is not enough");
	Check(Build_Group(each, limits, 1, true, false).IsReached, "one member at its limit is enough when any may match");

	std::vector<int> raised = {2, 5};
	Raise_Build_Limits(raised, 3, 2, 2, 7);
	Check(raised[0] == 6 && raised[1] == 7, "extra types raise the limits up to the maximum");
}


void Test_Either_Of(void)
{
	using namespace PhobosRules;
	int first = 1;
	int second = 2;
	int * const none = nullptr;
	Check(Either_Of(&first, &second, true) == &first && Either_Of(&first, &second, false) == &second, "the wanted one of two");
	Check(Either_Of(none, &second, true) == &second && Either_Of(&first, none, false) == &first, "the other one when the wanted one is missing");
	Check(Either_Of(none, none, true) == nullptr, "neither exists");
}

}


void Test_Stacking_Modes(void)
{
	using namespace PhobosRules;

	Check(Stacked(30, 50, STACKING_OVERRIDE) == 50, "override takes the new time");
	Check(Stacked(30, 50, STACKING_SET_IF_ZERO) == 30 && Stacked(0, 50, STACKING_SET_IF_ZERO) == 50, "setifzero counts only without a running time");
	Check(Stacked(30, 50, STACKING_MIN) == 30 && Stacked(30, 50, STACKING_MAX) == 50, "min and max pick one of the two");
	Check(Stacked(30, 50, STACKING_ADD) == 80 && Stacked(30, 50, STACKING_SUBTRACT) == -20, "add and subtract");
	Check(Stacked(INT_MAX, 50, STACKING_ADD) == INT_MAX, "a sum stays within the range of a number");
	Check(Stacked(30, 50, STACKING_MULTIPLY) == 1500 && Stacked(30, 4, STACKING_DIVIDE) == 7, "multiply and divide");
	Check(Stacked(30, 0, STACKING_DIVIDE) == 30, "a division by nothing changes nothing");
}


void Test_Keyframes(void)
{
	using namespace PhobosRules;

	std::vector<KeyframeStart> const frames = {{0.5, 75}, {0.25, 25}};
	Check(Keyframe_Value(frames, 0.0, false) == 0, "there is no value before the first keyframe");
	Check(Keyframe_Value(frames, 0.25, false) == 25 && Keyframe_Value(frames, 0.49, false) == 25, "a value holds until the next keyframe");
	Check(Keyframe_Value(frames, 0.9, false) == 75, "the last value holds to the end");
	Check(Keyframe_Value(frames, 0.375, true) == 50, "linear keyframes move evenly");
	Check(Keyframe_Value(frames, 0.9, true) == 75, "the last linear keyframe holds as well");
}


int main(void)
{
	Test_Ammo_Limits();
	Test_Either_Of();
	Test_Burst_Part_Delay();
	Test_Build_Group();
	Test_Object_Numbers();
	Test_Eaten_Ore();
	Test_Turn_Between();
	Test_Burst_Delay();
	Test_Banners();
	Test_Affected_Lists();
	Test_Target_Filters();
	Test_Set_Or();
	Test_Area_Fire_Target();
	Test_Engineer_Repaired();
	Test_Turret_Frames();
	Test_Damaged_Output();
	Test_Superweapon_Rolls();
	Test_Capture_Allowed();
	Test_Extra_Warhead_Lists();
	Test_AutoDeath();
	Test_Shield_Numbers();
	Test_Shield_Hits();
	Test_Shield_Drawing();
	Test_Shield_Modifiers();
	Test_Tint_Rules();
	Test_Cumulative_Animations();
	Test_Laser_Trail_Segments();
	Test_Interception();
	Test_Critical_Hits();
	Test_Attached_Effect_Rules();
	Test_Stacking_Modes();
	Test_Keyframes();
	Test_Drawing_Keys();

	std::printf("%d of %d checks passed\n", Checked - Failures, Checked);
	return(Failures == 0 ? 0 : 1);
}
