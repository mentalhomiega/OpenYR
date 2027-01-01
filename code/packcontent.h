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

class MixFileClass;

/*
 * The files of the mission pack in use. Every installed pack is listed, but a pack's rules, art, AI, sounds, music, strings
 * and archives count only for its own missions: the start of a scenario, or the load of a save, makes the content of its
 * pack the content in force, and the game's own comes back at the next scenario without a pack and at the main menu.
 *
 * The archives stay in memory once they are mounted, so what was fetched from one stays valid; a change of pack changes
 * only which of them are searched and in what order. Call these from the main thread.
 */

// Mounts an archive that a start searches. The same file mounted before, by this start or for another pack, gives the
// object it already has.
MixFileClass * Mount_Startup_Archive(char const * name);

// Notes the start's own content, once everything is read. Before this nothing below does anything.
void Pack_Content_Ready(void);
bool Pack_Content_Is_Ready(void);

// Makes the files, archives, strings and file names of the pack with this folder the ones found, or the game's own for an
// empty folder. The rules and everything else a start reads once stay as they are. For a look into a pack's files from a
// menu; PackFilesScope puts the files back.
void Pack_Files_Use(std::string const & folder);

// Pack_Files_Use, and reads the rules, art, AI, sounds, music and the rest from those files when another pack's are in
// force. A scenario start or the load of a save has to follow, since the types are made there.
void Pack_Content_Use(std::string const & folder);

// The folder of the pack whose content is in force, empty for the game's own.
std::string const & Pack_Content_In_Use(void);

// Forgets what is known of a pack whose folder is about to change or go. Its files are closed and nothing reads them again.
void Pack_Content_Forget(std::string const & folder);

// Frees the startup archives when the game ends.
void Delete_Startup_Archives(void);


// The pack's files for as long as the object lives, then those of the content in force.
class PackFilesScope
{
	public:
		explicit PackFilesScope(std::string const & folder) {Pack_Files_Use(folder);}
		~PackFilesScope(void) {Pack_Files_Use(Pack_Content_In_Use());}
		PackFilesScope(PackFilesScope const &) = delete;
		PackFilesScope & operator=(PackFilesScope const &) = delete;
};
