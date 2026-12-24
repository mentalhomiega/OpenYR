/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Holds the depth and alpha buffers to their ring arithmetic: how far the ring spans, where
// a point within it lands, how an address that walks off either end folds back, what a run
// fill writes, and which entries a pan and an update reset. Also checks that their memory lists
// the pages written to it where the system supports that.
//
// Every expectation is written as an absolute byte offset from the buffer base and every
// address crosses the API through a cast, so this file reads the same whether the buffers
// carry addresses as integers or as pointers. That is deliberate: it is what lets the same
// expectations be checked before and after that representation changes.
//
// Needs no game data.

#include <cstdint>
#include <cstdio>
#include <utility>
#include <vector>

#include "abuffer.h"
#include "point.h"
#include "rect.h"
#include "surface.h"
#include "writewatch.h"
#include "zbuffer.h"

ABuffer * AlphaBuffer;

namespace {

int Failures = 0;
int Checked = 0;

/// The buffer covers this many entries. The width is even so that a full-width run takes
/// the aligned path through Set, and neither dimension divides the other.
int const BUFFER_W = 40;
int const BUFFER_H = 24;

int const BPP = 2;
int const SPAN = BUFFER_W * BUFFER_H * BPP;

unsigned short const MARKER = 0x1234;


void Check(bool passed, char const * what)
{
	Checked++;
	if (!passed) {
		std::printf("FAILED %s\n", what);
		Failures++;
	}
}


void Check_Offset(std::uintptr_t got, std::uintptr_t base, int expected, char const * what)
{
	Checked++;
	if (got - base != (std::uintptr_t)expected) {
		std::printf("FAILED %s: expected base+%d, got base+%lld\n",
			what, expected, (long long)(got - base));
		Failures++;
	}
}


/// The entries as the surface stores them. The ring begins at the surface base, so entry i
/// sits at base + i * BPP whatever the pan offset happens to be.
template<typename BufferT>
unsigned short * Entries(BufferT & buffer)
{
	unsigned short * entries = (unsigned short *)buffer.Get_Surface()->Lock();
	buffer.Get_Surface()->Unlock();
	return(entries);
}


template<typename BufferT>
int Count_Entries(BufferT & buffer, unsigned short value)
{
	unsigned short * entries = Entries(buffer);
	int count = 0;
	for (int i = 0; i < BUFFER_W * BUFFER_H; i++) {
		if (entries[i] == value) {
			count++;
		}
	}
	return(count);
}


template<typename BufferT>
void Fill_Marker(BufferT & buffer)
{
	buffer.Fill(MARKER);
}


/// <summary>
/// Runs the ring checks against one of the two buffer classes.
/// </summary>
/// <param name="name">The buffer's name, for the failure messages.</param>
/// <param name="reset">The value the class resets an exposed or updated entry to.</param>
template<typename BufferT>
void Run(char const * name, unsigned short reset)
{
	char what[160];

	BufferT buffer(Rect(0, 0, BUFFER_W, BUFFER_H));

	/// The API's own address type: an integer before the buffers held pointers, a pointer
	/// after. Every address below round trips through it so that both spellings compile.
	using Addr = decltype(buffer.Get_Buffer_End());

	std::uintptr_t const base = (std::uintptr_t)buffer.Get_Buffer_Offset(Point2D(0, 0));
	std::uintptr_t const end = (std::uintptr_t)buffer.Get_Buffer_End();

	std::snprintf(what, sizeof(what), "%s: the ring spans one entry per covered pixel", name);
	Check(end - base == (std::uintptr_t)SPAN, what);

	std::snprintf(what, sizeof(what), "%s: the buffer reports the width it covers", name);
	Check((int)buffer.Get_Buffer_Width() == BUFFER_W, what);

	/*
	 * An address inside the ring is left alone; one that has walked off either end is
	 * folded back by exactly the span.
	 */
	std::snprintf(what, sizeof(what), "%s: the start does not overflow", name);
	Check_Offset((std::uintptr_t)buffer.Wrap_Overflow((Addr)base), base, 0, what);

	std::snprintf(what, sizeof(what), "%s: the last entry does not overflow", name);
	Check_Offset((std::uintptr_t)buffer.Wrap_Overflow((Addr)(end - BPP)), base, SPAN - BPP, what);

	std::snprintf(what, sizeof(what), "%s: one past the end folds to the start", name);
	Check_Offset((std::uintptr_t)buffer.Wrap_Overflow((Addr)end), base, 0, what);

	std::snprintf(what, sizeof(what), "%s: an address past the end folds back by the span", name);
	Check_Offset((std::uintptr_t)buffer.Wrap_Overflow((Addr)(end + 6 * BPP)), base, 6 * BPP, what);

	std::snprintf(what, sizeof(what), "%s: the start does not underflow", name);
	Check_Offset((std::uintptr_t)buffer.Wrap_Underflow((Addr)base), base, 0, what);

	std::snprintf(what, sizeof(what), "%s: an address before the start folds to the end", name);
	Check_Offset((std::uintptr_t)buffer.Wrap_Underflow((Addr)(base - BPP)), base, SPAN - BPP, what);

	std::snprintf(what, sizeof(what), "%s: an address inside does not underflow", name);
	Check_Offset((std::uintptr_t)buffer.Wrap_Underflow((Addr)(base + 4 * BPP)), base, 4 * BPP, what);

	/*
	 * A point maps to its entry within the covered area. The pan offset is still zero here,
	 * so the mapping is the plain row major one.
	 */
	int const points[][2] = {{0, 0}, {1, 0}, {BUFFER_W - 1, 0}, {0, 1}, {7, 5}, {BUFFER_W - 1, BUFFER_H - 1}};
	for (int i = 0; i < (int)(sizeof(points) / sizeof(points[0])); i++) {
		int const x = points[i][0];
		int const y = points[i][1];
		std::snprintf(what, sizeof(what), "%s: point %d,%d maps to its entry", name, x, y);
		Check_Offset((std::uintptr_t)buffer.Get_Buffer_Offset(Point2D(x, y)), base,
			(y * BUFFER_W + x) * BPP, what);
	}

	/*
	 * Set writes a run of entries and does not wrap; the caller splits a run that would
	 * cross the end. A run that starts on an odd entry writes that one on its own to reach
	 * an int boundary before the wide loop takes over.
	 */
	/*
	 * Every width from 0 to 9 writes exactly its own entries at the buffer start, one entry
	 * in, the middle of the buffer (both alignments) and the end of the buffer. A width of
	 * one aligned entry and an unaligned pair once lost their last entry.
	 */
	int const total = BUFFER_W * BUFFER_H;
	int const starts[] = {0, 1, total / 2, total / 2 + 1, total - 9, total - 8};
	for (int start : starts) {
		for (int size = 0; size <= 9; size++) {
			if (start + size > total) continue;

			Fill_Marker(buffer);
			buffer.Set((Addr)(base + start * BPP), size, reset);

			unsigned short * entries = Entries(buffer);
			int written = 0;
			int outside = 0;
			for (int e = 0; e < total; e++) {
				if (entries[e] == MARKER) continue;
				written++;
				if (e < start || e >= start + size) {
					outside++;
				}
			}

			std::snprintf(what, sizeof(what), "%s: a run of %d at entry %d writes exactly its entries", name, size, start);
			Check(written == size && outside == 0, what);
		}
	}

	/*
	 * Update resets a region through the pan offset, splitting the run when it straddles
	 * the wrap point. Updating the whole covered area reaches every entry wherever the
	 * origin sits.
	 */
	int const pans[] = {0, 7, BUFFER_W, BUFFER_W + 3};
	for (int i = 0; i < (int)(sizeof(pans) / sizeof(pans[0])); i++) {
		BufferT panned(Rect(0, 0, BUFFER_W, BUFFER_H));
		panned.Pan(pans[i], 0, MARKER);
		panned.Fill(MARKER);
		panned.Update(Rect(0, 0, BUFFER_W, BUFFER_H));

		std::snprintf(what, sizeof(what), "%s: a full update after a pan of %d resets every entry",
			name, pans[i]);
		Check(Count_Entries(panned, reset) == BUFFER_W * BUFFER_H, what);
	}

	/*
	 * A row that straddles the wrap point is split in two runs, and either run can be as
	 * short as one entry. Every width of the tail from 1 to 9 resets its entries.
	 */
	for (int tailwidth = 1; tailwidth <= 9; tailwidth++) {
		BufferT tail(Rect(0, 0, BUFFER_W, BUFFER_H));
		tail.Pan(tailwidth, 0, MARKER);
		tail.Fill(MARKER);
		tail.Update(Rect(0, 0, BUFFER_W, BUFFER_H));

		std::snprintf(what, sizeof(what), "%s: an update whose split leaves %d entries resets all of them", name, tailwidth);
		Check(Count_Entries(tail, reset) == total, what);
	}

	/*
	 * A pan slides the origin rather than moving the entries, so the point that was at the
	 * pan distance is the one that lands at the origin afterwards.
	 */
	struct PanCase {
		int X;
		int Y;
	};

	PanCase const pancases[] = {{1, 0}, {-1, 0}, {13, 0}, {-13, 0}, {0, 1}, {0, -1}, {0, 5}, {5, 3}, {-5, -3}};

	for (int i = 0; i < (int)(sizeof(pancases) / sizeof(pancases[0])); i++) {
		PanCase const & test = pancases[i];

		BufferT panned(Rect(0, 0, BUFFER_W, BUFFER_H));
		std::uintptr_t const panbase = (std::uintptr_t)panned.Get_Buffer_Offset(Point2D(0, 0));

		panned.Pan(test.X, test.Y, MARKER);

		int shift = (test.X + test.Y * BUFFER_W) * BPP;
		shift = ((shift % SPAN) + SPAN) % SPAN;

		std::snprintf(what, sizeof(what), "%s: a pan of %d,%d slides the origin", name, test.X, test.Y);
		Check_Offset((std::uintptr_t)panned.Get_Buffer_Offset(Point2D(0, 0)), panbase, shift, what);
	}

	/*
	 * A pan far enough to leave nothing worth keeping resets the whole buffer and returns
	 * the depth bias to the middle of its range.
	 */
	BufferT wholesale(Rect(0, 0, BUFFER_W, BUFFER_H));
	wholesale.Fill(MARKER);
	wholesale.Pan(BUFFER_W + 1, 0, reset);

	std::snprintf(what, sizeof(what), "%s: a pan past the width resets the whole buffer", name);
	Check(Count_Entries(wholesale, reset) == BUFFER_W * BUFFER_H, what);

	std::snprintf(what, sizeof(what), "%s: a wholesale pan returns the bias to the middle", name);
	Check((unsigned)wholesale.Get_Scroll() == 0x8000u, what);

	/*
	 * A view that jumps home and scrolls back clears the buffer and pans the same way each time. The
	 * bias must not add up, since a depth is stored in 16 bits.
	 */
	BufferT jumped(Rect(0, 0, BUFFER_W, BUFFER_H));
	jumped.Pan(0, -5, reset);
	jumped.Fill(reset);
	std::snprintf(what, sizeof(what), "%s: a clear returns the bias to the middle", name);
	Check((unsigned)jumped.Get_Scroll() == 0x8000u, what);
}


/// <summary>
/// Checks that the buffer's memory lists the pages written to it, which the GPU map pass relies
/// on to upload only those rows. Systems that cannot list writes are skipped.
/// </summary>
template<typename BufferT>
void Run_Write_Watch(char const * name)
{
	char what[160];

	int const WIDE = 1024;
	int const TALL = 64;
	BufferT buffer(Rect(0, 0, WIDE, TALL));
	void const * memory = buffer.Get_Buffer_Offset(Point2D(0, 0));
	std::size_t const size = (std::size_t)WIDE * TALL * BPP;

	std::vector<std::pair<std::size_t, std::size_t>> runs;
	if (!WriteWatch_Take(memory, size, runs)) {
		return;
	}
	std::snprintf(what, sizeof(what), "%s: the fill at creation is listed as written", name);
	Check(!runs.empty(), what);

	WriteWatch_Take(memory, size, runs);
	std::snprintf(what, sizeof(what), "%s: nothing is listed after taking the list", name);
	Check(runs.empty(), what);

	unsigned short * entry = (unsigned short *)buffer.Get_Buffer_Offset(Point2D(5, 40));
	*entry = MARKER;
	std::size_t const offset = (std::size_t)((char const *)entry - (char const *)memory);
	WriteWatch_Take(memory, size, runs);
	std::snprintf(what, sizeof(what), "%s: one write lists the one page holding it", name);
	Check(runs.size() == 1 && runs[0].first <= offset && offset < runs[0].second && runs[0].second - runs[0].first < size, what);
}


/// <summary>
/// Checks the steady pages of a watched buffer: a page written in enough takes in a row is listed by every take
/// after them until it is released, and a bounded take that lists more than a quarter of the pages turns none steady.
/// </summary>
void Run_Steady_Watch(void)
{
	int const WIDE = 1024;
	int const TALL = 64;
	ZBuffer buffer(Rect(0, 0, WIDE, TALL));
	char * const memory = (char *)buffer.Get_Buffer_Offset(Point2D(0, 0));
	std::size_t const size = (std::size_t)WIDE * TALL * BPP;
	std::size_t const page = WriteWatch_Page_Size();
	std::size_t const pages = size / page;

	std::vector<std::pair<std::size_t, std::size_t>> runs;
	if (!WriteWatch_Take(memory, size, runs) || pages < 16) {
		return;
	}
	auto const lists = [&](std::size_t index) {
		for (auto const & run : runs) {
			if (run.first <= index * page && index * page < run.second) {
				return(true);
			}
		}
		return(false);
	};
	auto const write_and_take = [&](std::size_t first, std::size_t count) {
		for (std::size_t index = first; index < first + count; index++) {
			memory[index * page + 8] = 1;
		}
		WriteWatch_Take(memory, size, runs, true, true);
	};

	auto const write_and_take_often = [&](std::size_t first, std::size_t count, unsigned takes) {
		for (unsigned take = 0; take < takes; take++) {
			write_and_take(first, count);
		}
	};

	write_and_take_often(3, 1, STEADY_AFTER_BOUNDED - 1);
	write_and_take(0, 0);
	Check(runs.empty(), "steady: a page written in one take too few is not steady");
	write_and_take_often(3, 1, STEADY_AFTER_BOUNDED);
	Check(lists(3), "steady: a page written in enough takes is listed by the last");
	write_and_take_often(0, 0, STICKY_FULL_RESET_EVERY + 1);
	Check(lists(3) && !lists(4), "steady: the page is listed by every take it was not written before");
	WriteWatch_Release(memory, 3 * page, 4 * page);
	write_and_take(0, 0);
	Check(runs.empty(), "steady: a released page is no longer listed");
	write_and_take(3, 1);
	Check(lists(3), "steady: a released page is listed when it is written again");
	write_and_take(0, 0);
	Check(runs.empty(), "steady: one write after the release does not make the page steady");

	std::size_t const many = pages / 4 + 1;
	write_and_take_often(0, many, STEADY_AFTER_BOUNDED);
	Check(lists(0) && lists(many - 1), "steady: a take of more than a quarter of the pages lists them");
	write_and_take(0, 0);
	Check(runs.empty(), "steady: such a take turns no page steady");

	write_and_take_often(5, 1, STEADY_AFTER_BOUNDED - 1);
	write_and_take(0, many);
	write_and_take(5, 1);
	write_and_take(0, 0);
	Check(lists(5) && !lists(6), "steady: a page such a take kept from turning steady does so in the next take");
}

} // namespace


/// Marks the entries the rectangles cover; false when a rectangle reaches outside the buffer.
bool Mark_Rects(std::vector<Rect> const & rects, std::vector<unsigned char> & covered)
{
	covered.assign(BUFFER_W * BUFFER_H, 0);
	for (Rect const & rect : rects) {
		if (rect.X < 0 || rect.Y < 0 || rect.Width <= 0 || rect.Height <= 0 || rect.X + rect.Width > BUFFER_W || rect.Y + rect.Height > BUFFER_H) {
			return(false);
		}
		for (int y = rect.Y; y < rect.Y + rect.Height; y++) {
			for (int x = rect.X; x < rect.X + rect.Width; x++) {
				covered[y * BUFFER_W + x] = 1;
			}
		}
	}
	return(true);
}


/// Runs one write on a buffer filled with the marker and checks that the rectangles the buffer
/// names afterwards cover exactly the entries the write changed.
template<typename BufferT, typename Write>
void Check_Named(char const * what, Write write)
{
	BufferT buffer(Rect(0, 0, BUFFER_W, BUFFER_H));
	buffer.Pan(7, 5, MARKER);
	Fill_Marker(buffer);
	std::vector<Rect> rects;
	buffer.Written.Take(rects);
	write(buffer);
	bool const listed = buffer.Written.Take(rects);
	std::vector<unsigned char> covered;
	bool exact = listed && Mark_Rects(rects, covered);
	unsigned short * entries = Entries(buffer);
	for (int i = 0; exact && i < BUFFER_W * BUFFER_H; i++) {
		exact = (covered[i] != 0) == (entries[i] != MARKER);
	}
	Check(exact, what);
}


template<typename BufferT>
void Run_Written(char const * name, unsigned short reset)
{
	char what[128];

	std::snprintf(what, sizeof(what), "%s: a new buffer counts as written everywhere", name);
	{
		BufferT fresh(Rect(0, 0, BUFFER_W, BUFFER_H));
		std::vector<Rect> rects;
		Check(!fresh.Written.Take(rects) && rects.empty() && fresh.Written.Take(rects) && rects.empty(), what);
	}

	std::snprintf(what, sizeof(what), "%s: a pan to the right names the columns it resets", name);
	Check_Named<BufferT>(what, [reset](BufferT & buffer) { buffer.Pan(3, 0, reset); });
	std::snprintf(what, sizeof(what), "%s: a pan to the left across the row end names both column strips", name);
	Check_Named<BufferT>(what, [reset](BufferT & buffer) { buffer.Pan(-9, 0, reset); });
	std::snprintf(what, sizeof(what), "%s: a pan down names the rows it resets", name);
	Check_Named<BufferT>(what, [reset](BufferT & buffer) { buffer.Pan(0, 4, reset); });
	std::snprintf(what, sizeof(what), "%s: a pan up across the ring end names both row runs", name);
	Check_Named<BufferT>(what, [reset](BufferT & buffer) { buffer.Pan(0, -8, reset); });
	std::snprintf(what, sizeof(what), "%s: a diagonal pan names its columns and rows", name);
	Check_Named<BufferT>(what, [reset](BufferT & buffer) { buffer.Pan(5, 21, reset); });
	std::snprintf(what, sizeof(what), "%s: an update names the rectangle where it lies in the ring", name);
	Check_Named<BufferT>(what, [](BufferT & buffer) { buffer.Update(Rect(30, 15, 9, 8)); });
	std::snprintf(what, sizeof(what), "%s: a named rectangle of the picture lands where an update of it writes", name);
	{
		BufferT named(Rect(0, 0, BUFFER_W, BUFFER_H));
		BufferT updated(Rect(0, 0, BUFFER_W, BUFFER_H));
		named.Pan(7, 5, MARKER);
		updated.Pan(7, 5, MARKER);
		std::vector<Rect> first;
		std::vector<Rect> second;
		named.Written.Take(first);
		updated.Written.Take(second);
		named.Note_Written(Rect(30, 15, 9, 8));
		updated.Update(Rect(30, 15, 9, 8));
		std::vector<unsigned char> a;
		std::vector<unsigned char> b;
		Check(named.Written.Take(first) && updated.Written.Take(second) && Mark_Rects(first, a) && Mark_Rects(second, b) && a == b, what);
	}

	std::snprintf(what, sizeof(what), "%s: more rectangles than the list holds count as the whole buffer", name);
	{
		BufferT busy(Rect(0, 0, BUFFER_W, BUFFER_H));
		std::vector<Rect> rects;
		busy.Written.Take(rects);
		for (std::size_t i = 0; i <= WrittenRects::LIMIT; i++) {
			busy.Written.Note(1, 1, 2, 2);
		}
		Check(!busy.Written.Take(rects) && rects.empty(), what);
	}
}


/// <summary>
/// Copies an area of a panned buffer, whose rows wrap around the end of its memory, into a buffer of
/// another size, as a zoom change does. The copied entries land at their new place, a depth is
/// rewritten for the new buffer's scroll bias and row, an unwritten depth stays unwritten, and the
/// rest of the new buffer keeps its reset value.
/// </summary>
template<typename BufferT>
void Run_Copy(char const * name, unsigned short reset, bool depth)
{
	char what[160];
	BufferT source(Rect(0, 0, BUFFER_W, BUFFER_H));
	source.Pan(7, 5, reset);
	auto const value = [](int x, int y) { return((unsigned short)(0x4000 + y * 64 + x)); };
	for (int y = 0; y < BUFFER_H; y++) {
		for (int x = 0; x < BUFFER_W; x++) {
			*(unsigned short *)source.Get_Buffer_Offset(Point2D(x, y)) = (x == 3 && y == 4) ? reset : value(x, y);
		}
	}

	int const width = 30;
	int const height = 30;
	BufferT dest(Rect(0, 0, width, height));
	Rect const from(1, 2, 25, 20);
	Point2D const to(4, 6);
	dest.Copy_From(source, from, to);
	unsigned short const shift = depth ? (unsigned short)(dest.Get_Scroll() - source.Get_Scroll() - (to.Y - from.Y)) : 0;

	int wrong = 0;
	for (int y = 0; y < height; y++) {
		for (int x = 0; x < width; x++) {
			int const fromx = x - to.X + from.X;
			int const fromy = y - to.Y + from.Y;
			bool const inside = x >= to.X && x < to.X + from.Width && y >= to.Y && y < to.Y + from.Height;
			unsigned short expected = reset;
			if (inside && !(fromx == 3 && fromy == 4)) {
				expected = (unsigned short)(value(fromx, fromy) + shift);
			}
			if (*(unsigned short *)dest.Get_Buffer_Offset(Point2D(x, y)) != expected) {
				wrong++;
			}
		}
	}
	std::snprintf(what, sizeof(what), "%s: a copied area lands at its new place and the rest keeps the reset value", name);
	Check(wrong == 0, what);
}


/// <summary>
/// Copies an area of a panned buffer, whose rows wrap around the end of its memory, to a packed block and back.
/// The block holds the area row by row, putting it back restores the area and nothing else, and Holds sees the
/// change of any one entry.
/// </summary>
template<typename BufferT>
void Run_Block(char const * name)
{
	char what[160];
	BufferT buffer(Rect(0, 0, BUFFER_W, BUFFER_H));
	buffer.Pan(BUFFER_W / 2, BUFFER_H / 2, 0);
	auto const value = [](int x, int y) { return((unsigned short)(0x4000 + y * 64 + x)); };
	auto const entry = [&](int x, int y) -> unsigned short & { return(*(unsigned short *)buffer.Get_Buffer_Offset(Point2D(x, y))); };
	for (int y = 0; y < BUFFER_H; y++) {
		for (int x = 0; x < BUFFER_W; x++) {
			entry(x, y) = value(x, y);
		}
	}

	Rect const area(2, 1, BUFFER_W - 5, BUFFER_H - 3);
	std::vector<unsigned short> block((std::size_t)area.Width * area.Height);
	buffer.Copy_Out(area, block.data());
	int wrong = 0;
	for (int y = 0; y < area.Height; y++) {
		for (int x = 0; x < area.Width; x++) {
			wrong += block[(std::size_t)y * area.Width + x] != value(area.X + x, area.Y + y);
		}
	}
	std::snprintf(what, sizeof(what), "%s: a block holds its area row by row", name);
	Check(wrong == 0, what);

	int missed = buffer.Holds(area, block.data()) ? 0 : 1;
	for (int y = 0; y < area.Height; y++) {
		for (int x = 0; x < area.Width; x++) {
			unsigned short & changed = entry(area.X + x, area.Y + y);
			changed ^= 1;
			missed += buffer.Holds(area, block.data());
			changed ^= 1;
		}
	}
	std::snprintf(what, sizeof(what), "%s: a block is held until any entry changes", name);
	Check(missed == 0, what);

	buffer.Fill(MARKER);
	buffer.Copy_In(area, block.data());
	wrong = 0;
	for (int y = 0; y < BUFFER_H; y++) {
		for (int x = 0; x < BUFFER_W; x++) {
			wrong += entry(x, y) != (area.Is_Point_Within(Point2D(x, y)) ? value(x, y) : MARKER);
		}
	}
	std::snprintf(what, sizeof(what), "%s: putting a block back writes its area only", name);
	Check(wrong == 0, what);
}


/// <summary>
/// Moves the area of a buffer with room to spare, as a zoom change does: out to a larger area with the
/// picture's corner inside it, then in to a smaller one. The entries stay where the picture took them,
/// the depth bias follows the corner, everything outside the picture is reset, and a pan of the smaller
/// area still resets only the strips it brings in.
/// </summary>
template<typename BufferT>
void Run_Reframe(char const * name, unsigned short reset)
{
	char what[160];
	BufferT buffer(Rect(0, 0, 20, 12), BUFFER_W, BUFFER_H);
	buffer.Pan(7, 5, reset);
	auto const value = [](int x, int y) { return((unsigned short)(0x4000 + y * 64 + x)); };
	auto const write = [&](int width, int height) {
		for (int y = 0; y < height; y++) {
			for (int x = 0; x < width; x++) {
				*(unsigned short *)buffer.Get_Buffer_Offset(Point2D(x, y)) = value(x, y);
			}
		}
	};
	// Counts the entries of the area that differ from the picture written before, now at offset.
	auto const wrong = [&](Rect const & area, Point2D const & offset, Rect const & kept) {
		int count = 0;
		for (int y = 0; y < area.Height; y++) {
			for (int x = 0; x < area.Width; x++) {
				bool const inside = x >= kept.X && x < kept.X + kept.Width && y >= kept.Y && y < kept.Y + kept.Height;
				unsigned short const expected = inside ? value(x - offset.X, y - offset.Y) : reset;
				count += (*(unsigned short *)buffer.Get_Buffer_Offset(Point2D(x, y)) != expected) ? 1 : 0;
			}
		}
		return(count);
	};
	write(20, 12);

	unsigned const scroll = buffer.Get_Scroll();
	std::snprintf(what, sizeof(what), "%s: an area larger than the room is refused", name);
	Check(!buffer.Reframe(Rect(0, 0, BUFFER_W + 1, 12), Point2D(0, 0), true) && buffer.Get_Bounds() == Rect(0, 0, 20, 12), what);

	std::snprintf(what, sizeof(what), "%s: a larger area keeps the picture at its corner and resets the rest", name);
	Check(buffer.Reframe(Rect(0, 0, 36, 22), Point2D(9, 6), true) && wrong(Rect(0, 0, 36, 22), Point2D(9, 6), Rect(9, 6, 20, 12)) == 0, what);
	std::snprintf(what, sizeof(what), "%s: the depth bias follows the picture's corner", name);
	Check((unsigned short)buffer.Get_Scroll() == (unsigned short)(scroll + 6), what);

	write(36, 22);
	std::snprintf(what, sizeof(what), "%s: a smaller area keeps the part of the picture it shows", name);
	Check(buffer.Reframe(Rect(0, 0, 18, 10), Point2D(-11, -5), true) && wrong(Rect(0, 0, 18, 10), Point2D(-11, -5), Rect(0, 0, 18, 10)) == 0, what);

	write(18, 10);
	buffer.Pan(3, -2, reset);
	std::snprintf(what, sizeof(what), "%s: a pan of an area narrower than the room resets only the strips it brings in", name);
	Check(wrong(Rect(0, 0, 18, 10), Point2D(-3, 2), Rect(0, 2, 15, 8)) == 0, what);

	std::snprintf(what, sizeof(what), "%s: an area that keeps nothing is reset whole", name);
	Check(buffer.Reframe(Rect(0, 0, 30, 20), Point2D(0, 0), false) && wrong(Rect(0, 0, 30, 20), Point2D(0, 0), Rect()) == 0, what);
}


/// <summary>
/// A rectangle named twice, or inside another named one, is taken once.
/// </summary>
void Run_Covered_Rects(void)
{
	WrittenRects written;
	std::vector<Rect> rects;
	written.Take(rects);
	written.Note(2, 3, 10, 4);
	written.Note(2, 3, 10, 4);
	written.Note(4, 4, 2, 2);
	written.Note(0, 20, 5, 1);
	written.Note(2, 3, 10, 4);
	Check(written.Take(rects) && rects.size() == 2 && rects[0] == Rect(2, 3, 10, 4) && rects[1] == Rect(0, 20, 5, 1),
		"written rectangles: one inside another or named again is taken once");
}


int main(void)
{
	Run_Reframe<ZBuffer>("depth", 0xFFFF);
	Run_Reframe<ABuffer>("alpha", 0x007F);
	Run_Covered_Rects();
	Run_Written<ZBuffer>("depth", 0xFFFF);
	Run_Written<ABuffer>("alpha", 0x007F);
	Run<ZBuffer>("depth", 0xFFFF);
	Run<ABuffer>("alpha", 0x007F);
	Run_Write_Watch<ZBuffer>("depth");
	Run_Write_Watch<ABuffer>("alpha");
	Run_Block<ZBuffer>("depth");
	Run_Block<ABuffer>("alpha");
	Run_Steady_Watch();
	Run_Copy<ZBuffer>("depth", 0xFFFF, true);
	Run_Copy<ABuffer>("alpha", 0x007F, false);

	std::printf("%-52s %s\n", "Ring addressing in the depth and alpha buffers",
		Failures == 0 ? "ok" : "FAILED");
	std::printf("checked %d cases, %d mismatches\n", Checked, Failures);

	return(Failures == 0 ? 0 : 1);
}
