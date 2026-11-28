/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

// The classic panel art: the player's side's Yuri's Revenge sidebar pictures, cut to fit the pieces of the modern build panel
// and command bar (docs/INGAME_UI.md, "Classic panel art").

#include "hud.h"
#include "hudartslice.h"

#include <string>
#include <vector>


// How a piece of art is fitted to the rectangle it covers.
enum class HudArtFit
{
	FLAT,	// One pixel of the part colours the whole rectangle.
	TILE,	// The part repeats.
	NINE,	// The part's corners stay and its edges and middle stretch.
};


// A piece of art: a part of frame 0 of a shape the side's archives hold.
struct HudArtPieceType
{
	char const * Name;
	char const * File;
	HudArtRect Part;
	HudArtFit Fit;
	HudArtInsets Insets;
	bool Flipped = false;	// The part is used upside down.
};


// A piece with the picture it was found as, or none.
struct HudArtLoadedPiece
{
	HudArtPieceType const * Type = nullptr;
	HudArtImage Source;
	bool Found = false;
};


// The pictures of every piece for the side whose archives are mounted.
struct HudArtSet
{
	int Archive = 0;	// The number of the side's SIDEC archive, or 0 before the first Hud_Art_Load.
	std::vector<HudArtLoadedPiece> Pieces;
};


// What the modern build panel draws with code where the classic art has no piece, with the reason.
struct HudArtFallback
{
	char const * Name;
	char const * Reason;
};

std::vector<HudArtFallback> const & Hud_Art_Fallbacks(void);

// Reads the pieces from the mounted sidebar archives. A piece whose shape is missing, or smaller than its part, is not found.
HudArtSet Hud_Art_Load(void);

// The side's archive number now, which a set loaded for another number no longer matches.
int Hud_Art_Archive(void);

// The build panel's art picture for the layout, with its size the panel's.
struct HudArtPanel
{
	HudArtImage Image;
	bool Frame = false;		// The frame and interior come from art, so the code-drawn ones are left out.
	bool Wells = false;		// The credits and power readout wells come from art.
};

// The background fades to opacity percent: the interior, the button strip's fill, the wells' fill and the cameo slots from filled_slots on.
// The frame's edges, the bevels, the radar's frame and the slots that hold a cameo stay opaque.
HudArtPanel Hud_Art_Panel(HudArtSet const & set, HudLayout const & layout, int opacity = 100, int filled_slots = 1000);

// The command bar's plate at the size of its box; empty when the art has no piece for it.
HudArtImage Hud_Art_Command_Bar(HudArtSet const & set, int width, int height);

// Logs each piece with the file, frame and part it resolved to, and each piece that falls back to code.
void Hud_Art_Log(HudArtSet const & set);

// Whether the build panel document shows the art now.
void Hud_Art_Set_Shown(bool shown);
bool Hud_Art_Shown(void);
