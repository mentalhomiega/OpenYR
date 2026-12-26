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
#include <optional>
#include <string>
#include <vector>

class EventClass;

/*
 * Replays of skirmish and network matches. A recording keeps the match as launch file text, the
 * build and data identity, and every event the match executed with its frame, plus a state hash
 * every few frames. A playback starts the same match from the launch file text, without a network,
 * runs the recorded events on their frames in place of the player's orders, and compares the state
 * hashes. The file layout is in replayfile.h, and docs/REPLAYS.md says what is recorded.
 */

// Turns recording on for the matches started from now on. A name is the file the
// recording is written to under the Replays folder; without one the file is named after the map
// and the time.
void Replay_Set_Recording(bool enabled, char const * name = nullptr);

// Asks for the replay at that path, or under the Replays folder when the text has no folder, to be
// played instead of the launch file. The launch itself is requested by the caller.
void Replay_Request_Playback(char const * path);

// Asks for the match that runs on another machine to be watched. Replay_Launch_Text connects to it. The launch itself is
// requested by the caller.
void Replay_Request_Live(std::string const & host, std::uint16_t port);

// True while the next skirmish or multiplayer match will be recorded.
bool Replay_Is_Recording_Enabled(void);

bool Replay_Is_Playing(void);

// True once a replay was asked for, whether or not it could be read.
bool Replay_Is_Requested(void);

// The launch file text for a playback, or the reason it cannot start, which is empty when the player cancelled.
bool Replay_Launch_Text(std::string & text, std::string & fault);

// The seed the recorded match started from, valid while a replay is playing.
int Replay_Seed(void);

// Called by the launch reader with the text that starts the same match again and the kind of match, or none for a launch
// that cannot be recorded.
void Replay_Note_Launch(std::string const & text, std::optional<ReplayFile::MatchType> match);

// Called before the scenario of a game the menus started is read.
void Replay_Note_Menu_Match(void);

// The kind of match the replay in play was recorded from.
ReplayFile::MatchType Replay_Match(void);

// The scenario file of that name when the replay in play holds it, else NULL.
std::vector<std::uint8_t> const * Replay_Map(char const * name);

// Called once the scenario is loaded and before the first frame. Starts the recording, or checks
// that the match about to be played is the one the replay was made from.
bool Replay_Begin(void);

// Called each frame of a playback in place of the queue that runs orders in a match.
void Replay_Run_Frame(void);

// Lets the watcher of a replay open the options menu and leave, also while it is paused.
void Replay_Serve_Watcher(void);

// Called for each event just before it runs.
void Replay_Note_Executed(EventClass const & event);

// Called each frame after the frame's events have run.
void Replay_Frame_End(void);

// Writes the end of a recording or the verdict of a playback. Safe to call more than once.
void Replay_Finish(void);

// Called when the machines of a match found that they differ. A bit is set for each house that differs from this machine.
void Replay_Note_Out_Of_Sync(unsigned int houses);

// The file of the last recording once it is closed, or an empty string.
std::string Replay_Last_Recording(void);

// Called when the match is over for the player: won, or lost. A recording keeps the result and ends.
void Replay_Note_Game_Over(bool won);

// Forgets the replay that was asked for, so that the next game started from the menus is an ordinary one.
void Replay_Release(void);

// Called once per pass of the main loop. False when a match watched live has no frame ready to run.
bool Replay_Serve_Playback(void);

// True while the watcher skips ahead, or a match watched live gets back to its host. The frames then run without the frame
// limit, most of them are not drawn, and sounds are left out.
bool Replay_Is_Catching_Up(void);

// Pause and faster play of a replay. Fast play removes the pacing of the frames; the simulation is unchanged. A pause during
// a skip ends the skip and pauses there.
void Replay_Toggle_Pause(void);
void Replay_Toggle_Fast(void);
bool Replay_Is_Paused(void);
bool Replay_Is_Fast(void);

// The time of the match in seconds at the frame played, and at the last frame there is so far.
int Replay_Match_Seconds(void);
int Replay_End_Seconds(void);

// True while a replay plays that is still arriving from the host of its match.
bool Replay_Is_Live(void);

// Skipping ahead: every frame up to the target runs, as in catching up, and then the replay goes on playing or stays paused as
// it was. The first adds that many seconds to the frame played, or to the target of a skip that runs. The second goes to a
// time of the match. Neither goes past the end of the recording, or past what has arrived of a live match. Both return why
// they cannot, or an empty string.
bool Replay_Can_Skip(void);
bool Replay_Is_Skipping(void);
std::string Replay_Skip_Ahead(int seconds);
std::string Replay_Skip_To(int seconds);

// Ends the skip at the frame it has reached.
void Replay_Cancel_Skip(void);

// The reason a recording cannot be played by this game, judged before a match starts; empty when it can.
std::string Replay_Playability(ReplayFile::HeaderType const & recorded);

// The sentence that refuses a replay whose map would be read from outside the game's folders.
std::string Replay_Foreign_Map_Text(std::string const & map);

// The text of the small label drawn over the view during playback, or an empty string outside playback.
std::string Replay_Label_Text(void);
