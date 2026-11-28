/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "gpuvoxel.h"

#include <algorithm>
#include <cfloat>
#include <climits>
#include <cmath>


// Follows one column's runs the way the drawers do. A forward walk reads each run as skip, length,
// voxels, length; a reverse walk reads the same bytes from the end.
static void Walk_Column(unsigned char const * ptr, int zsize, bool reversed, bool lit, int i, int j, std::vector<GpuVoxelInstance> & out)
{
	int remaining = zsize;
	int k = 0;
	while (remaining > 0) {
		if (!reversed) {
			int const delta = *ptr++;
			k += delta;
			remaining -= delta;
		}
		int const run = *ptr;
		ptr += reversed ? -1 : 1;
		remaining -= run;
		for (int n = 0; n < run; n++) {
			GpuVoxelInstance voxel = { (unsigned char)i, (unsigned char)j, (unsigned char)k, 0, 0 };
			if (reversed) {
				voxel.Normal = lit ? *ptr-- : 0;
				voxel.Colour = *ptr--;
			} else {
				voxel.Colour = *ptr++;
				voxel.Normal = lit ? *ptr++ : 0;
			}
			out.push_back(voxel);
			k++;
		}
		// The length is stored again after the voxels, and before them when read from the end.
		ptr += reversed ? -1 : 1;
		if (reversed) {
			int const delta = *ptr--;
			k += delta;
			remaining -= delta;
		}
	}
}


/// <summary>
/// Lists the voxels of the layer in the order the drawer would lay them down.
/// </summary>
void Gpu_Voxel_Walk(VoxelFuncArgumentStruct const & arg, bool reversed, bool lit, std::vector<GpuVoxelInstance> & out)
{
	unsigned int const * const table = (unsigned int const *)(reversed ? arg.EndOffset : arg.StartOffset);
	int index = arg.StartIndex;
	for (int j = 0; j < arg.YSize; j++) {
		int const row = index;
		for (int i = 0; i < arg.XSize; i++) {
			unsigned int const offset = table[index];
			if (offset != UINT_MAX) {
				Walk_Column(arg.DataOffset + offset, arg.ZSize, reversed, lit, i, j, out);
			}
			index += arg.StrideX;
		}
		index = arg.StrideY + row;
	}
}


// Gpu_Voxel_Cull_Hidden asks for seven voxels beside a voxel: those one step on along one, two or all three axes.
static int const CULL_NEIGHBOURS = 7;

static int Cull_Step(int neighbour, int axis)
{
	return(((neighbour + 1) >> axis) & 1);
}


/// <summary>
/// Removes the voxels of a walk that have a voxel of a colour that draws at each of the seven places one step on.
/// </summary>
void Gpu_Voxel_Cull_Hidden(std::vector<GpuVoxelInstance> & voxels, int const (&sizes)[3], bool const (&draws)[VOXEL_PALETTE_SIZE])
{
	if (sizes[0] <= 0 || sizes[1] <= 0 || sizes[2] <= 0) {
		return;
	}
	std::vector<unsigned char> filled((std::size_t)sizes[0] * sizes[1] * sizes[2], 0);
	auto const place = [&sizes](int i, int j, int k) {
		return(((std::size_t)k * sizes[1] + j) * sizes[0] + i);
	};
	for (GpuVoxelInstance const & voxel : voxels) {
		// A column whose runs pass the layer's height has voxels outside the box, which have no place here.
		if (draws[voxel.Colour] && voxel.I < sizes[0] && voxel.J < sizes[1] && voxel.K < sizes[2]) {
			filled[place(voxel.I, voxel.J, voxel.K)] = 1;
		}
	}
	std::erase_if(voxels, [&](GpuVoxelInstance const & voxel) {
		if (voxel.I + 1 >= sizes[0] || voxel.J + 1 >= sizes[1] || voxel.K + 1 >= sizes[2]) {
			return(false);
		}
		for (int neighbour = 0; neighbour < CULL_NEIGHBOURS; neighbour++) {
			if (!filled[place(voxel.I + Cull_Step(neighbour, 0), voxel.J + Cull_Step(neighbour, 1), voxel.K + Cull_Step(neighbour, 2))]) {
				return(false);
			}
		}
		return(true);
	});
}


// The positions inside a pixel, in 1/256 pixels from its top left, at which one neighbour's line covers the pixel.
struct CullSpan
{
	int Left;
	int Right;
	int Top;
	int Bottom;
};


// True when the spans together hold every position inside a pixel, 0 to 255 each way.
static bool Spans_Cover_Pixel(CullSpan const (&spans)[CULL_NEIGHBOURS])
{
	int const side = 256;
	int cuts[2 * CULL_NEIGHBOURS + 2] = { 0, side };
	int count = 2;
	for (CullSpan const & span : spans) {
		cuts[count++] = std::clamp(span.Top, 0, side);
		cuts[count++] = std::clamp(span.Bottom, 0, side);
	}
	std::sort(cuts, cuts + count);
	for (int cut = 0; cut + 1 < count; cut++) {
		int const top = cuts[cut];
		int const bottom = cuts[cut + 1];
		if (top == bottom) {
			continue;
		}
		// Between two cuts the same spans reach across, so the rows are covered when those join up from left to right.
		int reach = 0;
		while (reach < side) {
			int next = reach;
			for (CullSpan const & span : spans) {
				if (span.Top <= top && span.Bottom >= bottom && span.Left <= reach) {
					next = std::max(next, span.Right);
				}
			}
			if (next == reach) {
				return(false);
			}
			reach = next;
		}
	}
	return(true);
}


/// <summary>
/// Says whether a walk without its hidden voxels draws the whole walk's picture under the projection at scale 1.
/// </summary>
bool Gpu_Voxel_Cull_Holds(Vector3i16 const (&projection)[4], bool lit, int const (&sizes)[3])
{
	if (lit) {
		// A lit voxel's second pixel is clipped at the end of a buffer row, so the voxel left of a removed one has to
		// be on the same row: the layer may not run past either end of the 16-bit row position.
		int left = (unsigned short)projection[0].I;
		int right = left;
		for (int axis = 0; axis < 3; axis++) {
			int const across = (std::max(sizes[axis], 1) - 1) * (short)projection[axis + 1].I;
			left += std::min(across, 0);
			right += std::max(across, 0);
		}
		if (left < 0 || right > USHRT_MAX) {
			return(false);
		}
	}
	// A removed voxel can fall anywhere inside its pixel. A neighbour's line starts in the pixel its own position
	// falls in, so it covers the removed voxel's pixel over a rectangle of those positions, and the seven rectangles
	// have to hold every position. A lit voxel's line is two pixels long: its first pixel is also covered by a line
	// that starts one pixel to the left, and its second by a line that starts in either of the two.
	CullSpan first[CULL_NEIGHBOURS];
	CullSpan second[CULL_NEIGHBOURS];
	for (int neighbour = 0; neighbour < CULL_NEIGHBOURS; neighbour++) {
		int x = 0;
		int y = 0;
		for (int axis = 0; axis < 3; axis++) {
			x += Cull_Step(neighbour, axis) * (short)projection[axis + 1].I;
			y += Cull_Step(neighbour, axis) * (short)projection[axis + 1].J;
		}
		// Positions wrap at 16 bits, as the drawer's do.
		x = (short)x;
		y = (short)y;
		first[neighbour] = CullSpan{ (lit ? -256 : 0) - x, 256 - x, -y, 256 - y };
		second[neighbour] = CullSpan{ -x, 512 - x, -y, 256 - y };
	}
	return(Spans_Cover_Pixel(first) && (!lit || Spans_Cover_Pixel(second)));
}


bool Gpu_Voxel_Walk_Nears(VoxelRenderStruct const & object)
{
	VoxelRenderOrientation const & orientation = VoxelRenderOrientations[object.AnchorCornerIndex];
	float const origin = object.BoxCorner[orientation.Corner0].Z;
	return(object.BoxCorner[orientation.CornerX].Z >= origin && object.BoxCorner[orientation.CornerY].Z >= origin && object.BoxCorner[orientation.CornerZ].Z >= origin);
}


/// <summary>
/// Lists the voxels of a walk that are nearest, within a tolerance, on a pixel of their line.
/// </summary>
void Gpu_Voxel_Visible(std::vector<GpuVoxelInstance> const & walk, Vector3i16 const (&projection)[4], bool lit, GpuVoxelLayerDepth const & depth, float tolerance, std::vector<GpuVoxelInstance> & out)
{
	// A lit voxel in the last column has its second pixel one past the row, which the GPU clips.
	int const width = VOXEL_BITMAP_WIDTH + 1;
	auto const pixel = [&projection, width](GpuVoxelInstance const & voxel) {
		int const index = Gpu_Voxel_Buffer_Index(projection, voxel);
		return((index >> 8) * width + (index & 0xFF));
	};
	auto const place = [&depth](std::size_t index, GpuVoxelInstance const & voxel) {
		float const d = depth.Origin + (float)index * depth.PerVoxel + voxel.I * depth.Step[0] + voxel.J * depth.Step[1] + voxel.K * depth.Step[2];
		return(std::clamp(d, 0.0f, 1.0f));
	};
	static std::vector<float> nearest;
	nearest.assign((std::size_t)width * VOXEL_BITMAP_HEIGHT, FLT_MAX);
	int const pixels = lit ? 2 : 1;
	for (std::size_t index = 0; index < walk.size(); index++) {
		int const at = pixel(walk[index]);
		float const d = place(index, walk[index]);
		for (int p = 0; p < pixels; p++) {
			nearest[at + p] = std::min(nearest[at + p], d);
		}
	}
	// Walked from the end, later holds the nearest depth of the voxels drawn after this one on each pixel. One of them
	// at this voxel's depth or nearer covers it there whatever the steps of the stored depth.
	static std::vector<float> later;
	later.assign(nearest.size(), FLT_MAX);
	static std::vector<unsigned char> shows;
	shows.assign(walk.size(), 0);
	for (std::size_t index = walk.size(); index-- > 0;) {
		int const at = pixel(walk[index]);
		float const d = place(index, walk[index]);
		for (int p = 0; p < pixels; p++) {
			if (d < later[at + p]) {
				shows[index] |= (d - tolerance <= nearest[at + p]) ? 1 : 0;
				later[at + p] = d;
			}
		}
	}
	out.clear();
	for (std::size_t index = 0; index < walk.size(); index++) {
		if (shows[index]) {
			out.push_back(walk[index]);
		}
	}
}


bool Gpu_Voxel_Visible_Holds(float const (&made)[3], float const (&now)[3])
{
	// A layer that stands still asks with the steps its list was made under.
	if (made[0] == now[0] && made[1] == now[1] && made[2] == now[2]) {
		return(true);
	}
	float const made_length = std::sqrt(made[0] * made[0] + made[1] * made[1] + made[2] * made[2]);
	float const now_length = std::sqrt(now[0] * now[0] + now[1] * now[1] + now[2] * now[2]);
	if (!(made_length > 0.0f) || !(now_length >= made_length * 0.5f)) {
		return(made_length == now_length);
	}
	for (int axis = 0; axis < 3; axis++) {
		if (std::fabs(made[axis] / made_length - now[axis] / now_length) > 1.0e-4f) {
			return(false);
		}
	}
	return(true);
}


/// <summary>
/// Lists the occupied columns of the layer in the order the shadow drawer stamps them.
/// </summary>
void Gpu_Voxel_Walk_Shadow(VoxelFuncArgumentStruct const & arg, std::vector<GpuVoxelInstance> & out)
{
	unsigned int const * const table = (unsigned int const *)arg.EndOffset;
	for (int j = 0; j < arg.YSize; j++) {
		for (int i = 0; i < arg.XSize; i++) {
			if (table[j * arg.XSize + i] != UINT_MAX) {
				out.push_back(GpuVoxelInstance{ (unsigned char)i, (unsigned char)j, 0, 1, 0 });
			}
		}
	}
}


/// <summary>
/// Draws the walked voxels into the buffer the way the GPU shader does.
/// </summary>
void Gpu_Voxel_Draw_Reference(std::vector<GpuVoxelInstance> const & voxels, Vector3i16 const (&projection)[4], bool lit, unsigned char const (&lighting)[VOXEL_PALETTE_SIZE], unsigned char (&buffer)[VOXEL_BITMAP_WIDTH * VOXEL_BITMAP_HEIGHT])
{
	for (GpuVoxelInstance const & voxel : voxels) {
		int const index = Gpu_Voxel_Buffer_Index(projection, voxel);
		unsigned char const colour = lit ? VoxelPaletteTranslateTable[lighting[voxel.Normal]][voxel.Colour] : voxel.Colour;
		buffer[index] = colour;
		if (lit && index + 1 < VOXEL_BITMAP_WIDTH * VOXEL_BITMAP_HEIGHT) {
			buffer[index + 1] = colour;
		}
	}
}


float Gpu_Voxel_Slice_Depth(int slice, float d)
{
	return(((float)(GPU_VOXEL_SLICES - 1 - slice) + std::clamp(d, 0.0f, 1.0f)) * (1.0f / GPU_VOXEL_SLICES));
}


GpuVoxelLayerDepth Gpu_Voxel_Ordered_Depth(int first, int total)
{
	GpuVoxelLayerDepth depth;
	depth.Origin = (float)(total - first) / (float)(total + 1);
	depth.PerVoxel = -1.0f / (float)(total + 1);
	return(depth);
}


GpuVoxelLayerDepth Gpu_Voxel_Shared_Depth(VoxelRenderStruct const & object, VoxelFuncArgumentStruct const & arg, float nearest, float farthest)
{
	GpuVoxelLayerDepth depth;
	float const range = nearest - farthest;
	if (!(range > 0.0f)) {
		return(depth);
	}
	VoxelRenderOrientation const & orientation = VoxelRenderOrientations[object.AnchorCornerIndex];
	float const origin = object.BoxCorner[orientation.Corner0].Z;
	int const axes[3] = { orientation.CornerX, orientation.CornerY, orientation.CornerZ };
	int const sizes[3] = { std::max<int>(arg.XSize, 1), std::max<int>(arg.YSize, 1), std::max<int>(arg.ZSize, 1) };
	depth.Origin = (nearest - origin) / range;
	for (int axis = 0; axis < 3; axis++) {
		depth.Step[axis] = -(object.BoxCorner[axes[axis]].Z - origin) / (float)sizes[axis] / range;
	}
	return(depth);
}


void Gpu_Voxel_Widen_Depth_Range(VoxelRenderStruct const & object, float & nearest, float & farthest)
{
	for (Vector3 const & corner : object.BoxCorner) {
		nearest = std::max(nearest, corner.Z);
		farthest = std::min(farthest, corner.Z);
	}
}


/// <summary>
/// Lists the faces of the layer's voxels that have no voxel beside them, sorted by direction.
/// </summary>
void Gpu_Voxel_Faces(VoxelFuncArgumentStruct const & arg, bool normals, GpuVoxelFaceList & out)
{
	int const sizes[3] = { arg.XSize, arg.YSize, arg.ZSize };
	unsigned int const * const table = (unsigned int const *)arg.StartOffset;
	std::vector<GpuVoxelInstance> voxels;
	for (int y = 0; y < sizes[1]; y++) {
		for (int x = 0; x < sizes[0]; x++) {
			unsigned int const offset = table[y * sizes[0] + x];
			if (offset != UINT_MAX) {
				Walk_Column(arg.DataOffset + offset, sizes[2], false, normals, x, y, voxels);
			}
		}
	}

	// A column whose runs pass the layer's height has voxels outside the box, which have no place here.
	std::erase_if(voxels, [&sizes](GpuVoxelInstance const & voxel) {
		return(voxel.K >= sizes[2]);
	});
	std::vector<unsigned char> filled((std::size_t)sizes[0] * sizes[1] * sizes[2], 0);
	auto const place = [&sizes](int const (&at)[3]) {
		return(((std::size_t)at[2] * sizes[1] + at[1]) * sizes[0] + at[0]);
	};
	for (GpuVoxelInstance const & voxel : voxels) {
		int const at[3] = { voxel.I, voxel.J, voxel.K };
		filled[place(at)] = 1;
	}

	out.Faces.clear();
	for (int direction = 0; direction < GPU_VOXEL_DIRECTIONS; direction++) {
		out.First[direction] = (int)out.Faces.size();
		int const axis = direction / 2;
		for (GpuVoxelInstance const & voxel : voxels) {
			int beside[3] = { voxel.I, voxel.J, voxel.K };
			beside[axis] += (direction & 1) ? 1 : -1;
			if (beside[axis] >= 0 && beside[axis] < sizes[axis] && filled[place(beside)]) {
				continue;
			}
			out.Faces.push_back(GpuVoxelFace{ voxel.I, voxel.J, voxel.K, (unsigned char)direction, voxel.Colour, voxel.Normal });
		}
	}
	out.First[GPU_VOXEL_DIRECTIONS] = (int)out.Faces.size();
}


int Gpu_Voxel_Pass_Scale(int setting, double screen_zoom)
{
	if (setting > 0) {
		return(std::min<int>(setting, GPU_VOXEL_SCALE_MAX));
	}
	return((int)std::clamp(std::floor(screen_zoom + 0.5), 1.0, (double)GPU_VOXEL_SCALE_MAX));
}


/// <summary>
/// Restates the walk's projection and depth for positions on the layer's own axes.
/// </summary>
GpuVoxelModelView Gpu_Voxel_Model_View(VoxelFuncArgumentStruct const & arg, bool reversed, GpuVoxelLayerDepth const & depth)
{
	GpuVoxelModelView view;
	for (int row = 0; row < 4; row++) {
		view.Projection[row] = arg.TransformMatrix[row];
	}
	view.Depth = depth;
	view.Depth.PerVoxel = 0.0f;

	// The column tables keep the layer's own order, so a walk that steps back through them runs against that axis.
	bool const against[3] = { arg.StrideX < 0, arg.StrideY < 0, reversed };
	int const sizes[3] = { arg.XSize, arg.YSize, arg.ZSize };
	for (int axis = 0; axis < 3; axis++) {
		// The walk runs toward the viewer, so the face at its far end along each axis is the one that shows.
		view.Visible[axis] = 2 * axis + (against[axis] ? 0 : 1);
		if (!against[axis]) {
			continue;
		}
		int const last = sizes[axis] - 1;
		Vector3i16 & origin = view.Projection[0];
		Vector3i16 & step = view.Projection[axis + 1];
		origin.I = (unsigned short)(origin.I + last * step.I);
		origin.J = (unsigned short)(origin.J + last * step.J);
		origin.K = (unsigned short)(origin.K + last * step.K);
		step.I = (unsigned short)(0 - step.I);
		step.J = (unsigned short)(0 - step.J);
		step.K = (unsigned short)(0 - step.K);
		view.Depth.Origin += (float)last * view.Depth.Step[axis];
		view.Depth.Step[axis] = -view.Depth.Step[axis];
	}
	return(view);
}
