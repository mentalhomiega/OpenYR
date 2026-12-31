/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// What the CnCNet lobby needs to put a match on the screen: the check of the relay it goes through, and the second copy of
// the game that plays or shows it.

#pragma once

#include <chrono>
#include <cstdint>
#include <functional>
#include <string>

struct UICnCNetRoomSetupType;


/// <summary>
/// Accepts a relay when the CnCNet tunnel list holds it, or when it is the loopback relay this machine's own settings name,
/// which is how the local test setups run. A relay named by a host name is looked up once, and further lookups wait 15 seconds,
/// so a host cannot keep the window busy with names.
/// </summary>
class CnCNetRelayCheckClass
{
	public:
		// Whether the tunnel list is here, or the relay needs none.
		static bool Can_Check(UICnCNetRoomSetupType const & setup, std::string const & host, uint16_t port);

		// Why this machine will not use the relay host:port, in plain words, or empty when it will. subject names the relay in them.
		std::string Refusal(UICnCNetRoomSetupType const & setup, std::string const & host, uint16_t port, std::string const & subject);

		// The address found for the relay accepted last, or the name it was accepted under.
		std::string const & Address(void) const { return(Verified); }

	private:
		std::string Verified;
		std::chrono::steady_clock::time_point NextLookup;
};


struct CnCNetGameCopyType
{
	bool Started = false;
	unsigned long Code = 0;		// What it ended with, or why it could not start.
};

// Runs a second copy of the game with the launch option and the arguments added to it, hides this one, and returns once the
// copy has ended. serve is called meanwhile, at least every 150 ms; the copy is ended when it returns false.
CnCNetGameCopyType CnCNet_Run_Game_Copy(std::string const & launch, std::string const & arguments, std::function<bool(void)> const & serve);
