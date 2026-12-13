/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "loadscreennative.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

using NativePaint::Colour;
using NativePaint::Hex_Colour;
using NativePaint::Mix;
using NativePaint::Painter;


namespace {

// The colours of the three menu tints (ui/themes/modern/tint-*.rcss), for the variables the loading screen uses.
struct TintColours {
	unsigned Ink;
	unsigned Panel;
	unsigned Edge;
	unsigned EdgeDim;
	unsigned Face;
	unsigned Accent;
	unsigned AccentStrong;
	unsigned Text;
	unsigned Track;
};

TintColours const TINTS[] = {
	{0x04070b, 0x09121e, 0x478eeb, 0x2a486f, 0x182d49, 0x5a9ef6, 0xafd1fd, 0xe8ecf3, 0x152437},
	{0x0b0504, 0x1e0a09, 0xe62719, 0x6f2f2a, 0x491b18, 0xf32112, 0xfb746a, 0xf3e9e8, 0x371715},
	{0x08040b, 0x14091e, 0x9e47eb, 0x4f2a6f, 0x321849, 0xae5af6, 0xd9affd, 0xeee8f3, 0x271537},
};
char const * const TINT_NAMES[] = {"allied", "soviet", "yuri"};

// Sizes in layout pixels, which the screen's scale turns into pixels.
float const LINE = 1.2f;
float const BAR_ACCENT = 7.0f;
float const RULE = 2.0f;
float const CAMPAIGN_TRACK_HEIGHT = 14.0f;
float const ROW_TRACK_HEIGHT = 12.0f;
float const SEGMENT_GAP = 1.5f;
float const CAP = 2.0f;
float const PERCENT_GAP = 12.0f;
int const CAMPAIGN_SEGMENTS = 24;
int const ROW_SEGMENTS = 10;

Colour From_Hex(unsigned rgb)
{
	return(Hex_Colour(rgb));
}

Rect Inflate(Rect const & rect, int amount)
{
	return(Rect(rect.X - amount, rect.Y - amount, rect.Width + amount * 2, rect.Height + amount * 2));
}


}


LoadNativeUI::Palette LoadNativeUI::Colours(void) const
{
	TintColours const & tint = TINTS[(int)Faction];
	return(Palette{From_Hex(tint.Ink), From_Hex(tint.Panel), From_Hex(tint.Edge), From_Hex(tint.EdgeDim), From_Hex(tint.Face), From_Hex(tint.Accent),
		From_Hex(tint.AccentStrong), From_Hex(tint.Text), From_Hex(tint.Track)});
}


void LoadNativeUI::Reset(void)
{
	Bars = false;
	Flags = false;
	HasTitle = false;
	HasStrip = false;
	CampaignFraction = 0.0;
	Rows.clear();
	Texts.clear();
	Printer = nullptr;
}


void LoadNativeUI::Begin(Tint tint, bool bars, bool flags, Point2D const & origin, Point2D const & shown, Point2D const & layout, TextPrinter printer)
{
	Reset();
	Faction = tint;
	Bars = bars;
	Flags = flags;
	Origin = origin;
	Shown = shown;
	LayoutSize = layout;
	Printer = std::move(printer);
}


Rect LoadNativeUI::To_Screen(Rect const & layout) const
{
	float const across = (float)Shown.X / std::max(1, LayoutSize.X);
	float const down = (float)Shown.Y / std::max(1, LayoutSize.Y);
	int const left = Origin.X + (int)std::lround(layout.X * across);
	int const top = Origin.Y + (int)std::lround(layout.Y * down);
	int const right = Origin.X + (int)std::lround((layout.X + layout.Width) * across);
	int const bottom = Origin.Y + (int)std::lround((layout.Y + layout.Height) * down);
	return(Rect(left, top, right - left, bottom - top));
}


void LoadNativeUI::Set_Title(Rect const & title, Point2D const & text_at, std::string const & message, Colour const & colour)
{
	HasTitle = true;
	TitleBox = title;
	TitleTextAt = text_at;
	TitleText = message;
	TitleColour = colour;
}


void LoadNativeUI::Set_Strip(Rect const & strip, Rect const & track)
{
	HasStrip = true;
	StripBox = strip;

	// The track keeps the original bar's width and centre, and is tall enough to read.
	int const centre = track.Y + track.Height / 2;
	int const height = (int)CAMPAIGN_TRACK_HEIGHT;
	StripTrack = Rect(track.X, centre - height / 2, track.Width, height);
}


void LoadNativeUI::Add_Row(Rect const & plate, Rect const & track, Point2D const & flag_at, PixelScale::Image flag, Rect const & name, std::string const & text, Colour const & colour)
{
	Row row;
	row.Plate = plate;
	int const centre = track.Y + track.Height / 2;
	int const height = (int)ROW_TRACK_HEIGHT;
	row.Track = Rect(track.X, centre - height / 2, track.Width, height);
	row.FlagAt = flag_at;
	row.Flag = std::move(flag);
	row.Name = name;
	row.Text = text;
	row.Colour = colour;
	Rows.push_back(row);
}


void LoadNativeUI::Set_Fraction(int row, double fraction)
{
	fraction = std::clamp(fraction, 0.0, 1.0);
	if (row == 0 && HasStrip) {
		CampaignFraction = fraction;
	}
	if (row >= 0 && row < (int)Rows.size()) {
		Rows[row].Fraction = fraction;
	}
}


// How many screen pixels wide and high each pixel of a flag is drawn: the whole number nearest the layout's scale, the smaller
// of two equally near, so that every pixel of the flag is the same size.
int LoadNativeUI::Flag_Times(void) const
{
	return(std::max(1, (int)std::ceil(Scale() - 0.5f)));
}


// The part of the screen a row's flag is drawn on, centred on the place the layout gives it.
Rect LoadNativeUI::Flag_Box(Row const & row) const
{
	Rect const place = To_Screen(Rect(row.FlagAt.X, row.FlagAt.Y, row.Flag.Width, row.Flag.Height));
	int const width = row.Flag.Width * Flag_Times();
	int const height = row.Flag.Height * Flag_Times();
	return(Rect(place.X + (place.Width - width) / 2, place.Y + (place.Height - height) / 2, width, height));
}


// The line of text in the game font, enlarged to the screen's scale. It is made once for each text of a loading screen.
PixelScale::Image const & LoadNativeUI::Printed(std::string const & text)
{
	auto found = Texts.find(text);
	if (found == Texts.end()) {
		PixelScale::Image const line = Printer ? Printer(text) : PixelScale::Image();
		Rect const box = To_Screen(Rect(0, 0, line.Width, line.Height));
		found = Texts.emplace(text, PixelScale::Enlarged(line, box.Width, box.Height)).first;
	}
	return(found->second);
}


void LoadNativeUI::Print(Painter & painter, Rect const & clip, Point2D const & at, std::string const & text, Colour const & colour)
{
	NativePaint::Draw_Image(painter, clip, at, Printed(text), &colour);
}


// The track holds slots, each lit as far as the fraction reaches, so the progress reads by its length and by the count of lit
// slots as well as by colour. A bright cap marks the end of the lit part.
void LoadNativeUI::Draw_Track(Painter & painter, Rect const & clip, Rect const & track, Colour const & edge, Colour const & lit_top, Colour const & lit_bottom, int segments, double fraction)
{
	Palette const tint = Colours();

	float const line = std::max(1.0f, Pixels(LINE));
	float const cut = track.Height * 0.36f;
	NativePaint::FrameType frame;
	frame.Box = track;
	frame.Cut = cut;
	frame.Line = line;
	frame.Edge = edge;
	frame.FillTop = tint.Ink;
	frame.FillBottom = tint.Track;
	frame.FillAlpha = 1.0f;
	NativePaint::Draw_Frame(painter, clip, frame);

	float const gap = std::max(1.0f, Pixels(SEGMENT_GAP));
	float const pad = line + gap;
	Rect const inner(track.X + (int)std::ceil(pad), track.Y + (int)std::ceil(pad), track.Width - 2 * (int)std::ceil(pad), track.Height - 2 * (int)std::ceil(pad));
	if (inner.Width <= 0 || inner.Height <= 0) {
		return;
	}
	float const slot = ((float)inner.Width + gap) / segments;
	float const lit_end = (float)(fraction * inner.Width);
	float const cap = std::max(1.0f, Pixels(CAP));
	Colour const unlit = Mix(tint.Track, edge, 0.16f);

	painter.Paint(Intersect(clip, inner), [&](float x, float y) {
		float const across = x - inner.X;
		int const index = std::min((int)(across / slot), segments - 1);
		float const within = across - index * slot;
		float const body = slot - gap;
		float const slot_cover = std::clamp(within + 0.5f, 0.0f, 1.0f) * std::clamp(body - within + 0.5f, 0.0f, 1.0f);
		float const shape = std::clamp(NativePaint::Frame_Depth(track, cut, x, y) - pad + 0.5f, 0.0f, 1.0f) * slot_cover;
		if (shape <= 0.0f) {
			return(NativePaint::Shade());
		}

		float const rise = (y - inner.Y) / inner.Height;
		float const lit = std::clamp(lit_end - across + 0.5f, 0.0f, 1.0f);
		Colour tone = Mix(unlit, Mix(lit_top, lit_bottom, rise), lit);
		if (fraction > 0.0 && fraction < 1.0) {
			float const near_cap = std::clamp(across - (lit_end - cap) + 0.5f, 0.0f, 1.0f) * std::clamp(lit_end - across + 0.5f, 0.0f, 1.0f);
			tone = Mix(tone, tint.Text, near_cap);
		}
		return(NativePaint::Shade{tone, shape});
	});
}


void LoadNativeUI::Draw_Title(Painter & painter, Rect const & clip)
{
	Palette const tint = Colours();
	Rect const box = To_Screen(TitleBox);
	if (!Intersect(clip, box).Is_Valid()) {
		return;
	}

	// The plate runs the width of the layout, with a solid accent bar at its left and a rule along its lower edge.
	NativePaint::FrameType plate;
	plate.Box = box;
	plate.FillTop = tint.Face;
	plate.FillBottom = tint.Panel;
	plate.FillAlpha = 1.0f;
	plate.Line = 0.0f;
	plate.Bar = Pixels(BAR_ACCENT);
	plate.BarColour = tint.Accent;
	NativePaint::Draw_Frame(painter, clip, plate);
	int const rule = std::max(1, (int)std::lround(Pixels(RULE)));
	painter.Fill(Intersect(clip, Rect(box.X, box.Y + box.Height - rule, box.Width, rule)), tint.Edge);

	Rect const text_at = To_Screen(Rect(TitleTextAt.X, TitleTextAt.Y, 0, 0));
	Print(painter, Intersect(clip, box), text_at.Top_Left(), TitleText, TitleColour);
}


void LoadNativeUI::Draw_Strip(Painter & painter, Rect const & clip)
{
	Palette const tint = Colours();
	Rect const box = To_Screen(StripBox);
	if (!Intersect(clip, box).Is_Valid()) {
		return;
	}

	NativePaint::FrameType plate;
	plate.Box = box;
	plate.FillTop = tint.Panel;
	plate.FillBottom = tint.Face;
	plate.FillAlpha = 1.0f;
	plate.Line = 0.0f;
	plate.Bar = Pixels(BAR_ACCENT);
	plate.BarColour = tint.Accent;
	NativePaint::Draw_Frame(painter, clip, plate);
	int const rule = std::max(1, (int)std::lround(Pixels(RULE)));
	painter.Fill(Intersect(clip, Rect(box.X, box.Y, box.Width, rule)), tint.Edge);

	Rect const track = To_Screen(StripTrack);
	Draw_Track(painter, clip, track, tint.Edge, tint.AccentStrong, tint.Accent, CAMPAIGN_SEGMENTS, CampaignFraction);

	// The share as a number, so that the progress reads without colour or the bar's length.
	char percent[8];
	std::snprintf(percent, sizeof(percent), "%d%%", (int)(CampaignFraction * 100.0));
	int const text_height = Printed(percent).Height;
	Point2D const text_at(track.X + track.Width + (int)std::lround(Pixels(PERCENT_GAP)), box.Y + rule + (box.Height - rule - text_height) / 2);
	Print(painter, Intersect(clip, box), text_at, percent, TitleColour);
}


void LoadNativeUI::Draw_Row(Painter & painter, Rect const & clip, Row & row)
{
	Palette const tint = Colours();

	if (Bars) {
		Rect const plate = To_Screen(row.Plate);
		NativePaint::FrameType frame;
		frame.Box = plate;
		frame.Cut = plate.Height * 0.3f;
		frame.Line = std::max(1.0f, Pixels(1.0f));
		frame.Edge = tint.EdgeDim;
		frame.FillTop = tint.Panel;
		frame.FillBottom = tint.Ink;
		frame.FillAlpha = 0.78f;
		NativePaint::Draw_Frame(painter, clip, frame);

		Colour const bright = Mix(row.Colour, Colour{255, 255, 255}, 0.4f);
		Colour const deep = Mix(row.Colour, Colour{0, 0, 0}, 0.2f);
		Draw_Track(painter, clip, To_Screen(row.Track), row.Colour, bright, deep, ROW_SEGMENTS, row.Fraction);
	}

	if (Flags && !row.Flag.Is_Empty()) {
		if (row.FlagShown.Is_Empty()) {
			row.FlagShown = PixelScale::Repeated(row.Flag, Flag_Times());
		}
		NativePaint::Draw_Image(painter, clip, Flag_Box(row).Top_Left(), row.FlagShown);
	}

	if (Bars) {
		Rect const name = To_Screen(row.Name);
		Print(painter, Intersect(clip, name), name.Top_Left(), row.Text, row.Colour);
	}
}


void LoadNativeUI::Draw(Surface & dest, Rect const & layout_area)
{
	if (!Is_Enabled()) {
		return;
	}
	Painter painter(dest);
	if (!painter.Is_Ready()) {
		return;
	}
	Rect const clip = Inflate(To_Screen(layout_area), 1);
	if (Bars && HasTitle) {
		Draw_Title(painter, clip);
	}
	if (Bars && HasStrip) {
		Draw_Strip(painter, clip);
	}
	for (Row & row : Rows) {
		if (Intersect(clip, Inflate(To_Screen(row.Plate), 1)).Is_Valid()) {
			Draw_Row(painter, clip, row);
		}
	}
}


std::string LoadNativeUI::Describe(void) const
{
	char text[512];
	auto rect = [](Rect const & r) {
		char part[48];
		std::snprintf(part, sizeof(part), "%d,%d,%d,%d", r.X, r.Y, r.Width, r.Height);
		return(std::string(part));
	};

	std::string result = std::string("bars=") + (Bars ? "bracket" : "original") + " flags=" + (Flags ? "native" : "original") + " text=" + (Bars ? "native" : "bitmap");
	std::snprintf(text, sizeof(text), " tint=%s", TINT_NAMES[(int)Faction]);
	result += text;
	if (Bars && HasTitle) {
		result += " title=" + rect(To_Screen(TitleBox));
	}
	if (Bars && HasStrip) {
		result += " strip=" + rect(To_Screen(StripBox)) + " bar=" + rect(To_Screen(StripTrack));
	}
	if (!Rows.empty()) {
		std::snprintf(text, sizeof(text), " rows=%d", (int)Rows.size());
		result += text;
	}
	for (std::size_t index = 0; index < Rows.size(); index++) {
		Row const & row = Rows[index];
		result += " row" + std::to_string(index) + "(bar=" + rect(To_Screen(row.Track)) + " flag=" + (Flags && !row.Flag.Is_Empty() ? rect(Flag_Box(row)) : std::string("original")) + ")";
	}
	return(result);
}
