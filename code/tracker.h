/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2025 Electronic Arts Inc.
 * Copyright 2026 OpenTS contributors
 *
 * Contains material derived from Electronic Arts source code.
 * Modified by OpenTS contributors, 2026.
 * EA's GPLv3 Section 7 additional terms and supplemental warranty
 * disclaimers apply; see LICENSE.md.
 ******************************************************************************/

#pragma once

#include "rtti.hh"

#include <utility>
#include <vector>

class AbstractClass;
template<class T> class DynamicVectorClass;

void Detach_This_From_All(AbstractClass const * target, bool all = true);
void Process_Deferred_Deletion(void);

/*
 * These trackers exist for speed optimization reasons.
 * For example:
 * BuildingClass and HouseClass have a pointer to FactoryClass.
 * Their constructors add them to FactoryPtrTracker.
 * If you pass a FactoryClass pointer to Detach_This_From_All,
 * it will Detach that pointer from BuildingClass and HouseClass instances
 * tracked by FactoryPtrTracker.
 */
extern DynamicVectorClass<AbstractClass *> ObjectPtrTracker;

// Adds a holder to ObjectPtrTracker or takes it out again. Every addition and removal goes through these.
void Track_Object_Holder(AbstractClass * holder);
void Untrack_Object_Holder(AbstractClass * holder);

// Drops every tracked holder at once, for objects that were abandoned without their destructors.
void Forget_Object_Holders(void);

// The order in which the game's objects were made, for each list that holds objects of several kinds. Of two targets that are worth
// the same, the first in the list is taken, and an object that is removed tells the others in this order, of which some draw a random
// number then. A load makes the objects anew in the order of the save, so the order has to be put back for the match to go on as it
// would have without the save. A key is the kind and the ID of an object.
struct ObjectOrder
{
	using KeyType = std::pair<int, int>;
	std::vector<std::vector<KeyType>> Lists;

	template<typename S>
	void Serialize(S & stream)
	{
		stream.Serialize(Lists);
	}
};
ObjectOrder Object_Order_Copy(void);
void Object_Order_Put_Back(ObjectOrder const & order);

extern DynamicVectorClass<AbstractClass *> AbstractTypePtrTracker;
extern DynamicVectorClass<AbstractClass *> TagPtrTracker;
extern DynamicVectorClass<AbstractClass *> TriggerPtrTracker;
extern DynamicVectorClass<AbstractClass *> AnimPtrTracker;

// Adds an object that may store animation pointers to AnimPtrTracker, or takes it out again. Both are safe to repeat.
void Track_Anim_Holder(AbstractClass * holder);
void Untrack_Anim_Holder(AbstractClass * holder);
extern DynamicVectorClass<AbstractClass *> FactoryPtrTracker;

// Trigger types, events and actions. Events and actions are not in AbstractTypePtrTracker: the removal of a type
// visits them only for the kinds of type they can name.
extern DynamicVectorClass<AbstractClass *> EventActionPtrTracker;

// Tag types, trigger types, animation types and tile sets. They are not in AbstractTypePtrTracker: the removal of a
// type visits each list only for the kinds of type its members can name.
extern DynamicVectorClass<AbstractClass *> TagTypePtrTracker;
extern DynamicVectorClass<AbstractClass *> TriggerTypePtrTracker;
extern DynamicVectorClass<AbstractClass *> AnimTypePtrTracker;
extern DynamicVectorClass<AbstractClass *> TileSetPtrTracker;

// While one exists, the removal of a team, trigger or tag type visits trigger events and actions only when one of
// them named that type when it was made. Make one only where no event or action can come to name another type
// meanwhile, as Delete_All_Objects does around deleting every type.
class TypeTeardown
{
	public:
		TypeTeardown(void);
		~TypeTeardown(void);
		TypeTeardown(TypeTeardown const &) = delete;
		TypeTeardown & operator=(TypeTeardown const &) = delete;
};

// While one exists, Delete_All_Objects is deleting every object. A deleted soldier or vehicle may still be linked into its
// cell's occupier chain then, so an object told of a removal does no work that walks a chain.
class ObjectTeardown
{
	public:
		ObjectTeardown(void);
		~ObjectTeardown(void);
		ObjectTeardown(ObjectTeardown const &) = delete;
		ObjectTeardown & operator=(ObjectTeardown const &) = delete;

		static bool Is_Active(void);
};

// While one exists, removing a trigger event or action visits no holder, because the trigger type deleting its own
// lists is the only object that still names them. Only that trigger type's destructor makes one.
class TriggerListTeardown
{
	public:
		explicit TriggerListTeardown(AbstractClass const * owner);
		~TriggerListTeardown(void);
		TriggerListTeardown(TriggerListTeardown const &) = delete;
		TriggerListTeardown & operator=(TriggerListTeardown const &) = delete;

	private:
		AbstractClass const * Previous;
};
extern DynamicVectorClass<AbstractClass *> WaypointPathPtrTracker;
extern DynamicVectorClass<AbstractClass *> TeamPtrTracker;
extern DynamicVectorClass<AbstractClass *> HousePtrTracker;
extern DynamicVectorClass<AbstractClass *> NeuronPtrTracker;

/*
 * This vector holds all objects marked by ObjectClass::Delete_Me.
 */
extern DynamicVectorClass<AbstractClass *> ObjectsToDelete;

// The size in bytes of the object classes the detach check compares whole, and of the trigger and type classes it
// knows; 0 for any other class.
size_t Skipped_Holder_Size(AbstractClass const * holder);

// True for the kinds of object a large battle has thousands of: units, soldiers, aircraft, buildings, terrain,
// particles, bullets and animations. The referrer lists stand in for the removal broadcast's visits to these.
bool Is_Numerous_Kind(RTTIType rtti);

// The level OPENYR_DETACH_CHECK asks for: 0 off, 1 log, 2 stop the game at a difference.
int Detach_Check_Level(void);

// Turns on the detach check and the referrer list check beside it (docs/PERFORMANCE.md, "Referrer lists").
void Detach_Lists_Enable(void);

// Logs the totals of the referrer list check, each line after the prefix.
void Detach_Lists_Report(char const * prefix);
