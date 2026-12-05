/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <cstddef>

class ObjectClass;
struct GpuDrawList;

// The draw key check (docs/GPU_MAP.md, Draw keys). An object's draw key gathers what its draw reads. While the check
// is on, the map pass recorder hands over each object's draw, and the check compares it with the same object's draw
// in the pass before: an object whose key and place stand still must record the same blits. The check counts the
// objects by what changed and logs each kind of object whose blits changed although its key did not.

// The draws an object makes in one pass: its body with what is drawn under it, the indicators drawn over every body,
// and a building's attached pieces.
enum DrawKeyPart
{
	DRAW_KEY_BODY,
	DRAW_KEY_POST,
	DRAW_KEY_OVERLAYS,
	DRAW_KEY_PART_COUNT
};

// How much the list held when an object's draw began.
struct DrawKeyMark
{
	std::size_t Blits;
	std::size_t MaskOps;
	std::size_t Voxels;
	int Unsupported;
	// Whether the pass lists its emissive plane writes.
	bool MasksListed;
};

// True while the check is on: with OPENYR_DRAWKEY_CHECK=1 in the environment or after DrawKey_Set_Check(true).
bool DrawKey_Check_Is_On(void);

// Turns the check on or off. Turning it off logs the DRAW_KEY lines of the passes since it was turned on.
void DrawKey_Set_Check(bool enabled);

// Call between passes. Objects not drawn in the pass before count as new in the next one.
void DrawKey_Next_Pass(void);

// Call before an object's draw; reads the object's key. DrawKey_End_Object then takes what the list gained since the
// mark as that draw. masks_listed says whether the pass still lists its emissive plane writes; the writes of a draw
// are compared only while both passes listed them from its begin to its end.
void DrawKey_Begin_Object(ObjectClass const & object, DrawKeyPart part);
void DrawKey_End_Object(GpuDrawList const & list, DrawKeyMark const & mark, bool masks_listed);
