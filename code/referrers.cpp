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
#include <chrono>
#include <cstdlib>
#include <unordered_map>


// Both tables are looked up by address and never walked for anything the game reads. They are never destroyed,
// because objects are still deleted after the static destructors have run (Prog_End).
static std::unordered_map<AbstractClass const *, std::vector<ReferrerEntry>> & ReferrersByPointee = *new std::unordered_map<AbstractClass const *, std::vector<ReferrerEntry>>;
static std::unordered_map<AbstractClass const *, std::vector<AbstractClass const *>> & PointeesByHolder = *new std::unordered_map<AbstractClass const *, std::vector<AbstractClass const *>>;

// OPENYR_REFERRER_WALK: 0 or unset, the lists drive the removal broadcast; 1, the walk does and no lists are
// kept; 2, the walk does and the lists are kept.
static int Referrer_Walk_Mode(void)
{
	static int const mode = [] {
		char const * value = std::getenv("OPENYR_REFERRER_WALK");
		return(value != NULL && (value[0] == '1' || value[0] == '2') ? value[0] - '0' : 0);
	}();
	return(mode);
}

// OPENYR_REFERRER_TIME=1 times every call that keeps the lists, to measure what keeping them costs.
static bool const IsKeepingTimed = [] {
	char const * value = std::getenv("OPENYR_REFERRER_TIME");
	return(value != NULL && value[0] == '1');
}();
static long long KeepingCalls = 0;
static std::chrono::steady_clock::duration KeepingTime{};

class KeepingTimer
{
	public:
		KeepingTimer(void)
		{
			if (IsKeepingTimed) {
				Start = std::chrono::steady_clock::now();
			}
		}
		~KeepingTimer(void)
		{
			if (IsKeepingTimed) {
				KeepingCalls++;
				KeepingTime += std::chrono::steady_clock::now() - Start;
			}
		}
		KeepingTimer(KeepingTimer const &) = delete;
		KeepingTimer & operator=(KeepingTimer const &) = delete;

	private:
		std::chrono::steady_clock::time_point Start;
};


bool Referrer_Keeping_Cost(long long & calls, double & milliseconds)
{
	calls = KeepingCalls;
	milliseconds = std::chrono::duration<double, std::milli>(KeepingTime).count();
	return(IsKeepingTimed);
}


// The lists are kept from the first object on, unless the walk alone is asked for and the check is off.
bool AreReferrersKept = Referrer_Walk_Mode() != 1 || Detach_Check_Level() > 0;

// False between the start of a load and the rebuild that follows it.
static bool AreReferrersWhole = true;


bool Referrers_Drive_Removals(void)
{
	return(AreReferrersKept && AreReferrersWhole && Referrer_Walk_Mode() == 0);
}


void Referrers_Are_Loading(void)
{
	AreReferrersWhole = false;
}


void Referrers_Cleared(void)
{
	ReferrersByPointee.clear();
	PointeesByHolder.clear();
	AreReferrersWhole = true;
}


// An animation's removal has its own holder list (AnimPtrTracker), so no list is kept for one.
static bool Is_Listed_Pointee(AbstractClass const * pointee)
{
	return(pointee->As_ObjectClass() != NULL && pointee->RTTI != RTTI_ANIM);
}


void Referrer_Added(AbstractClass const * holder, AbstractClass const * pointee)
{
	// The holder's kind is not read: a constructor or destructor of a base class may be the caller.
	if (!AreReferrersKept || holder == NULL || pointee == NULL || pointee == holder || !Is_Listed_Pointee(pointee)) {
		return;
	}
	KeepingTimer const timer;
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
	KeepingTimer const timer;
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
	KeepingTimer const timer;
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


// Calls visit with every pointer to another object that the members of every listed kind of holder store, as
// Serialize names them, and with the Serialize call that named it.
template<class Visit>
static void For_Each_Stored_Pointer(Visit visit)
{
	struct VisitContext
	{
		Visit & Call;
		AbstractClass * Holder;
	};
	std::vector<unsigned char> image;
	for (int index = 0; index < ObjectPtrTracker.Count(); index++) {
		AbstractClass * holder = ObjectPtrTracker[index];
		// No removal visits a particle, which names only its own system, and every removal visits the other kinds.
		if (!Is_Numerous_Kind((RTTIType)holder->RTTI) || holder->RTTI == RTTI_PARTICLE) {
			continue;
		}
		image.clear();
		SaveStreamClass stream(image, SaveStreamClass::MODE_SAVE);
		VisitContext context{visit, holder};
		stream.Visit_Pointers([](void * context, AbstractClass const * pointee, std::source_location const & where) {
			VisitContext * visiting = (VisitContext *)context;
			if (pointee != NULL && pointee != visiting->Holder && Is_Listed_Pointee(pointee)) {
				visiting->Call(visiting->Holder, pointee, where);
			}
		}, &context);
		holder->Serialize(stream);

		// A hold serializes its first passenger only; the others hang off that one.
		if (TechnoClass * techno = holder->As_TechnoClass()) {
			bool first = true;
			std::source_location const where = std::source_location::current();
			techno->Cargo.For_Each_Attached([&](FootClass * passenger) {
				if (!first) {
					visit(holder, passenger, where);
				}
				first = false;
			});
		}
	}
}


void Rebuild_Referrers(void)
{
	if (!AreReferrersKept) {
		return;
	}
	ReferrersByPointee.clear();
	PointeesByHolder.clear();
	AreReferrersWhole = true;
	For_Each_Stored_Pointer([](AbstractClass const * holder, AbstractClass const * pointee, std::source_location const &) {
		Referrer_Added(holder, pointee);
	});
}


long long Audit_Referrers(void (*unlisted)(std::source_location const & where, void * context), void * context, AbstractClass const * skip)
{
	long long pointers = 0;
	For_Each_Stored_Pointer([&](AbstractClass const * holder, AbstractClass const * pointee, std::source_location const & where) {
		if (holder == skip || pointee == skip) {
			return;
		}
		pointers++;
		std::vector<ReferrerEntry> const * list = Referrers_Of(pointee);
		if (list == NULL || std::none_of(list->begin(), list->end(), [holder](ReferrerEntry const & e) { return(e.Holder == holder); })) {
			unlisted(where, context);
		}
	});
	return(pointers);
}


void Keep_Referrers(void)
{
	if (!AreReferrersKept) {
		AreReferrersKept = true;
		Rebuild_Referrers();
	}
}
