/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Holds the arithmetic of the advanced computer player to what manual/content/systems/advanced-ai.md describes. Needs no game data.

#include "always.h"

#include "advancedai/airules.h"
#include "advancedai/style.h"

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


void Test_Sight(void)
{
	using AdvancedAIRules::SightMapClass;
	static SightMapClass sight;
	sight.Mark_Circle(100, 60, 5);
	int wrong = 0;
	for (int y = 40; y < 80; y++) {
		for (int x = 80; x < 120; x++) {
			bool const inside = (x - 100) * (x - 100) + (y - 60) * (y - 60) <= 25;
			wrong += sight.Is_Seen(x, y) != inside ? 1 : 0;
		}
	}
	Check(wrong == 0, "a circle marks the cells within its radius and no others");

	sight.Clear();
	Check(!sight.Is_Seen(100, 60), "a cleared map sees nothing");
	sight.Mark_Circle(0, 0, 70);
	sight.Mark_Circle(SightMapClass::SIZE - 1, SightMapClass::SIZE - 1, 3);
	Check(sight.Is_Seen(0, 0) && sight.Is_Seen(70, 0) && !sight.Is_Seen(71, 0), "a circle over the edge is cut there");
	Check(sight.Is_Seen(SightMapClass::SIZE - 1, SightMapClass::SIZE - 1) && !sight.Is_Seen(-1, 0) && !sight.Is_Seen(0, SightMapClass::SIZE),
		"nothing off the map is seen");
}


void Test_Confidence(void)
{
	using namespace AdvancedAIRules;
	Check(Confidence(0) == 100 && Confidence(FRESH_FRAMES) == 100, "a fresh sighting counts in full");
	Check(Confidence((FRESH_FRAMES + FORGET_FRAMES) / 2) == 50, "it fades evenly");
	Check(Confidence(FORGET_FRAMES) == 0 && Confidence(FORGET_FRAMES * 10) == 0, "and is forgotten");
}


void Test_Distance(void)
{
	using AdvancedAIRules::Cells_Between;
	Check(Cells_Between(10, 10, 10, 10) == 0 && Cells_Between(10, 10, 30, 10) == 20 && Cells_Between(10, 10, 10, 4) == 6, "straight distances are exact");
	int worst = 0;
	for (int x = 0; x <= 40; x++) {
		for (int y = 0; y <= 40; y++) {
			int const guess = Cells_Between(0, 0, x, y);
			int const square = x * x + y * y;
			// Within a twelfth and one cell of the true distance.
			int const low = guess * 12 / 13 - 1;
			int const high = guess * 13 / 12 + 2;
			worst += (low > 0 && low * low > square) || high * high < square ? 1 : 0;
		}
	}
	Check(worst == 0, "slanted distances are near enough");
}


void Test_Needs(void)
{
	using namespace AdvancedAIRules;
	Check(Refineries_For_Ore(0) == 1 && Refineries_For_Ore(3000) == 2 && Refineries_For_Ore(13000) == 3 && Refineries_For_Ore(1000000) == 5,
		"refineries follow the ore in reach");
	Check(Ore_Share(0) == 100 && Ore_Share(10) == 100 && Ore_Share(20) == 70 && Ore_Share(45) == 30, "far ore counts for less");
	Check(Harvesters_For_Ore(0) == 2 && Harvesters_For_Ore(8000) == 4 && Harvesters_For_Ore(60000) == 30, "harvesters follow the ore in reach, and two always pay");
	Check(Defenses_Wanted(0, 0, 0) == 0 && Defenses_Wanted(6, 0, 0) == 2 && Defenses_Wanted(60, 0, 0) == 4, "a quiet match wants few defenses");
	Check(Defenses_Wanted(6, 8000, 0) == 4 && Defenses_Wanted(6, 0, 3000) == 4 && Defenses_Wanted(6, 10000000, 0) == 40, "an army and losses want more");
}


void Test_Square_Root(void)
{
	using AdvancedAIRules::Square_Root;
	bool exact = Square_Root(-4) == 0 && Square_Root(0) == 0;
	for (long long root = 1; root < 3000; root++) {
		exact = exact && Square_Root(root * root) == root && Square_Root(root * root + 2 * root) == root;
	}
	Check(exact, "the square root is rounded down");
	Check(Square_Root(4000000000000000000LL) == 2000000000LL, "a large number has one as well");
}


void Test_Learning(void)
{
	using namespace AdvancedAIRules;
	Check(Harvesters_Per_Refinery(2, 5000) == 3 && Harvesters_Per_Refinery(2, 400000) == 2 && Harvesters_Per_Refinery(0, 5000) == 0, "one more harvester for each refinery, unless money is plentiful or the rules want none");
	Check(Experience(0, 0, 500) == 100 && Experience(9000, 9000, 500) == 100, "a type without fights or with even ones keeps its rating");
	Check(Experience(0, 500, 500) == 85 && Experience(0, 100000, 500) == 15, "losses lower it, slowly at first and never below 15 percent");
	Check(Learn_Surprise(100, 5000, 5000) == 100 && Learn_Surprise(100, 11000, 5000) == 125, "an attack that meets more than was known raises the guess");
	Check(Learn_Surprise(300, 10000000, 0) == 300 && Learn_Surprise(50, 0, 10000000) == 50, "the guess stays between half and three times what is known");
	Check(Bold_Surprise(300, 0) == 300 && Bold_Surprise(300, 1) == 200 && Bold_Surprise(100, 5) == 100, "each round of patience leaves less of the guess");
	Check(Trade_For_Time(150, 700, 0, 400) == 15000 && Trade_For_Time(150, 700, -50, 400) == 15000, "without money only the price counts");
	Check(Trade_For_Time(200, 60, 400000, 54) < Trade_For_Time(200, 500, 400000, 80), "with much money the more expensive of two equal trades wins when it takes little longer");
	Check(Trade_For_Time(200, 60, 2000, 54) > Trade_For_Time(180, 500, 2000, 300), "with little money the better trade wins");
	Check(Do_Engineers_Pay(0, 1500, 500) && !Do_Engineers_Pay(0, 2000, 500) && Do_Engineers_Pay(2000, 3000, 500), "engineers are trained while they take more than they cost");
	Check(Experience(5000, 0, 500) == 200 && Experience(2000, 0, 500) == 166, "what it destroyed raises it, up to 200 percent");
}


void Test_Unseen(void)
{
	using AdvancedAIRules::Unseen_Defenders;
	Check(AdvancedAIRules::Doubt_After_Waiting(0) == 100 && AdvancedAIRules::Doubt_After_Waiting(2) == 100 && AdvancedAIRules::Doubt_After_Waiting(3) == 50 && AdvancedAIRules::Doubt_After_Waiting(9) == 0, "the guess at an unseen army fades from the third round of waiting on");
	Check(Unseen_Defenders(0, 10000) == 8000 && Unseen_Defenders(5000, 10000) == 4000, "of an enemy army nobody met yet, a part is still unseen");
	Check(Unseen_Defenders(10000, 10000) == 0 && Unseen_Defenders(20000, 10000) == 0, "an enemy army known to be large holds nothing more");

	using AdvancedAIRules::Odds_After_Waiting;
	Check(Odds_After_Waiting(130, 0) == 130 && Odds_After_Waiting(130, 1) == 120 && Odds_After_Waiting(130, 3) == 100, "patience that runs out lowers the odds step by step");
	Check(Odds_After_Waiting(130, 50) == 100 && Odds_After_Waiting(90, 50) == 90, "odds worse than even are only taken by a plan that asks for them");
}


void Test_Styles(void)
{
	bool are_named = true;
	for (int index = 0; index < static_cast<int>(PlayStyleType::COUNT); index++) {
		PlayStyleType const style = static_cast<PlayStyleType>(index);
		are_named = are_named && Play_Style_From_Key(Play_Style_Weights(style).Key, PlayStyleType::COUNT) == style;
	}
	Check(are_named, "each playing style is found by its name");
	Check(Play_Style_From_Key("", PlayStyleType::RAIDER) == PlayStyleType::RAIDER, "a name that is no style changes nothing");
	Check(&Play_Style_Weights(static_cast<PlayStyleType>(99)) == &Play_Style_Weights(PlayStyleType::BALANCED), "a style of a later build plays balanced");
	Check(Play_Style_From_Number(static_cast<int>(PlayStyleType::RAIDER)) == PlayStyleType::RAIDER && Play_Style_From_Number(-1) == PlayStyleType::BALANCED
		&& Play_Style_From_Number(99) == PlayStyleType::BALANCED, "a saved number that is no style gives the balanced one");
	Check(Play_Style_Choice(PLAY_STYLE_RANDOM) == PLAY_STYLE_RANDOM && Play_Style_Choice(2) == 2 && Play_Style_Choice(-2) == 0 && Play_Style_Choice(99) == 0,
		"a choice is a style or random, and balanced for anything else");
	Check(Play_Style_Choice_From_Key("random") == PLAY_STYLE_RANDOM && Play_Style_Choice_From_Key("Raider") == 3 && Play_Style_Choice_From_Key("") == 0
		&& Play_Style_Choice_From_Key("Later") == 0, "a choice is read by its name");
	std::array<int, static_cast<int>(PlayStyleType::COUNT)> drawn{};
	bool is_repeated = true;
	bool is_apart = false;
	for (unsigned int seed = 0; seed < 4000; seed++) {
		PlayStyleType const first = Play_Style_Drawn(PLAY_STYLE_RANDOM, seed, 0);
		drawn[static_cast<int>(first)]++;
		is_repeated = is_repeated && first == Play_Style_Drawn(PLAY_STYLE_RANDOM, seed, 0);
		is_apart = is_apart || first != Play_Style_Drawn(PLAY_STYLE_RANDOM, seed, 1);
	}
	Check(is_repeated && is_apart, "the seed and the seat decide a random style");
	Check(*std::min_element(drawn.begin(), drawn.end()) > 850, "every style is drawn about as often");
	Check(Play_Style_Drawn(1, 5, 0) == PlayStyleType::RUSHER && Play_Style_Drawn(99, 5, 0) == PlayStyleType::BALANCED, "a chosen style is not drawn");
	PlayStyleWeightsType const & balanced = Play_Style_Weights(PlayStyleType::BALANCED);
	Check(balanced.Defenses == 100 && balanced.Garrison == 100 && balanced.RaidWeight == 100 && balanced.RaidExtra == 0 && balanced.RaidEnd == 100 && balanced.StartTime == 100 && balanced.ArmyValue == 100 && balanced.Odds == 100
		&& balanced.Retreat == 100 && balanced.Patience == 100 && balanced.Pause == 100 && !balanced.IsFactoryFirst, "the balanced style changes nothing");
}


void Test_Saved_Numbers(void)
{
	using namespace AdvancedAIRules;
	Check(Saved_Choice(2, 3) == 2 && Saved_Choice(3, 3) == 0 && Saved_Choice(-1, 3) == 0, "a saved number that picks nothing gives the first");
	std::vector<Cell> way = {Cell(1, 1), Cell(2, 2)};
	int leg = 1;
	Check_Saved_Way(way, leg, Cell(9, 9));
	Check(leg == 1 && way.size() == 2, "a sound way from a save stays as it is");
	leg = 70;
	Check_Saved_Way(way, leg, Cell(9, 9));
	Check(leg == 1, "a leg past the end of the way becomes the last");
	way.clear();
	leg = -5;
	Check_Saved_Way(way, leg, Cell(9, 9));
	Check(leg == 0 && way.size() == 1 && way[0] == Cell(9, 9), "a way without points leads to the target");
}


void Test_Retreat(void)
{
	using namespace AdvancedAIRules;
	Check(Retreat_Odds(45, 0, 0) == 45 && Retreat_Odds(45, 30000, 30000) == 45, "an even fight keeps the plan's odds");
	Check(Retreat_Odds(45, 4000, 1000) == 22 && Retreat_Odds(45, 1000000, 0) == 15, "a fight that pays goes on, down to a third of them");
	Check(Retreat_Odds(45, 0, 1000000) == 67, "one that does not ends earlier");
	Check(Is_Spent(7, 20, 100) && !Is_Spent(8, 20, 100), "a large group turns back below 40 percent of its soldiers");
	Check(!Is_Spent(7, 20, 200) && !Is_Spent(1, 19, 100), "one that is clearly ahead goes on, and so does a small one");
}



void Test_Digging_In(void)
{
	using namespace AdvancedAIRules;
	Check(Is_Dug_In_Better(120, 100, false) && !Is_Dug_In_Better(119, 100, false), "a soldier digs in for a clear gain only");
	Check(Is_Dug_In_Better(90, 100, true) && !Is_Dug_In_Better(89, 100, true), "one that is dug in stays until it is clearly worse off");
	Check(Is_Dug_In_Better(1, 0, false) && !Is_Dug_In_Better(0, 0, false) && !Is_Dug_In_Better(0, 0, true), "without an enemy in reach there is no use in it");
	Check(Is_Blast_Worth_It(1000, 0, 600) && Is_Blast_Worth_It(1000, 333, 600) && !Is_Blast_Worth_It(1000, 334, 600), "a blast has to take three times as much from the enemies as from friends");
	Check(!Is_Blast_Worth_It(299, 0, 600), "a blast is not worth it against a few cheap soldiers");
	Check(!Is_Shot_Unwise(0, 0, true) && !Is_Shot_Unwise(10, 0, false), "a shot that hits no friend is never refused");
	Check(Is_Shot_Unwise(299, 100, true) && !Is_Shot_Unwise(300, 100, true), "with a choice of targets, a shot takes three times as much from the enemies as from friends");
	Check(Is_Shot_Unwise(99, 100, false) && !Is_Shot_Unwise(100, 100, false), "without one, it takes at least as much");
}


void Test_Stretches(void)
{
	using AdvancedAIRules::Stretches;
	Check(Stretches({true, true, true, true}) == 1 && Stretches({false, false, false}) == 0 && Stretches({}) == 0, "an open ring is one stretch, a closed one none");
	Check(Stretches({true, false, true, true}) == 1 && Stretches({true, false, true, false}) == 2, "a stretch goes on over the end of the ring");
}


void Test_Formation(void)
{
	using namespace AdvancedAIRules;
	bool in_order = true;
	bool in_reach = true;
	int places = 0;
	for (int strength = 1; strength <= 300; strength++) {
		int const last = Ranks_For(strength) - 1;
		in_order = in_order && Cells_Forward(LineType::FRONT, last, strength) > 0 && Cells_Forward(LineType::MIDDLE, 0, strength) < 0
			&& Cells_Forward(LineType::MIDDLE, last, strength) > Cells_Forward(LineType::BACK, 0, strength);
		int const side = Columns_For(strength) / 2 * 2;
		in_reach = in_reach && Cells_Between(0, 0, side, Cells_Forward(LineType::FRONT, 0, strength)) <= Formation_Reach(strength);
		in_order = in_order && Columns_For(strength) * Ranks_For(strength) >= places;
		places = Columns_For(strength) * Ranks_For(strength);
	}
	Check(in_order, "armor stands in front of soldiers, long-range weapons behind both, and a larger army has no fewer places");
	Check(in_reach, "who stands in the front line counts as in place");
}

} // namespace


int main(void)
{
	Test_Sight();
	Test_Confidence();
	Test_Distance();
	Test_Needs();
	Test_Square_Root();
	Test_Learning();
	Test_Unseen();
	Test_Styles();
	Test_Saved_Numbers();
	Test_Retreat();
	Test_Formation();
	Test_Digging_In();
	Test_Stretches();

	if (Failures != 0) {
		std::printf("%d of %d checks failed\n", Failures, Checked);
		return(1);
	}
	std::printf("%d checks passed\n", Checked);
	return(0);
}
