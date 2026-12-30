/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/


#pragma once

class HouseClass;
class TActionClass;
class TriggerClass;

// Carries out a trigger action with a Phobos number (MapNumbers::PhobosActions). Any other number does nothing.
void Run_Phobos_Action(TActionClass const & action, HouseClass * house, TriggerClass * trigger);
