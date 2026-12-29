/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

class TechnoClass;


namespace AdvancedAIBlasts
{

// Whether a shot at the target would take more from the shooter's own side around it than it is worth. Only shots that strike an area
// are ever refused.
bool Is_Unwise(TechnoClass const & shooter, TechnoClass const & target);

} // namespace AdvancedAIBlasts
