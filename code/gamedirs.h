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
#include <vector>

/*
 * The directories the game keeps its files in. The data directory holds what a deployment
 * ships and is never written to. The user directory holds what a player's game writes.
 * Either one unnamed means the game's own directory.
 */

void Set_Data_Directory(char const * path);
void Set_User_Directory(char const * path);

bool Apply_Game_Directories(void);

/*
 * The data directory as applied, empty or ending in a separator, for whatever is named
 * relative to it.
 */
std::string Data_Directory(void);

// Returns path with a separator appended. Returns it unchanged when it is empty or already
// ends in a backslash, a slash or a colon.
std::string Terminate_Path(std::string const & path);

// The full path of the running executable, or an empty string when Windows reports none. A path
// too long for MAX_PATH is cut short, and *truncated (when given) is set to say so.
std::string Executable_Path(bool * truncated = nullptr);

// The user directory as applied, empty or ending in a separator.
std::string User_Directory(void);

// Installs the folders the deployment's files are searched in, relative to the data directory.
void Init_Search_Folders(char const * list);

/*
 * What stopped the directories being used, for whoever has a window to say it in.
 */
char const * Game_Directory_Error(void);

/*
 * Where a file the game itself writes belongs. The file classes place their own files, so
 * this is for the few things that never reach them: structured storage, and the directory
 * searches and disk queries the game makes of Windows directly.
 */
std::string User_File_Write_Name(char const * filename);

/*
 * Where the player's saved games are. They are never searched for: the folder is named
 * outright wherever a saved game is opened, listed or removed.
 */
std::string Saved_Game_Name(char const * filename);

std::string Screenshot_Name(char const * filename);

// Where a replay is kept, in the same way as a screenshot.
std::string Replay_Name(char const * filename);

// Where the audio tests write their recordings, logs and decoded sounds, in the same way as a screenshot.
std::string Audio_Test_Name(char const * filename);

// The folder of the user directory that holds converted high-resolution copies of one kind of the game's art, such as
// "LoadScreens" for HiRes/LoadScreens/, ending in a separator. It is not made.
std::string Hires_Art_Folder(char const * kind);

// The folder of the player's own music tracks, ending in a separator.
std::string Music_Folder(void);

std::vector<std::string> Parse_Search_Folders(char const * list);
std::vector<std::string> Search_Files(char const * pattern);
