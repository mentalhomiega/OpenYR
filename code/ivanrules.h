/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once


/*
 * Ivan bomb decisions that depend on numbers only, apart from the objects involved, so a test can run
 * them on their own.
 */
namespace IvanBombRules
{
	// The frame of the bomb icon a bomb planted `elapsed` frames ago shows. The icon file holds blocks of two frames, one block
	// for each equal share of the bomb's delay; the second frame of a block shows on the half of each flicker period that
	// starts at `flicker_rate`. A file with no whole block shows nothing, which is -1.
	inline int Icon_Frame(int elapsed, int delay, int blocks, int flicker_rate, int game_frame)
	{
		if (blocks <= 0) {
			return(-1);
		}
		int frame = 0;
		if (delay >= blocks) {
			frame = elapsed / (delay / blocks) * 2;
		}
		if (flicker_rate > 0 && game_frame % (flicker_rate * 2) >= flicker_rate) {
			frame++;
		}
		int const last = blocks * 2 - 1;
		return(frame < last ? frame : last);
	}

	// The whole blocks of two frames an icon file with this many frames holds; an odd last frame is for a death bomb and is
	// not used for a time bomb.
	inline int Icon_Blocks(int frame_count)
	{
		return(frame_count / 2);
	}

	// The frame of the bomb icon a death bomb shows (BombClass::GetCurrentFlickerFrame, 0x438A00): the odd frame after the last
	// whole block, which is frame 12 of the stock icon and the only frame of a one-frame file, or -1 when the file has none.
	inline int Death_Bomb_Icon_Frame(int frame_count)
	{
		int const frame = Icon_Blocks(frame_count) * 2;
		return(frame < frame_count ? frame : -1);
	}

	// The frame of the bomb icon when a weapon's IvanBomb.FlickerRate=0 stops the flicker (Ares): every frame of the blocks
	// in turn, spread evenly over the bomb's delay. A file with no whole block shows nothing, which is -1.
	inline int Icon_Frame_Unflickered(int elapsed, int delay, int blocks)
	{
		if (blocks <= 0) {
			return(-1);
		}
		int const frames = blocks * 2;
		int frame = delay > 0 ? (int)((long long)elapsed * frames / delay) : frames - 1;
		frame = frame < 0 ? 0 : frame;
		return(frame < frames - 1 ? frame : frames - 1);
	}
}
