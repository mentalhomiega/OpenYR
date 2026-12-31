/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "slowdraw.h"

#include "dbgprint.h"
#include "ftimer.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
#include <windows.h>


bool Slow_Draw_On = false;

// Declared here and not through globals.h, so the perfstat test harness can compile this unit.


namespace {

char const * const Event_Names[SLOW_DRAW_EVENT_COUNT] = {
	"fallback", "layer redraw", "large upload", "atlas full", "texture made", "redraw asked", "voxels full",
};

char const * const Kind_Names[SLOW_SAMPLE_KIND_COUNT] = {"frame", "draw", "present"};

struct NotedEvent {
	SlowDrawEvent Event;
	std::string Detail;
	int Count;
};

double Limit = 0.0;
bool WindowOpen = false;
bool Counting = false;
int Counted[SLOW_DRAW_EVENT_COUNT];

// The events noted since the last draw sample ended.
std::vector<NotedEvent> Pending;

std::vector<float> WindowSamples[SLOW_SAMPLE_KIND_COUNT];
std::vector<float> WindowIntervals[SLOW_SAMPLE_KIND_COUNT];
int WindowEvents[SLOW_DRAW_EVENT_COUNT];


void Update_On(void)
{
	Slow_Draw_On = Limit > 0.0 || WindowOpen || Counting;
}


std::string Pending_Text(void)
{
	std::string text;
	for (NotedEvent const & noted : Pending) {
		text += text.empty() ? "" : ", ";
		text += Event_Names[noted.Event];
		if (!noted.Detail.empty()) {
			text += " (" + noted.Detail + ")";
		}
		if (noted.Count > 1) {
			text += " x" + std::to_string(noted.Count);
		}
	}
	return(text.empty() ? "none" : text);
}


// The nearest-rank percentile of sorted values, which must not be empty.
float Percentile(std::vector<float> const & sorted, double share)
{
	std::size_t const rank = (std::size_t)std::ceil(share * (double)sorted.size());
	return(sorted[std::min(sorted.size(), std::max<std::size_t>(rank, 1)) - 1]);
}


void Report_Values(char const * name, char const * kind, char const * what, std::vector<float> values)
{
	if (values.empty()) {
		return;
	}
	std::sort(values.begin(), values.end());
	double sum = 0.0;
	for (float value : values) {
		sum += value;
	}
	DebugString("AUTOTEST drawstats %s %s %s count %d avg %.2f p50 %.2f p99 %.2f p99.9 %.2f worst %.2f\n", name, kind, what,
		(int)values.size(), sum / (double)values.size(), Percentile(values, 0.5), Percentile(values, 0.99), Percentile(values, 0.999), values.back());
}

}


void Slow_Draw_Set_Limit(double milliseconds)
{
	Limit = milliseconds;
	Update_On();
}


void Slow_Draw_Note_Event(SlowDrawEvent event, char const * detail)
{
	if (WindowOpen) {
		WindowEvents[event]++;
	}
	Counted[event]++;
	std::string const text = detail != nullptr ? detail : "";
	for (NotedEvent & noted : Pending) {
		if (noted.Event == event && noted.Detail == text) {
			noted.Count++;
			return;
		}
	}
	if (Pending.size() < 16) {
		Pending.push_back(NotedEvent{event, text, 1});
	}
}


void Slow_Draw_Note_Redraw_Asked(void)
{
	if (!Slow_Draw_On) {
		return;
	}
	// Frame 0 is this function and frame 1 the Flag_To_Redraw that called it.
	void * callers[2] = {};
	USHORT const found = CaptureStackBackTrace(2, 2, callers, nullptr);
	char const * const base = (char const *)GetModuleHandleA(nullptr);
	char text[64] = "";
	int length = 0;
	for (USHORT index = 0; index < found; index++) {
		length += std::snprintf(text + length, sizeof(text) - length, "%srva %llx", index != 0 ? " " : "", (unsigned long long)((char const *)callers[index] - base));
	}
	Slow_Draw_Note_Event(SLOW_DRAW_REDRAW_ASKED, text);
}


bool Slow_Draw_Wants(double milliseconds)
{
	return(Limit > 0.0 && milliseconds >= Limit);
}


void Slow_Draw_Sample(SlowSampleKind kind, double milliseconds, char const * phases)
{
	if (!Slow_Draw_On) {
		return;
	}
	if (WindowOpen) {
		WindowSamples[kind].push_back((float)milliseconds);
	}
	if (Slow_Draw_Wants(milliseconds)) {
		DebugString("SLOW_DRAW %s frame %d %.2f ms events: %s; phases: %s\n", Kind_Names[kind], Frame, milliseconds, Pending_Text().c_str(),
			phases != nullptr ? phases : "");
	}
	if (kind == SLOW_SAMPLE_DRAW) {
		Pending.clear();
	}
}


void Slow_Draw_Interval(SlowSampleKind kind, double milliseconds)
{
	if (WindowOpen) {
		WindowIntervals[kind].push_back((float)milliseconds);
	}
}


int Slow_Draw_Events_Since(SlowDrawEvent event)
{
	int const count = Counting ? Counted[event] : 0;
	Counted[event] = 0;
	Counting = true;
	Update_On();
	return(count);
}


void Slow_Draw_Window_Start(void)
{
	WindowOpen = true;
	for (int kind = 0; kind < SLOW_SAMPLE_KIND_COUNT; kind++) {
		WindowSamples[kind].clear();
		WindowIntervals[kind].clear();
	}
	std::fill(std::begin(WindowEvents), std::end(WindowEvents), 0);
	Update_On();
}


void Slow_Draw_Window_Report(char const * name)
{
	for (int kind = 0; kind < SLOW_SAMPLE_KIND_COUNT; kind++) {
		Report_Values(name, Kind_Names[kind], "ms", WindowSamples[kind]);
		Report_Values(name, Kind_Names[kind], "interval", WindowIntervals[kind]);
	}
	std::string events;
	for (int event = 0; event < SLOW_DRAW_EVENT_COUNT; event++) {
		events += std::string(event != 0 ? ", " : "") + Event_Names[event] + " " + std::to_string(WindowEvents[event]);
	}
	DebugString("AUTOTEST drawstats %s events %s\n", name, events.c_str());
	WindowOpen = false;
	Update_On();
}
