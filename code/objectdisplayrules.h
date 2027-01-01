/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Adapted from Phobos (https://github.com/Phobos-developers/Phobos), src/New/Type/DigitalDisplayTypeClass.cpp, GPL-3.0-only.
#pragma once

#include <algorithm>
#include <cstdio>
#include <string>

/*
 * What the numbers over an object (Phobos [DigitalDisplayTypes]) say and where they stand, without the game's own types.
 */
namespace ObjectDisplayRules
{
	enum AlignType : unsigned {ALIGN_LEFT, ALIGN_CENTER, ALIGN_RIGHT};
	enum CornerType : unsigned {CORNER_TOP, CORNER_LEFT_TOP, CORNER_LEFT_BOTTOM, CORNER_BOTTOM, CORNER_RIGHT_BOTTOM, CORNER_RIGHT_TOP};
	enum ShowType : unsigned {SHOW_HOVER = 1, SHOW_SELECTED = 2, SHOW_IDLE = 4, SHOW_ALL = 7};

	struct Place
	{
		int X = 0;
		int Y = 0;
	};

	struct FormatType
	{
		bool IsTimer = false;
		bool IsPercentage = false;
		bool IsMaxHidden = false;
	};

	// The value and its maximum after ValueScaleDivisor. A value that is there stays at least 1.
	inline void Scale(int divisor, int & value, int & maximum)
	{
		if (divisor > 1) {
			value = std::max(value / divisor, value != 0 ? 1 : 0);
			maximum = std::max(maximum / divisor, 1);
		}
	}

	inline std::string Text(int value, int maximum, FormatType const & format)
	{
		char text[40];
		if (format.IsTimer) {
			int const minutes = value / 60;
			if (minutes >= 60) {
				snprintf(text, sizeof(text), "%d:%02d:%02d", minutes / 60, minutes % 60, value % 60);
			} else {
				snprintf(text, sizeof(text), "%d:%02d", minutes, value % 60);
			}
		} else if (format.IsPercentage) {
			snprintf(text, sizeof(text), "%d%%", (int)((double)value / maximum * 100));
		} else if (format.IsMaxHidden) {
			snprintf(text, sizeof(text), "%d", value);
		} else {
			snprintf(text, sizeof(text), "%d/%d", value, maximum);
		}
		return(text);
	}

	// Whether the health stands at or below a condition: 0 whole, 1 yellow, 2 red.
	inline int Condition(double ratio, double yellow, double red)
	{
		return(ratio > yellow ? 0 : (ratio > red ? 1 : 2));
	}

	// The frame of a character in a digit file: ten digits for each condition, then two signs for each. The second sign is
	// the percent sign, or the colon of a timer. -1 for any other character.
	inline int Digit_Frame(char character, int condition)
	{
		if (character >= '0' && character <= '9') {
			return(condition * 10 + character - '0');
		}
		if (character == '/') {
			return(30 + condition * 2);
		}
		return(character == '%' || character == ':' ? 31 + condition * 2 : -1);
	}

	// The frame that stands for a share of a whole file (Shape.PercentageFrame).
	inline int Share_Frame(double ratio, int frames)
	{
		return((int)(std::clamp(ratio, 0.0, 1.0) * (frames - 1) + 0.5));
	}

	// Where the numbers of a soldier, vehicle or aircraft start, from its place in the view. The anchors are 0, 1 or 2 from
	// the left and from the top.
	inline Place Foot_Place(bool infantry, unsigned horizontal, unsigned vertical)
	{
		int const length = infantry ? 8 : 17;
		Place const corner{-length + (infantry ? 1 : 0) + 1, -28 + (infantry ? 1 : 0)};
		return(Place{corner.X + length * 2 * (int)horizontal / 2, corner.Y + length * 3 * (int)vertical / 2});
	}

	// Where the numbers of a structure start, from the top corner of its box. Width, height and tall are its foundation in
	// cells and its height in pixels.
	inline Place Structure_Place(unsigned corner, int width, int height, int tall)
	{
		int const w = width * 7 + width / 2;
		int const h = height * 7 + height / 2;
		switch (corner) {
			case CORNER_LEFT_TOP:
				return(Place{-h * 4, h * 2});
			case CORNER_LEFT_BOTTOM:
				return(Place{-h * 4, h * 2 + tall});
			case CORNER_BOTTOM:
				return(Place{0, w * 2 + h * 2 + tall});
			case CORNER_RIGHT_BOTTOM:
				return(Place{w * 4, w * 2 + tall});
			case CORNER_RIGHT_TOP:
				return(Place{w * 4, w * 2});
			default:
				return(Place{});
		}
	}
}
