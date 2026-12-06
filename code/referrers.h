/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 ******************************************************************************/

#pragma once

#include <iterator>
#include <source_location>
#include <type_traits>
#include <vector>

class AbstractClass;

/*
 * Referrer lists: for each game object, the objects that store a pointer to it in a
 * member their Detach clears. They are derived state. Nothing saves them, the sync
 * hash leaves them out, and Rebuild_Referrers makes them again from the objects.
 *
 * The removal broadcast for an object visits the listed holders in place of every unit,
 * soldier, aircraft, building, bullet and animation (Detach_This_From_All). The walk
 * over all of them stays as a fallback: OPENYR_REFERRER_WALK=1 uses it and keeps no
 * lists, OPENYR_REFERRER_WALK=2 uses it and keeps the lists all the same, to time what
 * keeping them costs. The detach check (OPENYR_DETACH_CHECK, or the autotest step
 * detachlists on) walks too, and compares what the walk changes with the lists.
 */
extern bool AreReferrersKept;

// True when the removal broadcast may visit the listed holders in place of all of them: the lists are kept and
// whole, and no switch asks for the walk.
bool Referrers_Drive_Removals(void);

// With OPENYR_REFERRER_TIME=1, the calls that kept the lists (a changed store, or an object forgotten) and the time
// they took, clock reads included. Returns false when the switch is off.
bool Referrer_Keeping_Cost(long long & calls, double & milliseconds);

// A load stores pointers without Set_Ref. From this call until Rebuild_Referrers the lists are not whole.
void Referrers_Are_Loading(void);

// Every holder is gone, after a scenario was cleared: empties the lists, which are whole again.
void Referrers_Cleared(void);

// One holder in an object's list, with the number of its members that point at the object.
struct ReferrerEntry
{
	AbstractClass const * Holder;
	int Count;
};

void Referrer_Added(AbstractClass const * holder, AbstractClass const * pointee);
void Referrer_Removed(AbstractClass const * holder, AbstractClass const * pointee);

// Moves the entry of one stored pointer to another holder, for a member that is handed over with its value.
inline void Referrer_Moved(AbstractClass const * from, AbstractClass const * to, AbstractClass const * pointee)
{
	Referrer_Removed(from, pointee);
	Referrer_Added(to, pointee);
}

template<class L>
int List_Length(L const & list)
{
	if constexpr (requires { list.Count(); }) {
		return(list.Count());
	} else {
		return((int)std::size(list));
	}
}

// Takes out the entry of every pointer in a list the holder is about to empty.
template<class L>
void Referrers_Removed(AbstractClass const * holder, L const & list)
{
	if (AreReferrersKept) {
		for (int index = 0; index < List_Length(list); index++) {
			Referrer_Removed(holder, list[index]);
		}
	}
}

// Takes an object that is being destroyed out of every list, as a holder and as the object pointed at.
void Forget_Referrers(AbstractClass const * object);

// Starts keeping the lists, building them from the objects that exist.
void Keep_Referrers(void);

// Builds the lists again from the members every object serializes. A load calls it, because it stores pointers itself.
void Rebuild_Referrers(void);

// Counts the pointers to other objects that the holders' members store, and calls unlisted with the Serialize call of
// each one whose holder is not on the object's list. No call means every such store went through Set_Ref. Pointers
// held by or naming `skip` are left out.
long long Audit_Referrers(void (*unlisted)(std::source_location const & where, void * context), void * context, AbstractClass const * skip = NULL);

// The holders listed for an object, or NULL when there is none.
std::vector<ReferrerEntry> const * Referrers_Of(AbstractClass const * pointee);

/*
 * Stores value in a pointer member of holder that the holder's Detach clears. Every
 * such store goes through one of these, so that the referrer lists stay true.
 */
template<class T>
void Set_Ref(AbstractClass const * holder, T * & slot, std::type_identity_t<T *> value)
{
	if (AreReferrersKept && slot != value) {
		Referrer_Removed(holder, slot);
		Referrer_Added(holder, value);
	}
	slot = value;
}
