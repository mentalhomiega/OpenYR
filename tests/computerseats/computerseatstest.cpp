/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Pins the text a room sends for its computer players, who keeps a color or a start two seats ask for, the draw every
// machine of a match repeats, and the AI choice made from a list of seats.

#include "computerai.h"
#include "computerseats.h"

#include <algorithm>
#include <cstdio>
#include <set>

namespace {

int Failures = 0;


void Check(bool condition, char const * what)
{
	std::printf("%-76s %s\n", what, condition ? "ok" : "FAILED");
	if (!condition) {
		Failures++;
	}
}


ComputerSeatType Seat(int level, int country, int color, int team, int start)
{
	ComputerSeatType seat;
	seat.Level = level;
	seat.Country = country;
	seat.Color = color;
	seat.Team = team;
	seat.Start = start;
	return(seat);
}


void Check_Text(void)
{
	Check(Computer_Seats_Text({}).empty() && Computer_Seats_Text({ComputerSeatType(), ComputerSeatType()}).empty(), "seats at the default send nothing");

	ComputerSeatListType const seats = {Seat(2, 11, 15, 3, 15), ComputerSeatType(), Seat(0, -2, -1, -1, 0), ComputerSeatType()};
	ComputerSeatListType read;
	std::string const text = Computer_Seats_Text(seats);
	Check(text.size() == 15 && Computer_Seats_From_Text(text, read), "each seat up to the last chosen one is five characters");
	Check(read.size() == 3 && read[0] == seats[0] && read[1] == seats[1] && read[2] == seats[2], "every choice comes back, a random selector too");
	Check(Computer_Seat_At(read, 7) == ComputerSeatType(), "a seat past the list is at the default");

	for (char const * bad : {"1", "3----", "--G--", "---4-", "----G", "?----", "z----", "--z--", "2-----"}) {
		read = seats;
		Check(!Computer_Seats_From_Text(bad, read) && read.empty(), bad);
	}
	Check(!Computer_Seats_From_Text(std::string(17 * 5, '-'), read), "more seats than a match holds are refused");
	Check(Computer_Seats_From_Text("", read) && read.empty(), "no text is no choice");
}


void Check_Settle(void)
{
	ComputerSeatLimitsType limits;
	limits.Colors = 8;
	limits.Starts = {0, 1, 2, 3};
	limits.HeldColors = {4};
	limits.HeldStarts = {2, -1};
	ComputerSeatListType seats = {Seat(1, 3, 4, 0, 2), Seat(1, 3, 5, 0, 1), Seat(1, 3, 5, 0, 1), Seat(1, 3, 9, 0, 6), Seat(1, 3, -1, 0, -1)};
	Check(Computer_Seats_Settle(seats, limits), "a clash changes the seats");
	Check(seats[0].Color == -1 && seats[0].Start == -1, "a person keeps the color and the start");
	Check(seats[1].Color == 5 && seats[1].Start == 1 && seats[2].Color == -1 && seats[2].Start == -1, "then the first computer player does");
	Check(seats[3].Color == -1 && seats[3].Start == -1, "what the room does not offer goes back to random");
	Check(seats[0].Country == 3 && seats[0].Team == 0, "the country and the team stay");
	Check(!Computer_Seats_Settle(seats, limits), "settled seats stay as they are");
}


void Check_Draw(void)
{
	ComputerSeatLimitsType limits;
	limits.Colors = 8;
	limits.HeldColors = {0, 6};
	auto const pick = [](int value, unsigned int roll) { return(-value * 100 + static_cast<int>(roll % 3)); };

	ComputerSeatListType open = {Seat(1, -1, -1, -1, -1), Seat(1, 4, -1, -1, 2)};
	ComputerSeatListType const before = open;
	Computer_Seats_Draw(open, 77, limits, pick);
	Check(open == before, "with every color at random the game draws them itself");

	ComputerSeatListType const chosen = {Seat(1, -1, -1, -1, -1), Seat(1, -2, 3, -1, -1), Seat(1, 5, -1, -1, -1), Seat(1, -3, -1, -1, -1)};
	ComputerSeatListType first = chosen;
	ComputerSeatListType second = chosen;
	Computer_Seats_Draw(first, 77, limits, pick);
	Computer_Seats_Draw(second, 77, limits, pick);
	Check(first == second, "the same seed draws the same seats");

	std::set<int> colors(limits.HeldColors.begin(), limits.HeldColors.end());
	bool own = true;
	for (ComputerSeatType const & seat : first) {
		own = own && seat.Color >= 0 && seat.Color < 8 && colors.insert(seat.Color).second;
	}
	Check(own && first[1].Color == 3, "one chosen color gives every seat a color of its own");
	Check(first[0].Country == -1 && first[2].Country == 5, "a random country is left to the game and a chosen one stays");
	Check(first[1].Country >= 200 && first[1].Country < 203 && first[3].Country >= 300 && first[3].Country < 303, "a selector becomes one of its countries");
}


void Check_AI(void)
{
	using enum ComputerAIType;
	ComputerAIChoiceType const all = ComputerAIChoiceType::From_Seats({IMPROVED, IMPROVED}, CLASSIC);
	Check(all.All == IMPROVED && all == ComputerAIChoiceType(IMPROVED), "one AI for all is the room's own choice");
	ComputerAIChoiceType const mixed = ComputerAIChoiceType::From_Seats({IMPROVED, CLASSIC, IMPROVED}, CLASSIC);
	Check(mixed.All == CLASSIC && mixed.For_Seat(0) == IMPROVED && mixed.For_Seat(1) == CLASSIC && mixed.For_Seat(2) == IMPROVED, "a mix keeps each seat's");
	Check(mixed.To_Seats(3) == std::vector<ComputerAIType>({IMPROVED, CLASSIC, IMPROVED}), "and gives the list back");
	Check(ComputerAIChoiceType::From_Seats({}, IMPROVED).All == IMPROVED, "without computer players the usual AI stands");
	Check(ComputerAIChoiceType::From_Text(mixed.To_Text()) == mixed, "the rooms' text carries the mix");
	Check(Computer_Player_Names({CLASSIC, IMPROVED, CLASSIC}) == std::vector<std::string>({"Classic 1", "Improved", "Classic 2"}),
		"a computer player is named after its AI, with a number only when it is there twice");
	Check(Computer_Player_Names({ADVANCED, CLASSIC}) == std::vector<std::string>({ADVANCED_AI_NAME, "Classic"}), "the advanced AI goes by its shown name");
	Check(Computer_AI_From_Key("advanced", CLASSIC) == ADVANCED && Computer_AI_From_Key(ADVANCED_AI_NAME, CLASSIC) == CLASSIC,
		"files name it by its key, which its shown name never is");
	ComputerAIChoiceType const three = ComputerAIChoiceType::From_Seats({ADVANCED, IMPROVED}, CLASSIC);
	Check(ComputerAIChoiceType::From_Text(three.To_Text()) == three && three.Describe() == "Classic, computer 1 Advanced, computer 2 Improved",
		"the rooms' text and the description carry it");
}


void Check_Styles(void)
{
	using enum ComputerAIType;
	int const rusher = static_cast<int>(PlayStyleType::RUSHER);
	int const balanced = static_cast<int>(PlayStyleType::BALANCED);
	ComputerAIChoiceType choice = ComputerAIChoiceType::From_Seats({ADVANCED, CLASSIC, ADVANCED, ADVANCED}, CLASSIC);
	Check(choice.To_Text() == "0/2/-1/2/2", "a room with balanced styles sends the text it always has");
	ComputerAIChoiceType const plain = choice;
	choice.Set_Style(0, rusher);
	choice.Set_Style(1, rusher);
	choice.Set_Style(3, PLAY_STYLE_RANDOM);
	Check(choice.Style_For_Seat(0) == rusher && choice.Style_For_Seat(1) == balanced && choice.Style_For_Seat(3) == PLAY_STYLE_RANDOM,
		"only a seat of the advanced AI takes a style");
	Check(choice.To_Text() == "0/2:1/-1/2/2:-1" && ComputerAIChoiceType::From_Text(choice.To_Text()) == choice, "the styles follow the seats' numbers");
	Check(choice != plain && choice.Describe() == "Classic, computer 1 Advanced Rusher, computer 3 Advanced, computer 4 Advanced Random", "and the description names them");
	Check(ComputerAIChoiceType::From_Text("0/2:9/1:1/2:").Describe() == "Classic, computer 1 Advanced, computer 2 Improved, computer 3 Advanced",
		"a style this build does not know, or one of another AI, is balanced");

	ComputerAIChoiceType shared = ComputerAIChoiceType::From_Seats({ADVANCED, ADVANCED}, CLASSIC);
	shared.Set_Style(1, rusher);
	Check(shared.To_Text() == "2/-1/-1:1" && ComputerAIChoiceType::From_Text(shared.To_Text()) == shared, "a style is sent where the seats share the AI too");
	Check(ComputerAIChoiceType::From_Text("2").Style_For_Seat(0) == balanced && !shared.Is_Classic(), "a host without styles plays balanced");
	Check(shared.Style_For_Seat(-1) == balanced && shared.Style_For_Seat(MAX_MATCH_HOUSES) == balanced, "a seat past the last is balanced");
}


}


int main(void)
{
	Check_Text();
	Check_Settle();
	Check_Draw();
	Check_AI();
	Check_Styles();

	std::printf("%s\n", Failures == 0 ? "all ok" : "FAILURES");
	return(Failures == 0 ? 0 : 1);
}
