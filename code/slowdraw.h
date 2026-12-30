/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <cstdint>


// The slow sample log (docs/GPU_DRAW_ALL.md): names the drawing events of a game frame, draw or present that took
// longer than a limit, and gives the percentiles of a window of them. It is off until Slow_Draw_Set_Limit or
// Slow_Draw_Window_Start turns it on, and it runs only while the perf recording does.

// What a draw can do that takes far longer than a draw that does none of them.
enum SlowDrawEvent {
	SLOW_DRAW_FALLBACK,       // the map pass was drawn in software
	SLOW_DRAW_LAYER_REDRAW,   // the whole tile layer was redrawn
	SLOW_DRAW_LARGE_UPLOAD,   // one texture update of SLOW_DRAW_LARGE_UPLOAD_BYTES or more
	SLOW_DRAW_ATLAS_FULL,     // the pass's shape atlas filled
	SLOW_DRAW_TEXTURE_MADE,   // the map pass made a texture or a target
	SLOW_DRAW_REDRAW_ASKED,   // a redraw of the whole screen was asked for; the detail is the caller
	SLOW_DRAW_VOXELS_FULL,    // the store of rendered voxel pictures filled, and all are rendered again
	SLOW_DRAW_EVENT_COUNT
};

constexpr std::uint64_t SLOW_DRAW_LARGE_UPLOAD_BYTES = 2 * 1024 * 1024;

// The kinds of sample, in the order of PerfDomain.
enum SlowSampleKind {
	SLOW_SAMPLE_FRAME,
	SLOW_SAMPLE_DRAW,
	SLOW_SAMPLE_PRESENT,
	SLOW_SAMPLE_KIND_COUNT
};

extern bool Slow_Draw_On;

// Logs a SLOW_DRAW line for every later sample whose total reaches milliseconds. Zero stops the lines.
void Slow_Draw_Set_Limit(double milliseconds);

void Slow_Draw_Note_Event(SlowDrawEvent event, char const * detail);

// Notes an event for the sample being taken. The detail must be a string literal or NULL.
inline void Slow_Draw_Note(SlowDrawEvent event, char const * detail = nullptr)
{
	if (Slow_Draw_On) {
		Slow_Draw_Note_Event(event, detail);
	}
}

inline void Slow_Draw_Note_Upload(std::uint64_t bytes)
{
	if (Slow_Draw_On && bytes >= SLOW_DRAW_LARGE_UPLOAD_BYTES) {
		Slow_Draw_Note_Event(SLOW_DRAW_LARGE_UPLOAD, nullptr);
	}
}

// Notes that the caller's caller asked for a redraw of the whole screen.
void Slow_Draw_Note_Redraw_Asked(void);

// True when a sample of that total would be logged, so the caller builds the text of its phases only then.
bool Slow_Draw_Wants(double milliseconds);

// Ends one sample: counts it into the open window and logs it when its total reaches the limit. Phases is the
// text of the sample's phase times, or NULL.
void Slow_Draw_Sample(SlowSampleKind kind, double milliseconds, char const * phases);

// Counts one interval between two game frame ends, or one gap between two presents, into the open window.
void Slow_Draw_Interval(SlowSampleKind kind, double milliseconds);

// Starts a window of samples, and logs AUTOTEST drawstats lines for the window: for each kind the count, the
// mean, the median, the 99th and 99.9th percentile and the worst, then the count of each event.
void Slow_Draw_Window_Start(void);
void Slow_Draw_Window_Report(char const * name);

// The events of that kind noted since the last call for it. The first call turns the log on and returns zero.
int Slow_Draw_Events_Since(SlowDrawEvent event);
