/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 ******************************************************************************/

#include "always.h"

#include "referrers.h"

#include "abstract.h"
#include "object.h"
#include "savestream.h"
#include "techno.h"
#include "foot.h"
#include "tracker.h"
#include "vector.h"

#include <algorithm>
#include <unordered_map>


// With the check asked for by the environment, the lists are kept from the first object on.
bool AreReferrersKept = Detach_Check_Level() > 0;

// Both tables are looked up by address and never walked for anything the game reads.
static std::unordered_map<AbstractClass const *, std::vector<ReferrerEntry>> ReferrersByPointee;
static std::unordered_map<AbstractClass const *, std::vector<AbstractClass const *>> PointeesByHolder;


void Referrer_Added(AbstractClass const * holder, AbstractClass const * pointee)
{
	if (!AreReferrersKept || holder == NULL || pointee == NULL || pointee == holder) {
		return;
	}
	if (!Is_Numerous_Kind((RTTIType)holder->RTTI) || pointee->As_ObjectClass() == NULL) {
		return;
	}
	std::vector<ReferrerEntry> & list = ReferrersByPointee[pointee];
	for (ReferrerEntry & entry : list) {
		if (entry.Holder == holder) {
			entry.Count++;
			return;
		}
	}
	list.push_back({holder, 1});
	PointeesByHolder[holder].push_back(pointee);
}


// The old value of a member may be an object that no longer exists, so pointee is compared and never read.
void Referrer_Removed(AbstractClass const * holder, AbstractClass const * pointee)
{
	if (!AreReferrersKept || pointee == NULL || pointee == holder) {
		return;
	}
	auto const found = ReferrersByPointee.find(pointee);
	if (found == ReferrersByPointee.end()) {
		return;
	}
	std::vector<ReferrerEntry> & list = found->second;
	auto const entry = std::find_if(list.begin(), list.end(), [holder](ReferrerEntry const & e) { return(e.Holder == holder); });
	if (entry == list.end() || --entry->Count > 0) {
		return;
	}
	list.erase(entry);
	if (list.empty()) {
		ReferrersByPointee.erase(found);
	}
	auto const out = PointeesByHolder.find(holder);
	if (out != PointeesByHolder.end()) {
		std::erase(out->second, pointee);
		if (out->second.empty()) {
			PointeesByHolder.erase(out);
		}
	}
}


void Forget_Referrers(AbstractClass const * object)
{
	if (!AreReferrersKept) {
		return;
	}
	auto const out = PointeesByHolder.find(object);
	if (out != PointeesByHolder.end()) {
		for (AbstractClass const * pointee : out->second) {
			auto const list = ReferrersByPointee.find(pointee);
			if (list != ReferrersByPointee.end()) {
				std::erase_if(list->second, [object](ReferrerEntry const & e) { return(e.Holder == object); });
				if (list->second.empty()) {
					ReferrersByPointee.erase(list);
				}
			}
		}
		PointeesByHolder.erase(object);
	}
	auto const in = ReferrersByPointee.find(object);
	if (in != ReferrersByPointee.end()) {
		for (ReferrerEntry const & entry : in->second) {
			auto const holder = PointeesByHolder.find(entry.Holder);
			if (holder != PointeesByHolder.end()) {
				std::erase(holder->second, object);
				if (holder->second.empty()) {
					PointeesByHolder.erase(holder);
				}
			}
		}
		ReferrersByPointee.erase(in);
	}
}


std::vector<ReferrerEntry> const * Referrers_Of(AbstractClass const * pointee)
{
	auto const found = ReferrersByPointee.find(pointee);
	return(found != ReferrersByPointee.end() ? &found->second : NULL);
}


void Rebuild_Referrers(void)
{
	if (!AreReferrersKept) {
		return;
	}
	ReferrersByPointee.clear();
	PointeesByHolder.clear();

	std::vector<unsigned char> image;
	for (int index = 0; index < ObjectPtrTracker.Count(); index++) {
		AbstractClass * holder = ObjectPtrTracker[index];
		if (!Is_Numerous_Kind((RTTIType)holder->RTTI)) {
			continue;
		}
		image.clear();
		SaveStreamClass stream(image, SaveStreamClass::MODE_SAVE);
		stream.Visit_Pointers([](void * context, AbstractClass const * pointee, std::source_location const &) {
			Referrer_Added((AbstractClass const *)context, pointee);
		}, holder);
		holder->Serialize(stream);

		// A hold serializes its first passenger only; the others hang off that one.
		if (TechnoClass * techno = holder->As_TechnoClass()) {
			bool first = true;
			techno->Cargo.For_Each_Attached([&first, techno](FootClass * passenger) {
				if (!first) {
					Referrer_Added(techno, passenger);
				}
				first = false;
			});
		}
	}
}


void Keep_Referrers(void)
{
	if (!AreReferrersKept) {
		AreReferrersKept = true;
		Rebuild_Referrers();
	}
}
