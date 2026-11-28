/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

// The voxel image cache key of a body frame: the frame in the low 5 bits under the locomotor's pose key.
inline constexpr int VOXEL_CACHE_FRAME_BITS = 5;

// Returns the cache key for a vehicle or aircraft body drawn at an HVA frame, or -1 (draw without the cache) when
// the pose is not cacheable or the frame does not fit the key. gamemd masks the frame to 5 bits, so frames 32 and
// later of a longer HVA show the cached image of frame 0 onwards.
inline constexpr int Voxel_Frame_Cache_Key(int pose_key, int frame)
{
	if (pose_key < 0 || frame < 0 || frame >= (1 << VOXEL_CACHE_FRAME_BITS)) {
		return(-1);
	}
	return(frame | (pose_key << VOXEL_CACHE_FRAME_BITS));
}
