/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/


#pragma once

/*
 * Limits that once shared the number 8. Keep them apart: a network packet or a saved roster is sized by
 * the first, the CnCNet lobby by the second, a match's houses by the third, a map's starts by the others.
 */
// People in one LAN game, the most any network structure holds.
#define	MAX_NETWORK_PLAYERS				16
// People in one CnCNet room; its lobby neither offers nor accepts more.
#define	MAX_CNCNET_PLAYERS				8
// Players the in-game chat keys reach: F1 to the seventh player, F8 everyone.
#define	CHAT_HOTKEY_COUNT				8
// Playing houses in one match: the people and the computer players together.
#define	MAX_MATCH_HOUSES				16
// Teams a lobby offers, A to D.
#define	MAX_ROOM_TEAMS					4
// Numbered start waypoints a map offers unless its [Basic] StartWaypoints says more, and the most it may say.
#define	DEFAULT_START_WAYPOINTS			8
#define	MAX_START_WAYPOINTS				16
