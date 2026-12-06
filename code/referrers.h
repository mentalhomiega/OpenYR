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
 * The lists are kept only while AreReferrersKept is set, which the detach check does
 * (OPENYR_DETACH_CHECK, or the autotest step detachlists). The removal broadcast does
 * not read them yet; the check compares them with what the broadcast changes.
 */
extern bool AreReferrersKept;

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
