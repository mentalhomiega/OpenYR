/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "replayfile.h"

#include <cstdint>
#include <string>

/*
 * Watching a network match that is already running. The host's game serves the match it records, as watchstream.h
 * describes, and a spectator's game plays what arrives as a replay that is still growing. Neither takes part in the
 * match's own network traffic. docs/REPLAYS.md describes the rules.
 */

// The host's choice in the LAN lobby, which guests are told too. Every lobby that opens starts with it off.
void Watch_Live_Allow(bool allowed);
bool Watch_Live_Allowed(void);

// Takes in the choice and the delay of the room's host. False when neither is news.
bool Watch_Live_Hear(bool allowed, int delay_seconds);

// For tests: serves the next network match with this delay, whatever the lobby says.
void Watch_Live_Force(int delay_seconds);

// How many seconds spectators see a match of this machine behind the players.
int Watch_Live_Delay(void);

// The same for a match of the room this machine is in: the host's delay, once the host has told it.
int Watch_Live_Room_Delay(void);

// Does this machine serve the match that is about to start?
bool Watch_Live_Wanted(void);

// Starts serving the match and returns what its recording has to call, or an empty function when that is not possible.
ReplayFile::WriterClass::ListenerType Watch_Live_Open(void);

// The recording ended, with the match in sync up to there or not. What spectators have not seen yet still goes out while the
// game runs.
void Watch_Live_Finish(bool in_sync);

// Can somebody start to watch the match in play here? False once it has ended, though the rest of it may still go out.
bool Watch_Live_Is_Serving(void);

// Connects to the host of a running match and waits, with a box the player can cancel, until its first bytes are here.
// False when the player cancelled, which leaves fault empty, or with the reason in fault.
bool Watch_Live_Connect(std::string const & host, std::uint16_t port, ReplayFile::ReplayType & replay, std::string & fault);

enum class WatchLiveState
{
	OPEN,
	COMPLETE,		// The host sent everything up to the end of its recording.
	STOPPED,		// The host ended the stream before that.
	LOST,			// The connection broke.
	DAMAGED,		// The host sent something that is no part of a replay.
};

// Adds what arrived to the replay. When the host sent word that the match was decided, decided_frame becomes the last
// frame that had arrived before it.
WatchLiveState Watch_Live_Take(ReplayFile::ReplayType & replay, int & decided_frame);

// The last frame that can run with what the replay holds, or -1.
int Watch_Live_Safe_Frame(ReplayFile::ReplayType const & replay);

// Ends the connection to the host.
void Watch_Live_Leave(void);
