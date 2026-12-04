/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "bink/binkrgb.h"

#include "bink/binkvideo.h"

#include <algorithm>

namespace
{

// BINKW32.DLL's colour conversion, measured against its output: studio-range BT.601, with luma below 16
// taken as 16, and each term cut toward zero to a whole number before the terms are added and the sum
// held to 0 to 255. The factors are in 1/65536 and lie inside the ranges that give every frame of the
// 97 Red Alert 2 and Yuri's Revenge movies exactly as the DLL does.
constexpr int LUMA = 76308;         // 1.16437
constexpr int RED_FROM_V = 104599;  // 1.59605
constexpr int GREEN_FROM_U = 25678; // 0.39181
constexpr int GREEN_FROM_V = 53279; // 0.81297
constexpr int BLUE_FROM_U = 132206; // 2.01730


int Term(int factor, int value)
{
	int const magnitude = (value < 0 ? -value : value) * factor >> 16;
	return(value < 0 ? -magnitude : magnitude);
}


struct ConversionTables
{
	short Luma[256];
	short RedV[256];
	short GreenU[256];
	short GreenV[256];
	short BlueU[256];

	ConversionTables(void)
	{
		for (int i = 0; i < 256; i++) {
			Luma[i] = (short)Term(LUMA, std::max(i, 16) - 16);
			RedV[i] = (short)Term(RED_FROM_V, i - 128);
			GreenU[i] = (short)-Term(GREEN_FROM_U, i - 128);
			GreenV[i] = (short)-Term(GREEN_FROM_V, i - 128);
			BlueU[i] = (short)Term(BLUE_FROM_U, i - 128);
		}
	}
};


ConversionTables const & Tables(void)
{
	static ConversionTables const tables;
	return(tables);
}


inline unsigned Clamp_Channel(int value)
{
	return((unsigned)std::clamp(value, 0, 255));
}


template<BinkPixelFormatType FORMAT, typename Pixel>
void Copy_Rows(BinkVideoDecoderClass const & video, int width, int height, void * dest, int pitch)
{
	ConversionTables const & tables = Tables();
	std::uint8_t const * const y_plane = video.Plane(BINK_PLANE_Y);
	std::uint8_t const * const u_plane = video.Plane(BINK_PLANE_U);
	std::uint8_t const * const v_plane = video.Plane(BINK_PLANE_V);
	int const y_stride = video.Stride(BINK_PLANE_Y);
	int const u_stride = video.Stride(BINK_PLANE_U);
	int const v_stride = video.Stride(BINK_PLANE_V);

	for (int row = 0; row < height; row++) {
		Pixel * out = reinterpret_cast<Pixel *>(static_cast<std::uint8_t *>(dest) + (std::ptrdiff_t)row * pitch);
		std::uint8_t const * y_row = y_plane + (std::ptrdiff_t)row * y_stride;
		std::uint8_t const * u_row = u_plane + (std::ptrdiff_t)(row >> 1) * u_stride;
		std::uint8_t const * v_row = v_plane + (std::ptrdiff_t)(row >> 1) * v_stride;
		for (int column = 0; column < width; column++) {
			int const luma = tables.Luma[y_row[column]];
			unsigned const u = u_row[column >> 1];
			unsigned const v = v_row[column >> 1];
			unsigned const red = Clamp_Channel(luma + tables.RedV[v]);
			unsigned const green = Clamp_Channel(luma + tables.GreenU[u] + tables.GreenV[v]);
			unsigned const blue = Clamp_Channel(luma + tables.BlueU[u]);
			if constexpr (FORMAT == BINK_PIXELS_555) {
				out[column] = (Pixel)(((red >> 3) << 10) | ((green >> 3) << 5) | (blue >> 3));
			} else if constexpr (FORMAT == BINK_PIXELS_565) {
				out[column] = (Pixel)(((red >> 3) << 11) | ((green >> 2) << 5) | (blue >> 3));
			} else {
				out[column] = (Pixel)((red << 16) | (green << 8) | blue);
			}
		}
	}
}

}


void Bink_Copy_Picture(BinkVideoDecoderClass const & video, int width, int height, void * dest, int pitch, BinkPixelFormatType format)
{
	switch (format) {
		case BINK_PIXELS_555:
			Copy_Rows<BINK_PIXELS_555, std::uint16_t>(video, width, height, dest, pitch);
			break;
		case BINK_PIXELS_565:
			Copy_Rows<BINK_PIXELS_565, std::uint16_t>(video, width, height, dest, pitch);
			break;
		case BINK_PIXELS_XRGB8888:
			Copy_Rows<BINK_PIXELS_XRGB8888, std::uint32_t>(video, width, height, dest, pitch);
			break;
	}
}
