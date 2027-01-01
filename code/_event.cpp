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

#include "always.h"

#include "event.h"
#include "fnv.h"


/***************************************************************************
**	Table of what data is really used in the EventClass struct for different
**	events.  This table must be kept current with the EventType enum.
*/
unsigned char EventClass::EventLength[EventClass::LAST_EVENT] = {
	0,                                               // EMPTY
	size_of(EventClass, Data.Target),                // POWERON
	size_of(EventClass, Data.Target),                // POWEROFF
	size_of(EventClass, Data.General),               // ALLY
	size_of(EventClass, Data.MegaMission),           // MEGAMISSION
	size_of(EventClass, Data.MegaMission_F),         // MEGAMISSION_F
	size_of(EventClass, Data.Target),                // IDLE
	size_of(EventClass, Data.Target),                // SCATTER
	0,                                               // DESTRUCT
	size_of(EventClass, Data.Target),                // DEPLOY
	size_of(EventClass, Data.Place),                 // PLACE
	0,                                               // OPTIONS
	size_of(EventClass, Data.General),               // GAMESPEED
	size_of(EventClass, Data.Specific),              // PRODUCE
	size_of(EventClass, Data.Specific),              // SUSPEND
	size_of(EventClass, Data.Specific),              // ABANDON
	size_of(EventClass, Data.Target),                // PRIMARY
	size_of(EventClass, Data.Special),               // SPECIAL_PLACE
	0,                                               // EXIT
	size_of(EventClass, Data.Anim),                  // ANIMATION
	size_of(EventClass, Data.Target),                // REPAIR
	size_of(EventClass, Data.Target),                // SELL
	size_of(EventClass, Data.SellCell),              // SELLCELL
	size_of(EventClass, Data.Options),               // SPECIAL
	0,                                               // FRAMESYNC
	0,                                               // MESSAGE
	size_of(EventClass, Data.FrameInfo.Delay),       // RESPONSE_TIME
	size_of(EventClass, Data.FrameInfo),             // FRAMEINFO
	0,                                               // SAVEGAME
	size_of(EventClass, Data.NavCom),                // ARCHIVE
	size_of(EventClass, Data.Variable.Size),         // ADDPLAYER
	size_of(EventClass, Data.Timing),                // TIMING
	size_of(EventClass, Data.ProcessTime),           // PROCESS_TIME
	0,                                               // PAGEUSER
	size_of(EventClass, Data.General),               // REMOVEPLAYER
	size_of(EventClass, Data.General),               // LATENCYFUDGE
	size_of(EventClass, Data.NetworkReport),         // NETWORK_REPORT
	size_of(EventClass, Data.AbandonCount),          // ABANDON_COUNT
	size_of(EventClass, Data.Target),                // DETONATE
	0,                                               // ALL_CHEER
	size_of(EventClass, Data.MegaMission),           // PLAN_ORDER
	0,                                               // PLAN_COMMIT
	size_of(EventClass, Data.Beacon),                // BEACON_PLACE
	size_of(EventClass, Data.General),               // BEACON_DELETE
	size_of(EventClass, Data.Variable.Size),         // BEACON_TEXT
	size_of(EventClass, Data.NavCom),                // PLAN_LOOP
	size_of(EventClass, Data.General),               // CAMERA_MOVES
	0,                                               // AUTO_REPAIR
};

char const * EventClass::EventNames[EventClass::LAST_EVENT] = {
	"EMPTY",
	"POWERON",
	"POWEROFF",
	"ALLY",
	"MEGAMISSION",
	"MEGAMISSION_F",
	"IDLE",
	"SCATTER",
	"DESTRUCT",
	"DEPLOY",
	"PLACE",
	"OPTIONS",
	"GAMESPEED",
	"PRODUCE",
	"SUSPEND",
	"ABANDON",
	"PRIMARY",
	"SPECIAL_PLACE",
	"EXIT",
	"ANIMATION",
	"REPAIR",
	"SELL",
	"SELLCELL",
	"SPECIAL",
	"FRAMESYNC",
	"MESSAGE",
	"RESPONSE_TIME",
	"FRAMEINFO",
	"SAVEGAME",
	"ARCHIVE",
	"ADDPLAYER",
	"TIMING",
	"PROCESS_TIME",
	"PAGEUSER",
	"REMOVEPLAYER",
	"LATENCYFUDGE",
	"NETWORK_REPORT",
	"ABANDON_COUNT",
	"DETONATE",
	"ALL_CHEER",
	"PLAN_ORDER",
	"PLAN_COMMIT",
	"BEACON_PLACE",
	"BEACON_DELETE",
	"BEACON_TEXT",
	"PLAN_LOOP",
	"CAMERA_MOVES",
	"AUTO_REPAIR",
};


std::size_t EventClass::Sync_Record_Bytes(unsigned char * out, std::size_t capacity) const
{
	std::size_t length = 0;
	if (Has_Variable_Payload(Type)) {
		// A payload that the sender sized past this limit still gives the same hash on every peer.
		constexpr std::uint32_t HASHED_LIMIT = 4096;
		std::uint32_t const size = Data.Variable.Size;
		std::uint32_t hash = FNV_BASIS;
		if (Data.Variable.Pointer != nullptr) {
			hash = Fnv_Add_Bytes(hash, Data.Variable.Pointer, size < HASHED_LIMIT ? size : HASHED_LIMIT);
		}
		unsigned char bytes[8];
		for (int index = 0; index < 4; index++) {
			bytes[index] = (unsigned char)(size >> (8 * index));
			bytes[4 + index] = (unsigned char)(hash >> (8 * index));
		}
		length = sizeof(bytes) < capacity ? sizeof(bytes) : capacity;
		std::memcpy(out, bytes, length);
		return(length);
	}

	length = Fixed_Length(Type);
	if (length > capacity) {
		length = capacity;
	}
	std::memcpy(out, &Data, length);
	return(length);
}
