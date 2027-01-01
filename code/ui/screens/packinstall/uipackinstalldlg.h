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


struct PackAddedType
{
	// Whether a pack was installed, by its name.
	bool Installed = false;
	bool NoPack = false;
	std::string Name;

	// Whether it is in the list of the running game's packs, with its folder as that list has it.
	bool Listed = false;
	std::string Folder;

	// Its mission count is the list's matter; this says what else there is to tell, and is empty when there is nothing.
	std::string Note;
};

// Installs the mission pack in a zip or folder over the screen that is shown, and lists its missions. The player is asked
// only for what the file does not say. It ends the game itself when the player wants the pack's own game started.
// With or_mod a file without a mission pack only sets NoPack.
PackAddedType UI_Pack_Install(std::string const & path, bool or_mod = false);

// Asks for the zip, in the Downloads folder first. Empty when the player cancels.
std::string UI_Pack_Pick(void);

// Asks whether to delete a pack and its files, and does it. True when it is gone; text says what came of it and is empty when the
// player said no.
bool UI_Pack_Remove(std::string const & folder, std::string const & name, std::string & text);

// Lists the packs and their campaigns again, after one was installed, renamed or removed.
void UI_Packs_Changed(void);
