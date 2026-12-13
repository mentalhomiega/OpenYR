/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "gamedirs.h"

#include "cdfile.h"
#include "dbgprint.h"
#include "strutil.h"

#include <algorithm>
#include <cstring>
#include <filesystem>
#include <windows.h>

/*
 * The directories the command line named. Empty means the game's own directory, so an
 * installation that names neither resolves every file exactly as it always did.
 */
static std::string DataDirectory;
static std::string UserDirectory;

/*
 * The folder saved games are kept in, under whichever directory the player's own files go.
 */
static char const * const SavedGamesFolder = "Saved Games";

static char const * const ScreenshotsFolder = "Screenshots";

static char const * const ReplaysFolder = "Replays";

static char const * const AudioTestFolder = "AudioTest";

static char const * const MusicFolder = "Music";

// The folder of the user directory that holds converted high-resolution copies of the game's art, a folder for each kind of art.
static char const * const HiresArtFolder = "HiRes";


/// <summary>
/// Puts a directory in the form a file name can simply be appended to, which is what the
/// search chain has always expected of one.
/// </summary>
/// <param name="path">The directory to terminate.</param>
/// <returns>The directory, ending in a separator.</returns>
std::string Terminate_Path(std::string const & path)
{
	if (path.empty()) {
		return(path);
	}

	switch (path[path.length() - 1]) {
		case '\\':
		case '/':
		case ':':
			return(path);

		default:
			return(path + (char)std::filesystem::path::preferred_separator);
	}
}


std::string Executable_Path(bool * truncated)
{
	char path[MAX_PATH];
	DWORD const length = GetModuleFileNameA(NULL, path, sizeof(path));
	if (truncated != nullptr) {
		*truncated = length >= MAX_PATH;
	}
	if (length == 0) {
		return(std::string());
	}
	return(std::string(path));
}


static bool Is_Same_Path(std::string const & left, std::string const & right)
{
	return(Equals_No_Case(left.c_str(), right.c_str()));
}


static bool Is_Registered(std::string const & path)
{
	for (int index = 0; ; index++) {
		char const * registered = CDFileClass::Search_Path(index);
		if (registered == NULL) {
			return(false);
		}

		if (Is_Same_Path(registered, path)) {
			return(true);
		}
	}
}


std::string Data_Directory(void)
{
	return(DataDirectory);
}


std::string User_Directory(void)
{
	return(UserDirectory);
}


/*
 * What went wrong with the directories, kept for whoever is in a position to tell the
 * player. Reporting it is not this module's business, since it has no window to report in.
 */
static std::string DirectoryError;


static void Report_Directory_Error(char const * what, std::string const & path)
{
	char message[MAX_PATH + 128];

	sprintf(message, "The %s directory cannot be used:\n\n%s", what, path.c_str());
	DirectoryError = message;

	DebugString("[GameDirs] %s directory unusable: %s.\n", what, path.c_str());
	printf("The %s directory cannot be used: %s\n", what, path.c_str());
}


char const * Game_Directory_Error(void)
{
	return(DirectoryError.c_str());
}


static bool Is_Directory(std::string const & path)
{
	DWORD attributes = GetFileAttributes(path.c_str());

	return(attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0);
}


void Set_Data_Directory(char const * path)
{
	DataDirectory = Terminate_Path(Trimmed(path != NULL ? path : "", TRIM_SPACE_TAB));
}


void Set_User_Directory(char const * path)
{
	UserDirectory = Terminate_Path(Trimmed(path != NULL ? path : "", TRIM_SPACE_TAB));

	// The file layer places and finds the player's own files; this is the only thing that
	// tells it where they go.
	CDFileClass::Set_User_Path(UserDirectory.c_str());
}


/// <summary>
/// Splits a configured folder list into the folders it names.
/// Folders are separated by commas, since a semicolon opens a comment in the file the list
/// is written in. They are returned in the order written, with the whitespace around them
/// dropped and a trailing separator supplied, and a folder named twice is kept once.
/// </summary>
/// <param name="list">The comma separated list of folders.</param>
/// <returns>The folders named, in the order they were written.</returns>
std::vector<std::string> Parse_Search_Folders(char const * list)
{
	std::vector<std::string> folders;

	if (list == NULL) {
		return(folders);
	}

	for (std::string const & part : Split_List(list, ',', TRIM_SPACE_TAB, false)) {
		/*
		 * Comparing the folders only once they are in the form they will be searched in
		 * keeps the same folder written two ways from being searched twice.
		 */
		std::string const folder = Terminate_Path(part);

		/*
		 * The game's own directory is examined before any of these, so naming it adds
		 * nothing. Naming only it is how a deployment asks for no other folder, an entry
		 * with nothing after the equals sign being one an INI file cannot carry.
		 */
		if (folder == ".\\" || folder == "./") {
			continue;
		}

		if (!folder.empty()) {
			bool present = false;
			for (std::string const & existing : folders) {
				if (Is_Same_Path(existing, folder)) {
					present = true;
					break;
				}
			}

			if (!present) {
				folders.push_back(folder);
			}
		}
	}

	return(folders);
}


/// <summary>
/// Makes the directories the command line named usable.
/// The user directory is created when it is not there yet, because it is the game's own to
/// write. A named data directory must already exist, a missing one being reported here
/// rather than as the missing files it would become later.
/// </summary>
/// <returns>bool; Can the game run with the directories it was given?</returns>
bool Apply_Game_Directories(void)
{
	if (!UserDirectory.empty()) {
		if (!Is_Directory(UserDirectory) && !CreateDirectory(UserDirectory.c_str(), NULL)) {
			Report_Directory_Error("user", UserDirectory);
			return(false);
		}

		DebugString("[GameDirs] User directory is %s.\n", UserDirectory.c_str());
	}

	if (!DataDirectory.empty()) {
		if (!Is_Directory(DataDirectory)) {
			Report_Directory_Error("data", DataDirectory);
			return(false);
		}

		CDFileClass::Add_Search_Drive(DataDirectory.c_str());
		DebugString("[GameDirs] Data directory is %s.\n", DataDirectory.c_str());
	}

	return(true);
}


void Init_Search_Folders(char const * list)
{
	std::string const home = Data_Directory();

	for (std::string const & folder : Parse_Search_Folders(list)) {
		std::string const path = home + folder;

		if (!Is_Registered(path)) {
			CDFileClass::Add_Search_Drive(path.c_str());
			DebugString("[GameDirs] Searching %s.\n", path.c_str());
		}
	}
}


std::string User_File_Write_Name(char const * filename)
{
	if (UserDirectory.empty()) {
		return(filename);
	}

	return(UserDirectory + filename);
}


static std::string Own_Folder_Name(char const * folder, char const * filename)
{
	std::string const path = UserDirectory + folder;

	CreateDirectory(path.c_str(), NULL);

	return(path + (char)std::filesystem::path::preferred_separator + filename);
}


/// <summary>
/// Names a saved game inside the folder they are kept in. The folder is not one of the
/// searched ones and is created here, so a launcher can browse it before the first save is
/// written.
/// </summary>
/// <returns>The name to open, delete or scan for.</returns>
std::string Saved_Game_Name(char const * filename)
{
	return(Own_Folder_Name(SavedGamesFolder, filename));
}


/// <summary>
/// Names a screen capture inside the Screenshots folder, making the folder on every call.
/// </summary>
std::string Screenshot_Name(char const * filename)
{
	return(Own_Folder_Name(ScreenshotsFolder, filename));
}


/// <summary>
/// Names a replay inside the Replays folder, making the folder on every call.
/// </summary>
std::string Replay_Name(char const * filename)
{
	return(Own_Folder_Name(ReplaysFolder, filename));
}


/// <summary>
/// Names a recording, log or decoded sound of the audio tests inside the AudioTest folder, making the folder on
/// every call.
/// </summary>
std::string Audio_Test_Name(char const * filename)
{
	return(Own_Folder_Name(AudioTestFolder, filename));
}


/// <summary>
/// Names the folder the player's own music goes in, ending in a separator, making it on
/// every call so the player can find it before the first track is dropped in.
/// </summary>
std::string Music_Folder(void)
{
	std::string const path = UserDirectory + MusicFolder;

	CreateDirectory(path.c_str(), NULL);

	return(path + (char)std::filesystem::path::preferred_separator);
}


/// <summary>
/// Names the folder in the user directory that holds the high-resolution copies of one kind of the game's art, ending in
/// a separator, such as HiRes/LoadScreens/. The folder is not made: the converters that fill it make it.
/// </summary>
/// <param name="kind">The kind of art, which is the name of the folder inside HiRes.</param>
std::string Hires_Art_Folder(char const * kind)
{
	std::filesystem::path const path = std::filesystem::path(UserDirectory) / HiresArtFolder / kind;
	return(path.string() + (char)std::filesystem::path::preferred_separator);
}


static void Scan_Folder(char const * prefix, char const * pattern, std::vector<std::string> & names)
{
	std::string const search = std::string(prefix) + pattern;

	WIN32_FIND_DATA block;
	HANDLE handle = FindFirstFile(search.c_str(), &block);
	if (handle == INVALID_HANDLE_VALUE) {
		return;
	}

	do {
		if ((block.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_HIDDEN|FILE_ATTRIBUTE_SYSTEM|FILE_ATTRIBUTE_TEMPORARY)) != 0) {
			continue;
		}

		bool present = false;
		for (std::string const & existing : names) {
			if (Is_Same_Path(existing, block.cFileName)) {
				present = true;
				break;
			}
		}

		if (!present) {
			names.push_back(block.cFileName);
		}
	} while (FindNextFile(handle, &block));

	FindClose(handle);
}


/// <summary>
/// Finds the files matching a pattern in every directory the game reads from.
/// A name held by more than one directory is reported once, and opening that name afterwards
/// lands on the same file this scan saw, because both walk the directories in the same order.
/// The names come back sorted, so the order does not depend on the file system.
/// </summary>
/// <param name="pattern">The wildcard pattern to match, with no directory attached.</param>
/// <returns>The matching file names, without the directory they were found in.</returns>
std::vector<std::string> Search_Files(char const * pattern)
{
	std::vector<std::string> names;

	/*
	 * Asked of the file layer rather than kept here, so that a scan and an open are reading
	 * the very same directory.
	 */
	char const * user = CDFileClass::User_Path();
	if (user != NULL) {
		Scan_Folder(user, pattern, names);
	}

	for (int index = 0; ; index++) {
		char const * path = CDFileClass::Priority_Path(index);
		if (path == NULL) {
			break;
		}

		Scan_Folder(path, pattern, names);
	}

	Scan_Folder("", pattern, names);

	for (int index = 0; ; index++) {
		char const * path = CDFileClass::Search_Path(index);
		if (path == NULL) {
			break;
		}

		Scan_Folder(path, pattern, names);
	}

	std::sort(names.begin(), names.end(), [](std::string const & left, std::string const & right) {
		return(_stricmp(left.c_str(), right.c_str()) < 0);
	});

	return(names);
}
