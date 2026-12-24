/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "gpuatlas.h"

#include "dbgprint.h"
#include "gpumap.h"
#include "keptcopy.h"
#include "objtype.h"
#include "perfstat.h"
#include "shapememory.h"
#include "slowdraw.h"
#include "unittype.h"

#include <algorithm>
#include <cstring>
#include <iterator>


static bool _KeptFrames = true;


void GpuAtlasClass::Set_Kept_Frames(bool enabled)
{
	_KeptFrames = enabled;
}


unsigned char const * Decode_RLE_Rows(unsigned char * out, void const * rows, int leftmargin, int width, int height)
{
	unsigned char const * row = (unsigned char const *)rows;
	int const end = leftmargin + width;
	for (int r = 0; r < height; r++) {
		unsigned char const * data = row + sizeof(unsigned short);
		int position = 0;
		while (position < end) {
			int count;
			if (*data == 0) {
				count = data[1];
				int const first = std::max(position, leftmargin);
				int const last = std::min(position + count, end);
				if (last > first) {
					std::memset(out + (first - leftmargin), 0, (std::size_t)(last - first));
				}
				data += 2;
			} else {
				// A literal span runs until the next transparent run or the end of the drawn width.
				count = 1;
				while (position + count < end && data[count] != 0) {
					count++;
				}
				int const first = std::max(position, leftmargin);
				int const last = position + count;
				if (last > first) {
					std::memcpy(out + (first - leftmargin), data + (first - position), (std::size_t)(last - first));
				}
				data += count;
			}
			position += count;
		}
		out += width;
		row += *(unsigned short const *)row;
	}
	return(row);
}


// Writes GpuAtlas::Skips for height rows of width pixels.
static void Decode_Skips(unsigned char * out, void const * rows, int width, int height)
{
	unsigned char const * row = (unsigned char const *)rows;
	for (int r = 0; r < height; r++) {
		unsigned char const * data = row + sizeof(unsigned short);
		std::memset(out, 0, (std::size_t)width);
		for (int position = 0; position < width;) {
			if (*data++ != 0) {
				position++;
				continue;
			}
			int const count = *data++;
			for (int i = 1; i < count && position + i < width; i++) {
				out[position + i] = (unsigned char)(count - i);
			}
			position += count;
		}
		out += width;
		row += *(unsigned short const *)row;
	}
}


static bool Upload_Check_Is_On(void)
{
	return(Kept_Copy_Needs_Compare(Kept_Table_Generation()));
}


static void Note_Registered_Difference(void)
{
	if (Kept_Copy_Unannounced()) {
		DebugString("UPLOAD_CHECK DIFFERENCE kept shape frame changed in registered shape memory\n");
	}
}


void GpuAtlasClass::Begin_Pass(bool inuse)
{
	Pass++;
	if (Stale && !inuse) {
		Atlas.Bytes.clear();
		Atlas.Skips.clear();
		KeptRows.clear();
		Images.clear();
		Atlas.Epoch++;
		Stale = false;
	}
	if (ObjectTypeClass::VoxelIndexGeneration != VoxelGeneration) {
		for (auto it = Images.begin(); it != Images.end();) {
			it = it->second.Kept == NO_KEPT ? Images.erase(it) : std::next(it);
		}
		VoxelGeneration = ObjectTypeClass::VoxelIndexGeneration;
	}
}


void GpuAtlasClass::Set_Limit(std::size_t bytes)
{
	Limit = bytes;
	Stale = true;
}


// Whether the rows at source are the ones kept for the image. Each row's length is compared before
// its bytes are read, so a source that is another shape is never read past its own rows.
bool GpuAtlasClass::Rows_Match(BlitRecordSource const & source, Image const & image) const
{
	unsigned char const * live = (unsigned char const *)source.Base;
	unsigned char const * kept = &KeptRows[image.Kept];
	for (int r = 0; r < source.Height; r++) {
		unsigned short const length = *(unsigned short const *)live;
		if (length != *(unsigned short const *)kept || std::memcmp(live, kept, length) != 0) {
			return(false);
		}
		live += length;
		kept += length;
	}
	return(true);
}


void GpuAtlasClass::Look_Up_Registration(Image & image, void const * base)
{
	unsigned const generation = Shape_Memory_Generation();
	if (image.Verified != generation) {
		image.Serial = Shape_Memory_Serial(base);
		image.Verified = generation;
	}
}


// Whether the picture at base still lies in the registered shape memory it was taken from.
bool GpuAtlasClass::Still_Registered(Image & image, void const * base)
{
	if (!_KeptFrames || image.Serial == 0) {
		return(false);
	}
	if (image.Verified != Shape_Memory_Generation()) {
		unsigned const serial = image.Serial;
		Look_Up_Registration(image, base);
		if (image.Serial != serial) {
			// The memory was retired, so the image must equal its source again before it counts as registered.
			image.Serial = 0;
			image.Verified = 0;
			return(false);
		}
	}
	return(true);
}


// Makes room for a picture and returns its offset. A full atlas is emptied at the next pass; until then it takes no
// picture and this returns -1.
std::int64_t GpuAtlasClass::Reserve(int width, int height)
{
	std::size_t const size = (std::size_t)width * height;
	if (Stale || Atlas.Bytes.size() + size > Limit) {
		if (!Stale) {
			Slow_Draw_Note(SLOW_DRAW_ATLAS_FULL);
		}
		Stale = true;
		return(-1);
	}
	std::int64_t const offset = (std::int64_t)Atlas.Bytes.size();
	Atlas.Bytes.resize(Atlas.Bytes.size() + size);
	if (KeepSkips) {
		Atlas.Skips.resize(Atlas.Bytes.size(), 0);
	}
	return(offset);
}


std::int64_t GpuAtlasClass::Add_Plain(unsigned char const * pixels, int pitch, int width, int height)
{
	std::int64_t const offset = Reserve(width, height);
	if (offset >= 0) {
		for (int r = 0; r < height; r++) {
			std::memcpy(&Atlas.Bytes[(std::size_t)offset + (std::size_t)r * width], pixels + (std::size_t)r * pitch, (std::size_t)width);
		}
	}
	return(offset);
}


std::int64_t GpuAtlasClass::Frame(BlitRecordSource const & source)
{
	if (source.Width <= 0 || source.Height <= 0) {
		return(-1);
	}
	bool const voxel = VoxelStaticBuffer.Contains(source.Base);
	if (voxel && ObjectTypeClass::VoxelIndexGeneration != VoxelGeneration) {
		return(-1);
	}
	auto found = Images.find(source.Base);
	if (found != Images.end()) {
		Image & image = found->second;
		if (image.Kept != PLAIN_KEPT && (image.Kept == NO_KEPT || image.Checked == Pass)) {
			return(image.Offset);
		}
		if (image.Kept != PLAIN_KEPT && image.Width == source.Width && image.Height == source.Height) {
			bool const registered = Still_Registered(image, source.Base);
			if (registered && !Upload_Check_Is_On()) {
				return(image.Offset);
			}
			Perf_Count(PERF_COUNT_GPU_FRAME_COMPARES);
			if (Rows_Match(source, image)) {
				image.Checked = Pass;
				Look_Up_Registration(image, source.Base);
				return(image.Offset);
			}
			if (registered) {
				Note_Registered_Difference();
			}
		}
		Images.erase(found);
	}
	std::int64_t const offset = Reserve(source.Width, source.Height);
	if (offset < 0) {
		return(-1);
	}
	unsigned char const * const first = (unsigned char const *)source.Base;
	unsigned char const * const last = Decode_RLE_Rows(&Atlas.Bytes[(std::size_t)offset], first, 0, source.Width, source.Height);
	if (KeepSkips) {
		Decode_Skips(&Atlas.Skips[(std::size_t)offset], first, source.Width, source.Height);
	}
	Image image = { (std::uint32_t)offset, source.Width, source.Height, NO_KEPT, Pass, 0, 0, 0 };
	if (!voxel) {
		image.Kept = (std::uint32_t)KeptRows.size();
		KeptRows.insert(KeptRows.end(), first, last);
		Look_Up_Registration(image, source.Base);
	}
	Images.emplace(source.Base, image);
	return(offset);
}


// Whether the picture of width by height bytes at pixels, pitch bytes a row, equals the atlas bytes at offset.
bool GpuAtlasClass::Plain_Matches(unsigned char const * pixels, int pitch, int width, int height, std::uint32_t offset) const
{
	for (int r = 0; r < height; r++) {
		if (std::memcmp(pixels + (std::size_t)r * pitch, &Atlas.Bytes[offset + (std::size_t)r * width], (std::size_t)width) != 0) {
			return(false);
		}
	}
	return(true);
}


std::int64_t GpuAtlasClass::Table_Picture(unsigned char const * pixels, int pitch, int width, int height)
{
	if (width <= 0 || height <= 0) {
		return(-1);
	}
	auto found = Images.find(pixels);
	if (found != Images.end()) {
		Image & image = found->second;
		if (image.Kept == PLAIN_KEPT && image.Serial == 0 && image.Width == width && image.Height == height) {
			if (image.Checked == Pass || !Kept_Copy_Needs_Compare(image.Generation)) {
				return(image.Offset);
			}
			if (Plain_Matches(pixels, pitch, width, height, image.Offset)) {
				image.Checked = Pass;
				image.Generation = Kept_Table_Generation();
				return(image.Offset);
			}
			GpuMap_Note_Kept_Difference(image.Generation, "picture");
		}
		Images.erase(found);
	}
	std::int64_t const offset = Add_Plain(pixels, pitch, width, height);
	if (offset >= 0) {
		Images.emplace(pixels, Image{ (std::uint32_t)offset, width, height, PLAIN_KEPT, Pass, Kept_Table_Generation(), 0, 0 });
	}
	return(offset);
}


std::int64_t GpuAtlasClass::Picture(BlitRecordSource const & source)
{
	if (!_KeptFrames || source.Base == NULL || source.Width <= 0 || source.Height <= 0) {
		return(-1);
	}
	unsigned char const * const pixels = (unsigned char const *)source.Base;
	auto found = Images.find(source.Base);
	if (found != Images.end()) {
		Image & image = found->second;
		if (image.Kept == PLAIN_KEPT && image.Width == source.Width && image.Height == source.Height && Still_Registered(image, source.Base)) {
			if (!Upload_Check_Is_On() || image.Checked == Pass || Plain_Matches(pixels, source.Pitch, source.Width, source.Height, image.Offset)) {
				image.Checked = Pass;
				return(image.Offset);
			}
			Note_Registered_Difference();
		}
	}
	unsigned const serial = Shape_Memory_Serial(source.Base);
	if (serial == 0 || serial != Shape_Memory_Serial(pixels + (std::size_t)(source.Height - 1) * source.Pitch + source.Width - 1)) {
		return(-1);
	}
	std::int64_t const offset = Add_Plain(pixels, source.Pitch, source.Width, source.Height);
	if (offset >= 0) {
		Images.insert_or_assign(source.Base, Image{ (std::uint32_t)offset, source.Width, source.Height, PLAIN_KEPT, Pass, 0, serial, Shape_Memory_Generation() });
	}
	return(offset);
}
