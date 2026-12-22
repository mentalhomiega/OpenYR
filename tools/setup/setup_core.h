/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <windows.h>

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

/*
 * The logic behind OpenYR-Setup.exe: finding Yuri's Revenge, installing OpenYR beside it,
 * updating that install and removing it. It has no window, so the tests drive the same code.
 * Every path is wide and absolute, and nothing here writes to a Yuri's Revenge folder.
 */
namespace setup {

// One file of the package, named relative to the package root with backslashes.
struct PayloadFileType
{
	std::wstring Name;
	std::string Data;
};

// The build named by OPENYR-BUILD.txt in a package. Empty fields when the package has no such file.
struct BuildType
{
	std::wstring Build;
	std::wstring Commit;
};

// Reads every file of a package laid out in a folder.
bool Load_Folder_Payload(std::wstring const & folder, std::vector<PayloadFileType> & files, std::wstring & error);

// Expands the raw deflate data of one zip entry into exactly size bytes. False when the data is damaged.
using InflateType = std::function<bool(char const * packed, std::size_t packed_size, std::size_t size, std::string & out)>;

// Reads every file of a zip archive. Entries are stored without compression, as the packager writes
// the setup's package, unless inflate is given: the launcher's patch zips are deflated and it passes one.
bool Load_Zip_Payload(std::string const & archive, std::vector<PayloadFileType> & files, std::wstring & error, InflateType const & inflate = nullptr);

// Reads the package appended to the setup executable, from its trailer. False with no
// error text when the executable carries no package.
bool Read_Embedded_Archive(std::wstring const & exe, std::string & archive, std::uint64_t & stub_bytes, std::wstring & error);

BuildType Package_Build(std::vector<PayloadFileType> const & files);

// A Yuri's Revenge install that has the two archives the game needs.
struct CandidateType
{
	std::wstring Folder;
	std::wstring Source;
};

struct FindOptionsType
{
	// Asks the registry for install paths. Off in the tests.
	bool UseRegistry = true;

	// Looks in the default Steam, Origin and EA App folders. Off in the tests.
	bool UseDefaultFolders = true;

	// The Steam folder to read libraryfolders.vdf from. Empty takes it from the registry.
	std::wstring SteamFolder;
};

// Every valid install the options find, in the order: registry, Steam, Origin, EA App. A folder is listed once.
std::vector<CandidateType> Find_Yuri_Installs(FindOptionsType const & options);

// True when the folder holds ra2md.mix and ra2.mix.
bool Is_Yuri_Folder(std::wstring const & folder);

// What the player is told about a folder that is not one: what it lacks and what to do. Empty when it is one.
std::wstring Yuri_Folder_Problem(std::wstring const & folder);

// The libraries a Steam folder lists in steamapps\libraryfolders.vdf, the Steam folder included.
std::vector<std::wstring> Steam_Library_Folders(std::wstring const & steam_folder);

// The folder OpenYR installs to unless the player picks another: <system drive>\Games\OpenYR, or the install an earlier
// setup made in %LOCALAPPDATA%\Programs\OpenYR when one is there (it is updated where it is).
std::wstring Default_Install_Folder(void);

// %LOCALAPPDATA%\Programs\OpenYR, where setups before the portable layout installed.
std::wstring Legacy_Install_Folder(void);

// <system drive>\Games\OpenYR: where a new install goes, and where an install under AppData is offered a move to.
std::wstring Portable_Install_Folder(void);

// Where the shortcuts and the Apps & Features entry go. An empty field takes the player's own folder.
struct LocationType
{
	std::wstring DesktopFolder;
	std::wstring ProgramsFolder;
	std::wstring UninstallKey;
};

// What an install at a folder holds, from its record. Present is false when there is no record.
// Files holds only names that stay inside the install folder and are not the player's own files
// (user\, Debug\, OPENTS.INI and the record). An update and an uninstall delete just those; any
// other line of the record's [Files] list is kept in Refused and left alone.
struct InstalledType
{
	bool Present = false;
	std::wstring Build;
	std::wstring Commit;
	std::wstring Yuri;
	std::vector<std::wstring> Files;
	std::vector<std::wstring> Refused;
};

InstalledType Read_Installed(std::wstring const & folder);

// Writes the install record (openyr-install.ini) in the folder: the build, the Yuri's Revenge folder
// and the install's file list. The launcher's patch uses it to record the build it brought the install to.
bool Write_Install_Record(std::wstring const & folder, BuildType const & build, std::wstring const & yuri, std::vector<std::wstring> const & files, std::wstring & error);

// Name of the uninstaller the setup copies into an install. It is in the record's file list but not in a package.
inline constexpr wchar_t const * const UninstallerFileName = L"Uninstall OpenYR.exe";

// Sets DisplayVersion of the Apps & Features entry, when the install has one. A patch changes the build without the setup.
void Update_Display_Version(LocationType const & where, std::wstring const & build);

// Empty when the folder can take an install of OpenYR for the Yuri's Revenge folder given. Otherwise the reason.
std::wstring Check_Install_Folder(std::wstring const & folder, std::wstring const & yuri);

// Reports progress as a percentage, from -1 for "no change", and a line of text. Either may be empty.
using ReportType = std::function<void(int percent, std::wstring const & line)>;

struct InstallType
{
	std::wstring Yuri;
	std::wstring Folder;
	bool Desktop = true;

	// Set by the launcher's update: a desktop shortcut this install already has is refreshed, and none is added.
	bool KeepDesktop = false;

	// False writes no shortcut and no Apps & Features entry. The tests use it to stay off the player's desktop.
	bool Shortcuts = true;

	// The setup executable's own bytes, without its package, copied as the uninstaller. Empty skips the copy.
	std::wstring UninstallerSource;
	std::uint64_t UninstallerBytes = 0;

	LocationType Where;
};

// Installs or updates OpenYR. Settings and saves under user\ are kept on an update, and so are the keys
// OPENTS.INI holds outside [Paths], which the setup rewrites.
bool Install_Package(InstallType const & request, std::vector<PayloadFileType> const & files, ReportType const & report, std::wstring & error);

struct UninstallType
{
	std::wstring Folder;
	bool DeleteData = false;
	LocationType Where;

	// False leaves the shortcuts and the Apps & Features entry alone. The tests use it, as the install does.
	bool Shortcuts = true;
};

struct MoveType
{
	std::wstring From;
	std::wstring To;

	// False writes no shortcut and no Apps & Features entry. The tests use it.
	bool Shortcuts = true;
	LocationType Where;
};

// Moves an install to another folder: its files, settings, saves and mods are copied and checked in the new folder, the
// text of OPENTS.INI that names the old folder is changed to the new one, and the shortcuts and the Apps & Features entry
// are pointed at the new folder. The old folder is left as it was, whole, until the caller removes it (the launcher that
// is running from it cannot). On any failure the new folder is removed again and the old install is untouched.
bool Move_Install(MoveType const & request, ReportType const & report, std::wstring & error);

// Removes what the install record names, its shortcuts and its Apps & Features entry. Settings and
// saves are removed only when DeleteData is set. OPENTS.INI keeps the player's own keys unless it is set.
// A file that could not be removed is added to left;
// the uninstaller running from the folder is one of them.
bool Uninstall_Package(UninstallType const & request, ReportType const & report, std::wstring & error, std::vector<std::wstring> & left);

// Starts the launcher in the folder, or OpenYRGame.exe when the install has none, with the folder as its working directory. False when it cannot start.
bool Launch_Game(std::wstring const & folder, std::wstring & error);

// The text of a path or name that a setup run prints or stores; false when it has characters
// the Windows ANSI code page cannot hold, which the game could not read back.
bool Is_Plain_Text(std::wstring const & text);

// Reads a file into memory, false when it cannot be read.
bool Read_File_Bytes(std::wstring const & path, std::string & bytes);

}
