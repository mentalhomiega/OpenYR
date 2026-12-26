/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/


#include "matchtime.h"

#include "strutil.h"

#include <algorithm>
#include <climits>
#include <cmath>


namespace {

constexpr double SECOND = 1e9;

// Sums of frame lengths that are no whole nanoseconds, such as a 45th of a second, end a little beside the second they stand for.
constexpr double ROUNDING = 1.0;

constexpr int HOURS_LIMIT = 100;

}


void MatchTimeClass::Start(double nanoseconds)
{
	Spans.clear();
	Spans.push_back({0, 0.0, nanoseconds});
}


void MatchTimeClass::Change(int frame, double nanoseconds)
{
	if (Spans.empty() || frame <= 0) {
		Start(nanoseconds);
		return;
	}
	SpanType & last = Spans.back();
	if (frame <= last.Frame) {
		last.Length = nanoseconds;
	} else if (last.Length != nanoseconds) {
		Spans.push_back({frame, last.Begin + last.Length * (frame - last.Frame), nanoseconds});
	}
}


double MatchTimeClass::Seconds_At(int frame) const
{
	if (Spans.empty() || frame <= 0) {
		return(0.0);
	}
	auto const after = std::upper_bound(Spans.begin(), Spans.end(), frame, [](int wanted, SpanType const & span) {return(wanted < span.Frame);});
	SpanType const & span = *std::prev(after);
	return((span.Begin + span.Length * (frame - span.Frame) + ROUNDING) / SECOND);
}


int MatchTimeClass::Frame_At(double seconds) const
{
	double const wanted = seconds * SECOND;
	if (Spans.empty() || wanted <= 0.0) {
		return(0);
	}
	auto const after = std::upper_bound(Spans.begin(), Spans.end(), wanted, [](double time, SpanType const & span) {return(time < span.Begin);});
	SpanType const & span = *std::prev(after);
	double const frames = std::ceil((wanted - span.Begin - ROUNDING) / span.Length);
	return(static_cast<int>(std::min<double>(span.Frame + std::max(frames, 0.0), INT_MAX / 2)));
}


std::optional<int> Parse_Match_Time(std::string const & text)
{
	std::vector<std::string> const parts = Split_Parts(Trimmed(text, TRIM_SPACE_TAB), ':');
	if (parts.empty() || parts.size() > 3) {
		return(std::nullopt);
	}
	std::vector<int> numbers;
	for (std::string const & part : parts) {
		std::optional<int> const number = Parse_Decimal_Int(part);
		if (!number || *number < 0 || (!numbers.empty() && *number >= 60)) {
			return(std::nullopt);
		}
		numbers.push_back(*number);
	}

	int const hours = parts.size() == 3 ? numbers[0] : 0;
	int const minutes = parts.size() == 3 ? numbers[1] : numbers[0];
	int const seconds = parts.size() == 1 ? 0 : numbers.back();
	if (hours >= HOURS_LIMIT || minutes >= HOURS_LIMIT * 60) {
		return(std::nullopt);
	}
	return(hours * 3600 + minutes * 60 + seconds);
}
