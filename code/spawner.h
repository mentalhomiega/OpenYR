/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/


#pragma once

#include <string>

struct LobbyChoiceType;


void Spawner_Request(void);
bool Spawner_Is_Requested(void);
bool Spawner_Is_Active(void);
bool Spawner_Prepare(bool & gameloaded);
int Spawner_Session_Identity(void);

// Tells the player why a launch cannot go ahead and leaves the reason in the log. Answers false, so a caller can
// refuse and return in one statement.
bool Spawner_Refuse(char const * fault, ...);

// Judges the other players' game build, data and mods before the first frame of a launch-file network match.
// Answers false after telling the player, when the match must not start.
bool Spawner_Verify_Peers(void);
void Spawner_Announce_Master(void);

// The launch file text that starts the skirmish the session now describes, as a menu committed it;
// empty when the session holds no such skirmish.
std::string Spawner_Describe_Session(void);

// Plays the skirmish the menus set up with a mod's lobby choice: its launch keys for the map set the match options and
// the multiplayer mode as a launch file's would, and the session keeps the choice for the scenario's overlays.
void Spawner_Commit_Lobby_Choice(LobbyChoiceType const & choice, char const * map, bool network = false);

// Plays the match the menus set up in the mode of the game a choice names: the mode's rules file applies, and the session
// keeps the choice. The first mode changes nothing, so a match nobody chose a mode for is played as it always was.
void Spawner_Commit_Stock_Mode(LobbyChoiceType const & choice);

// Plays on in the mode the session's choice names, after a save is loaded; a save holds the choice and not the mode.
void Spawner_Resume_Stock_Mode(void);

// Plays the replay file from the menus. Answers false when the replay cannot be played, after the
// player has been told why, and leaves the menus as they were.
bool Spawner_Play_Replay(char const * path, bool & gameloaded);

// The launch file's entry that names the port of this machine where the match serves late spectators to the CnCNet lobby.
inline char const * Spawner_Late_Spectator_Key(void) { return("LateSpectatorPort"); }

// Watches the match that runs on another machine, in the same way. Nobody is told anything when the player cancels.
bool Spawner_Watch_Live(std::string const & host, unsigned short port, bool & gameloaded);

// True from Spawner_Play_Replay or Spawner_Watch_Live until Spawner_Release.
bool Spawner_Is_Menu_Replay(void);

// Hands the game back to the menus after a game started by either has ended.
void Spawner_Release(void);
