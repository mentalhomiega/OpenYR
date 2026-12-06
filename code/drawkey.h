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
#include <cstdint>
#include <vector>

class ObjectClass;
struct GpuDrawList;
struct GpuKeptDraw;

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

// True while the passes come more than one to a game frame, which is when a draw kept from one pass can serve the
// next: the pass is at the game frame of the pass before, or the game frame before held several passes.
bool DrawKey_Pass_Repeats_Frame(void);

// Call before an object's draw; reads the object's key. With keeping, kept is set to where the object's draw is to
// be kept, or to NULL for an object outside the view, whose draw records nothing and needs no End. Returns true
// when the draw kept there is the one the object would make now: it was made in the pass before, at this game
// frame, with the same key and place.
bool DrawKey_Begin_Object(ObjectClass const & object, DrawKeyPart part, bool keeping, GpuKeptDraw * & kept);

// Call in place of the draw and DrawKey_End_Object after adding the kept draw to the pass.
void DrawKey_Keep_Object(void);

// One value for each blit and each emissive plane write the list holds from first_blit and first_write on, made from
// what it draws and where, without the places of its data in the list. A write's blit is counted from first_blit.
// The same draw recorded in two passes gives the same values.
std::vector<std::uint64_t> DrawKey_List_Values(GpuDrawList const & list, std::size_t first_blit = 0, std::size_t first_write = 0);

// Takes what the list gained since the mark as the draw DrawKey_Begin_Object opened. masks_listed says whether the
// pass still lists its emissive plane writes; the check compares the writes of a draw only while both passes listed
// them from its begin to its end.
void DrawKey_End_Object(GpuDrawList const & list, DrawKeyMark const & mark, bool masks_listed);
