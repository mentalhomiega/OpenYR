/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "voxdrsys.h"

#include <cstdint>
#include <vector>


// One voxel of a layer as the GPU draws it: its place in the order the software drawer walks the
// layer (I along the column row, J along the rows, K along the column) and its data bytes.
struct GpuVoxelInstance
{
	unsigned char I;
	unsigned char J;
	unsigned char K;
	unsigned char Colour;
	unsigned char Normal;
};

enum { GPU_VOXEL_SCALE_MAX = 4 };

// The scale a map pass draws at for a GpuVoxelScale setting, 1 to GPU_VOXEL_SCALE_MAX: the setting itself, or for a
// setting of 0 the whole number nearest screen_zoom, the screen pixels one map pixel covers.
int Gpu_Voxel_Pass_Scale(int setting, double screen_zoom);

// Lists the voxels of the layer the drawer would lay down for arg, in drawing order. A later voxel
// overwrites an earlier one that lands on the same pixel. Lit layers carry a normal byte per voxel.
void Gpu_Voxel_Walk(VoxelFuncArgumentStruct const & arg, bool reversed, bool lit, std::vector<GpuVoxelInstance> & out);

// Removes from the walk of a layer of sizes voxels along I, J and K each voxel whose seven neighbours one step on
// along one, two or all three of I, J and K are in the layer with a colour that draws, and keeps the order of the
// rest. draws names the colours that never come out as the transparent index 0. The seven are walked after the voxel,
// and none is farther from the viewer while the walk nears the viewer (Gpu_Voxel_Walk_Nears), so each of them wins a
// pixel it shares with the voxel.
void Gpu_Voxel_Cull_Hidden(std::vector<GpuVoxelInstance> & voxels, int const (&sizes)[3], bool const (&draws)[VOXEL_PALETTE_SIZE]);

// True when, under projection at scale 1, every pixel on the line of a voxel Gpu_Voxel_Cull_Hidden removes is also on
// the line of one of its seven neighbours, wherever inside its pixel the voxel falls. The culled walk then draws the
// picture of the whole walk, by drawing order and by any depth that does not grow along I, J or K. False for a lit
// layer that runs past an end of the buffer's 16-bit row position.
bool Gpu_Voxel_Cull_Holds(Vector3i16 const (&projection)[4], bool lit, int const (&sizes)[3]);

// True when the prepared layer's view depth does not fall along any axis of its walk, so that under
// Gpu_Voxel_Shared_Depth a voxel is never nearer than the voxel one step on.
bool Gpu_Voxel_Walk_Nears(VoxelRenderStruct const & object);

// Lists one voxel for each occupied column of a shadow's layer, with K 0, colour 1 and normal 0, in the order
// VoxelLibrary::Render_Shadow stamps them.
void Gpu_Voxel_Walk_Shadow(VoxelFuncArgumentStruct const & arg, std::vector<GpuVoxelInstance> & out);

// The index into the 256 by 256 voxel buffer of the first pixel the software drawer writes for a
// voxel, from the drawer's projection (VoxelFuncArgumentStruct::TransformMatrix). Pixels past the end
// of a row continue on the next, as the buffer does.
inline int Gpu_Voxel_Buffer_Index(Vector3i16 const (&projection)[4], GpuVoxelInstance const & voxel)
{
	unsigned short const x = (unsigned short)(projection[0].I + voxel.I * projection[1].I + voxel.J * projection[2].I + voxel.K * projection[3].I);
	unsigned short const y = (unsigned short)(projection[0].J + voxel.I * projection[1].J + voxel.J * projection[2].J + voxel.K * projection[3].J);
	return((x >> 8) | (y & 0xFF00));
}

// Draws the walked voxels into a 256 by 256 buffer exactly as the GPU shader does: one pixel for an
// unlit layer, two for a lit one, colours through the lighting row of each voxel's normal.
void Gpu_Voxel_Draw_Reference(std::vector<GpuVoxelInstance> const & voxels, Vector3i16 const (&projection)[4], bool lit, unsigned char const (&lighting)[VOXEL_PALETTE_SIZE], unsigned char (&buffer)[VOXEL_BITMAP_WIDTH * VOXEL_BITMAP_HEIGHT]);


// The depth slices of a map pass's voxel blits (docs/GPU_DIRECT_VOXELS.md): the n-th voxel blit since the pass last
// emptied its depth writes its depths in slice n, and no depth of slice n + 1 is farther than any depth of slice n, so
// a later blit passes a LEQUAL test over an earlier one.
inline constexpr int GPU_VOXEL_SLICES = 4096;

// Where a layer puts a voxel inside its slice: d = Origin + voxel * PerVoxel + dot(cell, Step), 0 nearest and 1
// farthest, where voxel is its place in the layer's walk and cell its position along the walk's three axes in voxels.
struct GpuVoxelLayerDepth
{
	float Origin = 0.0f;
	float PerVoxel = 0.0f;
	float Step[3] = { 0.0f, 0.0f, 0.0f };
};

// The depth a fragment of slice at place d writes, as vs_voxelscene.sc computes it; d is clamped to 0 to 1.
float Gpu_Voxel_Slice_Depth(int slice, float d);

// GpuVoxelLayerDepth=Ordered: a layer whose walk starts at voxel first of a part of total voxels. Each voxel is at
// the depth of the voxel walked before it or nearer, so the part draws as it does without depth.
GpuVoxelLayerDepth Gpu_Voxel_Ordered_Depth(int first, int total);

// GpuVoxelLayerDepth=Shared: the layer's view depth from its prepared corners (VoxelLibrary::Setup_Object's walk
// axes), scaled so that nearest, the largest view Z of the part, is 0 and farthest is 1.
GpuVoxelLayerDepth Gpu_Voxel_Shared_Depth(VoxelRenderStruct const & object, VoxelFuncArgumentStruct const & arg, float nearest, float farthest);

// Widens nearest and farthest to the view Z of the prepared layer's box. Start them at -FLT_MAX and FLT_MAX; every
// layer of a part, hull, turret and barrel alike, widens the same pair, because their corners share one view space.
void Gpu_Voxel_Widen_Depth_Range(VoxelRenderStruct const & object, float & nearest, float & farthest);


// The voxels of a walk that can show at scale 1 under projection and depth, in walk order: a voxel is kept when, on a
// pixel of its line, its depth is within tolerance of the nearest depth any voxel of the walk has there and no voxel
// drawn after it is as near or nearer. The GPU shows the last drawn of the voxels whose stored depths are equal, and
// a stored depth has steps of up to 1 / 2048 of a slice, so a tolerance of GPU_VOXEL_VISIBLE_TOLERANCE keeps every
// voxel the whole walk can show. With an ordered depth the kept voxels are those drawn last on a pixel.
void Gpu_Voxel_Visible(std::vector<GpuVoxelInstance> const & walk, Vector3i16 const (&projection)[4], bool lit, GpuVoxelLayerDepth const & depth, float tolerance, std::vector<GpuVoxelInstance> & out);

// Four depth steps, which leaves a list made with it complete while the layer's depth steps are at least half of
// what they were (Gpu_Voxel_Visible_Holds).
inline constexpr float GPU_VOXEL_VISIBLE_TOLERANCE = 4.0f / 2048.0f;

// True when a list Gpu_Voxel_Visible made with GPU_VOXEL_VISIBLE_TOLERANCE under the depth steps made is still
// complete under the steps now: both point the same way, and now is at least half as long as made.
bool Gpu_Voxel_Visible_Holds(float const (&made)[3], float const (&now)[3]);

inline constexpr int GPU_VOXEL_DIRECTIONS = 6;

// One face of a voxel that has no voxel beside it, at the voxel's position on the layer's own axes, which no
// orientation changes. Direction 2 * axis is the face toward the axis's start and 2 * axis + 1 the one toward its end.
struct GpuVoxelFace
{
	unsigned char X;
	unsigned char Y;
	unsigned char Z;
	unsigned char Direction;
	unsigned char Colour;
	unsigned char Normal;
};

// A layer's exposed faces sorted by direction: those of direction d are Faces[First[d]] up to Faces[First[d + 1]].
struct GpuVoxelFaceList
{
	std::vector<GpuVoxelFace> Faces;
	int First[GPU_VOXEL_DIRECTIONS + 1] = {};
};

// Lists the exposed faces of the layer arg names, whatever orientation arg was set up for. A layer with normals
// carries a normal byte per voxel.
void Gpu_Voxel_Faces(VoxelFuncArgumentStruct const & arg, bool normals, GpuVoxelFaceList & out);

// A walk's projection and depth for voxel positions on the layer's own axes, and the three directions whose faces
// are turned toward the viewer, one an axis.
struct GpuVoxelModelView
{
	Vector3i16 Projection[4];
	GpuVoxelLayerDepth Depth;
	int Visible[3];
};

// Restates the walk of arg: a voxel at (x, y, z) on the layer's axes gets the pixel and the depth the walk gives it.
// The depth's PerVoxel has no meaning off the walk and is left out.
GpuVoxelModelView Gpu_Voxel_Model_View(VoxelFuncArgumentStruct const & arg, bool reversed, GpuVoxelLayerDepth const & depth);
