/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "blit.h"

#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>


// Pictures decoded once for the GPU, one colour index a byte. An offset stays valid until the atlas is emptied,
// which happens only between passes; Epoch counts the emptyings.
struct GpuAtlas
{
	std::vector<unsigned char> Bytes;

	// With the class below made to keep them, a byte for each of Bytes: inside a see-through run of a compressed row,
	// but not at its first pixel, the pixels left of the run from there on; 0 anywhere else.
	std::vector<unsigned char> Skips;

	unsigned Epoch = 0;
};


// Decodes height rows of an RLE shape frame from rows on, width pixels from pixel leftmargin of each, into out, and
// returns the row after them.
unsigned char const * Decode_RLE_Rows(unsigned char * out, void const * rows, int leftmargin, int width, int height);


// Fills a GpuAtlas with the source pictures of the blits being recorded (Blit_Record_Source), each looked up by address.
class GpuAtlasClass
{
	public:
		GpuAtlasClass(std::size_t limit, bool keepskips) : Limit(limit), KeepSkips(keepskips) {}

		// Call it before each pass. A full atlas is emptied, unless inuse says draws still use the offsets given out.
		void Begin_Pass(bool inuse = false);

		// The offset of the whole source image of an RLE blit, decoded on first use, or -1 when the atlas cannot take
		// it. A frame in registered shape memory (shapememory.h) is taken as unchanged; any other is compared, once a
		// pass, with the rows kept from when it was decoded.
		std::int64_t Frame(BlitRecordSource const & source);

		// The offset of an uncompressed source picture, copied in on first use, or -1 when it is not in registered
		// shape memory or the atlas cannot take it.
		std::int64_t Picture(BlitRecordSource const & source);

		// The offset of the uncompressed picture at pixels, pitch bytes a row, copied in on first use and whenever its
		// bytes have changed, or -1. Its owner must call Kept_Tables_Changed() when it writes or frees the picture,
		// because the picture is compared again only after that.
		std::int64_t Table_Picture(unsigned char const * pixels, int pitch, int width, int height);

		// The most bytes the atlas takes; the next pass empties it.
		void Set_Limit(std::size_t bytes);

		// True once a picture did not fit, until the next pass; the atlas takes no new picture meanwhile.
		bool Is_Full(void) const { return(Stale); }

		GpuAtlas const & Contents(void) const { return(Atlas); }

		// With enabled (GpuKeptFrames), a picture in registered shape memory is not compared with its source.
		static void Set_Kept_Frames(bool enabled);

	private:
		// A shape frame also keeps its compressed rows in KeptRows, since the shape's memory can be freed and reused for
		// another shape; Kept is NO_KEPT for a voxel image and PLAIN_KEPT for an uncompressed picture.
		struct Image
		{
			std::uint32_t Offset;
			int Width;
			int Height;
			std::uint32_t Kept;
			unsigned Checked;
			// The table generation at which a table picture equalled its atlas bytes.
			unsigned Generation;
			// The serial of the registered shape memory the picture lies in, or 0, and the shape memory generation at
			// which that was last looked up.
			unsigned Serial;
			unsigned Verified;
		};
		static constexpr std::uint32_t NO_KEPT = 0xFFFFFFFFu;
		static constexpr std::uint32_t PLAIN_KEPT = 0xFFFFFFFEu;

		static void Look_Up_Registration(Image & image, void const * base);
		static bool Still_Registered(Image & image, void const * base);
		bool Rows_Match(BlitRecordSource const & source, Image const & image) const;
		bool Plain_Matches(unsigned char const * pixels, int pitch, int width, int height, std::uint32_t offset) const;
		std::int64_t Reserve(int width, int height);
		std::int64_t Add_Plain(unsigned char const * pixels, int pitch, int width, int height);

		GpuAtlas Atlas;
		std::unordered_map<void const *, Image> Images;
		std::vector<unsigned char> KeptRows;
		unsigned VoxelGeneration = 0;
		// Counts the passes; a shape frame is compared with its kept rows once a pass.
		unsigned Pass = 1;
		bool Stale = false;
		std::size_t Limit;
		bool KeepSkips;
};
