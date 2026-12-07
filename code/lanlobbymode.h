/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The game mode and options of a mod's declared lobby (docs/LOBBY_MODES.md) in a LAN game: the host's choice, and the
// one a guest received from it.

#pragma once

#include "lobbymodes.h"

#include <string>


// Whether a mod declares a lobby for network games.
bool Lan_Lobby_Offered(void);

// The host's choice, kept while the game runs so that a new LAN game starts where the last one left off.
LobbyChoiceType & Lan_Lobby_Host_Choice(void);

// Gives the host's choice a mode that can be played.
void Lan_Lobby_Settle_Host(void);

// The host sends its choice to every guest, with the other game options.
void Lan_Lobby_Send(void);

// A guest reads the line the host sent; a line that cannot be played is kept as a problem instead of a choice. The
// guest forgets both when a lobby opens. True when the line changed what the guest had already received.
bool Lan_Lobby_Take_Text(char const * text);
void Lan_Lobby_Forget_Guest(void);
LobbyChoiceType const & Lan_Lobby_Guest_Choice(void);

// Why this machine cannot play the host's choice, in words; empty when it can.
std::string const & Lan_Lobby_Guest_Problem(void);

// Applies the choice to the session as the game starts, on the host (true) or a guest (false): the launch keys for the
// map set the match options and the multiplayer mode, and the session keeps the choice for the map's overlays. A game
// with no choice clears the session's.
void Lan_Lobby_Commit(bool host);
