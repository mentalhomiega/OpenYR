/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.

#pragma once

#include "coord.h"

class AnimTypeClass;
class TechnoClass;


// What a fall does to an object that has reached the ground: it dies, or loses FallingDownDamage and goes on.
void Land_After_Fall(TechnoClass * techno, bool has_chute);

// Plays the animation of an aircraft that comes down at the place.
void Play_Landing_Anim(TechnoClass const * techno, Coord const & coord);
