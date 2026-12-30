/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Compares the pixel loops that work on eight pixels at a time with the loops they stand for, one pixel at a time, over
// rows of every length up to 80 at random alignments. The depths wrap past 65,535 as the engine's do.
// The bands of rows that several threads draw (rowbands.h) must cover each row once.
//
// Needs no game data.

#include "pixelruns.h"
#include "rowbands.h"

#include <atomic>
#include <cstdio>
#include <random>
#include <vector>


namespace {

int const ROOM = 128;

int Failures = 0;
int SpritePixels = 0;
std::mt19937 Random(20261230);


int Pick(int below)
{
	return((int)(Random() % (unsigned)below));
}


template<bool KEYED>
void Check_Lit(int count, int offset, std::vector<unsigned short> const & lights, std::vector<unsigned short> const & translate)
{
	std::vector<unsigned char> pixels(ROOM), depths(ROOM);
	std::vector<unsigned short> dest(ROOM), zbuffer(ROOM), alphas(ROOM);
	// Some rows are lit evenly and lie wholly in front, as most of a map does.
	bool const even = Pick(2) == 0;
	bool const front = Pick(3) == 0;
	unsigned short const base = (unsigned short)(Pick(3) == 0 ? 65400 + Pick(136) : Pick(65536));
	int const alpha = Pick(256);
	for (int index = 0; index < ROOM; index++) {
		pixels[index] = (unsigned char)(Pick(4) == 0 ? 0 : Pick(256));
		depths[index] = (unsigned char)Pick(256);
		dest[index] = (unsigned short)Pick(65536);
		zbuffer[index] = (unsigned short)(front ? 65535 : Pick(2) == 0 ? base + depths[index] + Pick(3) - 1 : Pick(65536));
		alphas[index] = (unsigned short)(even ? alpha : Pick(256));
	}

	std::vector<unsigned short> want_dest = dest, want_zbuffer = zbuffer;
	for (int index = offset; index < offset + count; index++) {
		unsigned short const depth = (unsigned short)(base + depths[index]);
		if (want_zbuffer[index] >= depth && (!KEYED || pixels[index] != 0)) {
			want_zbuffer[index] = depth;
			want_dest[index] = translate[pixels[index] | lights[alphas[index]]];
		}
	}

	Draw_Lit_Pixels<KEYED>(count, &dest[offset], &pixels[offset], &depths[offset], &zbuffer[offset], &alphas[offset], base, lights.data(), translate.data());
	if (dest != want_dest || zbuffer != want_zbuffer) {
		std::printf("FAILED: %s lit row of %d pixels at %d\n", KEYED ? "a keyed" : "an opaque", count, offset);
		Failures++;
	}
}


void Check_Sprite(int count, int offset, std::vector<unsigned short> const & lights, std::vector<unsigned short> const & translate)
{
	std::vector<unsigned char> row(ROOM);
	std::vector<signed char> zshape(ROOM);
	std::vector<unsigned short> dest(ROOM), zbuffer(ROOM), alphas(ROOM);
	int const z_min = Pick(4) == 0 ? Pick(65800) - 130 : 127 + Pick(65536 - 255);
	bool const front = Pick(3) == 0;
	for (int index = 0; index < ROOM; index++) {
		row[index] = (unsigned char)(1 + Pick(255));
		zshape[index] = (signed char)(Pick(256) - 128);
		dest[index] = (unsigned short)Pick(65536);
		zbuffer[index] = (unsigned short)(front ? 65535 : Pick(2) == 0 ? z_min - zshape[index] + Pick(3) - 1 : Pick(65536));
		alphas[index] = (unsigned short)Pick(256);
	}
	int const end = Pick(3) == 0 ? offset + Pick(count + 1) : ROOM;
	if (end < ROOM) {
		row[end] = 0;
	}

	std::vector<unsigned short> want_dest = dest, want_zbuffer = zbuffer;
	int const done = Draw_Sprite_Groups(count, &dest[offset], &row[offset], &zshape[offset], z_min, &zbuffer[offset], &alphas[offset], lights.data(), translate.data());
	for (int index = offset; index < offset + done; index++) {
		if (z_min - zshape[index] < want_zbuffer[index]) {
			want_zbuffer[index] = (unsigned short)(z_min - zshape[index]);
			want_dest[index] = translate[row[index] | lights[alphas[index]]];
		}
	}
	SpritePixels += done;
	if (done < 0 || done > count || done % 8 != 0 || offset + done > end || dest != want_dest || zbuffer != want_zbuffer) {
		std::printf("FAILED: a sprite row of %d pixels at %d\n", count, offset);
		Failures++;
	}
}


void Check_Shroud(int count, int offset)
{
	std::vector<unsigned char> shape(ROOM);
	std::vector<unsigned short> alphas(ROOM);
	int const clear = Pick(4);
	for (int index = 0; index < ROOM; index++) {
		shape[index] = (unsigned char)(Pick(3) < clear ? 0xFE : Pick(256));
		alphas[index] = (unsigned short)Pick(65536);
	}

	std::vector<unsigned short> want = alphas;
	for (int index = offset; index < offset + count; index++) {
		if (shape[index] != 0xFE) {
			want[index] = shape[index];
		}
	}

	Lay_Shroud_Pixels(count, &alphas[offset], &shape[offset]);
	if (alphas != want) {
		std::printf("FAILED: a shroud row of %d pixels at %d\n", count, offset);
		Failures++;
	}
}

}


// The bands cover every row once, for any number of rows.
static void Check_Bands(int rows)
{
	std::vector<std::atomic<int>> drawn(rows);
	Draw_In_Row_Bands(rows, [&](int first, int last) {
		for (int row = first; row < last; row++) {
			drawn[row]++;
		}
	});
	for (std::atomic<int> const & count : drawn) {
		if (count != 1) {
			std::printf("FAILED: a row of %d drawn %d times\n", rows, (int)count);
			Failures++;
			break;
		}
	}
}


int main(void)
{
	for (int rows = 0; rows < 60; rows++) {
		Check_Bands(rows);
	}
	Check_Bands(2160);

	std::vector<unsigned short> lights(256), translate(65536);
	for (unsigned short & light : lights) {
		light = (unsigned short)(Pick(256) << 8);
	}
	for (unsigned short & colour : translate) {
		colour = (unsigned short)Pick(65536);
	}

	for (int round = 0; round < 40; round++) {
		for (int count = 0; count <= 80; count++) {
			int const offset = Pick(ROOM - 80);
			Check_Lit<false>(count, offset, lights, translate);
			Check_Lit<true>(count, offset, lights, translate);
			Check_Sprite(count, offset, lights, translate);
			Check_Shroud(count, offset);
		}
	}

	if (SpritePixels == 0) {
		std::printf("FAILED: no sprite row was drawn in groups\n");
		Failures++;
	}
	std::printf("%d failures\n", Failures);
	return(Failures == 0 ? 0 : 1);
}
