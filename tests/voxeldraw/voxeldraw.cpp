/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Holds the six voxel drawers in voxlib.cpp to the output the assembly they replaced produced.
// The vectors in voxelgolden.h were recorded from that assembly before it was removed.
//
// These drawers were reached only through entries 16 to 31 of VoxelDrawFunctions, which the
// dispatch never indexed, so until that table was repointed none of this code had ever run and
// nothing would have noticed it drawing the wrong thing. Needs no game data.

#include <cstdio>
#include <cstring>
#include <climits>

#include "emissive.h"
#include "voxdrsys.h"
#include "voxlib.h"

#include "voxelgolden.h"

void __cdecl Draw_Voxel_Regular_Normals(VoxelFuncArgumentStruct * state);
void __cdecl Draw_Voxel_Reverse_Normals(VoxelFuncArgumentStruct * state);
void __cdecl Draw_Voxel_Regular_Normals_Lighting(VoxelFuncArgumentStruct * state);
void __cdecl Draw_Voxel_Reverse_Normals_Lighting(VoxelFuncArgumentStruct * state);
void __cdecl Draw_Voxel_Regular(VoxelFuncArgumentStruct * state);
void __cdecl Draw_Voxel_Reverse(VoxelFuncArgumentStruct * state);

/*
 * Standing in for voxdrsys.cpp, which the harness does not build. The draw buffer is larger
 * than the engine's so that a drawer overrunning it is caught here rather than corrupting
 * whatever the engine happens to place next to it.
 */
extern "C" {
unsigned char VoxelDrawBuffer[262144];
unsigned char VoxelDrawZBuffer[262144];
unsigned char VoxelMaskBuffer[262144];
bool VoxelMaskActive = false;
unsigned char VoxelPaletteTranslateTable[MAX_PALETTE_LOOKUP_ENTRIES][VOXEL_PALETTE_SIZE];
}

RGBStruct VoxelRGBColors[VOXEL_PALETTE_SIZE];

namespace VoxelDrawSystem {
	BOOL EnableLighting = 0;
	BOOL EnableZBuffer = 0;
}

Matrix3D::Matrix3D(float * const) {}
VoxelPaletteLibrary::VoxelPaletteLibrary(RGBStruct *, void *) {}
VoxelPaletteLibrary::~VoxelPaletteLibrary(void) {}
void VoxelPaletteLibrary::Calculate_Lookup_Table(float *, int) {}

namespace {

int const SPANMAX = 4096;
int const DATAMAX = 65536;

unsigned char StartOffsets[SPANMAX];
unsigned char EndOffsets[SPANMAX];
unsigned char VoxelData[DATAMAX];

unsigned int Seed = 0;

int Failures = 0;
int Checked = 0;


unsigned int Next_Random(void)
{
	Seed = Seed * 1103515245u + 12345u;
	return(Seed >> 8);
}


unsigned long long Hash(unsigned char const * data, int size)
{
	unsigned long long hash = 1469598103934665603ULL;
	for (int i = 0; i < size; i++) {
		hash ^= (unsigned long long)data[i];
		hash *= 1099511628211ULL;
	}
	return(hash);
}

typedef void (* Drawer)(VoxelFuncArgumentStruct *);

Drawer const Drawers[6] = {
	Draw_Voxel_Regular_Normals,
	Draw_Voxel_Reverse_Normals,
	Draw_Voxel_Regular_Normals_Lighting,
	Draw_Voxel_Reverse_Normals_Lighting,
	Draw_Voxel_Regular,
	Draw_Voxel_Reverse
};

char const * const Names[6] = {
	"Draw_Voxel_Regular_Normals",
	"Draw_Voxel_Reverse_Normals",
	"Draw_Voxel_Regular_Normals_Lighting",
	"Draw_Voxel_Reverse_Normals_Lighting",
	"Draw_Voxel_Regular",
	"Draw_Voxel_Reverse"
};


/*
 * Must build byte for byte what the generator built.
 *
 * A column's spans have to account for exactly ZSize voxels between them, because the drawers
 * count down from ZSize and stop on zero; a column adding up to anything else takes the counter
 * past it and the walk runs away through the data. The column table holds 32 bit offsets and a
 * negative entry means an empty column. Each span ends with a repeat of its length, which the
 * forward drawers step over and the reverse drawers read first.
 */
void Build_Layer(unsigned int seed, int columns, int zsize, bool withnormals)
{
	Seed = seed;

	unsigned int * starts = (unsigned int *)StartOffsets;
	unsigned int * ends = (unsigned int *)EndOffsets;

	int at = 0;

	for (int i = 0; i < columns; i++) {

		if ((Next_Random() % 8) == 0) {
			starts[i] = UINT_MAX;
			ends[i] = UINT_MAX;
			continue;
		}

		starts[i] = (unsigned int)at;

		int remaining = zsize;

		while (remaining > 0) {
			int const skip = (int)(Next_Random() % (unsigned int)remaining);
			remaining -= skip;

			int const run = 1 + (int)(Next_Random() % (unsigned int)remaining);
			remaining -= run;

			VoxelData[at++] = (unsigned char)skip;
			VoxelData[at++] = (unsigned char)run;

			/*
			 * A voxel is a color and a normal for the drawers that shade, and a color
			 * on its own for the two that do not.
			 */
			for (int v = 0; v < run; v++) {
				VoxelData[at++] = (unsigned char)(1 + (Next_Random() % 254));

				if (withnormals) {
					VoxelData[at++] = (unsigned char)(Next_Random() % 244);
				}
			}

			VoxelData[at++] = (unsigned char)run;
		}

		ends[i] = (unsigned int)(at - 1);
	}

	for (int i = 0; i < 256 * 3; i++) {
		((unsigned char *)VoxelRGBColors)[i] = (unsigned char)(Next_Random() & 0xFF);
	}

	for (int i = 0; i < MAX_PALETTE_LOOKUP_ENTRIES; i++) {
		for (int j = 0; j < VOXEL_PALETTE_SIZE; j++) {
			VoxelPaletteTranslateTable[i][j] = (unsigned char)(Next_Random() & 0xFF);
		}
	}

	/*
	 * The shaded drawers pick a palette lookup row through this table, and the engine only
	 * ever puts a row number in it. Left zeroed it holds every voxel to row zero, which is
	 * the one case that would not tell a wrong lookup apart from a right one.
	 */
	for (int i = 0; i < VOXEL_PALETTE_SIZE; i++) {
		VoxelNormalTranslateTable[i] = (unsigned char)(Next_Random() % MAX_PALETTE_LOOKUP_ENTRIES);
	}
}


void Setup(VoxelFuncArgumentStruct & arg)
{
	std::memset(&arg, 0, sizeof(arg));

	arg.StartOffset = StartOffsets;
	arg.EndOffset = EndOffsets;
	arg.DataOffset = VoxelData;
	arg.StartIndex = 24;
	arg.StrideX = 1;
	arg.StrideY = 4;

	for (int i = 0; i < 4; i++) {
		arg.TransformMatrix[i].I = (short)(64 + i * 16);
		arg.TransformMatrix[i].J = (short)(48 + i * 8);
		arg.TransformMatrix[i].K = (short)(32 + i * 4);
	}

	arg.XSize = 4;
	arg.YSize = 4;
	arg.ZSize = 8;
}


// What the two lit drawers must draw, written for one voxel at a time with 16 bit positions.
void Draw_Lit_Plainly(VoxelFuncArgumentStruct const & arg, bool reversed, unsigned char * picture, unsigned char * mask)
{
	auto const step = [](unsigned short & x, unsigned short & y, Vector3i16 const & by, int times) {
		x = (unsigned short)(x + by.I * times);
		y = (unsigned short)(y + by.J * times);
	};
	unsigned int const * const columns = (unsigned int const *)(reversed ? arg.EndOffset : arg.StartOffset);
	for (int row = 0; row < (int)arg.YSize; row++) {
		for (int column = 0; column < (int)arg.XSize; column++) {
			unsigned int const offset = columns[arg.StartIndex + row * arg.StrideY + column * arg.StrideX];
			if (offset == UINT_MAX) {
				continue;
			}
			unsigned short x = (unsigned short)arg.TransformMatrix[0].I;
			unsigned short y = (unsigned short)arg.TransformMatrix[0].J;
			step(x, y, arg.TransformMatrix[1], column);
			step(x, y, arg.TransformMatrix[2], row);

			unsigned char const * data = arg.DataOffset + offset;
			int left = arg.ZSize;
			while (left > 0) {
				int const skip = reversed ? 0 : *data++;
				step(x, y, arg.TransformMatrix[3], skip);
				int const run = *data;
				data += reversed ? -1 : 1;
				left -= skip + run;
				for (int voxel = 0; voxel < run; voxel++) {
					unsigned char const color = reversed ? data[-1] : data[0];
					unsigned char const shade = VoxelNormalTranslateTable[reversed ? data[0] : data[1]];
					data += reversed ? -2 : 2;
					int const at = (y & 0xFF00) | (x >> 8);
					for (int pixel = at; pixel <= at + 1; pixel++) {
						picture[pixel] = VoxelPaletteTranslateTable[shade][color];
						if (VoxelMaskActive) {
							mask[pixel] = Emissive_Voxel_Highlight(shade);
						}
					}
					step(x, y, arg.TransformMatrix[3], 1);
				}
				data += reversed ? -1 : 1;
				if (reversed) {
					int const behind = *data--;
					step(x, y, arg.TransformMatrix[3], behind);
					left -= behind;
				}
			}
		}
	}
}


// Compares the lit drawers with the plain ones over steps of either sign, with and without the highlight mask.
void Check_Lit_Drawers(void)
{
	static unsigned char picture[sizeof(VoxelDrawBuffer)];
	static unsigned char mask[sizeof(VoxelMaskBuffer)];
	for (int test = 0; test < 400; test++) {
		Build_Layer(1000 + test, 64, 8, true);
		VoxelFuncArgumentStruct arg;
		Setup(arg);
		for (int i = 0; i < 4; i++) {
			// The origin lies in the middle of the buffer, so that no voxel of these steps leaves it.
			int const middle = i == 0 ? 0x7800 : 0;
			arg.TransformMatrix[i].I = (short)(middle + (int)(Next_Random() % 2048) - 1024);
			arg.TransformMatrix[i].J = (short)(middle + (int)(Next_Random() % 2048) - 1024);
		}
		bool const reversed = (test & 1) != 0;
		VoxelMaskActive = (test & 2) != 0;

		std::memset(VoxelDrawBuffer, 0, sizeof(VoxelDrawBuffer));
		std::memset(VoxelMaskBuffer, 0, sizeof(VoxelMaskBuffer));
		std::memset(picture, 0, sizeof(picture));
		std::memset(mask, 0, sizeof(mask));
		Drawers[reversed ? 3 : 2](&arg);
		Draw_Lit_Plainly(arg, reversed, picture, mask);
		if (std::memcmp(picture, VoxelDrawBuffer, sizeof(picture)) != 0 || std::memcmp(mask, VoxelMaskBuffer, sizeof(mask)) != 0) {
			std::printf("FAILED %s differs from the plain drawer in test %d\n", Names[reversed ? 3 : 2], test);
			Failures++;
		}
		Checked++;
	}
	VoxelMaskActive = false;
}

}	// namespace


int main(void)
{
	Check_Lit_Drawers();

	for (int i = 0; i < VoxelGoldenCaseCount; i++) {
		VoxelGoldenCase const & test = VoxelGoldenCases[i];

		Build_Layer(test.Seed, 64, 8, test.Which < 4);

		VoxelFuncArgumentStruct arg;
		std::memset(VoxelDrawBuffer, 0, sizeof(VoxelDrawBuffer));
		Setup(arg);

		Drawers[test.Which](&arg);

		unsigned long long const hash = Hash(VoxelDrawBuffer, sizeof(VoxelDrawBuffer));

		if (hash != test.Hash) {
			std::printf("FAILED %-38s seed %u: expected %llu, got %llu\n",
				Names[test.Which], test.Seed, test.Hash, hash);
			Failures++;
		}

		Checked++;
	}

	// A rectangle larger than the buffer, or off its edges, is clipped to it.
	struct ClipCase { int X, Y, W, H, ExpectX, ExpectY, ExpectW, ExpectH; };
	ClipCase const clips[] = {
		{ 4, 4, 100, 100, 4, 4, 100, 100 },
		{ -20, -30, 400, 500, 0, 0, 256, 256 },
		{ 200, 250, 100, 100, 200, 250, 56, 6 },
		{ 300, 10, 20, 20, 300, 10, 0, 20 },
		{ 10, -50, 20, 20, 10, 0, 20, 0 },
	};
	for (ClipCase const & clip : clips) {
		int x = clip.X, y = clip.Y, w = clip.W, h = clip.H;
		VoxelDrawSystem::Clip_To_Buffer(x, y, w, h);
		bool const empty = clip.ExpectW == 0 || clip.ExpectH == 0;
		bool const ok = empty ? (w == 0 || h == 0) : (x == clip.ExpectX && y == clip.ExpectY && w == clip.ExpectW && h == clip.ExpectH);
		if (!ok) {
			std::printf("FAILED clip %d,%d %dx%d gave %d,%d %dx%d\n", clip.X, clip.Y, clip.W, clip.H, x, y, w, h);
			Failures++;
		}
		Checked++;
	}

	std::printf("%-52s %s\n", "Voxel drawing matches the recorded assembly", Failures == 0 ? "ok" : "FAILED");
	std::printf("checked %d cases, %d mismatches\n", Checked, Failures);

	return(Failures == 0 ? 0 : 1);
}
