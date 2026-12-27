/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "rect.h"

#include <cstdint>
#include <functional>


struct GpuDrawList;


// The value a voxel part leaves in the target's emissive plane under its blit while the GPU draws it. A pixel still
// holding it at the end of the pass takes its highlight strength from the voxel the scene shows there (fs_mapmask.sc
// uses the same value).
inline constexpr unsigned char GPU_VOXEL_MASK_MARK = 1;

// What the scene target's voxel attachment keeps of the ordinal of a pass's voxel blit, counted over its copy and
// translucent blits: a number from 1 to 255, which starts over after 255 blits, as 0 is a pixel without a voxel.
// The emissive mask takes a voxel's mark and highlight only under a blit of the same number.
inline constexpr int Voxel_Ordinal(int ordinal)
{
	return(ordinal % 255 + 1);
}

// With shared (GpuVoxelLayerDepth=Shared), the layers of a part hide each other by depth rather than by drawing order
// in the passes that follow (docs/GPU_DIRECT_VOXELS.md).
void GpuVoxel_Set_Shared_Depth(bool shared);

// With ripple (GpuVoxelCloak=Ripple), a cloaked object is drawn with the predator ripple instead of the plain
// translucent blend.
void GpuVoxel_Set_Cloak_Ripple(bool ripple);
bool GpuVoxel_Cloak_Ripple(void);

// With cull (GpuVoxelCull=yes), a layer is drawn at scale 1 without the voxels its neighbours hide
// (Gpu_Voxel_Cull_Hidden) whenever its projection leaves the picture as it is (Gpu_Voxel_Cull_Holds).
void GpuVoxel_Set_Cull_Hidden(bool cull);

// With visible (GpuVoxelVisibleSets=yes), a layer that keeps its projection is drawn at scale 1 from the voxels of its
// walk that can show (Gpu_Voxel_Visible), which leaves the picture as it is.
void GpuVoxel_Set_Visible_Sets(bool visible);

// The stencil values a pass has for the blits that blend once a pixel, hard shadows and translucent blits: each such
// blit passes through its own value from 1 to this, and the pass empties the stencil when the values run out.
inline constexpr int GPU_VOXEL_STENCILS = 255;

// True when the GPU can draw every voxel part the list's blits show. It draws a part without shadow layers that copy
// or translucent blits show, whether one prepared object or a composite of hull, turret and barrel, and a part of one
// prepared shadow that shadow blits show. False also when the voxel programs or textures could not be made.
bool GpuVoxel_Fits(GpuDrawList const & list);

// Loads the layers of the parts the list's blits show, for GpuVoxel_Draw_Direct to draw at scale. False when the voxel
// programs are unavailable or the layers do not fit the model store or the lighting rows; GpuVoxel_Draw_Direct then
// draws nothing of the list.
bool GpuVoxel_Submit(GpuDrawList const & list, int scale);

// One blit of a voxel part, in area pixels: where the part's Area lands, the blit's rectangle clipped to the area,
// its depth slice (GPU_VOXEL_SLICES), the values fs_voxelscene.sc reads as u_vblit, and the bgfx render state, without
// the primitive type, and stencil state its draws take.
struct GpuVoxelDirectBlit
{
	int Part = 0;
	int OriginX = 0;
	int OriginY = 0;
	Rect Clip;
	int Slice = 0;
	float Values[16] = {};
	std::uint64_t State = 0;
	// The second argument of bgfx::setState: with BGFX_STATE_BLEND_INDEPENDENT in State, the blend of the target's
	// second colour attachment.
	std::uint32_t Blend = 0;
	std::uint32_t Stencil = 0;
	// Draws the layers and their voxels last first, so a draw that passes each pixel once takes the voxel the walk
	// draws last among those at the nearest depth, the one a LEQUAL draw in walk order leaves.
	bool LastFirst = false;
};

// Submits the layers of a voxel part into view, which draws into a target at scale times the area; the target needs a
// depth and stencil attachment when the blit's state or stencil uses one. bind is called before each draw to set the
// map pass's stores (mapcommon.sh). Call it after GpuVoxel_Submit in the same pass. Open draw 0 is submitted first.
void GpuVoxel_Draw_Direct(GpuDrawList const & list, GpuVoxelDirectBlit const & blit, int scale, std::uint16_t view, std::function<void(void)> const & bind);

// As GpuVoxel_Draw_Direct, but the layers join those already gathered in the open draw numbered draw, and go out with
// them in one draw call when GpuVoxel_Flush_Direct is called for it. What the open draw holds is submitted first when
// it is full or when the blit's state, blend or stencil differs from that of the blits in it, so the caller decides
// only which blits may share a draw: their pixels must not depend on the order between them. scale, view and bind
// must be the same for every blit of one open draw.
inline constexpr int GPU_VOXEL_OPEN_DRAWS = 7;
void GpuVoxel_Queue_Direct(int draw, GpuDrawList const & list, GpuVoxelDirectBlit const & blit, int scale, std::uint16_t view, std::function<void(void)> const & bind);
void GpuVoxel_Flush_Direct(int draw, int scale, std::uint16_t view, std::function<void(void)> const & bind);

// What the voxel draws submitted since the last GpuVoxel_Submit hold: the layers, how many of them were drawn from a
// visible set and how many without their hidden voxels, the draw calls and their vertices.
struct GpuVoxelDrawCount
{
	int Layers = 0;
	int FromSets = 0;
	int Culled = 0;
	int Draws = 0;
	long long Vertices = 0;
};

GpuVoxelDrawCount GpuVoxel_Draw_Count(void);

// What GpuVoxel_Check_Cull found in the object layers of the pass GpuVoxel_Submit took last: the layers, how many of
// them draw without their hidden voxels, the voxels of those layers' whole walks and how many of them the culled walks
// keep, and the culled layers whose picture differs from their whole walk's.
struct GpuVoxelCullCheck
{
	int Layers = 0;
	int Culled = 0;
	long long Voxels = 0;
	long long Kept = 0;
	int Differing = 0;
};

// Draws each culled layer of the last pass on the CPU, as its whole walk and as its culled walk, and compares which
// voxel each pixel shows. Call it between passes; it walks every culled layer twice.
GpuVoxelCullCheck GpuVoxel_Check_Cull(void);

void GpuVoxel_Shutdown(void);
