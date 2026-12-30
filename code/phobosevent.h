/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/


#pragma once

#include "tevent.hh"

class HouseClass;
class ObjectClass;
class TEventClass;

// The events that something in the game raises at its moment; the others are conditions that a trigger examines.
enum PhobosEventType : int
{
	PHOBOS_EVENT_SHIELD_BROKEN = 600,
	PHOBOS_EVENT_EFFECT_ATTACHED = 606,
};

// Whether the condition of a trigger event with a Phobos number (MapNumbers::PhobosEvents) holds now. The trigger is being
// offered the event sprung, with the object it happened to. An event of any other number never holds.
bool Phobos_Event_Holds(TEventClass & event, TEventType sprung, HouseClass const * house, ObjectClass const * object);

// Does the event compare this scenario variable, on either side?
bool Phobos_Event_Reads_Variable(TEventClass const & event, bool is_global, int index);
