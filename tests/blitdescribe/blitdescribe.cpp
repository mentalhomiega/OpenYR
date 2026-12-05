/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Checks that the darkening blitter of an uncompressed shape describes itself to the GPU recorder as the
// run-length one does. A blit whose blitter has no description sends its whole map pass to the software.
// Needs no game data.

#include <cstdio>

#include "blitblit.h"

// The depth-tested blitter names the depth buffer; no blit here reads one.
ZBuffer * DepthBuffer = NULL;


int main()
{
	int failures = 0;
	unsigned short const mask = 0x7BEF;

	BlitTransDarken<unsigned short> const darken(mask);
	BlitDesc desc = {};
	if (!darken.Describe(desc) || desc.Kind != BlitDesc::DARKEN || desc.ZRead || desc.Translator != NULL || desc.AlphaRemap != NULL || desc.Mask != mask) {
		std::printf("FAIL: the 16-bit darkening blitter does not describe a darken without a depth test\n");
		failures++;
	}

	BlitTransDarkenZRead<unsigned short> const tested(mask);
	BlitDesc tested_desc = {};
	if (!tested.Describe(tested_desc) || tested_desc.Kind != desc.Kind || !tested_desc.ZRead || tested_desc.Mask != desc.Mask) {
		std::printf("FAIL: the depth-tested darkening blitter differs in more than the depth test\n");
		failures++;
	}

	BlitTransDarken<unsigned char> const narrow(0x7F);
	BlitDesc narrow_desc = {};
	if (narrow.Describe(narrow_desc)) {
		std::printf("FAIL: the 8-bit darkening blitter describes itself\n");
		failures++;
	}

	// The description must give the pixels the blitter writes: half of each channel where the source is set.
	unsigned short dest[4] = { 0xFFFF, 0x8410, 0x1234, 0xFFFF };
	unsigned char const source[4] = { 1, 0, 9, 0 };
	darken.BlitForward(dest, source, 4);
	if (dest[0] != ((0xFFFF >> 1) & mask) || dest[1] != 0x8410 || dest[2] != ((0x1234 >> 1) & mask) || dest[3] != 0xFFFF) {
		std::printf("FAIL: the darkening blitter does not halve the pixels under the shape\n");
		failures++;
	}

	std::printf(failures == 0 ? "blitdescribe: passed\n" : "blitdescribe: %d failed\n", failures);
	return(failures == 0 ? 0 : 1);
}
