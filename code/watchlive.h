/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "netglobal.h"
#include "replayfile.h"
#include "watchstream.h"

#include <cstdint>
#include <string>
#include <vector>

/*
 * Watching a network match that is already running. The host's game serves the match it records, as watchstream.h
 * describes, and a spectator's game plays what arrives as a replay that is still growing. Neither takes part in the
 * match's own network traffic. docs/REPLAYS.md describes the rules.
 */

// The host's choice in the LAN lobby, which guests are told too. Every lobby that opens starts with it off, and switching it off
// brings the limit on their number back.
void Watch_Live_Allow(bool allowed);

// Lifts the limit on their number, or brings it back. Does nothing while late spectators are off.
void Watch_Live_Lift_Limit(bool lifted);

// The choice as it stands: this machine's own as a host, with its delay, and the host's on a guest's machine.
NetGlobal::LateSpectators Watch_Live_Choice(void);

// Takes in the choice of the room's host. False when it is not news.
bool Watch_Live_Hear(NetGlobal::LateSpectators const & choice);

// For tests: serves the next network match with this delay, whatever the lobby says.
void Watch_Live_Force(int delay_seconds);

// Serves the next match on that port of this machine alone, for the CnCNet lobby that started this game and relays it to late
// spectators (cncnet/watchrelay.h). 0 stops that.
void Watch_Live_Serve_Relay(std::uint16_t port);

// How many seconds spectators see a match of this machine behind the players.
int Watch_Live_Delay(void);

// Does this machine serve the match that is about to start?
bool Watch_Live_Wanted(void);

// Starts serving the match and returns what its recording has to call, or an empty function when that is not possible.
ReplayFile::WriterClass::ListenerType Watch_Live_Open(void);

// The recording ended, with the match in sync up to there or not, and won or lost or neither. What spectators have not seen yet
// still goes out while the game runs.
void Watch_Live_Finish(bool in_sync, bool has_result);

// Waits a moment until the relay has the rest of a match that was decided, since this game is about to close.
void Watch_Live_Hand_Over(void);

// Can somebody start to watch the match in play here? False once it has ended, though the rest of it may still go out.
bool Watch_Live_Is_Serving(void);

// Who watches the match in play here, in the order they came, and nobody when it is not served. One who comes through the
// CnCNet lobby has the address 0.
std::vector<WatchStream::WatcherType> Watch_Live_Spectators(void);

// Ends the view of that spectator and keeps everybody at the same address out for the rest of the match, which itself takes no
// notice.
void Watch_Live_Remove(std::uint32_t id);

// Connects to the host of a running match and waits, with a box the player can cancel, until its first bytes are here.
// decided_frame is set as by Watch_Live_Take. False when the player cancelled, which leaves fault empty, or with the reason in
// fault.
bool Watch_Live_Connect(std::string const & host, std::uint16_t port, std::string const & name, ReplayFile::ReplayType & replay, int & decided_frame, std::string & fault);

enum class WatchLiveState
{
	OPEN,
	COMPLETE,		// The host sent everything up to the end of its recording.
	STOPPED,		// The host ended the stream before that.
	REMOVED,		// The host removed this spectator.
	LOST,			// The connection broke.
	DAMAGED,		// The host sent something that is no part of a replay.
};

// Adds what arrived to the replay. When the host sent word that the match was decided, decided_frame becomes the last
// frame that had arrived before it.
WatchLiveState Watch_Live_Take(ReplayFile::ReplayType & replay, int & decided_frame);

// Ends the connection to the host.
void Watch_Live_Leave(void);
