/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * Follows ideas of the Advanced AI by Rampastring in Vinifera (GPL-3.0-or-later).
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "coord.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <vector>


// Arithmetic of the advanced computer player that needs no game object, so a test can run it on its own. Whole numbers only: every
// machine of a match must reach the same decision.
namespace AdvancedAIRules
{

// A number from a save that picks one of count things, or the first one when there is no such thing.
constexpr int Saved_Choice(int number, int count)
{
	return(number >= 0 && number < count ? number : 0);
}


// A way from a save that is under way always has a next point: without one, the target is the only point.
inline void Check_Saved_Way(std::vector<Cell> & way, int & leg, Cell const & target)
{
	if (way.empty()) {
		way.push_back(target);
	}
	leg = std::clamp(leg, 0, static_cast<int>(way.size()) - 1);
}


// The cells one computer player sees at one moment, a bit for each.
class SightMapClass
{
	public:
		static constexpr int SIZE = 512;

		void Clear(void) {Rows = {};}

		// Marks every cell at most radius cells from the center.
		void Mark_Circle(int x, int y, int radius)
		{
			for (int dy = -radius; dy <= radius; dy++) {
				int reach = 0;
				while ((reach + 1) * (reach + 1) + dy * dy <= radius * radius) {
					reach++;
				}
				Mark_Row(y + dy, x - reach, x + reach);
			}
		}

		bool Is_Seen(int x, int y) const
		{
			return(x >= 0 && x < SIZE && y >= 0 && y < SIZE && (Rows[y][x / 64] >> (x % 64) & 1) != 0);
		}

	private:
		void Mark_Row(int y, int from, int to)
		{
			from = std::max(from, 0);
			to = std::min(to, SIZE - 1);
			if (y < 0 || y >= SIZE || from > to) {
				return;
			}
			for (int word = from / 64; word <= to / 64; word++) {
				std::uint64_t bits = ~std::uint64_t(0);
				if (word == from / 64) {
					bits &= ~std::uint64_t(0) << (from % 64);
				}
				if (word == to / 64) {
					bits &= ~std::uint64_t(0) >> (63 - to % 64);
				}
				Rows[y][word] |= bits;
			}
		}

		std::array<std::array<std::uint64_t, SIZE / 64>, SIZE> Rows = {};
};


// How much an enemy that moves still counts, in percent, after it was last seen: in full for FRESH_FRAMES, then less until it is
// forgotten at FORGET_FRAMES.
constexpr int FRESH_FRAMES = 30 * 15;
constexpr int FORGET_FRAMES = 6 * 60 * 15;

constexpr int Confidence(int frames_unseen)
{
	if (frames_unseen <= FRESH_FRAMES) {
		return(100);
	}
	return(std::max(0, 100 - (frames_unseen - FRESH_FRAMES) * 100 / (FORGET_FRAMES - FRESH_FRAMES)));
}


// Distance in cells, near enough for ranges and never above the true one by more than a twelfth.
constexpr int Cells_Between(int x1, int y1, int x2, int y2)
{
	int const dx = x1 > x2 ? x1 - x2 : x2 - x1;
	int const dy = y1 > y2 ? y1 - y2 : y2 - y1;
	return(dx > dy ? dx + dy * 3 / 8 : dy + dx * 3 / 8);
}

inline int Cells_Between(Cell const & from, Cell const & to)
{
	return(Cells_Between(from.X, from.Y, to.X, to.Y));
}


// With more money than this, in credits, a house does not lack money but factories to spend it in.
constexpr int WELL_OFF = 12000;
// With this much, the technology comes before more of the same, and there may be more factories.
constexpr int RICH = 30000;
// With this much, more ore would not help before the match is over.
constexpr int ORE_IS_NOTHING = 100000;


// How many harvesters the house keeps for each refinery, where the rules give a computer player so many. One more pays for itself in minutes.
constexpr int Harvesters_Per_Refinery(int by_rules, int money)
{
	return(by_rules > 0 && money < ORE_IS_NOTHING ? by_rules + 1 : by_rules);
}


// How much ore so many cells from a construction yard counts for, in percent of ore beside it. A harvester brings less of the far ore home.
constexpr int Ore_Share(int cells)
{
	return(std::clamp(130 - cells * 3, 30, 100));
}


// How many harvesters the ore around a base is worth at most, given its worth in credits. Fewer than two would stop the income with the first loss.
constexpr int Harvesters_For_Ore(int credits)
{
	constexpr int LEAST_EACH = 2000;
	return(std::max(2, credits / LEAST_EACH));
}


// How many refineries the ore around a base feeds, given its worth in credits.
constexpr int Refineries_For_Ore(int credits)
{
	return(std::clamp((credits + 17000) / 10000, 1, 5));
}


// How many base defenses the house wants after so many minutes, against what it knows of the enemies' army and what it lost lately.
constexpr int Defenses_Wanted(int minutes, long long enemy_army, long long structures_lost)
{
	long long const by_time = std::min(minutes / 3, 4);
	return(static_cast<int>(std::min(by_time + enemy_army / 4000 + structures_lost / 1500, 40LL)));
}


// How well a type did so far, in percent of a type that destroys as much as it costs. Few fights say little.
constexpr int Experience(long long destroyed, long long lost, int price)
{
	long long const doubt = 2LL * price + 2000;
	return(static_cast<int>(std::clamp((destroyed + doubt) * 100 / (lost + doubt), 15LL, 200LL)));
}


// A hundred times the value of a trade once the time a factory needs for the object counts beside its price. All factories together spend the money
// at hand in about eleven minutes, so the more of it there is, the more an object is worth that is strong for its build time.
constexpr int Trade_For_Time(long long trade, long long price, long long money, long long frames)
{
	constexpr long long SPENDING_FRAMES = 10000;
	constexpr long long TURNAROUND = 20;		// The frames between one object and the next.
	long long const cost = std::max(1LL, price);
	return(static_cast<int>(trade * 100 * cost / (cost + std::max(money, 0LL) * (frames + TURNAROUND) / SPENDING_FRAMES)));
}


// Whether the engineers of the attacks take more than they cost, in credits. The first ones are sent on trust.
constexpr bool Do_Engineers_Pay(int captured, int lost, int price)
{
	constexpr int ON_TRUST = 3;
	return(lost <= captured + ON_TRUST * price);
}


// The odds at which an attack gives up, in percent. One that destroys more than it loses fights on against worse odds.
constexpr int Retreat_Odds(int usual, long long destroyed, long long lost)
{
	constexpr long long DOUBT = 2000;
	return(static_cast<int>(std::clamp(usual * (lost + DOUBT) / (destroyed + DOUBT), usual / 3LL, usual * 3LL / 2)));
}


// The enemies an attack meets against those that were known at its target, in percent, after one more attack. Each counts a quarter.
constexpr int Learn_Surprise(int surprise, long long met, long long expected)
{
	constexpr long long LEAST = 1000;		// Credits; a guard or two more is no surprise.
	return(static_cast<int>((surprise * 3LL + std::clamp((met + LEAST) * 100 / (expected + LEAST), 50LL, 300LL)) / 4));
}


// The worst odds a house settles for after a long wait, in percent.
constexpr int LEAST_ODDS = 70;

// The odds it still asks for after some rounds of patience: those of its plan at first, then less with each round. It never settles for less than
// even ones, because such attacks cost more than they destroy.
constexpr int Odds_After_Waiting(int odds, int rounds)
{
	constexpr int EVEN = 100;
	return(rounds == 0 ? odds : std::min(odds, std::max(130 - rounds * 10, EVEN)));
}


// What the enemies still unseen at a place are worth, in credits. Until an attack has met them, the enemies are taken to have an army as
// large as the house's own, and four fifths of what is not known of it at the place.
constexpr int Unseen_Defenders(long long known, long long own)
{
	return(static_cast<int>(std::max(own - known, 0LL) * 4 / 5));
}


// What is left of that guess after some rounds of patience. The enemies grow as well, so an army that only ever waited would not win.
constexpr int Bold_Surprise(int surprise, int rounds)
{
	return(100 + (surprise - 100) / (1 + rounds));
}


// How much of the guess at an unseen army still counts after some rounds of patience, in percent. Enemies with such an army would have come by then.
constexpr int Doubt_After_Waiting(int rounds)
{
	return(std::clamp(4 - rounds, 0, 2) * 50);
}


// Whether an attack has lost so many that the rest should save itself, unless it is clearly ahead. A small group is not worth the way back.
constexpr bool Is_Spent(int left, int strength, int odds)
{
	constexpr int LARGE = 20;
	return(strength >= LARGE && left * 100 < strength * 40 && odds < 200);
}


// The longest reach of a soldier's weapon worth a look, in cells.
constexpr int LONGEST_REACH = 20;


// Whether a soldier does better dug in, by the damage it does in each mode. Getting down needs a clear gain, and staying down only that it is not clearly worse.
constexpr bool Is_Dug_In_Better(long long dug_in, long long walking, bool is_dug_in)
{
	return(dug_in > 0 && dug_in * 100 >= walking * (is_dug_in ? 90 : 120));
}


// How much more a blast has to take from the enemies than from friends.
constexpr int BLAST_MARGIN = 3;


// Whether a blast that takes so much from the enemies is worth what it takes from friends. A soldier of that price would do more with its other weapon against a few.
constexpr bool Is_Blast_Worth_It(long long gain, long long harm, int price)
{
	return(gain >= price / 2 && gain > harm * BLAST_MARGIN);
}


// The same for a shot. Without another target to choose, it has to take as much from the enemies as from friends.
constexpr bool Is_Shot_Unwise(long long gain, long long harm, bool has_choice)
{
	return(harm > 0 && gain < harm * (has_choice ? BLAST_MARGIN : 1));
}


// What a type's MaxSpeed is for a Speed= of the rules.
constexpr int Leptons_For_Speed(int speed)
{
	return(speed * 256 / 100);
}


// The whole part of the square root, 0 for a negative number.
constexpr long long Square_Root(long long value)
{
	if (value <= 0) {
		return(0);
	}
	long long guess = value;
	long long next = (guess + 1) / 2;
	while (next < guess) {
		guess = next;
		next = (guess + value / guess) / 2;
	}
	return(guess);
}


// How many stretches of true a closed ring has.
inline int Stretches(std::vector<bool> const & ring)
{
	int starts = 0;
	for (std::size_t index = 0; index < ring.size(); index++) {
		starts += ring[index] && !ring[(index + ring.size() - 1) % ring.size()] ? 1 : 0;
	}
	bool const is_whole = starts == 0 && !ring.empty() && ring[0];
	return(is_whole ? 1 : starts);
}


// The three lines of a formation: armor, then soldiers and light vehicles, then weapons with a long reach.
enum class LineType {
	FRONT,
	MIDDLE,
	BACK,
};

// How many columns and ranks a line of an army of so many has. The columns are two cells apart.
constexpr int Columns_For(int strength)
{
	return(strength < 12 ? 3 : strength < 40 ? 5 : strength < 80 ? 7 : strength < 160 ? 9 : 11);
}

constexpr int Ranks_For(int strength)
{
	return(strength < 80 ? 2 : 3);
}

// How many cells before the middle of the formation a rank of a line stands, less than 0 for behind it.
constexpr int Cells_Forward(LineType line, int rank, int strength)
{
	int const ranks = Ranks_For(strength);
	int const first = line == LineType::FRONT ? ranks : line == LineType::MIDDLE ? -1 : -ranks - 3;
	return(first - rank);
}

// How far from the middle of a formation its members may be and still be in place, in cells.
constexpr int Formation_Reach(int strength)
{
	return(std::max(7, Columns_For(strength) + 2));
}

} // namespace AdvancedAIRules
