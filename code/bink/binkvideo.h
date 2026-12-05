/*
 * Bink video decoder
 * Copyright (c) 2009 Konstantin Shishkov
 * Copyright (C) 2011 Peter Ross <pross@xvid.org>
 *
 * This file is part of FFmpeg.
 *
 * SPDX-License-Identifier: LGPL-2.1-or-later
 * Modified by OpenTS contributors, 2026: FFmpeg n7.1's Bink video decoder (libavcodec/bink.c and
 * binkdsp.c) as a C++ class with its own frame buffers, bit reader and Huffman tables. A residue
 * that starts at mask 128 is decoded as Red Alert 2's BINKW32.DLL decodes it.
 *
 * FFmpeg is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * FFmpeg is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with FFmpeg; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA
 */

// Decodes the pictures of a Bink 1 movie into Y, U and V planes (and A, for a movie with alpha), the
// chroma planes at half the width and height.

#pragma once

#include "bink/binkbits.h"

#include <cstdint>
#include <vector>

class BinkFileClass;


enum BinkPlaneType {
	BINK_PLANE_Y,
	BINK_PLANE_U,
	BINK_PLANE_V,
	BINK_PLANE_A,
	BINK_PLANE_COUNT
};


class BinkVideoDecoderClass
{
	public:
		// The file must outlive the decoder.
		bool Open(BinkFileClass const & file);

		// Decodes the next frame, the first after Open or Rewind. Returns false at the end of the movie or
		// when the frame's data is damaged; the planes then keep the last frame decoded in full.
		bool Decode_Next_Frame(void);

		// Starts again at the first frame.
		void Rewind(void);

		// The frame the planes show, from 0; -1 before the first.
		int Frame_Shown(void) const { return(Shown); }
		bool Has_Alpha(void) const { return(HasAlpha); }

		std::uint8_t const * Plane(BinkPlaneType plane) const { return(Buffers[Current][plane].data()); }
		int Stride(BinkPlaneType plane) const { return(Strides[plane]); }

	private:
		struct Tree {
			int VlcNum;
			std::uint8_t Syms[16];
		};

		struct Bundle {
			int Length;
			Tree Huffman;
			std::uint8_t * Data;
			std::uint8_t * DataEnd;
			std::uint8_t * CurDec;
			std::uint8_t * CurPtr;
		};

		void Init_Lengths(int width, int bw);
		int Read_Tree(BinkBitReaderClass & gb, Tree & tree);
		int Read_Bundle(BinkBitReaderClass & gb, int bundle_num);
		int Read_Runs(BinkBitReaderClass & gb, Bundle & b);
		int Read_Motion_Values(BinkBitReaderClass & gb, Bundle & b);
		int Read_Block_Types(BinkBitReaderClass & gb, Bundle & b);
		int Read_Patterns(BinkBitReaderClass & gb, Bundle & b);
		int Read_Colors(BinkBitReaderClass & gb, Bundle & b);
		int Read_Dcs(BinkBitReaderClass & gb, Bundle & b, int start_bits, int has_sign);
		int Get_Value(int bundle);
		void Binkb_Init_Bundles(void);
		int Binkb_Read_Bundle(BinkBitReaderClass & gb, int bundle_num);
		int Binkb_Get_Value(int bundle_num);
		int Read_Dct_Coeffs(BinkBitReaderClass & gb, std::int32_t block[64], std::uint8_t const * scan, int * coef_count_, int coef_idx[64], int q);
		int Bink_Put_Pixels(std::uint8_t * dst, std::uint8_t * prev, int stride, std::uint8_t * ref_start, std::uint8_t * ref_end);
		int Bink_Decode_Plane(BinkBitReaderClass & gb, int plane_idx, int is_chroma);
		int Binkb_Decode_Plane(BinkBitReaderClass & gb, int plane_idx, int is_key, int is_chroma);
		bool Decode_Packet(std::uint8_t const * data, std::size_t size);

		BinkFileClass const * File = nullptr;
		int Version = 0;
		bool HasAlpha = false;
		bool SwapPlanes = false;
		int Width = 0;
		int Height = 0;
		int NextFrame = 0;
		int Shown = -1;
		unsigned FrameNum = 0;
		bool HasLast = false;

		// Two sets of planes: the one shown and the one the next frame is decoded into. Version 'b'
		// movies decode in place, into the set shown.
		std::vector<std::uint8_t> Buffers[2][BINK_PLANE_COUNT];
		int Strides[BINK_PLANE_COUNT] = {};
		int Current = 0;
		int Target = 0;

		std::vector<std::uint8_t> BundleMemory;
		Bundle Bundles[10] = {};
		Tree ColHigh[16] = {};
		int ColLastVal = 0;
		std::vector<std::uint8_t> Packet;
};
