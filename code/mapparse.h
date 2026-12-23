/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

/*
 * Helpers for reading the comma lists of a map. A map is written by hand or received from another
 * player, so a line can be short, hold text where a number belongs, or name something out of range.
 * The helpers give such a field a fallback and report it as the map name, section and key of the
 * line, in the style of the INI check. They need no engine state: the engine gives them a sink
 * for the report.
 */
namespace MapParse
{
	typedef void (*Report_Sink)(char const * text);

	struct Where {
		char Map[64] = "";
		char Section[64] = "";
		char Key[64] = "";
		Report_Sink Sink = nullptr;
	};

	inline Where & Current(void)
	{
		static Where where;
		return(where);
	}

	// Starts reading a map. Every report goes to the sink until the next map begins.
	inline void Begin_Map(char const * name, Report_Sink sink)
	{
		Where & where = Current();
		std::snprintf(where.Map, sizeof(where.Map), "%s", name != nullptr ? name : "");
		where.Section[0] = '\0';
		where.Key[0] = '\0';
		where.Sink = sink;
	}

	// Names the line the next fields belong to.
	inline void Begin_Line(char const * section, char const * key)
	{
		Where & where = Current();
		std::snprintf(where.Section, sizeof(where.Section), "%s", section != nullptr ? section : "");
		std::snprintf(where.Key, sizeof(where.Key), "%s", key != nullptr ? key : "");
	}

	// Reports one problem with the current line, such as "field 3 is missing".
	inline void Report(char const * problem)
	{
		Where const & where = Current();
		if (where.Sink != nullptr) {
			char text[320];
			std::snprintf(text, sizeof(text), "Map %s [%s] %s: %s\n", where.Map, where.Section, where.Key, problem);
			where.Sink(text);
		}
	}

	// The next field of a strtok(buffer, ",") list that is already under way, read as a whole number.
	// A list that has run out gives the fallback and a report, where atoi(NULL) would end the game. A
	// field that is not a number reads as atoi reads it, zero.
	inline int Next_Int(int fallback = 0)
	{
		char const * field = std::strtok(nullptr, ",");
		if (field == nullptr) {
			char problem[64];
			std::snprintf(problem, sizeof(problem), "the line ends early, a field is read as %d", fallback);
			Report(problem);
			return(fallback);
		}
		return(std::atoi(field));
	}

	// Does a map of this size fit the cell array, which is 512 cells a side? The map's diamond reaches
	// width + height - 1 cells along each side of the array.
	inline bool Size_Fits(int width, int height)
	{
		return(width >= 1 && height >= 1 && width <= 511 && height <= 511 && width + height <= 511);
	}

	// Is this an index into a list of count entries? Reports it when not.
	inline bool Index_Fits(int index, int count, char const * what)
	{
		if (index >= 0 && index < count) {
			return(true);
		}
		char problem[96];
		std::snprintf(problem, sizeof(problem), "%s %d is out of range (0 to %d)", what, index, count - 1);
		Report(problem);
		return(false);
	}

	constexpr int TUBE_STEP_MAX = 99;

	// One line of [Tubes]: the entrance, the direction it is entered by, the exit, and the direction of each step between.
	struct TubeLine {
		int EnterX;
		int EnterY;
		int EnterDir;
		int ExitX;
		int ExitY;
		int Steps[TUBE_STEP_MAX];
		int StepCount;
	};

	// Reads a [Tubes] line for a cell array of side cells a side; line is cut up. Returns false with a report when an
	// end lies off the array, a step is not one of the eight directions, or there is no step. The list ends at -1, at
	// the end of the line or after TUBE_STEP_MAX steps.
	inline bool Read_Tube(char * line, int side, TubeLine & tube)
	{
		// A field that is missing reads as zero.
		auto field = [](char const * token) {return(token != nullptr ? std::atoi(token) : 0);};
		tube.EnterX = field(std::strtok(line, ","));
		tube.EnterY = field(std::strtok(nullptr, ","));
		tube.EnterDir = field(std::strtok(nullptr, ","));
		tube.ExitX = field(std::strtok(nullptr, ","));
		tube.ExitY = field(std::strtok(nullptr, ","));
		for (int place : {tube.EnterX, tube.EnterY, tube.ExitX, tube.ExitY}) {
			if (!Index_Fits(place, side, "tunnel cell")) {
				return(false);
			}
		}

		tube.StepCount = 0;
		while (tube.StepCount < TUBE_STEP_MAX) {
			char const * token = std::strtok(nullptr, ",");
			int const step = token != nullptr ? std::atoi(token) : -1;
			if (step == -1) {
				break;
			}
			if (!Index_Fits(step, 8, "tunnel step")) {
				return(false);
			}
			tube.Steps[tube.StepCount++] = step;
		}
		if (tube.StepCount == 0) {
			Report("the tunnel has no step");
			return(false);
		}
		return(true);
	}

	// Copies text into a buffer of size bytes and always ends it. Returns false when the text had to be
	// cut, and true for a missing text (an empty result) as well as for text that fits.
	inline bool Copy_Text(char * destination, size_t size, char const * text)
	{
		int const written = std::snprintf(destination, size, "%s", text != nullptr ? text : "");
		return(written >= 0 && (size_t)written < size);
	}
}
