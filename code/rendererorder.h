/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "bgfxbackend.h"

#include <vector>

// The graphics APIs to try on Wine or Proton, in order, for the one the settings ask for. There Direct3D 12 and Vulkan
// start only when a player picks them; bgfx's own order would reach both whenever Direct3D 11 fails.
inline std::vector<BackendRenderer> Wine_Renderer_Order(BackendRenderer wanted)
{
	std::vector<BackendRenderer> order;
	if (wanted != BACKEND_RENDERER_AUTO) {
		order.push_back(wanted);
	}
	for (BackendRenderer const fallback : {BACKEND_RENDERER_D3D11, BACKEND_RENDERER_OPENGL}) {
		if (fallback != wanted) {
			order.push_back(fallback);
		}
	}
	return(order);
}
