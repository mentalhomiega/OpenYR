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

#include "bink/binkvideo.h"

#include "bink/binkdata.h"
#include "bink/binkfile.h"

#include <algorithm>
#include <cstring>

namespace
{

constexpr unsigned BINK_FLAG_ALPHA = 0x00100000;
constexpr int BINK_ERROR = -1;

// IDs for the data types of the old ('b') version of the codec.
enum OldSources {
	BINKB_SRC_BLOCK_TYPES = 0,
	BINKB_SRC_COLORS,
	BINKB_SRC_PATTERN,
	BINKB_SRC_X_OFF,
	BINKB_SRC_Y_OFF,
	BINKB_SRC_INTRA_DC,
	BINKB_SRC_INTER_DC,
	BINKB_SRC_INTRA_Q,
	BINKB_SRC_INTER_Q,
	BINKB_SRC_INTER_COEFS,

	BINKB_NB_SRC
};

const std::uint8_t binkb_bundle_sizes[BINKB_NB_SRC] = {
	4, 8, 8, 5, 5, 11, 11, 4, 4, 7
};

const std::uint8_t binkb_bundle_signed[BINKB_NB_SRC] = {
	0, 0, 0, 1, 1, 0, 1, 0, 0, 0
};

enum Sources {
	BINK_SRC_BLOCK_TYPES = 0,
	BINK_SRC_SUB_BLOCK_TYPES,
	BINK_SRC_COLORS,
	BINK_SRC_PATTERN,
	BINK_SRC_X_OFF,
	BINK_SRC_Y_OFF,
	BINK_SRC_INTRA_DC,
	BINK_SRC_INTER_DC,
	BINK_SRC_RUN,

	BINK_NB_SRC
};

enum BlockTypes {
	SKIP_BLOCK = 0,
	SCALED_BLOCK,
	MOTION_BLOCK,
	RUN_BLOCK,
	RESIDUE_BLOCK,
	INTRA_BLOCK,
	FILL_BLOCK,
	INTER_BLOCK,
	PATTERN_BLOCK,
	RAW_BLOCK,
};

const std::uint8_t bink_rlelens[4] = { 4, 8, 12, 32 };

constexpr int DC_START_BITS = 11;


struct StaticTables
{
	BinkVlcClass Trees[16];
	std::int32_t BinkbIntraQuant[16][64];
	std::int32_t BinkbInterQuant[16][64];

	StaticTables(void)
	{
		for (int i = 0; i < 16; i++) {
			Trees[i].Build(bink_tree_bits[i], bink_tree_lens[i], 16);
		}

		static const int s[64] = {
			1073741824,1489322693,1402911301,1262586814,1073741824, 843633538, 581104888, 296244703,
			1489322693,2065749918,1945893874,1751258219,1489322693,1170153332, 806015634, 410903207,
			1402911301,1945893874,1832991949,1649649171,1402911301,1102260336, 759250125, 387062357,
			1262586814,1751258219,1649649171,1484645031,1262586814, 992008094, 683307060, 348346918,
			1073741824,1489322693,1402911301,1262586814,1073741824, 843633538, 581104888, 296244703,
			 843633538,1170153332,1102260336, 992008094, 843633538, 662838617, 456571181, 232757969,
			 581104888, 806015634, 759250125, 683307060, 581104888, 456571181, 314491699, 160326478,
			 296244703, 410903207, 387062357, 348346918, 296244703, 232757969, 160326478,  81733730,
		};
		std::uint8_t inv_bink_scan[64];
		constexpr std::int64_t C = std::int64_t(1) << 30;
		for (int i = 0; i < 64; i++) {
			inv_bink_scan[bink_scan[i]] = (std::uint8_t)i;
		}
		for (int j = 0; j < 16; j++) {
			for (int i = 0; i < 64; i++) {
				int k = inv_bink_scan[i];
				BinkbIntraQuant[j][k] = (std::int32_t)(binkb_intra_seed[i] * (std::int64_t)s[i] * binkb_num[j] / (binkb_den[j] * (C >> 12)));
				BinkbInterQuant[j][k] = (std::int32_t)(binkb_inter_seed[i] * (std::int64_t)s[i] * binkb_num[j] / (binkb_den[j] * (C >> 12)));
			}
		}
	}
};


StaticTables const & Tables(void)
{
	static StaticTables const tables;
	return(tables);
}


int Log2(unsigned value)
{
	int result = 0;
	while (value > 1) {
		value >>= 1;
		result++;
	}
	return(result);
}


int Get_Huff(BinkBitReaderClass & gb, int vlc_num, std::uint8_t const * syms)
{
	return(syms[Tables().Trees[vlc_num].Read(gb)]);
}


//---- The Bink DSP routines (libavcodec/binkdsp.c) ----

constexpr int A1 = 2896; // (1/sqrt(2))<<12
constexpr int A2 = 2217;
constexpr int A3 = 3784;
constexpr int A4 = -5352;

inline int Mul(int x, int y) { return((int)((unsigned)x * (unsigned)y) >> 11); }

inline int Munge_None(int x) { return(x); }
inline int Munge_Row(int x) { return((x + 0x7F) >> 8); }

template<typename Dest, int (*Munge)(int)>
inline void Idct_Transform(Dest * dest, int ds, int const * src, int ss)
{
	const int a0 = src[0] + src[4 * ss];
	const int a1 = src[0] - src[4 * ss];
	const int a2 = src[2 * ss] + src[6 * ss];
	const int a3 = Mul(A1, src[2 * ss] - src[6 * ss]);
	const int a4 = src[5 * ss] + src[3 * ss];
	const int a5 = src[5 * ss] - src[3 * ss];
	const int a6 = src[1 * ss] + src[7 * ss];
	const int a7 = src[1 * ss] - src[7 * ss];
	const int b0 = a4 + a6;
	const int b1 = Mul(A3, a5 + a7);
	const int b2 = Mul(A4, a5) - b0 + b1;
	const int b3 = Mul(A1, a6 - a4) - b2;
	const int b4 = Mul(A2, a7) + b3 - b1;
	dest[0 * ds] = (Dest)Munge(a0 + a2 + b0);
	dest[1 * ds] = (Dest)Munge(a1 + a3 - a2 + b2);
	dest[2 * ds] = (Dest)Munge(a1 - a3 + a2 + b3);
	dest[3 * ds] = (Dest)Munge(a0 - a2 - b4);
	dest[4 * ds] = (Dest)Munge(a0 - a2 + b4);
	dest[5 * ds] = (Dest)Munge(a1 - a3 + a2 - b3);
	dest[6 * ds] = (Dest)Munge(a1 + a3 - a2 - b2);
	dest[7 * ds] = (Dest)Munge(a0 + a2 - b0);
}


inline void Bink_Idct_Col(int * dest, std::int32_t const * src)
{
	if ((src[8] | src[16] | src[24] | src[32] | src[40] | src[48] | src[56]) == 0) {
		dest[0] = dest[8] = dest[16] = dest[24] = dest[32] = dest[40] = dest[48] = dest[56] = src[0];
	} else {
		Idct_Transform<int, Munge_None>(dest, 8, src, 8);
	}
}


void Bink_Idct(std::int32_t * block)
{
	int temp[64];
	for (int i = 0; i < 8; i++) {
		Bink_Idct_Col(&temp[i], &block[i]);
	}
	for (int i = 0; i < 8; i++) {
		Idct_Transform<std::int32_t, Munge_Row>(&block[8 * i], 1, &temp[8 * i], 1);
	}
}


void Bink_Idct_Add(std::uint8_t * dest, int linesize, std::int32_t * block)
{
	Bink_Idct(block);
	for (int i = 0; i < 8; i++, dest += linesize, block += 8) {
		for (int j = 0; j < 8; j++) {
			dest[j] = (std::uint8_t)(dest[j] + block[j]);
		}
	}
}


void Bink_Idct_Put(std::uint8_t * dest, int linesize, std::int32_t const * block)
{
	int temp[64];
	for (int i = 0; i < 8; i++) {
		Bink_Idct_Col(&temp[i], &block[i]);
	}
	for (int i = 0; i < 8; i++) {
		Idct_Transform<std::uint8_t, Munge_Row>(&dest[i * linesize], 1, &temp[8 * i], 1);
	}
}


void Scale_Block(std::uint8_t const src[64], std::uint8_t * dst, int linesize)
{
	for (int j = 0; j < 8; j++) {
		std::uint8_t * row1 = dst + 2 * j * linesize;
		std::uint8_t * row2 = row1 + linesize;
		for (int i = 0; i < 8; i++) {
			row1[2 * i] = row1[2 * i + 1] = row2[2 * i] = row2[2 * i + 1] = src[i];
		}
		src += 8;
	}
}


void Add_Pixels8(std::uint8_t * pixels, std::int16_t const * block, int line_size)
{
	for (int i = 0; i < 8; i++) {
		for (int j = 0; j < 8; j++) {
			pixels[j] = (std::uint8_t)(pixels[j] + block[j]);
		}
		pixels += line_size;
		block += 8;
	}
}


//---- The block helpers FFmpeg takes from hpeldsp and blockdsp ----

void Put_Pixels8(std::uint8_t * dst, std::uint8_t const * src, int stride)
{
	for (int i = 0; i < 8; i++) {
		std::memmove(dst + i * stride, src + i * stride, 8);
	}
}


void Fill_Block(std::uint8_t * dst, int value, int stride, int size)
{
	for (int i = 0; i < size; i++) {
		std::memset(dst + i * stride, value, size);
	}
}


void Put_Pixels8x8_Overlapped(std::uint8_t * dst, std::uint8_t const * src, int stride)
{
	std::uint8_t tmp[64];
	for (int i = 0; i < 8; i++) {
		std::memcpy(tmp + i * 8, src + i * stride, 8);
	}
	for (int i = 0; i < 8; i++) {
		std::memcpy(dst + i * stride, tmp + i * 8, 8);
	}
}


// Merges two consecutive lists of equal size depending on bits read.
void Merge(BinkBitReaderClass & gb, std::uint8_t * dst, std::uint8_t * src, int size)
{
	std::uint8_t * src2 = src + size;
	int size2 = size;

	do {
		if (!gb.Bit()) {
			*dst++ = *src++;
			size--;
		} else {
			*dst++ = *src2++;
			size2--;
		}
	} while (size && size2);

	while (size--) {
		*dst++ = *src++;
	}
	while (size2--) {
		*dst++ = *src2++;
	}
}


void Unquantize_Dct_Coeffs(std::int32_t block[64], std::int32_t const quant[64], int coef_count, int coef_idx[64], std::uint8_t const * scan)
{
	block[0] = (int)(block[0] * (std::uint32_t)quant[0]) >> 11;
	for (int i = 0; i < coef_count; i++) {
		int idx = coef_idx[i];
		block[scan[idx]] = (int)(block[scan[idx]] * (std::uint32_t)quant[idx]) >> 11;
	}
}


// Reads an 8x8 block with the residue after motion compensation.
int Read_Residue(BinkBitReaderClass & gb, std::int16_t block[64], int masks_count)
{
	int coef_list[128];
	int mode_list[128];
	int i, sign, mask, ccoef, mode;
	int list_start = 64, list_end = 64, list_pos;
	int nz_coeff[64];
	int nz_coeff_count = 0;

	coef_list[list_end] = 4;  mode_list[list_end++] = 0;
	coef_list[list_end] = 24; mode_list[list_end++] = 0;
	coef_list[list_end] = 44; mode_list[list_end++] = 0;
	coef_list[list_end] = 0;  mode_list[list_end++] = 2;

	// BINKW32.DLL holds the mask in a signed byte, so a first mask of 128 is -128 and every later one keeps
	// the minus sign. FFmpeg's positive masks give other pixels when a residue runs out after such a start.
	int const first_bits = (int)gb.Bits(3);
	int passes = first_bits + 1;
	for (mask = (std::int8_t)(1 << first_bits); passes > 0; passes--, mask >>= 1) {
		for (i = 0; i < nz_coeff_count; i++) {
			if (!gb.Bit()) {
				continue;
			}
			if (block[nz_coeff[i]] < 0) {
				block[nz_coeff[i]] = (std::int16_t)(block[nz_coeff[i]] - mask);
			} else {
				block[nz_coeff[i]] = (std::int16_t)(block[nz_coeff[i]] + mask);
			}
			masks_count--;
			if (masks_count < 0) {
				return(0);
			}
		}
		list_pos = list_start;
		while (list_pos < list_end) {
			if (!(coef_list[list_pos] | mode_list[list_pos]) || !gb.Bit()) {
				list_pos++;
				continue;
			}
			ccoef = coef_list[list_pos];
			mode = mode_list[list_pos];
			switch (mode) {
				case 0:
				case 2:
					if (mode == 0) {
						coef_list[list_pos] = ccoef + 4;
						mode_list[list_pos] = 1;
					} else {
						coef_list[list_pos] = 0;
						mode_list[list_pos++] = 0;
					}
					for (i = 0; i < 4; i++, ccoef++) {
						if (gb.Bit()) {
							coef_list[--list_start] = ccoef;
							mode_list[list_start] = 3;
						} else {
							nz_coeff[nz_coeff_count++] = bink_scan[ccoef];
							sign = -(int)gb.Bit();
							block[bink_scan[ccoef]] = (std::int16_t)((mask ^ sign) - sign);
							masks_count--;
							if (masks_count < 0) {
								return(0);
							}
						}
					}
					break;
				case 1:
					mode_list[list_pos] = 2;
					for (i = 0; i < 3; i++) {
						ccoef += 4;
						coef_list[list_end] = ccoef;
						mode_list[list_end++] = 2;
					}
					break;
				case 3:
					nz_coeff[nz_coeff_count++] = bink_scan[ccoef];
					sign = -(int)gb.Bit();
					block[bink_scan[ccoef]] = (std::int16_t)((mask ^ sign) - sign);
					coef_list[list_pos] = 0;
					mode_list[list_pos++] = 0;
					masks_count--;
					if (masks_count < 0) {
						return(0);
					}
					break;
			}
		}
	}

	return(0);
}

}


bool BinkVideoDecoderClass::Open(BinkFileClass const & file)
{
	File = &file;
	Version = file.Version();
	HasAlpha = (file.Video_Flags() & BINK_FLAG_ALPHA) != 0;
	SwapPlanes = Version >= 'h';
	Width = file.Width();
	Height = file.Height();

	// Each plane covers its whole 8x8 block grid, plus one block to the right and below for a 16x16
	// block that starts in the last column or row.
	for (int plane = 0; plane < BINK_PLANE_COUNT; plane++) {
		bool const chroma = plane == BINK_PLANE_U || plane == BINK_PLANE_V;
		int const bw = chroma ? (Width + 15) >> 4 : (Width + 7) >> 3;
		int const bh = chroma ? (Height + 15) >> 4 : (Height + 7) >> 3;
		Strides[plane] = (bw + 1) * 8;
		std::size_t const bytes = (plane == BINK_PLANE_A && !HasAlpha) ? 0 : (std::size_t)Strides[plane] * (bh + 1) * 8;
		for (int set = 0; set < 2; set++) {
			Buffers[set][plane].assign(bytes, 0);
		}
	}

	int const blocks = ((Width + 7) >> 3) * ((Height + 7) >> 3);
	BundleMemory.assign((std::size_t)blocks * 64 * BINKB_NB_SRC, 0);
	std::uint8_t * tmp = BundleMemory.data();
	for (int i = 0; i < BINKB_NB_SRC; i++) {
		Bundles[i].Data = tmp;
		tmp += (std::size_t)blocks * 64;
		Bundles[i].DataEnd = tmp;
	}

	Tables();
	Rewind();
	return(true);
}


void BinkVideoDecoderClass::Rewind(void)
{
	NextFrame = 0;
	Shown = -1;
	FrameNum = 0;
	HasLast = false;
}


// Sets the bit length of every bundle's entry count for a plane of the given width.
void BinkVideoDecoderClass::Init_Lengths(int width, int bw)
{
	width = (width + 7) & ~7;

	Bundles[BINK_SRC_BLOCK_TYPES].Length = Log2((width >> 3) + 511) + 1;
	Bundles[BINK_SRC_SUB_BLOCK_TYPES].Length = Log2((width >> 4) + 511) + 1;
	Bundles[BINK_SRC_COLORS].Length = Log2(bw * 64 + 511) + 1;
	Bundles[BINK_SRC_INTRA_DC].Length =
	Bundles[BINK_SRC_INTER_DC].Length =
	Bundles[BINK_SRC_X_OFF].Length =
	Bundles[BINK_SRC_Y_OFF].Length = Log2((width >> 3) + 511) + 1;
	Bundles[BINK_SRC_PATTERN].Length = Log2((bw << 3) + 511) + 1;
	Bundles[BINK_SRC_RUN].Length = Log2(bw * 48 + 511) + 1;
}


int BinkVideoDecoderClass::Read_Tree(BinkBitReaderClass & gb, Tree & tree)
{
	std::uint8_t tmp1[16] = { 0 }, tmp2[16], * in = tmp1, * out = tmp2;
	int i, t, len;

	if (gb.Bits_Left() < 4) {
		return(BINK_ERROR);
	}

	tree.VlcNum = (int)gb.Bits(4);
	if (!tree.VlcNum) {
		for (i = 0; i < 16; i++) {
			tree.Syms[i] = (std::uint8_t)i;
		}
		return(0);
	}
	if (gb.Bit()) {
		len = (int)gb.Bits(3);
		for (i = 0; i <= len; i++) {
			tree.Syms[i] = (std::uint8_t)gb.Bits(4);
			tmp1[tree.Syms[i]] = 1;
		}
		for (i = 0; i < 16 && len < 16 - 1; i++) {
			if (!tmp1[i]) {
				tree.Syms[++len] = (std::uint8_t)i;
			}
		}
	} else {
		len = (int)gb.Bits(2);
		for (i = 0; i < 16; i++) {
			in[i] = (std::uint8_t)i;
		}
		for (i = 0; i <= len; i++) {
			int size = 1 << i;
			for (t = 0; t < 16; t += size << 1) {
				Merge(gb, out + t, in + t, size);
			}
			std::swap(in, out);
		}
		std::memcpy(tree.Syms, in, 16);
	}
	return(0);
}


int BinkVideoDecoderClass::Read_Bundle(BinkBitReaderClass & gb, int bundle_num)
{
	if (bundle_num == BINK_SRC_COLORS) {
		for (int i = 0; i < 16; i++) {
			if (Read_Tree(gb, ColHigh[i]) < 0) {
				return(BINK_ERROR);
			}
		}
		ColLastVal = 0;
	}
	if (bundle_num != BINK_SRC_INTRA_DC && bundle_num != BINK_SRC_INTER_DC) {
		if (Read_Tree(gb, Bundles[bundle_num].Huffman) < 0) {
			return(BINK_ERROR);
		}
	}
	Bundles[bundle_num].CurDec = Bundles[bundle_num].CurPtr = Bundles[bundle_num].Data;
	return(0);
}


// The common check before decoding a bundle's data: returns from the caller while the bundle still holds
// undelivered values or has ended, and otherwise reads the number of values to decode.
#define CHECK_READ_VAL(gb, b, t) \
	if (!(b).CurDec || ((b).CurDec > (b).CurPtr)) \
		return(0); \
	t = (int)(gb).Bits((b).Length); \
	if (!t) { \
		(b).CurDec = nullptr; \
		return(0); \
	}


int BinkVideoDecoderClass::Read_Runs(BinkBitReaderClass & gb, Bundle & b)
{
	int t, v;
	std::uint8_t const * dec_end;

	CHECK_READ_VAL(gb, b, t);
	dec_end = b.CurDec + t;
	if (dec_end > b.DataEnd) {
		return(BINK_ERROR);
	}
	if (gb.Bits_Left() < 1) {
		return(BINK_ERROR);
	}
	if (gb.Bit()) {
		v = (int)gb.Bits(4);
		std::memset(b.CurDec, v, t);
		b.CurDec += t;
	} else {
		while (b.CurDec < dec_end) {
			*b.CurDec++ = (std::uint8_t)Get_Huff(gb, b.Huffman.VlcNum, b.Huffman.Syms);
		}
	}
	return(0);
}


int BinkVideoDecoderClass::Read_Motion_Values(BinkBitReaderClass & gb, Bundle & b)
{
	int t, sign, v;
	std::uint8_t const * dec_end;

	CHECK_READ_VAL(gb, b, t);
	dec_end = b.CurDec + t;
	if (dec_end > b.DataEnd) {
		return(BINK_ERROR);
	}
	if (gb.Bits_Left() < 1) {
		return(BINK_ERROR);
	}
	if (gb.Bit()) {
		v = (int)gb.Bits(4);
		if (v) {
			sign = -(int)gb.Bit();
			v = (v ^ sign) - sign;
		}
		std::memset(b.CurDec, v, t);
		b.CurDec += t;
	} else {
		while (b.CurDec < dec_end) {
			v = Get_Huff(gb, b.Huffman.VlcNum, b.Huffman.Syms);
			if (v) {
				sign = -(int)gb.Bit();
				v = (v ^ sign) - sign;
			}
			*b.CurDec++ = (std::uint8_t)v;
		}
	}
	return(0);
}


int BinkVideoDecoderClass::Read_Block_Types(BinkBitReaderClass & gb, Bundle & b)
{
	int t, v;
	int last = 0;
	std::uint8_t const * dec_end;

	CHECK_READ_VAL(gb, b, t);
	if (Version == 'k') {
		t ^= 0xBBu;
		if (t == 0) {
			b.CurDec = nullptr;
			return(0);
		}
	}
	dec_end = b.CurDec + t;
	if (dec_end > b.DataEnd) {
		return(BINK_ERROR);
	}
	if (gb.Bits_Left() < 1) {
		return(BINK_ERROR);
	}
	if (gb.Bit()) {
		v = (int)gb.Bits(4);
		std::memset(b.CurDec, v, t);
		b.CurDec += t;
	} else {
		while (b.CurDec < dec_end) {
			v = Get_Huff(gb, b.Huffman.VlcNum, b.Huffman.Syms);
			if (v < 12) {
				last = v;
				*b.CurDec++ = (std::uint8_t)v;
			} else {
				int run = bink_rlelens[v - 12];

				if (dec_end - b.CurDec < run) {
					return(BINK_ERROR);
				}
				std::memset(b.CurDec, last, run);
				b.CurDec += run;
			}
		}
	}
	return(0);
}


int BinkVideoDecoderClass::Read_Patterns(BinkBitReaderClass & gb, Bundle & b)
{
	int t, v;
	std::uint8_t const * dec_end;

	CHECK_READ_VAL(gb, b, t);
	dec_end = b.CurDec + t;
	if (dec_end > b.DataEnd) {
		return(BINK_ERROR);
	}
	while (b.CurDec < dec_end) {
		if (gb.Bits_Left() < 2) {
			return(BINK_ERROR);
		}
		v = Get_Huff(gb, b.Huffman.VlcNum, b.Huffman.Syms);
		v |= Get_Huff(gb, b.Huffman.VlcNum, b.Huffman.Syms) << 4;
		*b.CurDec++ = (std::uint8_t)v;
	}

	return(0);
}


int BinkVideoDecoderClass::Read_Colors(BinkBitReaderClass & gb, Bundle & b)
{
	int t, sign, v;
	std::uint8_t const * dec_end;

	CHECK_READ_VAL(gb, b, t);
	dec_end = b.CurDec + t;
	if (dec_end > b.DataEnd) {
		return(BINK_ERROR);
	}
	if (gb.Bits_Left() < 1) {
		return(BINK_ERROR);
	}
	if (gb.Bit()) {
		ColLastVal = Get_Huff(gb, ColHigh[ColLastVal].VlcNum, ColHigh[ColLastVal].Syms);
		v = Get_Huff(gb, b.Huffman.VlcNum, b.Huffman.Syms);
		v = (ColLastVal << 4) | v;
		if (Version < 'i') {
			sign = ((std::int8_t)v) >> 7;
			v = ((v & 0x7F) ^ sign) - sign;
			v += 0x80;
		}
		std::memset(b.CurDec, v, t);
		b.CurDec += t;
	} else {
		while (b.CurDec < dec_end) {
			if (gb.Bits_Left() < 2) {
				return(BINK_ERROR);
			}
			ColLastVal = Get_Huff(gb, ColHigh[ColLastVal].VlcNum, ColHigh[ColLastVal].Syms);
			v = Get_Huff(gb, b.Huffman.VlcNum, b.Huffman.Syms);
			v = (ColLastVal << 4) | v;
			if (Version < 'i') {
				sign = ((std::int8_t)v) >> 7;
				v = ((v & 0x7F) ^ sign) - sign;
				v += 0x80;
			}
			*b.CurDec++ = (std::uint8_t)v;
		}
	}
	return(0);
}


int BinkVideoDecoderClass::Read_Dcs(BinkBitReaderClass & gb, Bundle & b, int start_bits, int has_sign)
{
	int i, j, len, len2, bsize, sign, v, v2;
	std::int16_t * dst = (std::int16_t *)b.CurDec;
	std::int16_t * dst_end = (std::int16_t *)b.DataEnd;

	CHECK_READ_VAL(gb, b, len);
	if (gb.Bits_Left() < start_bits - has_sign) {
		return(BINK_ERROR);
	}
	v = (int)gb.Bits(start_bits - has_sign);
	if (v && has_sign) {
		sign = -(int)gb.Bit();
		v = (v ^ sign) - sign;
	}
	if (dst_end - dst < 1) {
		return(BINK_ERROR);
	}
	*dst++ = (std::int16_t)v;
	len--;
	for (i = 0; i < len; i += 8) {
		len2 = std::min(len - i, 8);
		if (dst_end - dst < len2) {
			return(BINK_ERROR);
		}
		bsize = (int)gb.Bits(4);
		if (bsize) {
			for (j = 0; j < len2; j++) {
				v2 = (int)gb.Bits(bsize);
				if (v2) {
					sign = -(int)gb.Bit();
					v2 = (v2 ^ sign) - sign;
				}
				v += v2;
				*dst++ = (std::int16_t)v;
				if (v < -32768 || v > 32767) {
					return(BINK_ERROR);
				}
			}
		} else {
			for (j = 0; j < len2; j++) {
				*dst++ = (std::int16_t)v;
			}
		}
	}

	b.CurDec = (std::uint8_t *)dst;
	return(0);
}


int BinkVideoDecoderClass::Get_Value(int bundle)
{
	int ret;

	if (bundle < BINK_SRC_X_OFF || bundle == BINK_SRC_RUN) {
		return(*Bundles[bundle].CurPtr++);
	}
	if (bundle == BINK_SRC_X_OFF || bundle == BINK_SRC_Y_OFF) {
		return((std::int8_t)*Bundles[bundle].CurPtr++);
	}
	std::int16_t value;
	std::memcpy(&value, Bundles[bundle].CurPtr, sizeof(value));
	ret = value;
	Bundles[bundle].CurPtr += 2;
	return(ret);
}


void BinkVideoDecoderClass::Binkb_Init_Bundles(void)
{
	for (int i = 0; i < BINKB_NB_SRC; i++) {
		Bundles[i].CurDec = Bundles[i].CurPtr = Bundles[i].Data;
		Bundles[i].Length = 13;
	}
}


int BinkVideoDecoderClass::Binkb_Read_Bundle(BinkBitReaderClass & gb, int bundle_num)
{
	const int bits = binkb_bundle_sizes[bundle_num];
	const int mask = 1 << (bits - 1);
	const int issigned = binkb_bundle_signed[bundle_num];
	Bundle & b = Bundles[bundle_num];
	int i, len;

	CHECK_READ_VAL(gb, b, len);
	if (b.DataEnd - b.CurDec < len * (1 + (bits > 8))) {
		return(BINK_ERROR);
	}
	if (bits <= 8) {
		if (!issigned) {
			for (i = 0; i < len; i++) {
				*b.CurDec++ = (std::uint8_t)gb.Bits(bits);
			}
		} else {
			for (i = 0; i < len; i++) {
				*b.CurDec++ = (std::uint8_t)((int)gb.Bits(bits) - mask);
			}
		}
	} else {
		std::int16_t * dst = (std::int16_t *)b.CurDec;

		if (!issigned) {
			for (i = 0; i < len; i++) {
				*dst++ = (std::int16_t)gb.Bits(bits);
			}
		} else {
			for (i = 0; i < len; i++) {
				*dst++ = (std::int16_t)((int)gb.Bits(bits) - mask);
			}
		}
		b.CurDec = (std::uint8_t *)dst;
	}
	return(0);
}


int BinkVideoDecoderClass::Binkb_Get_Value(int bundle_num)
{
	const int bits = binkb_bundle_sizes[bundle_num];

	if (bits <= 8) {
		int val = *Bundles[bundle_num].CurPtr++;
		return(binkb_bundle_signed[bundle_num] ? (std::int8_t)val : val);
	}
	std::int16_t ret;
	std::memcpy(&ret, Bundles[bundle_num].CurPtr, sizeof(ret));
	Bundles[bundle_num].CurPtr += 2;
	return(ret);
}


// Reads an 8x8 block of DCT coefficients. Returns the quantizer index, or BINK_ERROR.
int BinkVideoDecoderClass::Read_Dct_Coeffs(BinkBitReaderClass & gb, std::int32_t block[64], std::uint8_t const * scan, int * coef_count_, int coef_idx[64], int q)
{
	int coef_list[128];
	int mode_list[128];
	int i, t, bits, ccoef, mode, sign;
	int list_start = 64, list_end = 64, list_pos;
	int coef_count = 0;
	int quant_idx;

	if (gb.Bits_Left() < 4) {
		return(BINK_ERROR);
	}

	coef_list[list_end] = 4;  mode_list[list_end++] = 0;
	coef_list[list_end] = 24; mode_list[list_end++] = 0;
	coef_list[list_end] = 44; mode_list[list_end++] = 0;
	coef_list[list_end] = 1;  mode_list[list_end++] = 3;
	coef_list[list_end] = 2;  mode_list[list_end++] = 3;
	coef_list[list_end] = 3;  mode_list[list_end++] = 3;

	for (bits = (int)gb.Bits(4) - 1; bits >= 0; bits--) {
		list_pos = list_start;
		while (list_pos < list_end) {
			if (!(mode_list[list_pos] | coef_list[list_pos]) || !gb.Bit()) {
				list_pos++;
				continue;
			}
			ccoef = coef_list[list_pos];
			mode = mode_list[list_pos];
			switch (mode) {
				case 0:
				case 2:
					if (mode == 0) {
						coef_list[list_pos] = ccoef + 4;
						mode_list[list_pos] = 1;
					} else {
						coef_list[list_pos] = 0;
						mode_list[list_pos++] = 0;
					}
					for (i = 0; i < 4; i++, ccoef++) {
						if (gb.Bit()) {
							coef_list[--list_start] = ccoef;
							mode_list[list_start] = 3;
						} else {
							if (!bits) {
								t = 1 - (int)(gb.Bit() << 1);
							} else {
								t = (int)gb.Bits(bits) | 1 << bits;
								sign = -(int)gb.Bit();
								t = (t ^ sign) - sign;
							}
							block[scan[ccoef]] = t;
							coef_idx[coef_count++] = ccoef;
						}
					}
					break;
				case 1:
					mode_list[list_pos] = 2;
					for (i = 0; i < 3; i++) {
						ccoef += 4;
						coef_list[list_end] = ccoef;
						mode_list[list_end++] = 2;
					}
					break;
				case 3:
					if (!bits) {
						t = 1 - (int)(gb.Bit() << 1);
					} else {
						t = (int)gb.Bits(bits) | 1 << bits;
						sign = -(int)gb.Bit();
						t = (t ^ sign) - sign;
					}
					block[scan[ccoef]] = t;
					coef_idx[coef_count++] = ccoef;
					coef_list[list_pos] = 0;
					mode_list[list_pos++] = 0;
					break;
			}
		}
	}

	if (q == -1) {
		quant_idx = (int)gb.Bits(4);
	} else {
		quant_idx = q;
		if ((unsigned)quant_idx > 15U) {
			return(BINK_ERROR);
		}
	}

	*coef_count_ = coef_count;

	return(quant_idx);
}


int BinkVideoDecoderClass::Binkb_Decode_Plane(BinkBitReaderClass & gb, int plane_idx, int is_key, int is_chroma)
{
	int blk, ret;
	int i, j, bx, by;
	std::uint8_t * dst, * ref, * ref_start, * ref_end;
	int v, col[2];
	std::uint8_t const * scan;
	int xoff, yoff;
	std::int16_t block[64];
	std::int32_t dctblock[64];
	int coordmap[64];
	int ybias = is_key ? -15 : 0;
	int qp, quant_idx, coef_count, coef_idx[64];
	StaticTables const & tables = Tables();

	std::uint8_t * const data = Buffers[Target][plane_idx].data();
	const int stride = Strides[plane_idx];
	int bw = is_chroma ? (Width + 15) >> 4 : (Width + 7) >> 3;
	int bh = is_chroma ? (Height + 15) >> 4 : (Height + 7) >> 3;

	Binkb_Init_Bundles();
	ref_start = data;
	ref_end = data + ((bh - 1) * stride + bw - 1) * 8;

	for (i = 0; i < 64; i++) {
		coordmap[i] = (i & 7) + (i >> 3) * stride;
	}

	for (by = 0; by < bh; by++) {
		for (i = 0; i < BINKB_NB_SRC; i++) {
			if ((ret = Binkb_Read_Bundle(gb, i)) < 0) {
				return(ret);
			}
		}

		dst = data + 8 * by * stride;
		for (bx = 0; bx < bw; bx++, dst += 8) {
			blk = Binkb_Get_Value(BINKB_SRC_BLOCK_TYPES);
			switch (blk) {
				case 0:
					break;
				case 1:
					scan = bink_patterns[gb.Bits(4)];
					i = 0;
					do {
						int mode, run;

						mode = (int)gb.Bit();
						run = (int)gb.Bits(binkb_runbits[i]) + 1;

						i += run;
						if (i > 64) {
							return(BINK_ERROR);
						}
						if (mode) {
							v = Binkb_Get_Value(BINKB_SRC_COLORS);
							for (j = 0; j < run; j++) {
								dst[coordmap[*scan++]] = (std::uint8_t)v;
							}
						} else {
							for (j = 0; j < run; j++) {
								dst[coordmap[*scan++]] = (std::uint8_t)Binkb_Get_Value(BINKB_SRC_COLORS);
							}
						}
					} while (i < 63);
					if (i == 63) {
						dst[coordmap[*scan++]] = (std::uint8_t)Binkb_Get_Value(BINKB_SRC_COLORS);
					}
					break;
				case 2:
					std::memset(dctblock, 0, sizeof(dctblock));
					dctblock[0] = Binkb_Get_Value(BINKB_SRC_INTRA_DC);
					qp = Binkb_Get_Value(BINKB_SRC_INTRA_Q);
					if ((quant_idx = Read_Dct_Coeffs(gb, dctblock, bink_scan, &coef_count, coef_idx, qp)) < 0) {
						return(quant_idx);
					}
					Unquantize_Dct_Coeffs(dctblock, tables.BinkbIntraQuant[quant_idx], coef_count, coef_idx, bink_scan);
					Bink_Idct_Put(dst, stride, dctblock);
					break;
				case 3:
					xoff = Binkb_Get_Value(BINKB_SRC_X_OFF);
					yoff = Binkb_Get_Value(BINKB_SRC_Y_OFF) + ybias;
					ref = dst + xoff + yoff * stride;
					if (ref < ref_start || ref > ref_end) {
						// FFmpeg warns and leaves the block as it was.
					} else if (ref + 8 * stride < dst || ref >= dst + 8 * stride) {
						Put_Pixels8(dst, ref, stride);
					} else {
						Put_Pixels8x8_Overlapped(dst, ref, stride);
					}
					std::memset(block, 0, sizeof(block));
					v = Binkb_Get_Value(BINKB_SRC_INTER_COEFS);
					Read_Residue(gb, block, v);
					Add_Pixels8(dst, block, stride);
					break;
				case 4:
					xoff = Binkb_Get_Value(BINKB_SRC_X_OFF);
					yoff = Binkb_Get_Value(BINKB_SRC_Y_OFF) + ybias;
					ref = dst + xoff + yoff * stride;
					if (ref < ref_start || ref > ref_end) {
					} else if (ref + 8 * stride < dst || ref >= dst + 8 * stride) {
						Put_Pixels8(dst, ref, stride);
					} else {
						Put_Pixels8x8_Overlapped(dst, ref, stride);
					}
					std::memset(dctblock, 0, sizeof(dctblock));
					dctblock[0] = Binkb_Get_Value(BINKB_SRC_INTER_DC);
					qp = Binkb_Get_Value(BINKB_SRC_INTER_Q);
					if ((quant_idx = Read_Dct_Coeffs(gb, dctblock, bink_scan, &coef_count, coef_idx, qp)) < 0) {
						return(quant_idx);
					}
					Unquantize_Dct_Coeffs(dctblock, tables.BinkbInterQuant[quant_idx], coef_count, coef_idx, bink_scan);
					Bink_Idct_Add(dst, stride, dctblock);
					break;
				case 5:
					v = Binkb_Get_Value(BINKB_SRC_COLORS);
					Fill_Block(dst, v, stride, 8);
					break;
				case 6:
					for (i = 0; i < 2; i++) {
						col[i] = Binkb_Get_Value(BINKB_SRC_COLORS);
					}
					for (i = 0; i < 8; i++) {
						v = Binkb_Get_Value(BINKB_SRC_PATTERN);
						for (j = 0; j < 8; j++, v >>= 1) {
							dst[i * stride + j] = (std::uint8_t)col[v & 1];
						}
					}
					break;
				case 7:
					xoff = Binkb_Get_Value(BINKB_SRC_X_OFF);
					yoff = Binkb_Get_Value(BINKB_SRC_Y_OFF) + ybias;
					ref = dst + xoff + yoff * stride;
					if (ref < ref_start || ref > ref_end) {
					} else if (ref + 8 * stride < dst || ref >= dst + 8 * stride) {
						Put_Pixels8(dst, ref, stride);
					} else {
						Put_Pixels8x8_Overlapped(dst, ref, stride);
					}
					break;
				case 8:
					for (i = 0; i < 8; i++) {
						std::memcpy(dst + i * stride, Bundles[BINKB_SRC_COLORS].CurPtr + i * 8, 8);
					}
					Bundles[BINKB_SRC_COLORS].CurPtr += 64;
					break;
				default:
					return(BINK_ERROR);
			}
		}
	}
	gb.Align_32();

	return(0);
}


int BinkVideoDecoderClass::Bink_Put_Pixels(std::uint8_t * dst, std::uint8_t * prev, int stride, std::uint8_t * ref_start, std::uint8_t * ref_end)
{
	int xoff = Get_Value(BINK_SRC_X_OFF);
	int yoff = Get_Value(BINK_SRC_Y_OFF);
	std::uint8_t * ref = prev + xoff + yoff * stride;
	if (ref < ref_start || ref > ref_end) {
		return(BINK_ERROR);
	}
	Put_Pixels8(dst, ref, stride);
	return(0);
}


int BinkVideoDecoderClass::Bink_Decode_Plane(BinkBitReaderClass & gb, int plane_idx, int is_chroma)
{
	int blk, ret;
	int i, j, bx, by;
	std::uint8_t * dst, * prev, * ref_start, * ref_end;
	int v, col[2];
	std::uint8_t const * scan;
	std::int16_t block[64];
	std::uint8_t ublock[64];
	std::int32_t dctblock[64];
	int coordmap[64], quant_idx, coef_count, coef_idx[64];

	std::uint8_t * const data = Buffers[Target][plane_idx].data();
	std::uint8_t * const last = HasLast ? Buffers[Current][plane_idx].data() : data;
	const int stride = Strides[plane_idx];
	int bw = is_chroma ? (Width + 15) >> 4 : (Width + 7) >> 3;
	int bh = is_chroma ? (Height + 15) >> 4 : (Height + 7) >> 3;
	int width = Width >> is_chroma;
	int height = Height >> is_chroma;

	if (Version == 'k' && gb.Bit()) {
		int fill = (int)gb.Bits(8);

		dst = data;

		for (i = 0; i < height; i++) {
			std::memset(dst + i * stride, fill, width);
		}
		gb.Align_32();
		return(0);
	}

	Init_Lengths(std::max(width, 8), bw);
	for (i = 0; i < BINK_NB_SRC; i++) {
		ret = Read_Bundle(gb, i);
		if (ret < 0) {
			return(ret);
		}
	}

	ref_start = last;
	ref_end = ref_start + (bw - 1 + stride * (bh - 1)) * 8;

	for (i = 0; i < 64; i++) {
		coordmap[i] = (i & 7) + (i >> 3) * stride;
	}

	for (by = 0; by < bh; by++) {
		if ((ret = Read_Block_Types(gb, Bundles[BINK_SRC_BLOCK_TYPES])) < 0) {
			return(ret);
		}
		if ((ret = Read_Block_Types(gb, Bundles[BINK_SRC_SUB_BLOCK_TYPES])) < 0) {
			return(ret);
		}
		if ((ret = Read_Colors(gb, Bundles[BINK_SRC_COLORS])) < 0) {
			return(ret);
		}
		if ((ret = Read_Patterns(gb, Bundles[BINK_SRC_PATTERN])) < 0) {
			return(ret);
		}
		if ((ret = Read_Motion_Values(gb, Bundles[BINK_SRC_X_OFF])) < 0) {
			return(ret);
		}
		if ((ret = Read_Motion_Values(gb, Bundles[BINK_SRC_Y_OFF])) < 0) {
			return(ret);
		}
		if ((ret = Read_Dcs(gb, Bundles[BINK_SRC_INTRA_DC], DC_START_BITS, 0)) < 0) {
			return(ret);
		}
		if ((ret = Read_Dcs(gb, Bundles[BINK_SRC_INTER_DC], DC_START_BITS, 1)) < 0) {
			return(ret);
		}
		if ((ret = Read_Runs(gb, Bundles[BINK_SRC_RUN])) < 0) {
			return(ret);
		}

		dst = data + 8 * by * stride;
		prev = last + 8 * by * stride;
		for (bx = 0; bx < bw; bx++, dst += 8, prev += 8) {
			blk = Get_Value(BINK_SRC_BLOCK_TYPES);
			// A 16x16 block type on an odd line or column is part of a block already decoded.
			if (((by & 1) || (bx & 1)) && blk == SCALED_BLOCK) {
				bx++;
				dst += 8;
				prev += 8;
				continue;
			}
			switch (blk) {
				case SKIP_BLOCK:
					Put_Pixels8(dst, prev, stride);
					break;
				case SCALED_BLOCK:
					blk = Get_Value(BINK_SRC_SUB_BLOCK_TYPES);
					switch (blk) {
						case RUN_BLOCK:
							if (gb.Bits_Left() < 4) {
								return(BINK_ERROR);
							}
							scan = bink_patterns[gb.Bits(4)];
							i = 0;
							do {
								int run = Get_Value(BINK_SRC_RUN) + 1;

								i += run;
								if (i > 64) {
									return(BINK_ERROR);
								}
								if (gb.Bit()) {
									v = Get_Value(BINK_SRC_COLORS);
									for (j = 0; j < run; j++) {
										ublock[*scan++] = (std::uint8_t)v;
									}
								} else {
									for (j = 0; j < run; j++) {
										ublock[*scan++] = (std::uint8_t)Get_Value(BINK_SRC_COLORS);
									}
								}
							} while (i < 63);
							if (i == 63) {
								ublock[*scan++] = (std::uint8_t)Get_Value(BINK_SRC_COLORS);
							}
							break;
						case INTRA_BLOCK:
							std::memset(dctblock, 0, sizeof(dctblock));
							dctblock[0] = Get_Value(BINK_SRC_INTRA_DC);
							if ((quant_idx = Read_Dct_Coeffs(gb, dctblock, bink_scan, &coef_count, coef_idx, -1)) < 0) {
								return(quant_idx);
							}
							Unquantize_Dct_Coeffs(dctblock, bink_intra_quant[quant_idx], coef_count, coef_idx, bink_scan);
							Bink_Idct_Put(ublock, 8, dctblock);
							break;
						case FILL_BLOCK:
							v = Get_Value(BINK_SRC_COLORS);
							Fill_Block(dst, v, stride, 16);
							break;
						case PATTERN_BLOCK:
							for (i = 0; i < 2; i++) {
								col[i] = Get_Value(BINK_SRC_COLORS);
							}
							for (j = 0; j < 8; j++) {
								v = Get_Value(BINK_SRC_PATTERN);
								for (i = 0; i < 8; i++, v >>= 1) {
									ublock[i + j * 8] = (std::uint8_t)col[v & 1];
								}
							}
							break;
						case RAW_BLOCK:
							for (j = 0; j < 8; j++) {
								for (i = 0; i < 8; i++) {
									ublock[i + j * 8] = (std::uint8_t)Get_Value(BINK_SRC_COLORS);
								}
							}
							break;
						default:
							return(BINK_ERROR);
					}
					if (blk != FILL_BLOCK) {
						Scale_Block(ublock, dst, stride);
					}
					bx++;
					dst += 8;
					prev += 8;
					break;
				case MOTION_BLOCK:
					ret = Bink_Put_Pixels(dst, prev, stride, ref_start, ref_end);
					if (ret < 0) {
						return(ret);
					}
					break;
				case RUN_BLOCK:
					scan = bink_patterns[gb.Bits(4)];
					i = 0;
					do {
						int run = Get_Value(BINK_SRC_RUN) + 1;

						i += run;
						if (i > 64) {
							return(BINK_ERROR);
						}
						if (gb.Bit()) {
							v = Get_Value(BINK_SRC_COLORS);
							for (j = 0; j < run; j++) {
								dst[coordmap[*scan++]] = (std::uint8_t)v;
							}
						} else {
							for (j = 0; j < run; j++) {
								dst[coordmap[*scan++]] = (std::uint8_t)Get_Value(BINK_SRC_COLORS);
							}
						}
					} while (i < 63);
					if (i == 63) {
						dst[coordmap[*scan++]] = (std::uint8_t)Get_Value(BINK_SRC_COLORS);
					}
					break;
				case RESIDUE_BLOCK:
					ret = Bink_Put_Pixels(dst, prev, stride, ref_start, ref_end);
					if (ret < 0) {
						return(ret);
					}
					std::memset(block, 0, sizeof(block));
					v = (int)gb.Bits(7);
					Read_Residue(gb, block, v);
					Add_Pixels8(dst, block, stride);
					break;
				case INTRA_BLOCK:
					std::memset(dctblock, 0, sizeof(dctblock));
					dctblock[0] = Get_Value(BINK_SRC_INTRA_DC);
					if ((quant_idx = Read_Dct_Coeffs(gb, dctblock, bink_scan, &coef_count, coef_idx, -1)) < 0) {
						return(quant_idx);
					}
					Unquantize_Dct_Coeffs(dctblock, bink_intra_quant[quant_idx], coef_count, coef_idx, bink_scan);
					Bink_Idct_Put(dst, stride, dctblock);
					break;
				case FILL_BLOCK:
					v = Get_Value(BINK_SRC_COLORS);
					Fill_Block(dst, v, stride, 8);
					break;
				case INTER_BLOCK:
					ret = Bink_Put_Pixels(dst, prev, stride, ref_start, ref_end);
					if (ret < 0) {
						return(ret);
					}
					std::memset(dctblock, 0, sizeof(dctblock));
					dctblock[0] = Get_Value(BINK_SRC_INTER_DC);
					if ((quant_idx = Read_Dct_Coeffs(gb, dctblock, bink_scan, &coef_count, coef_idx, -1)) < 0) {
						return(quant_idx);
					}
					Unquantize_Dct_Coeffs(dctblock, bink_inter_quant[quant_idx], coef_count, coef_idx, bink_scan);
					Bink_Idct_Add(dst, stride, dctblock);
					break;
				case PATTERN_BLOCK:
					for (i = 0; i < 2; i++) {
						col[i] = Get_Value(BINK_SRC_COLORS);
					}
					for (i = 0; i < 8; i++) {
						v = Get_Value(BINK_SRC_PATTERN);
						for (j = 0; j < 8; j++, v >>= 1) {
							dst[i * stride + j] = (std::uint8_t)col[v & 1];
						}
					}
					break;
				case RAW_BLOCK:
					for (i = 0; i < 8; i++) {
						std::memcpy(dst + i * stride, Bundles[BINK_SRC_COLORS].CurPtr + i * 8, 8);
					}
					Bundles[BINK_SRC_COLORS].CurPtr += 64;
					break;
				default:
					return(BINK_ERROR);
			}
		}
	}

	gb.Align_32();
	return(0);
}


bool BinkVideoDecoderClass::Decode_Packet(std::uint8_t const * data, std::size_t size)
{
	Packet.assign(data, data + size);
	Packet.resize(size + BINK_BIT_PADDING, 0);
	BinkBitReaderClass gb(Packet.data(), size);
	std::int64_t const bits_count = (std::int64_t)size * 8;

	if (HasAlpha) {
		if (Version >= 'i') {
			gb.Skip(32);
		}
		if (Bink_Decode_Plane(gb, BINK_PLANE_A, 0) < 0) {
			return(false);
		}
	}
	if (Version >= 'i') {
		gb.Skip(32);
	}

	FrameNum++;

	for (int plane = 0; plane < 3; plane++) {
		int const plane_idx = (!plane || !SwapPlanes) ? plane : (plane ^ 3);

		if (Version > 'b') {
			if (Bink_Decode_Plane(gb, plane_idx, !!plane) < 0) {
				return(false);
			}
		} else {
			if (Binkb_Decode_Plane(gb, plane_idx, FrameNum == 1, !!plane) < 0) {
				return(false);
			}
		}
		if (gb.Bits_Read() >= bits_count) {
			break;
		}
	}
	return(true);
}


bool BinkVideoDecoderClass::Decode_Next_Frame(void)
{
	if (File == nullptr || NextFrame >= File->Frame_Count()) {
		return(false);
	}
	BinkPacketType const packet = File->Video_Packet(NextFrame);
	NextFrame++;

	// Version 'b' decodes into the picture it shows; the later versions read the shown picture as
	// the reference for the next.
	Target = Version > 'b' ? 1 - Current : Current;
	if (!Decode_Packet(packet.Data, packet.Size)) {
		return(false);
	}
	Current = Target;
	HasLast = true;
	Shown = NextFrame - 1;
	return(true);
}
