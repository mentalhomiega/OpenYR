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
 * Three limits that once shared the number 8. Keep them apart: a network packet or a saved roster
 * is sized by the first, a match's houses by the second, a map's numbered starts by the others.
 */
// People in one LAN or CnCNet game; a packet or a saved roster is sized by this.
#define	MAX_NETWORK_PLAYERS				8
// Playing houses in one match: the people and the computer players together.
#define	MAX_MATCH_HOUSES				16
// Numbered start waypoints a map offers unless its [Basic] StartWaypoints says more, and the most it may say.
#define	DEFAULT_START_WAYPOINTS			8
#define	MAX_START_WAYPOINTS				16
