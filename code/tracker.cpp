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

/* $Header: /CounterStrike/TRACKER.CPP 1     3/03/97 10:26a Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : TRACKER.CPP                                                  *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : 06/14/96                                                     *
 *                                                                                             *
 *                  Last Update : June 14, 1996 [JLB]                                          *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 *   Detach_This_From_All -- Detaches this object from all others.                             *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "always.h"

#include "tracker.h"
#include "perfstat.h"
#include "referrers.h"
#include "savestream.h"

#include "_kamikaze.h"
#include "_logic.h"
#include "_map.h"
#include "_rules.h"
#include "_tactica.h"
#include "abstract.h"
#include "particle.h"
#include "terrain.h"
#include "globals.h"
#include "dbgprint.h"
#include "super.h"
#include "bullet.h"
#include "bullettype.h"
#include "alphashp.h"
#include "anim.h"
#include "animtype.h"
#include "aircraft.h"
#include "building.h"
#include "infantry.h"
#include "isotype.h"
#include "lstorm.h"
#include "object.h"
#include "parasite.h"
#include "partsys.h"
#include "psydom.h"
#include "radsite.h"
#include "rules.h"
#include "tactical.h"
#include "tagtype.h"
#include "techtype.h"
#include "taction.h"
#include "tevent.h"
#include "trigtype.h"
#include "unit.h"
#include "vector.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <optional>
#include <source_location>
#include <string>
#include <typeinfo>
#include <unordered_set>
#include <vector>


DynamicVectorClass<AbstractClass *> ObjectPtrTracker;
DynamicVectorClass<AbstractClass *> AbstractTypePtrTracker;
DynamicVectorClass<AbstractClass *> TagTypePtrTracker;
DynamicVectorClass<AbstractClass *> TriggerTypePtrTracker;
DynamicVectorClass<AbstractClass *> AnimTypePtrTracker;
DynamicVectorClass<AbstractClass *> TileSetPtrTracker;
DynamicVectorClass<AbstractClass *> TagPtrTracker;
DynamicVectorClass<AbstractClass *> TriggerPtrTracker;
DynamicVectorClass<AbstractClass *> AnimPtrTracker;

// The members of AnimPtrTracker, to tell whether an animation's remembered holder still exists.
// Membership only; never walked, so the order of the addresses does not reach the game.
static std::unordered_set<AbstractClass const *> AnimHolders;
DynamicVectorClass<AbstractClass *> FactoryPtrTracker;
DynamicVectorClass<AbstractClass *> EventActionPtrTracker;
DynamicVectorClass<AbstractClass *> WaypointPathPtrTracker;
DynamicVectorClass<AbstractClass *> TeamPtrTracker;
DynamicVectorClass<AbstractClass *> HousePtrTracker;
DynamicVectorClass<AbstractClass *> NeuronPtrTracker;

DynamicVectorClass<AbstractClass *> ObjectsToDelete;


// The RTTI of the ObjectPtrTracker entry at the same index, or RTTI_NONE until a removal first reads it.
static std::vector<unsigned char> ObjectHolderRtti;


// The few holders of ObjectPtrTracker that are not of a numerous kind, in tracker order, so that the
// removal of a bullet or a particle walks these alone. The first SortedHolders entries of
// ObjectPtrTracker are sorted into the list; the newer ones are sorted in at the next removal.
struct FewHolder
{
	AbstractClass * Holder;
	RTTIType Rtti;
	unsigned long long Order;
};
static std::vector<FewHolder> FewObjectHolders;
static int SortedHolders = 0;
static unsigned ObjectHolderChanges = 0;

// The order number of the ObjectPtrTracker entry at the same index. A new entry takes the next number, so the
// numbers ascend with the index, and the place of a holder is found from its number without a walk. A particle
// system is tracked twice, by ObjectClass and by its own class; its HolderOrder is that of the first entry.
static std::vector<unsigned long long> ObjectHolderOrders;
static unsigned long long LastHolderOrder = 0;

// The order numbers of the entries taken out of ObjectPtrTracker while a removal broadcast for an object runs.
static std::vector<unsigned long long> HolderOrdersRemoved;
static int ObjectBroadcastDepth = 0;


bool Is_Numerous_Kind(RTTIType rtti)
{
	switch (rtti) {
		case RTTI_UNIT:
		case RTTI_INFANTRY:
		case RTTI_AIRCRAFT:
		case RTTI_BUILDING:
		case RTTI_TERRAIN:
		case RTTI_PARTICLE:
		case RTTI_BULLET:
		case RTTI_ANIM:
			return(true);
		default:
			return(false);
	}
}


void Track_Object_Holder(AbstractClass * holder)
{
	if (ObjectPtrTracker.Add(holder)) {
		ObjectHolderRtti.push_back(RTTI_NONE);
		ObjectHolderOrders.push_back(++LastHolderOrder);
		if (holder->HolderOrder == 0) {
			holder->HolderOrder = LastHolderOrder;
		}
		ObjectHolderChanges++;
	}
}


// The index of the first ObjectPtrTracker entry with this order number or a later one.
static int Index_Of_Holder_Order(unsigned long long order)
{
	return((int)(std::lower_bound(ObjectHolderOrders.begin(), ObjectHolderOrders.end(), order) - ObjectHolderOrders.begin()));
}


// The index of the holder's first entry in ObjectPtrTracker, or -1.
static int Object_Holder_Index(AbstractClass const * holder)
{
	if (holder->HolderOrder == 0) {
		// The second entry of a holder that was tracked twice, after its first one went.
		return(ObjectPtrTracker.ID(const_cast<AbstractClass *>(holder)));
	}
	int const index = Index_Of_Holder_Order(holder->HolderOrder);
	return(index < ObjectPtrTracker.Count() && ObjectHolderOrders[index] == holder->HolderOrder ? index : -1);
}


void Untrack_Object_Holder(AbstractClass * holder)
{
	Forget_Referrers(holder);
	int const index = Object_Holder_Index(holder);
	holder->HolderOrder = 0;
	if (index != -1 && ObjectPtrTracker.Delete_Index(index)) {
		unsigned long long const order = ObjectHolderOrders[index];
		if (index < SortedHolders) {
			SortedHolders--;
			std::erase_if(FewObjectHolders, [order](FewHolder const & few) { return(few.Order == order); });
		}
		if (ObjectBroadcastDepth > 0) {
			HolderOrdersRemoved.push_back(order);
		}
		ObjectHolderRtti.erase(ObjectHolderRtti.begin() + index);
		ObjectHolderOrders.erase(ObjectHolderOrders.begin() + index);
		ObjectHolderChanges++;
	}
}


// Read when a removal needs it rather than when the holder is tracked, because a holder is tracked
// before its own constructor has run.
static RTTIType Object_Holder_Rtti(int index)
{
	if (ObjectHolderRtti[index] == RTTI_NONE) {
		ObjectHolderRtti[index] = (unsigned char)ObjectPtrTracker[index]->RTTI;
	}
	return((RTTIType)ObjectHolderRtti[index]);
}


// Returns false while a holder whose constructor has not set its kind yet is left unsorted.
static bool Sort_New_Object_Holders(void)
{
	for (; SortedHolders < ObjectPtrTracker.Count(); SortedHolders++) {
		RTTIType const rtti = Object_Holder_Rtti(SortedHolders);
		if (rtti == RTTI_NONE) {
			return(false);
		}
		if (!Is_Numerous_Kind(rtti)) {
			FewObjectHolders.push_back({ObjectPtrTracker[SortedHolders], rtti, ObjectHolderOrders[SortedHolders]});
		}
	}
	return(true);
}


static void Count_Detach(AbstractClass const * target)
{
	Perf_Count(PERF_COUNT_DETACH_CALLS);
	int visits = 0;
	if (target->RTTI == RTTI_HOUSE) visits = HousePtrTracker.Count();
	else if (target->RTTI == RTTI_ANIM) visits = !((AnimClass const *)target)->IsHeld ? 0 : (((AnimClass const *)target)->IsHeldByMany ? AnimPtrTracker.Count() : 1);
	// The visits of an object's removal are counted as it makes them.
	Perf_Count(PERF_COUNT_DETACH_VISITS, visits);
	switch ((RTTIType)target->RTTI) {
		case RTTI_BULLET: Perf_Count(PERF_COUNT_DETACH_BULLET); break;
		case RTTI_ANIM: Perf_Count(PERF_COUNT_DETACH_ANIM); break;
		case RTTI_PARTICLE:
		case RTTI_PARTICLESYSTEM: Perf_Count(PERF_COUNT_DETACH_PARTICLE); break;
		case RTTI_UNIT:
		case RTTI_INFANTRY:
		case RTTI_AIRCRAFT:
		case RTTI_BUILDING: Perf_Count(PERF_COUNT_DETACH_TECHNO); break;
		default: Perf_Count(PERF_COUNT_DETACH_OTHER); break;
	}
}

// OPENYR_DETACH_CHECK=1 visits every holder a removal skips as well, and logs any holder whose
// bytes the visit changed: a store of an animation pointer that does not go through
// AnimClass::Held, or a holder kind Holder_Cannot_Name is wrong about. OPENYR_DETACH_CHECK=2 also
// stops the game there, so that a test run fails.
static int DetachCheckLevel = -1;

static bool Detach_Is_Checked(void)
{
	if (DetachCheckLevel < 0) {
		char const * value = std::getenv("OPENYR_DETACH_CHECK");
		DetachCheckLevel = (value != NULL && (value[0] == '1' || value[0] == '2')) ? value[0] - '0' : 0;
	}
	return(DetachCheckLevel > 0);
}


static void Detach_Check_Failed(void)
{
	if (DetachCheckLevel == 2) {
		std::abort();
	}
}


static size_t Anim_Holder_Size(AbstractClass const * holder)
{
	switch ((RTTIType)holder->RTTI) {
		case RTTI_BUILDING: return(sizeof(BuildingClass));
		case RTTI_BULLET: return(sizeof(BulletClass));
		case RTTI_SUPERWEAPON: return(sizeof(SuperClass));
		// A unit, soldier or aircraft with an attached effect holds its status animations.
		default: return(Skipped_Holder_Size(holder));
	}
}


void Track_Anim_Holder(AbstractClass * holder)
{
	if (AnimHolders.insert(holder).second) {
		AnimPtrTracker.Add(holder);
	}
}


void Untrack_Anim_Holder(AbstractClass * holder)
{
	if (AnimHolders.erase(holder) != 0) {
		AnimPtrTracker.Delete(holder);
	}
}


// The offset of the first byte the last Detach_Changes_Holder call found changed.
static int LastChangedOffset = 0;

// Detaches target from holder and returns whether that changed any of the holder's first size bytes. A size of 0,
// for a holder of unknown size, counts as a change.
static bool Detach_Changes_Holder(AbstractClass * holder, size_t size, AbstractClass const * target, bool all)
{
	static std::vector<unsigned char> before;
	before.assign((unsigned char const *)holder, (unsigned char const *)holder + size);
	holder->Detach(target, all);
	if (size == 0) {
		return(true);
	}
	unsigned char const * const now = (unsigned char const *)holder;
	LastChangedOffset = (int)(std::mismatch(before.begin(), before.end(), now).first - before.begin());
	return(LastChangedOffset != (int)size);
}


// The check for the holders an animation's removal skipped; `visited` is the one holder that was not skipped.
static void Check_Unheld_Anim(AbstractClass const * target, bool all, AbstractClass const * visited)
{
	static long long checks = 0;
	static long long differences = 0;
	for (int index = 0; index < AnimPtrTracker.Count(); index++) {
		AbstractClass * holder = AnimPtrTracker[index];
		if (holder == visited) {
			continue;
		}
		size_t const size = Anim_Holder_Size(holder);
		checks++;
		if (Detach_Changes_Holder(holder, size, target, all)) {
			differences++;
			DebugString("DETACH CHECK DIFFERENCE frame %d holder rtti %d size %d\n", Frame, (int)holder->RTTI, (int)size);
			Detach_Check_Failed();
		}
	}
	if (checks / 5000000 != (checks - AnimPtrTracker.Count()) / 5000000) {
		DebugString("DETACH CHECK %lld visits, %lld differences\n", checks, differences);
	}
}


// True for a kind of holder that has no member that can point at the object being removed, so its
// Detach would change nothing.
// An animation names only an object it stored (ObjectClass::IsNamedByAnim). A particle names no
// object: it occupies no cell, so its Next stays null.
// A particle is named only by its particle system.
// A bullet is named by an animation, by a particle system, a wave or an alpha shape. Units, infantry, aircraft and buildings only name what they can target, follow or carry,
// which is never a bullet or a particle, except that an interceptor targets an interceptable bullet
// and its shot names that bullet.
static bool Holder_Cannot_Name(RTTIType holder, RTTIType removed, bool interceptable, bool anim_names)
{
	if (holder == RTTI_ANIM) {
		return(!anim_names);
	}
	if (holder == RTTI_PARTICLE) {
		return(true);
	}
	if (removed != RTTI_BULLET && removed != RTTI_PARTICLE) {
		return(false);
	}
	if (interceptable) {
		return(holder == RTTI_TERRAIN);
	}
	switch (holder) {
		case RTTI_UNIT:
		case RTTI_INFANTRY:
		case RTTI_AIRCRAFT:
		case RTTI_BUILDING:
		case RTTI_TERRAIN:
		case RTTI_BULLET:
			return(true);
		default:
			return(false);
	}
}


size_t Skipped_Holder_Size(AbstractClass const * holder)
{
	switch ((RTTIType)holder->RTTI) {
		case RTTI_UNIT: return(sizeof(UnitClass));
		case RTTI_INFANTRY: return(sizeof(InfantryClass));
		case RTTI_AIRCRAFT: return(sizeof(AircraftClass));
		case RTTI_BUILDING: return(sizeof(BuildingClass));
		case RTTI_TERRAIN: return(sizeof(TerrainClass));
		case RTTI_PARTICLE: return(sizeof(ParticleClass));
		case RTTI_PARTICLESYSTEM: return(sizeof(ParticleSystemClass));
		case RTTI_BULLET: return(sizeof(BulletClass));
		case RTTI_ANIM: return(sizeof(AnimClass));
		case RTTI_EVENT: return(sizeof(TEventClass));
		case RTTI_ACTION: return(sizeof(TActionClass));
		case RTTI_TRIGGERTYPE: return(sizeof(TriggerTypeClass));
		case RTTI_TAGTYPE: return(sizeof(TagTypeClass));
		case RTTI_ANIMTYPE: return(sizeof(AnimTypeClass));
		case RTTI_ISOTILETYPE: return(sizeof(IsometricTileTypeClass));
		default: return(0);
	}
}


// True for a removed bullet that an interceptor may have targeted: TechnoClass::Interceptor_AI picks
// only bullets of an interceptable type.
static bool Is_Interceptable_Bullet(AbstractClass const * target)
{
	if (target->RTTI != RTTI_BULLET || !TechnoTypeClass::InterceptorsExist) {
		return(false);
	}
	BulletTypeClass const * type = ((BulletClass const *)target)->Class;
	return(type == NULL || type->Is_Interceptable());
}


// The types kept out of AbstractTypePtrTracker, each list with the kinds of removed type for which its members'
// Detach can change anything. They are the most numerous types on a large mission.
struct NarrowTypeList
{
	DynamicVectorClass<AbstractClass *> * Holders;
	RTTIType Names[2];
};

static NarrowTypeList const NarrowTypeLists[] = {
	{&TagTypePtrTracker, {RTTI_TRIGGERTYPE, RTTI_TRIGGERTYPE}},
	{&TriggerTypePtrTracker, {RTTI_TRIGGERTYPE, RTTI_TRIGGERTYPE}},
	{&AnimTypePtrTracker, {RTTI_ANIMTYPE, RTTI_WEAPONTYPE}},
	{&TileSetPtrTracker, {RTTI_ISOTILETYPE, RTTI_ANIMTYPE}},
};


// While a TypeTeardown exists: the team, trigger and tag types that some trigger event or action named when it began.
static std::unordered_set<AbstractClass const *> const * TypesNamedByTriggerParts = NULL;

// Each teardown owns its set: a function-local static set is already destroyed when Prog_End runs at exit.
TypeTeardown::TypeTeardown(void)
{
	std::unordered_set<AbstractClass const *> * named = new std::unordered_set<AbstractClass const *>;
	for (int index = 0; index < EventActionPtrTracker.Count(); index++) {
		AbstractClass const * holder = EventActionPtrTracker[index];
		if (holder->RTTI == RTTI_EVENT) {
			named->insert(((TEventClass const *)holder)->Team);
		} else if (holder->RTTI == RTTI_ACTION) {
			TActionClass const * action = (TActionClass const *)holder;
			named->insert(action->Team);
			named->insert(action->Trigger);
			named->insert(action->Tag);
		}
	}
	TypesNamedByTriggerParts = named;
}


TypeTeardown::~TypeTeardown(void)
{
	delete TypesNamedByTriggerParts;
	TypesNamedByTriggerParts = NULL;
}


static int ObjectTeardownDepth = 0;

ObjectTeardown::ObjectTeardown(void)
{
	ObjectTeardownDepth++;
}


ObjectTeardown::~ObjectTeardown(void)
{
	if (--ObjectTeardownDepth == 0 && ObjectPtrTracker.Count() == 0) {
		Referrers_Cleared();
	}
}


bool ObjectTeardown::Is_Active(void)
{
	return(ObjectTeardownDepth > 0);
}


static bool Trigger_Parts_May_Name(AbstractClass const * target)
{
	return(TypesNamedByTriggerParts == NULL || TypesNamedByTriggerParts->count(target) != 0);
}


// True for a trigger event or action that can point at a removed type of this kind: an event names a team type,
// an action a team, trigger or tag type.
static bool Trigger_Part_Can_Name(AbstractClass const * holder, RTTIType removed)
{
	if (removed == RTTI_TEAMTYPE) {
		return(true);
	}
	return(holder->RTTI == RTTI_ACTION && (removed == RTTI_TRIGGERTYPE || removed == RTTI_TAGTYPE));
}


static AbstractClass const * TriggerListOwner = NULL;

TriggerListTeardown::TriggerListTeardown(AbstractClass const * owner) :
	Previous(TriggerListOwner)
{
	TriggerListOwner = owner;
}


TriggerListTeardown::~TriggerListTeardown(void)
{
	TriggerListOwner = Previous;
}


// The check for a holder a removal skipped: visits it after all and logs it if the visit changed its bytes.
static void Check_Skipped_Holder(AbstractClass * holder, AbstractClass const * target, bool all)
{
	static long long checks = 0;
	static long long differences = 0;
	checks++;
	if (Detach_Changes_Holder(holder, Skipped_Holder_Size(holder), target, all)) {
		differences++;
		DebugString("DETACH CHECK DIFFERENCE frame %d holder rtti %d target rtti %d\n", Frame, (int)holder->RTTI, (int)target->RTTI);
		Detach_Check_Failed();
	}
	if (checks % 5000000 == 0) {
		DebugString("DETACH CHECK objects %lld visits, %lld differences\n", checks, differences);
	}
}


// The check for an event or action that a trigger type deletes with its lists: visits every other holder.
static void Check_Trigger_List_Teardown(AbstractClass const * target, bool all)
{
	for (int index = 0; index < EventActionPtrTracker.Count(); index++) {
		AbstractClass * holder = EventActionPtrTracker[index];
		if (holder != TriggerListOwner) {
			Check_Skipped_Holder(holder, target, all);
		}
	}
}


// The check that the short holder list is ObjectPtrTracker without the numerous kinds, in the same order, and
// that the order numbers ascend and lead from each holder back to its entry.
static void Check_Few_Object_Holders(void)
{
	std::size_t few = 0;
	bool same = (int)ObjectHolderOrders.size() == ObjectPtrTracker.Count();
	for (int index = 0; same && index < ObjectPtrTracker.Count(); index++) {
		RTTIType const rtti = Object_Holder_Rtti(index);
		if (rtti != (RTTIType)ObjectPtrTracker[index]->RTTI) {
			same = false;
		}
		if (index > 0 && ObjectHolderOrders[index] <= ObjectHolderOrders[index - 1]) {
			same = false;
		}
		if (!Is_Numerous_Kind(rtti)) {
			same = same && few < FewObjectHolders.size() && FewObjectHolders[few].Holder == ObjectPtrTracker[index] && FewObjectHolders[few].Rtti == rtti
				&& FewObjectHolders[few].Order == ObjectHolderOrders[index];
			few++;
		} else if (ObjectPtrTracker[index]->HolderOrder != ObjectHolderOrders[index] || Object_Holder_Index(ObjectPtrTracker[index]) != index) {
			same = false;
		}
	}
	if (!same || few != FewObjectHolders.size()) {
		DebugString("DETACH CHECK DIFFERENCE frame %d short holder list\n", Frame);
		Detach_Check_Failed();
	}
}


// The referrer list check: what a removal broadcast changes, compared with the list of the object removed.
// Index 0 counts the broadcasts that keep friendly pointers (a cloak), index 1 the full removals.
struct ListCheckTotals
{
	long long Broadcasts = 0;
	// Visits to units, soldiers, aircraft, buildings, bullets, animations, terrain and particles.
	long long WalkVisits = 0;
	long long ListVisits = 0;
	long long Changed = 0;
	long long Missed = 0;
	long long Stale = 0;
};
static ListCheckTotals ListTotals[2];
static long long ListCheckBroadcasts = 0;
static int ListCheckDeepInterval = 1;

// The Serialize call of each member that pointed at the removed object, as "file:line", with a count.
static std::map<std::string, long long> MissedMembers;
static std::map<std::string, long long> UnlistedMembers;

// The audits, made every LIST_AUDIT_FRAMES frames and by Detach_Lists_Report: the pointers they read and those
// whose holder was not listed.
static constexpr int LIST_AUDIT_FRAMES = 256;
static long long AuditPointers = 0;
static long long AuditUnlisted = 0;
static std::map<std::string, long long> AuditMembers;
static std::string Member_Name(std::source_location const & where);


class ListCheck
{
	public:
		ListCheck(AbstractClass const * target, bool all);
		~ListCheck(void);
		ListCheck(ListCheck const &) = delete;
		ListCheck & operator=(ListCheck const &) = delete;

		// Detaches the target from the holder and compares the result with the list. `visited` is false for a holder
		// the walk skips.
		void Visit(AbstractClass * holder, bool visited);

	private:
		static void Note_Pointer(void * context, AbstractClass const * pointee, std::source_location const & where);
		void Take_Image(AbstractClass * holder, std::vector<unsigned char> & image, bool note_names);

		AbstractClass const * Target;
		bool All;
		bool IsDeep;
		ListCheckTotals & Totals;
		std::vector<AbstractClass const *> Listed;
		std::size_t ListedSeen = 0;
		std::vector<std::string> Names;
};


ListCheck::ListCheck(AbstractClass const * target, bool all) :
	Target(target),
	All(all),
	IsDeep(ListCheckBroadcasts++ % ListCheckDeepInterval == 0),
	Totals(ListTotals[all ? 1 : 0])
{
	if (std::vector<ReferrerEntry> const * list = Referrers_Of(target)) {
		for (ReferrerEntry const & entry : *list) {
			if (Is_Numerous_Kind((RTTIType)entry.Holder->RTTI) && entry.Holder->RTTI != RTTI_PARTICLE) {
				Listed.push_back(entry.Holder);
			}
		}
	}
	Totals.Broadcasts++;
	Totals.ListVisits += (long long)Listed.size();
}


ListCheck::~ListCheck(void)
{
	if (ListedSeen != Listed.size()) {
		Totals.Stale += (long long)(Listed.size() - ListedSeen);
		DebugString("DETACH LISTS STALE frame %d target rtti %d: %d listed holders are not tracked\n", Frame, (int)Target->RTTI, (int)(Listed.size() - ListedSeen));
		Detach_Check_Failed();
	}
}


void ListCheck::Note_Pointer(void * context, AbstractClass const * pointee, std::source_location const & where)
{
	ListCheck * check = (ListCheck *)context;
	if (pointee == check->Target) {
		check->Names.push_back(Member_Name(where));
	}
}


void ListCheck::Take_Image(AbstractClass * holder, std::vector<unsigned char> & image, bool note_names)
{
	image.clear();
	SaveStreamClass stream(image, SaveStreamClass::MODE_SAVE);
	stream.Visit_Pointers(note_names ? &Note_Pointer : [](void *, AbstractClass const *, std::source_location const &) {}, this);
	holder->Serialize(stream);
}


void ListCheck::Visit(AbstractClass * holder, bool visited)
{
	static std::vector<unsigned char> before;
	static std::vector<unsigned char> after;
	static int logged = 0;

	// The lists are read as the broadcast reads them: a holder counts as listed if it is on the list when its turn comes.
	std::vector<ReferrerEntry> const * const list = Referrers_Of(Target);
	bool const listed = list != NULL && std::any_of(list->begin(), list->end(), [holder](ReferrerEntry const & e) { return(e.Holder == holder); });
	Names.clear();
	if (IsDeep) {
		Take_Image(holder, before, true);
	}
	bool changed = Detach_Changes_Holder(holder, Skipped_Holder_Size(holder), Target, All);
	if (IsDeep && !changed) {
		Take_Image(holder, after, false);
		changed = before != after;
	}

	ListedSeen += std::find(Listed.begin(), Listed.end(), holder) != Listed.end();
	Totals.WalkVisits += visited;
	Totals.Changed += changed;

	if (changed && !visited) {
		DebugString("DETACH CHECK DIFFERENCE frame %d holder rtti %d target rtti %d\n", Frame, (int)holder->RTTI, (int)Target->RTTI);
		Detach_Check_Failed();
	}
	if (changed && !listed) {
		Totals.Missed++;
		std::string members;
		for (std::string const & name : Names) {
			MissedMembers[name]++;
			members += " " + name;
		}
		if (Names.empty()) {
			MissedMembers[(IsDeep ? "(no serialized member) rtti " : "(members not read) rtti ") + std::to_string((int)holder->RTTI) + " offset " + std::to_string(LastChangedOffset)]++;
		}
		if (logged++ < 40) {
			DebugString("DETACH LISTS MISSED frame %d all %d holder rtti %d target rtti %d members%s\n", Frame, (int)All, (int)holder->RTTI, (int)Target->RTTI, members.c_str());
		}
		Detach_Check_Failed();
	} else if (!listed) {
		for (std::string const & name : Names) {
			UnlistedMembers[name]++;
		}
	}
}


// An object that is being removed, with what decides which holders its broadcast visits.
struct ObjectRemoval
{
	AbstractClass const * Target;
	bool All;
	RTTIType Removed;
	bool IsInterceptable;
	bool IsNamedByAnim;
	// The one particle system that holds a removed particle, or NULL.
	AbstractClass const * OnlySystem;

	bool Visits(AbstractClass const * holder, RTTIType holder_rtti) const
	{
		bool const other_system = OnlySystem != NULL && holder_rtti == RTTI_PARTICLESYSTEM && holder != OnlySystem;
		return(!other_system && !Holder_Cannot_Name(holder_rtti, Removed, IsInterceptable, IsNamedByAnim));
	}
};


// The index the walk is at after a visit that added or removed holders: that of the entry it visited, which had
// this order number, before the visit. `removed` is the size of HolderOrdersRemoved before the visit. Every entry
// taken out before the visited one moved it down a place.
static int Walk_Index_After_Visit(unsigned long long order, std::size_t removed)
{
	int const index = Index_Of_Holder_Order(order);
	return(index + (int)std::count_if(HolderOrdersRemoved.begin() + removed, HolderOrdersRemoved.end(), [order](unsigned long long gone) { return(gone < order); }));
}


// The visits of a checked walk that added or removed holders. Each compared Walk_Index_After_Visit with the walk's index.
static long long WalkIndexChecks = 0;


// The walk: tells every holder from the ObjectPtrTracker entry `from` on of the removal. Returns the visits made.
static int Walk_Object_Holders(ObjectRemoval const & removal, int from, bool checked, ListCheck * list_check)
{
	int visits = 0;
	for (int index = from; index < ObjectPtrTracker.Count(); index++) {
		AbstractClass * const holder = ObjectPtrTracker[index];
		RTTIType const holder_rtti = Object_Holder_Rtti(index);
		bool const visited = removal.Visits(holder, holder_rtti);
		unsigned const changes = ObjectHolderChanges;
		std::size_t const removed = HolderOrdersRemoved.size();
		unsigned long long const order = ObjectHolderOrders[index];
		if (list_check != NULL && Is_Numerous_Kind(holder_rtti) && holder_rtti != RTTI_PARTICLE && holder != removal.Target) {
			visits += visited;
			list_check->Visit(holder, visited);
		} else if (visited) {
			visits++;
			holder->Detach(removal.Target, removal.All);
		} else if (checked) {
			Check_Skipped_Holder(holder, removal.Target, removal.All);
		}
		if (checked && changes != ObjectHolderChanges) {
			WalkIndexChecks++;
			if (Walk_Index_After_Visit(order, removed) != index) {
				DebugString("DETACH CHECK DIFFERENCE frame %d walk index %d worked out as %d\n", Frame, index, Walk_Index_After_Visit(order, removed));
				Detach_Check_Failed();
			}
		}
	}
	return(visits);
}


// The broadcasts the lists drove, the visits they made, those of them to a listed holder or the object itself, and
// the broadcasts the walk finished because a visit added or removed a holder.
static long long ListDrivenBroadcasts = 0;
static long long ListDrivenVisits = 0;
static long long ListDrivenListedVisits = 0;
static long long ListDrivenFinishedByWalk = 0;


// The holder of a numerous kind that names the object on its referrer list, or the object itself, whose entry
// comes first in ObjectPtrTracker after the place `after`. The list is read again for every holder, because the
// visit before may have changed it.
static AbstractClass * Next_Listed_Holder(AbstractClass const * target, unsigned long long after)
{
	AbstractClass const * next = NULL;
	auto const consider = [&](AbstractClass const * holder) {
		if (holder->HolderOrder > after && (next == NULL || holder->HolderOrder < next->HolderOrder) && Is_Numerous_Kind((RTTIType)holder->RTTI)) {
			next = holder;
		}
	};
	consider(target);
	if (std::vector<ReferrerEntry> const * list = Referrers_Of(target)) {
		for (ReferrerEntry const & entry : *list) {
			consider(entry.Holder);
		}
	}
	return(const_cast<AbstractClass *>(next));
}


// The removal broadcast without the walk: tells the few holders of the other kinds, the listed holders of the
// numerous kinds and the object itself, in the order of their ObjectPtrTracker entries, which is the order the
// walk tells them in. A holder that is not listed holds no pointer to the object, so the walk's visit to it
// changes nothing. If a visit adds or removes a holder, the walk finishes the broadcast from the entry it would
// visit next. Returns the visits made.
static int Detach_Listed_Holders(ObjectRemoval const & removal)
{
	int visits = 0;
	std::size_t few = 0;
	unsigned long long last = 0;
	ListDrivenBroadcasts++;
	for (;;) {
		AbstractClass * holder = Next_Listed_Holder(removal.Target, last);
		RTTIType holder_rtti = holder != NULL ? (RTTIType)holder->RTTI : RTTI_NONE;
		unsigned long long order = holder != NULL ? holder->HolderOrder : 0;
		bool is_listed = holder != NULL;
		if (few < FewObjectHolders.size() && (holder == NULL || FewObjectHolders[few].Order < order)) {
			holder = FewObjectHolders[few].Holder;
			holder_rtti = FewObjectHolders[few].Rtti;
			order = FewObjectHolders[few].Order;
			is_listed = false;
			few++;
		}
		if (holder == NULL) {
			break;
		}
		last = order;
		if (!removal.Visits(holder, holder_rtti)) {
			continue;
		}

		unsigned const changes = ObjectHolderChanges;
		std::size_t const removed = HolderOrdersRemoved.size();
		visits++;
		ListDrivenListedVisits += is_listed;
		holder->Detach(removal.Target, removal.All);
		if (changes != ObjectHolderChanges) {
			ListDrivenFinishedByWalk++;
			visits += Walk_Object_Holders(removal, Walk_Index_After_Visit(order, removed) + 1, false, NULL);
			break;
		}
	}
	ListDrivenVisits += visits;
	return(visits);
}


// Counts the removal broadcasts for objects that are running, one inside another when a visit removes an object.
class ObjectBroadcast
{
	public:
		ObjectBroadcast(void) { ObjectBroadcastDepth++; }
		~ObjectBroadcast(void)
		{
			if (--ObjectBroadcastDepth == 0) {
				HolderOrdersRemoved.clear();
			}
		}
		ObjectBroadcast(ObjectBroadcast const &) = delete;
		ObjectBroadcast & operator=(ObjectBroadcast const &) = delete;
};


int Detach_Check_Level(void)
{
	Detach_Is_Checked();
	return(DetachCheckLevel);
}


static void Write_Lists_Report(void (*print)(char const * line, void * context), void * context, char const * prefix)
{
	char line[512];
	char const * const kinds[2] = {"cloak", "removal"};
	for (int kind = 0; kind < 2; kind++) {
		ListCheckTotals const & totals = ListTotals[kind];
		double const saved = totals.WalkVisits > 0 ? 100.0 * (double)(totals.WalkVisits - totals.ListVisits) / (double)totals.WalkVisits : 0.0;
		std::snprintf(line, sizeof(line), "%sdetach lists %s: %lld broadcasts, %lld walk visits, %lld list visits (%.1f%% saved), %lld changed, %lld missed, %lld stale\n",
			prefix, kinds[kind], totals.Broadcasts, totals.WalkVisits, totals.ListVisits, saved, totals.Changed, totals.Missed, totals.Stale);
		print(line, context);
	}
	for (auto const & [name, count] : MissedMembers) {
		std::snprintf(line, sizeof(line), "%sdetach lists missed member %s: %lld\n", prefix, name.c_str(), count);
		print(line, context);
	}
	std::snprintf(line, sizeof(line), "%sdetach lists audits: %lld pointers, %lld unlisted\n", prefix, AuditPointers, AuditUnlisted);
	print(line, context);
	long long keeping_calls = 0;
	double keeping_ms = 0.0;
	if (Referrer_Keeping_Cost(keeping_calls, keeping_ms)) {
		std::snprintf(line, sizeof(line), "%sdetach lists keeping: %lld calls, %.1f ms, frame %d\n", prefix, keeping_calls, keeping_ms, Frame);
		print(line, context);
		// The holders every broadcast still visits, by kind.
		std::map<int, int> few_kinds;
		for (FewHolder const & few : FewObjectHolders) {
			few_kinds[(int)few.Rtti]++;
		}
		std::string kinds;
		for (auto const & [rtti, count] : few_kinds) {
			kinds += " rtti " + std::to_string(rtti) + ": " + std::to_string(count) + ",";
		}
		std::snprintf(line, sizeof(line), "%sdetach lists short holder list: %d holders,%s\n", prefix, (int)FewObjectHolders.size(), kinds.c_str());
		print(line, context);
	}
	std::snprintf(line, sizeof(line), "%sdetach lists drove %lld broadcasts with %lld visits, %lld to listed holders; the walk finished %lld; %lld walk index checks\n", prefix, ListDrivenBroadcasts, ListDrivenVisits, ListDrivenListedVisits, ListDrivenFinishedByWalk, WalkIndexChecks);
	print(line, context);
	for (auto const & [name, count] : AuditMembers) {
		std::snprintf(line, sizeof(line), "%sdetach lists audit unlisted member %s: %lld\n", prefix, name.c_str(), count);
		print(line, context);
	}
	for (auto const & [name, count] : UnlistedMembers) {
		std::snprintf(line, sizeof(line), "%sdetach lists unlisted member %s: %lld\n", prefix, name.c_str(), count);
		print(line, context);
	}
}


static std::string Member_Name(std::source_location const & where)
{
	std::string const file = where.file_name();
	return(file.substr(file.find_last_of("\\/") + 1) + ":" + std::to_string(where.line()));
}


// Compares the lists with every pointer the holders store. `skip` is an object in the middle of its removal.
static void Audit_Lists(AbstractClass const * skip)
{
	long long unlisted = 0;
	AuditPointers += Audit_Referrers([](std::source_location const & where, void * context) {
		++*(long long *)context;
		AuditMembers[Member_Name(where)]++;
	}, &unlisted, skip);
	if (unlisted != 0) {
		AuditUnlisted += unlisted;
		DebugString("DETACH LISTS UNLISTED frame %d: %lld stored pointers\n", Frame, unlisted);
		Detach_Check_Failed();
	}
}


void Detach_Lists_Report(char const * prefix)
{
	if (AreReferrersKept) {
		Audit_Lists(NULL);
	}
	Write_Lists_Report([](char const * line, void *) { DebugString("%s", line); }, NULL, prefix);
}


// With OPENYR_DETACH_CHECK_LOG set, the totals of the run are added to that file when the game ends.
static void Append_Lists_Report_At_Exit(void)
{
	char const * path = std::getenv("OPENYR_DETACH_CHECK_LOG");
	std::FILE * file = path != NULL ? std::fopen(path, "a") : NULL;
	if (file != NULL) {
		std::fprintf(file, "run %s\n", GetCommandLineA());
		Write_Lists_Report([](char const * line, void * context) { std::fputs(line, (std::FILE *)context); }, file, "");
		std::fclose(file);
	}
}


void Detach_Lists_Enable(void)
{
	static bool enabled = false;
	if (enabled) {
		return;
	}
	enabled = true;
	Detach_Is_Checked();
	if (DetachCheckLevel == 0) {
		DetachCheckLevel = 1;
	}
	char const * deep = std::getenv("OPENYR_DETACH_CHECK_DEEP");
	ListCheckDeepInterval = std::max(1, deep != NULL ? std::atoi(deep) : 1);
	std::atexit(Append_Lists_Report_At_Exit);
	Keep_Referrers();
}


/***********************************************************************************************
 * Detach_This_From_All -- Detaches this object from all others.                               *
 *                                                                                             *
 *    This routine sweeps through all game objects and makes sure that it is no longer         *
 *    referenced by them. Typically, this is called in preparation for the object's death      *
 *    or limbo state.                                                                          *
 *                                                                                             *
 * INPUT:   target   -- This object expressed as a target number.                              *
 *                                                                                             *
 *          all      -- Is this object really in truly being removed from the game? The        *
 *                      answer would be false if the target was actually a stealth             *
 *                      tank that is cloaking. In such a case, the object should be removed    *
 *                      from all non-friendly tracking systems, but otherwise left alone.      *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/08/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void Detach_This_From_All(AbstractClass const * target, bool all)
{
	int index = 0;
	PerfScope detach_scope(PERF_FRAME_DETACH);
	if (Perf_Enabled) Count_Detach(target);

	if (Map.PendingObjectPtr == target) {
		Map.PendingObjectPtr = NULL;
	}

	if (Map.PendingObject == target) {
		Map.PendingObject = NULL;
		Map.Set_Cursor_Shape(NULL);
	}

	if (Map.HoverObject == target) {
		Map.HoverObject = NULL;
	}

	if (target->RTTI == RTTI_PARTICLESYSTEM && target == GasSystem) {
		GasSystem = NULL;
	}

	RadSiteClass::Detach_All(target);

	if (target->RTTI == RTTI_HOUSE) {
		LightningStormClass::Detach(target);
		PsychicDominatorClass::Detach(target);
		for (index = 0; index < HousePtrTracker.Count(); index++) {
			HousePtrTracker[index]->Detach(target, all);
		}
		Logic.Detach(target, all);
		/*
		 * nothing else needs to be done
		 */
		return;
	}

	if (target->RTTI == RTTI_ANIM) {
		LightningStormClass::Detach(target);
		PsychicDominatorClass::Detach(target);
		// Only an animation that a building, a bullet or a super weapon has stored can be named by one
		// of them, and one stored by a single object only by that object, if it still exists.
		AnimClass const * anim = (AnimClass const *)target;
		if (anim->IsHeld && anim->IsHeldByMany) {
			for (index = 0; index < AnimPtrTracker.Count(); index++) {
				AnimPtrTracker[index]->Detach(target, all);
			}
		} else {
			AbstractClass const * holder = NULL;
			if (anim->IsHeld && AnimHolders.find(anim->HeldBy) != AnimHolders.end()) {
				holder = anim->HeldBy;
				const_cast<AbstractClass *>(holder)->Detach(target, all);
			}
			if (Detach_Is_Checked()) {
				Check_Unheld_Anim(target, all, holder);
			}
		}

		// An animation with an alpha image owns a light shape the tracker does not list.
		if (anim->Class_Of() != NULL && anim->Class_Of()->AlphaImageData != NULL) {
			AlphaShapeClass::Detach_All(target);
		}
		// A giant squid's grapple animation is held by its parasite, which the tracker does not list.
		Detach_Grapple_Holders(target);
		/*
		 * nothing else needs to be done
		 */
		return;
	}

	if (ObjectClass const * const object = target->As_ObjectClass()) {
		RTTIType const removed = (RTTIType)target->RTTI;
		bool const interceptable = Is_Interceptable_Bullet(target);
		bool const anim_names = object->IsNamedByAnim;
		// A particle is held by its own system alone; one without a system visits every system.
		AbstractClass const * const only_system = removed == RTTI_PARTICLE ? ((ParticleClass const *)target)->System : NULL;
		bool const checked = Detach_Is_Checked();
		if (checked) {
			Detach_Lists_Enable();
		}
		ObjectBroadcast const broadcast;
		int visits = 0;
		bool const all_sorted = Sort_New_Object_Holders();
		if (checked && all_sorted) {
			Check_Few_Object_Holders();
		}
		// The removal of a bullet or a particle that no numerous kind of holder can name walks the short list.
		bool const few_only = all_sorted && !checked && !anim_names && !interceptable && (removed == RTTI_BULLET || removed == RTTI_PARTICLE);
		if (few_only) {
			unsigned const changes = ObjectHolderChanges;
			for (std::size_t few = 0; few < FewObjectHolders.size(); few++) {
				FewHolder const & entry = FewObjectHolders[few];
				if (only_system == NULL || entry.Rtti != RTTI_PARTICLESYSTEM || entry.Holder == only_system) {
					visits++;
					entry.Holder->Detach(target, all);
				}
			}
			if (changes != ObjectHolderChanges) {
				DebugString("DETACH holders changed during the removal of rtti %d, frame %d\n", (int)removed, Frame);
			}
		}
		// The lists stand in for the walk over the numerous kinds, which a plain bullet or particle never takes.
		bool const numerous_walk = anim_names || interceptable || (removed != RTTI_BULLET && removed != RTTI_PARTICLE);
		std::optional<ListCheck> list_check;
		if (checked && AreReferrersKept && numerous_walk && !ObjectTeardown::Is_Active()) {
			static int audited = -1;
			if (audited != Frame / LIST_AUDIT_FRAMES) {
				audited = Frame / LIST_AUDIT_FRAMES;
				Audit_Lists(target);
			}
			list_check.emplace(target, all);
		}
		ObjectRemoval const removal{target, all, removed, interceptable, anim_names, only_system};
		if (few_only) {
			// Walked above.
		} else if (numerous_walk && all_sorted && !checked && !ObjectTeardown::Is_Active() && Referrers_Drive_Removals()) {
			visits += Detach_Listed_Holders(removal);
		} else {
			visits += Walk_Object_Holders(removal, 0, checked, list_check ? &*list_check : NULL);
		}
		Perf_Count(PERF_COUNT_DETACH_VISITS, visits);
		if (TacticalMap != NULL) {
			TacticalMap->Detach(target, true);
		}
		Logic.Detach(target, all);
		Kamikaze.Detach(target);
		/*
		 * nothing else needs to be done
		 */
		return;
	}

	if (target->As_AbstractTypeClass() != NULL) {
		RTTIType const removed = (RTTIType)target->RTTI;
		bool const checked = Detach_Is_Checked();
		for (index = 0; index < AbstractTypePtrTracker.Count(); index++) {
			AbstractTypePtrTracker[index]->Detach(target, all);
		}
		for (NarrowTypeList const & list : NarrowTypeLists) {
			bool const names = removed == list.Names[0] || removed == list.Names[1];
			if (!names && !checked) {
				continue;
			}
			for (index = 0; index < list.Holders->Count(); index++) {
				AbstractClass * holder = (*list.Holders)[index];
				if (names) {
					holder->Detach(target, all);
				} else {
					Check_Skipped_Holder(holder, target, all);
				}
			}
		}
		bool const parts_name = (removed == RTTI_TEAMTYPE || removed == RTTI_TRIGGERTYPE || removed == RTTI_TAGTYPE) && Trigger_Parts_May_Name(target);
		if (parts_name || checked) {
			for (index = 0; index < EventActionPtrTracker.Count(); index++) {
				AbstractClass * holder = EventActionPtrTracker[index];
				if (holder->RTTI == RTTI_TRIGGERTYPE) {
					continue;
				}
				if (parts_name && Trigger_Part_Can_Name(holder, removed)) {
					holder->Detach(target, all);
				} else if (checked) {
					Check_Skipped_Holder(holder, target, all);
				}
			}
		}
		Rule->Detach(target, all);
		/*
		 * nothing else needs to be done
		 */
		return;
	}

	switch ((RTTIType)target->RTTI)
	{
		case RTTI_TAG:
			for (index = 0; index < TagPtrTracker.Count(); index++) {
				TagPtrTracker[index]->Detach(target, all);
			}
			Map.Detach(target, true);
			Logic.Detach(target, all);
			break;

		case RTTI_TRIGGER:
			for (index = 0; index < TriggerPtrTracker.Count(); index++) {
				TriggerPtrTracker[index]->Detach(target, all);
			}
			break;

		case RTTI_FACTORY:
			for (index = 0; index < FactoryPtrTracker.Count(); index++) {
				FactoryPtrTracker[index]->Detach(target, all);
			}
			Map.Detach(target, true);
			break;

		case RTTI_EVENT:
		case RTTI_ACTION:
			if (TriggerListOwner != NULL) {
				if (Detach_Is_Checked()) {
					Check_Trigger_List_Teardown(target, all);
				}
				break;
			}
			for (index = 0; index < EventActionPtrTracker.Count(); index++) {
				EventActionPtrTracker[index]->Detach(target, all);
			}
			break;

		case RTTI_WAYPOINT:
			for (index = 0; index < WaypointPathPtrTracker.Count(); index++) {
				WaypointPathPtrTracker[index]->Detach(target, all);
			}
			break;

		case RTTI_TEAM:
			for (index = 0; index < TeamPtrTracker.Count(); index++) {
				TeamPtrTracker[index]->Detach(target, all);
			}
			break;

		case RTTI_NEURON:
			for (index = 0; index < NeuronPtrTracker.Count(); index++) {
				NeuronPtrTracker[index]->Detach(target, all);
			}
			break;
	}
}


/// <summary>
/// Disposes of the objects that are waiting on deferred deletion list.
/// This routine is called by the main game loop once the logic has finished with the
/// objects it destroyed. Any object that has gone inactive is taken off the list and
/// released; one that is still active is left behind for a later pass.
/// </summary>
void Process_Deferred_Deletion(void)
{
	int index = 0;
	while (index < ObjectsToDelete.Count()) {
		AbstractClass *obj = ObjectsToDelete[index];
		if (obj->Is_Inactive()) {
			while (true) {
				if (!ObjectsToDelete.Delete(obj)) {
					break;
				}
			}
			if (typeid(BuildingClass) == typeid(*obj)
			 || typeid(UnitClass) == typeid(*obj)
			 || typeid(InfantryClass) == typeid(*obj)
			 || typeid(AircraftClass) == typeid(*obj)) {
				((ObjectClass *)obj)->IsActive = true;
			}
			delete obj;
		} else {
			++index;
		}
	}
}


void Forget_Object_Holders(void)
{
	ObjectPtrTracker.Clear();
	ObjectHolderRtti.clear();
	ObjectHolderOrders.clear();
	FewObjectHolders.clear();
	HolderOrdersRemoved.clear();
	SortedHolders = 0;
	ObjectHolderChanges++;
}


static ObjectOrder::KeyType Order_Key(AbstractClass const * object)
{
	return(ObjectOrder::KeyType((int)object->RTTI, object->AbstractClass::Fetch_ID()));
}


// Calls the function with each list of objects of several kinds.
template<class Function>
static void For_Each_Mixed_List(Function function)
{
	function(Objects);
	function(Technos);
	function(Feet);
	for (DynamicVectorClass<AbstractClass *> * tracker : {&ObjectPtrTracker, &TagPtrTracker, &TriggerPtrTracker, &AnimPtrTracker,
		&FactoryPtrTracker, &TeamPtrTracker, &HousePtrTracker}) {
		function(*tracker);
	}
}


ObjectOrder Object_Order_Copy(void)
{
	ObjectOrder order;
	For_Each_Mixed_List([&order](auto const & list) {
		std::vector<ObjectOrder::KeyType> & keys = order.Lists.emplace_back();
		for (int index = 0; index < list.Count(); index++) {
			keys.push_back(Order_Key(list[index]));
		}
	});
	return(order);
}


// Entries of one key keep the order they have, and those the order does not name come last.
template<class T>
static void Put_In_Order(DynamicVectorClass<T *> & list, std::vector<ObjectOrder::KeyType> const & order)
{
	std::map<ObjectOrder::KeyType, std::vector<int>> places;
	for (int place = (int)order.size() - 1; place >= 0; place--) {
		places[order[place]].push_back(place);
	}
	std::vector<std::pair<int, T *>> entries;
	for (int index = 0; index < list.Count(); index++) {
		std::vector<int> & free = places[Order_Key(list[index])];
		entries.emplace_back(free.empty() ? (int)order.size() : free.back(), list[index]);
		if (!free.empty()) {
			free.pop_back();
		}
	}
	std::stable_sort(entries.begin(), entries.end(), [](auto const & left, auto const & right) {return(left.first < right.first);});
	for (int index = 0; index < list.Count(); index++) {
		list[index] = entries[index].second;
	}
}


void Object_Order_Put_Back(ObjectOrder const & order)
{
	std::size_t place = 0;
	For_Each_Mixed_List([&order, &place](auto & list) {
		if (place < order.Lists.size()) {
			Put_In_Order(list, order.Lists[place++]);
		}
	});

	ObjectHolderRtti.assign(ObjectPtrTracker.Count(), RTTI_NONE);
	ObjectHolderOrders.clear();
	FewObjectHolders.clear();
	SortedHolders = 0;
	for (int index = 0; index < ObjectPtrTracker.Count(); index++) {
		ObjectPtrTracker[index]->HolderOrder = 0;
	}
	for (int index = 0; index < ObjectPtrTracker.Count(); index++) {
		ObjectHolderOrders.push_back(++LastHolderOrder);
		if (ObjectPtrTracker[index]->HolderOrder == 0) {
			ObjectPtrTracker[index]->HolderOrder = LastHolderOrder;
		}
	}
	ObjectHolderChanges++;
}
