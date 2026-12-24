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
#include <functional>

class AlphaLightingRemapClass;

namespace bgfx
{
struct VertexLayout;
}


// The GPU's copy of the map view's tile layer (docs/GPU_DRAW_ALL.md, stage 1), which gpumap.cpp draws with its map
// pass: a colour target and a depth target the size of the map area, kept between frames. Each frame the draws that
// gpulayer.h recorded are repeated into them.

// A vertex of the map pass and of the layer: a position and four values that the fragment shader reads.
struct MapVertex
{
	float X;
	float Y;
	float T0[4];
	float T1[4];
	float T2[4];
	float T3[4];
};

// What the layer draws with, which gpumap.cpp owns. Rows gives the first row of a translator in the stacked
// translators and of a lighting remap in the stacked remaps, or -1 for no remap; Bind binds the stacks and the alpha
// buffer.
struct GpuMapLayerTables
{
	struct RowsType
	{
		int Translator;
		int Remap;
	};

	bgfx::VertexLayout const * Layout;
	std::function<RowsType(unsigned short const * translator, AlphaLightingRemapClass const * remap)> Rows;
	std::function<void(void)> Bind;
};

// Calls visit for each translator and lighting remap that the draws waiting to be repeated go through.
void GpuMapLayer_For_Each_Table(std::function<void(unsigned short const *, AlphaLightingRemapClass const *)> const & visit);

// Repeats the recorded draws into the layer's targets. Call it once a frame before the map pass is drawn, after the
// translator stacks hold the tables GpuMapLayer_For_Each_Table names.
void GpuMapLayer_Submit(GpuMapLayerTables const & tables);

// The layer's targets as bgfx texture indices, and their texel of the map area's top left pixel. Each row and column
// starts over at the target's edge. A colour target holds each 565 channel in its channel's top bits.
struct GpuMapLayerSource
{
	std::uint16_t Colour;
	std::uint16_t Depth;
	int Column;
	int Row;
};

// True when the last GpuMapLayer_Submit left the targets equal to the software's layer of a width by height map area.
bool GpuMapLayer_Held(int width, int height, GpuMapLayerSource & source);

// Compares the layer read back by an earlier GpuMapLayer_Submit with the software's and logs a GPU_LAYER line.
void GpuMapLayer_After_Frame(std::uint32_t frame);

// Releases the targets, the store and the programs.
void GpuMapLayer_Shutdown(void);
