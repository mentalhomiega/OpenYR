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
#include <emmintrin.h>

// The rows of pixels a redraw of the whole view draws by the million, eight at a time. Each function writes what its own
// closing loop would write for every pixel. tests/pixelruns compares the two.


// The first value where the mask is set, and the second elsewhere.
inline __m128i Pick_Pixels(__m128i mask, __m128i first, __m128i second)
{
	return(_mm_or_si128(_mm_and_si128(mask, first), _mm_andnot_si128(mask, second)));
}


// The surface pixels of eight palette indexes, each lit by its own alpha value.
inline __m128i Lit_Pixels(unsigned char const * pixels, unsigned short const * alphas, unsigned short const * lights, unsigned short const * translate)
{
	auto const lit = [&](int at) {return((short)translate[pixels[at] | lights[alphas[at]]]);};
	return(_mm_set_epi16(lit(7), lit(6), lit(5), lit(4), lit(3), lit(2), lit(1), lit(0)));
}


/// <summary>
/// Draws lit, depth tested pixels. A pixel is drawn where the depth buffer does not hold a lower value than its own depth.
/// </summary>
/// <param name="count">The number of pixels. No row may wrap within them.</param>
/// <param name="dest">The surface pixels.</param>
/// <param name="pixels">The palette index of each pixel.</param>
/// <param name="depths">The depth of each pixel, added to base.</param>
/// <param name="zbuffer">The depth buffer entries, which take the depth of a pixel that is drawn.</param>
/// <param name="alphas">The alpha buffer entries, each below 256.</param>
/// <param name="lights">The shading band for an alpha value, as the high byte of an index of translate.</param>
/// <param name="translate">The surface pixel for a shading band and a palette index.</param>
/// <typeparam name="KEYED">Whether palette index zero is transparent.</typeparam>
template<bool KEYED>
inline void Draw_Lit_Pixels(int count, unsigned short * dest, unsigned char const * pixels, unsigned char const * depths, unsigned short * zbuffer,
	unsigned short const * alphas, unsigned short base, unsigned short const * lights, unsigned short const * translate)
{
	__m128i const none = _mm_setzero_si128();
	__m128i const bases = _mm_set1_epi16((short)base);
	int index = 0;
	for (; index + 8 <= count; index += 8) {
		__m128i const stored = _mm_loadu_si128((__m128i const *)(zbuffer + index));
		__m128i const depth = _mm_add_epi16(bases, _mm_unpacklo_epi8(_mm_loadl_epi64((__m128i const *)(depths + index)), none));
		// The saturated difference is zero where the depth is not above the stored value.
		__m128i drawn = _mm_cmpeq_epi16(_mm_subs_epu16(depth, stored), none);
		if constexpr (KEYED) {
			__m128i const clear = _mm_cmpeq_epi16(_mm_unpacklo_epi8(_mm_loadl_epi64((__m128i const *)(pixels + index)), none), none);
			drawn = _mm_andnot_si128(clear, drawn);
		}
		int const mask = _mm_movemask_epi8(drawn);
		if (mask == 0) {
			continue;
		}

		unsigned char const * const p = pixels + index;
		unsigned short const * const a = alphas + index;
		__m128i colours;
		__m128i const alpha = _mm_loadu_si128((__m128i const *)a);
		if (_mm_movemask_epi8(_mm_cmpeq_epi16(alpha, _mm_set1_epi16((short)a[0]))) == 0xFFFF) {
			// The low byte of a band is zero, so adding the index is the same as joining the two.
			unsigned short const * const band = translate + lights[a[0]];
			colours = _mm_set_epi16((short)band[p[7]], (short)band[p[6]], (short)band[p[5]], (short)band[p[4]],
				(short)band[p[3]], (short)band[p[2]], (short)band[p[1]], (short)band[p[0]]);
		} else {
			colours = Lit_Pixels(p, a, lights, translate);
		}

		if (mask == 0xFFFF) {
			_mm_storeu_si128((__m128i *)(dest + index), colours);
			_mm_storeu_si128((__m128i *)(zbuffer + index), depth);
		} else {
			__m128i const under = _mm_loadu_si128((__m128i const *)(dest + index));
			_mm_storeu_si128((__m128i *)(dest + index), Pick_Pixels(drawn, colours, under));
			_mm_storeu_si128((__m128i *)(zbuffer + index), Pick_Pixels(drawn, depth, stored));
		}
	}

	for (; index < count; index++) {
		unsigned short const depth = (unsigned short)(base + depths[index]);
		if (zbuffer[index] >= depth && (!KEYED || pixels[index] != 0)) {
			zbuffer[index] = depth;
			dest[index] = translate[pixels[index] | lights[alphas[index]]];
		}
	}
}


/// <summary>
/// Draws the lit, depth tested pixels of a run-length sprite row in whole groups of eight, up to the first zero of the row. A
/// pixel is drawn where its depth, z_min less its entry of the depth shape, is below the depth buffer's.
/// </summary>
/// <param name="limit">The most pixels to draw. No buffer may wrap within them.</param>
/// <param name="row">The packed row, at a palette index.</param>
/// <returns>Returns with the number of pixels done, a multiple of eight. The caller does the rest, starting from there.</returns>
inline int Draw_Sprite_Groups(int limit, unsigned short * dest, unsigned char const * row, signed char const * zshape, int z_min, unsigned short * zbuffer,
	unsigned short const * alphas, unsigned short const * lights, unsigned short const * translate)
{
	// Depths outside the range of the buffer are compared as whole numbers, which the groups cannot do.
	if (z_min < 127 || z_min > 65535 - 128) {
		return(0);
	}
	__m128i const none = _mm_setzero_si128();
	__m128i const nearest = _mm_set1_epi16((short)z_min);
	int index = 0;
	for (; index + 8 <= limit; index += 8) {
		unsigned char const * const p = row + index;
		// A packed row may end sooner than eight bytes on, and what follows it in the next page may not be readable.
		if (((std::uintptr_t)p & 4095) > 4096 - 8) {
			break;
		}
		__m128i const packed = _mm_loadl_epi64((__m128i const *)p);
		if (_mm_movemask_epi8(_mm_cmpeq_epi8(packed, none)) & 0xFF) {
			break;
		}

		__m128i const shape = _mm_loadl_epi64((__m128i const *)(zshape + index));
		__m128i const depth = _mm_sub_epi16(nearest, _mm_srai_epi16(_mm_unpacklo_epi8(shape, shape), 8));
		__m128i const stored = _mm_loadu_si128((__m128i const *)(zbuffer + index));
		// The saturated difference is zero where the stored value is not above the depth.
		__m128i const hidden = _mm_cmpeq_epi16(_mm_subs_epu16(stored, depth), none);
		int const mask = _mm_movemask_epi8(hidden);
		if (mask == 0xFFFF) {
			continue;
		}

		__m128i const colours = Lit_Pixels(p, alphas + index, lights, translate);
		if (mask == 0) {
			_mm_storeu_si128((__m128i *)(dest + index), colours);
			_mm_storeu_si128((__m128i *)(zbuffer + index), depth);
		} else {
			__m128i const under = _mm_loadu_si128((__m128i const *)(dest + index));
			_mm_storeu_si128((__m128i *)(dest + index), Pick_Pixels(hidden, under, colours));
			_mm_storeu_si128((__m128i *)(zbuffer + index), Pick_Pixels(hidden, stored, depth));
		}
	}
	return(index);
}


enum {
	SHROUD_SHAPE_CLEAR = 0xFE,		// The value of a shroud shape that leaves the alpha buffer as it is.
};


/// <summary>
/// Lays a row of a shroud shape over the alpha buffer, except where the shape is clear.
/// </summary>
/// <param name="count">The number of pixels. The alpha buffer may not wrap within them.</param>
/// <param name="alphas">The alpha buffer entries.</param>
/// <param name="shape">The row of the shape.</param>
inline void Lay_Shroud_Pixels(int count, unsigned short * alphas, unsigned char const * shape)
{
	__m128i const none = _mm_setzero_si128();
	__m128i const clear = _mm_set1_epi16(SHROUD_SHAPE_CLEAR);
	int index = 0;
	for (; index + 8 <= count; index += 8) {
		__m128i const values = _mm_unpacklo_epi8(_mm_loadl_epi64((__m128i const *)(shape + index)), none);
		__m128i const kept = _mm_cmpeq_epi16(values, clear);
		int const mask = _mm_movemask_epi8(kept);
		if (mask == 0) {
			_mm_storeu_si128((__m128i *)(alphas + index), values);
		} else if (mask != 0xFFFF) {
			__m128i const under = _mm_loadu_si128((__m128i const *)(alphas + index));
			_mm_storeu_si128((__m128i *)(alphas + index), Pick_Pixels(kept, under, values));
		}
	}
	for (; index < count; index++) {
		if (shape[index] != SHROUD_SHAPE_CLEAR) {
			alphas[index] = shape[index];
		}
	}
}
