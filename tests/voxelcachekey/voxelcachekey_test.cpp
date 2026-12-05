/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Pins the voxel body cache key: every HVA frame that gets a key gets its own, so a model with more
// than 32 frames (such as a 43-frame walk cycle) never shows another frame's or another pose's cached
// image. No engine code or game data is needed.

#include <cstdio>
#include <set>

#include "voxelcachekey.h"

namespace
{

int failures = 0;

void Expect(bool condition, char const * what, int pose, int frame)
{
	if (!condition) {
		std::printf("FAIL: %s (pose %d, frame %d)\n", what, pose, frame);
		failures++;
	}
}

}

int main()
{
	static_assert(Voxel_Frame_Cache_Key(0, 0) == 0);
	static_assert(Voxel_Frame_Cache_Key(3, 7) == (3 << 5 | 7));

	std::set<int> keys;
	int keyed = 0;
	for (int pose = 0; pose < 256; pose++) {
		for (int frame = 0; frame < 64; frame++) {
			int const key = Voxel_Frame_Cache_Key(pose, frame);
			if (frame < 32) {
				Expect(key == (frame | (pose << 5)), "a frame below 32 keeps the gamemd key", pose, frame);
			} else {
				Expect(key == -1, "a frame from 32 on is drawn without the cache", pose, frame);
			}
			if (key != -1) {
				keyed++;
				Expect(keys.insert(key).second, "two pose and frame pairs share a key", pose, frame);
			}
		}
	}
	Expect(keyed == 256 * 32, "every frame below 32 of every pose is keyed", -1, -1);

	Expect(Voxel_Frame_Cache_Key(-1, 0) == -1, "an uncacheable pose stays uncached", -1, 0);
	Expect(Voxel_Frame_Cache_Key(0, -1) == -1, "a negative frame is not keyed", 0, -1);

	if (failures != 0) {
		std::printf("%d failures\n", failures);
		return(1);
	}
	std::printf("voxelcachekey: all checks passed\n");
	return(0);
}
