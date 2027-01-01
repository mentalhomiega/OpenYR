/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "launcher_system.h"

/*
 * The launcher's content logic, without a window: the data file (content.ini) that lists the game
 * packages, the places a player's copy of Red Alert 2 and Yuri's Revenge may be found, and the community
 * mods; the state of each package and mod on disk; the sources found on this PC; copying package files
 * from a source; and installing a mod from a download. docs/INSTALLER.md describes the data file and the
 * flow. The tests drive this code against temporary folders.
 */
namespace launcher::content {

// A file the data file knows by content. Size zero and an empty digest mean "not given".
struct IdFileType
{
	std::wstring Name;
	std::uint64_t Size = 0;

	// Lower-case hex.
	std::string Sha256;
};

struct PackageType
{
	std::wstring Id;
	std::wstring Name;
	std::wstring Description;
	bool Required = false;

	// Each entry must be found; an entry lists alternatives ("audiomd.mix|audio.mix") and may hold a
	// wildcard ("movmd*.mix"). Any one alternative satisfies it.
	std::vector<std::vector<std::wstring>> Files;

	// Patterns the package copies when the source has them and that never decide its state.
	std::vector<std::wstring> Optional;

	// Sizes (and digests) of known good files. An installed file of another size makes the package "Update available".
	std::vector<IdFileType> Known;
};

enum class SourceKindType {
	Registry,	// the folder is a registry value
	Steam,		// a folder under steamapps\common in a Steam library
	Folder,		// a fixed folder, with %NAME% expanded from the environment
	Disc,		// the root of a disc in a drive
	Browse,		// a folder the player chose
};

struct SourceDefType
{
	std::wstring Id;
	std::wstring Name;
	SourceKindType Kind = SourceKindType::Folder;

	// Registry: the keys under HKLM and HKCU (both registry views are read) and the value that holds the folder.
	std::vector<std::wstring> Keys;
	std::wstring Value = L"InstallPath";

	// Steam: names under steamapps\common. Folder: full paths.
	std::vector<std::wstring> Folders;

	// Folders inside the source that may hold the files, besides its top ("." is implied).
	std::vector<std::wstring> SubFolders;

	// Disc: a file that must be on the disc.
	std::wstring Probe;

	// Files that identify the source by content. All must match for the source to count as verified.
	std::vector<IdFileType> Ids;
};

struct LinkType
{
	std::wstring Label;
	std::wstring Url;
};

struct ModType
{
	std::wstring Id;
	std::wstring Name;
	std::wstring Author;
	std::wstring Version;
	std::wstring Description;

	// The folder under the Mods folder.
	std::wstring Folder;

	// What the mod is for: "total", "submod" or "missions" (docs/INSTALLER.md), or empty for an ordinary mod. Any other
	// word in the file reads as empty.
	std::wstring Type;

	// Ids of the mods this one needs. For a submod or mission pack the first is the mod it goes on.
	std::vector<std::wstring> Needs;

	// Website, ModDB page and community link, in that order, each only when the entry has it.
	std::vector<LinkType> Links;
	std::wstring ModDbPage;

	// The download. Url is empty when the mod has none; Install then opens its ModDB page or first link, and
	// Install from file takes a zip or folder.
	std::wstring Url;
	std::uint64_t Size = 0;
	std::string Sha256;

	// The most the archive may unpack to, in bytes. Zero means 16 GB.
	std::uint64_t UnpackedLimit = 0;

	// Files that identify the mod's own data, any one of them. An archive with no mod.ini that holds one is
	// installed from the folder that holds it, with Manifest written as its mod.ini. Both are empty for a
	// mod that has no manifest in the data file.
	std::vector<std::wstring> Markers;
	std::string Manifest;

	// The files that belong to the mod, from its [Files.<Id>] section: paths below the mod's folder, with * and ?,
	// case ignored. An install from a folder or archive copies only these (and mod.ini); everything else is skipped
	// and logged. Empty means no filter. Require names files (patterns) that must be among them, or the install fails.
	std::vector<std::wstring> Files;
	std::vector<std::wstring> Require;

	// Files (patterns, as Files) that are moved up to the top of the mod's folder when installed from a folder or archive.
	// The CnCNet client keeps Mental Omega's maps in MapsMO\<kind>\, while the game opens a map by its name in the mod folder.
	std::vector<std::wstring> Flatten;

	// For a mission pack recognised by what it holds (launcher_pack.h): the folder of the zip that is the top of the pack, with
	// / and empty for the zip's own top, the files written over the unpacked ones, and which of its files are left out.
	std::optional<std::wstring> Root;
	std::vector<std::pair<std::wstring, std::string>> Added;
	std::function<bool(std::wstring const & below)> LeaveOut;

	// For the Browse list (docs/INSTALLER.md): whether we have played the mod with OpenYR, and its size in bytes as
	// the list states it (ApproxSize=); Size is only the size of a direct download.
	bool Tested = false;
	std::uint64_t ListSize = 0;
};

struct DataType
{
	std::vector<PackageType> Packages;
	std::vector<SourceDefType> Sources;
	std::vector<ModType> Mods;

	// Url= under [List]: where the game fetches the online mod list; empty when there is none or it is not https://.
	std::wstring ListUrl;

	// Entries or values that were dropped, for the log.
	std::vector<std::wstring> Warnings;

	PackageType const * Find_Package(std::wstring const & id) const;
	ModType const * Find_Mod(std::wstring const & id) const;
};

// Reads content.ini (UTF-8). False with the reason when the text is unusable as a whole; an entry with a
// bad link is kept without that link and noted in Warnings.
bool Parse_Data(std::string const & text, DataType & data, std::wstring & error);

// The most a mod list file may hold, in bytes, and the most entries read from it.
inline constexpr std::size_t ModListMaxBytes = 256 * 1024;
inline constexpr std::size_t ModListMaxEntries = 200;

// A mod list: the [Mod.<Id>] entries of content.ini plus a [List] section with Version=<number>. Comes from the
// network or a disk copy, so it is read as untrusted: an entry with an unsafe id or folder, or no name, is dropped;
// text is cut to length caps; a link that is not https:// is dropped; a download is kept only with an https://
// address, a size and a SHA-256 (otherwise the entry stays and has no download). Warnings say what was dropped.
struct ModListType
{
	std::uint64_t Version = 0;
	std::vector<ModType> Mods;
	std::vector<std::wstring> Warnings;
};

// False with the reason when the text is too large, has no [List] Version line or is not a data file.
bool Parse_Mod_List(std::string const & text, ModListType & list, std::wstring & error);

// Wildcard match of a file name against a pattern with * and ?, ignoring case.
bool Name_Matches(std::wstring const & pattern, std::wstring const & name);

// Where things are. Content and mods go beside the game; mods go in the Mods folder of the install folder.
// The game also reads the Mods folder of the data directory, so a mod installed there earlier still counts
// as installed and is read when the install folder holds no mod of that name.
struct PlacesType
{
	std::wstring Install;
	std::wstring Data;
	std::wstring Mods;

	// The Mods folder of the data directory; empty when the data directory is the install folder.
	std::wstring DataMods;

	// The folders the game finds its files in, in order.
	std::vector<std::wstring> Search;
};

// From the bytes of OPENTS.INI and the install folder, as the game works them out. A -DATADIR= argument
// replaces the data directory.
PlacesType Work_Out_Places(std::string const & opents_ini, std::wstring const & install, std::wstring const & data_override);

enum class StateType {
	Installed,
	Missing,
	UpdateAvailable,
};

struct PackageStatusType
{
	PackageType const * Package = nullptr;
	StateType State = StateType::Missing;

	// The file names (the first alternative of each entry) that were not found.
	std::vector<std::wstring> MissingFiles;
};

std::vector<PackageStatusType> Package_States(DataType const & data, PlacesType const & places);

// True when a required package is not installed.
bool Required_Missing(std::vector<PackageStatusType> const & states);

struct ModStatusType
{
	ModType const * Mod = nullptr;

	// Missing here means not installed.
	StateType State = StateType::Missing;
	std::wstring InstalledVersion;

	// Names of the mods this one needs that are not installed.
	std::vector<std::wstring> MissingNeeds;
};

// What a mod row offers, in button order. Every mod that is not installed has at least one action that
// does something: a download, its page, or an install from a file the player has.
enum class ModActionType {
	Download,		// Install_Mod from the data file's download
	OpenPage,		// open the ModDB page or first link
	FromFile,		// Install_Mod_From_Path with a zip or folder the player chooses
	Play,
};

std::vector<ModActionType> Mod_Actions(ModStatusType const & status);

// The page Install opens for a mod with no download: its ModDB page, else its first link; empty when it has none.
std::wstring Mod_Page(ModType const & mod);

// The sentence on a missing mod's row that says what Install does; empty when it has a download.
std::wstring Mod_Install_Note(ModType const & mod);

std::vector<ModStatusType> Mod_States(DataType const & data, PlacesType const & places);

// Compares dotted version numbers: -1, 0 or 1. A part that is not a number compares as text.
int Compare_Versions(std::wstring const & left, std::wstring const & right);

// What a source offers for one package.
struct OfferType
{
	std::wstring PackageId;

	// Full source path and the name it takes in the content folder.
	std::vector<std::pair<std::wstring, std::wstring>> Files;

	// True when the source has every file the package needs.
	bool Complete = false;
};

enum class VerifyType {
	Verified,		// every identifying file matched in size and digest
	Unverified,		// the data file gives no identifying files, so only names were checked
	Mismatch,		// an identifying file is there with other content
};

struct FoundSourceType
{
	std::wstring DefId;
	std::wstring Name;
	std::wstring Folder;
	VerifyType Verify = VerifyType::Unverified;
	std::vector<OfferType> Offers;
};

struct DiscoverOptionsType
{
	bool UseRegistry = true;
	bool UseDrives = true;

	// The Steam folder; empty takes it from the registry.
	std::wstring SteamFolder;

	// Folders the player chose, tried as "Another folder".
	std::vector<std::wstring> Browsed;
};

// The sources whose folders exist and offer at least one package file. A source that holds a file of a
// known size or digest with other content is not offered.
std::vector<FoundSourceType> Find_Sources(DataType const & data, DiscoverOptionsType const & options);

// One folder, whether or not a source's rules lead to it: named after the source whose identifying files it
// matches, or "Another folder" when none does. Empty when the folder offers nothing.
bool Inspect_Folder(DataType const & data, std::wstring const & folder, FoundSourceType & found);

struct CopyOptionsType
{
	// Hard-link instead of copying when the source and the destination are on one volume.
	bool Link = true;
	std::function<bool()> Cancelled;

	// Receives the file name and the bytes done and total of the whole offer.
	std::function<void(std::wstring const & name, std::uint64_t done, std::uint64_t total)> Progress;
};

enum class ResultType { Done, Cancelled, Failed };

// Puts the offer's files in the folder. A file already there is kept unless replace is set. Each file is
// written under a temporary name and renamed, so a failure leaves no half file. The sizes the package knows
// are checked on the result.
ResultType Copy_Offer(DataType const & data, OfferType const & offer, std::wstring const & folder, bool replace, CopyOptionsType const & options, std::wstring & error);

struct InstallOptionsType
{
	std::function<bool()> Cancelled;

	// A stage line ("Downloading", "Unpacking") and the bytes done and total of the stage.
	std::function<void(std::wstring const & stage, std::uint64_t done, std::uint64_t total)> Progress;

	// Tries of the download; each continues the partial file.
	unsigned Tries = 3;

	// An install from a path goes on top of the installed mod, for a patch or a part that comes on its own.
	// The new files take the place of installed ones of the same name, and nothing else of the mod is removed.
	bool Add = false;
};

// What stopped a folder move: the Windows error and the first file in the folder that was locked or could
// not be copied (relative to the folder, empty when none was found).
struct MoveFailureType
{
	unsigned long Error = 0;
	std::wstring File;
};

// How long a folder move keeps trying while a scanner or another program holds a file in it.
unsigned const FolderMoveRetryMs = 6000;

// Moves a folder to a name that does not exist, retrying for retry_ms on access-denied and sharing errors.
// With copy_fallback a move that still fails copies the folder tree and removes the source (an unremovable
// locked file stays in the source). Returns false with `failure` filled when nothing could be put in place;
// a failed copy leaves no partial `to`.
bool Move_Folder(std::wstring const & from, std::wstring const & to, unsigned retry_ms, bool copy_fallback, MoveFailureType & failure);

// Downloads the mod, checks its size and SHA-256, unpacks it in a staging folder inside the Mods folder
// and swaps it in as Mods\<Folder>. The old folder is put back on any failure, and nothing but the partial
// download, kept for a retry of the same download, is left behind. A mod with no Url fails.
ResultType Install_Mod(ModType const & mod, PlacesType const & places, InstallOptionsType const & options, std::wstring & error);

// Installs the mod from a zip or an unpacked folder the player chose, as Mods\<Folder>, with the limits and
// checks of a download. The mod root is the top of the zip (or folder) when it holds mod.ini, else its single
// top folder; with no mod.ini at that root the install is refused. An old folder is put back on any failure.
ResultType Install_Mod_From_Path(ModType const & mod, PlacesType const & places, std::wstring const & path, InstallOptionsType const & options, std::wstring & error);

// Which mod a zip or folder the player chose holds, as Install_Mod_From_Path takes it. A mod of the data file is known
// by its Marker files; when several match, the one with the id `preferred` is taken, else the first. Anything else
// needs a mod.ini at its top or in its single top folder, which names the mod; its Mods folder is then named after
// that top folder, the chosen folder or the zip. False with the reason when it does not look like a mod.
bool Identify_Mod(DataType const & data, std::wstring const & path, std::wstring const & preferred, ModType & mod, std::wstring & error);

// Which installed mod a zip or folder adds to, for one that does not hold a mod by itself: the installed mod of the
// data file whose Files list names the most of its files, `preferred` on a tie. False when none names any.
bool Identify_Addition(DataType const & data, PlacesType const & places, std::wstring const & path, std::wstring const & preferred, ModType & mod);

// Cleans up after an install that was killed: puts an old mod folder back when its mod folder is gone and
// removes half-unpacked staging folders. A partial download kept for a retry stays. Returns true when
// anything was found. The launcher calls it before it shows the content window.
bool Recover_Mod_Installs(DataType const & data, PlacesType const & places);

// A zip entry's name as a relative path with /, or empty when it could leave the folder the zip is unpacked in.
std::wstring Safe_Zip_Path(std::string const & name);

// Unpacks a zip into an existing empty folder, without the files `wanted` turns down (by relative path with /). An entry that would leave the folder, or a total larger
// than the limit, fails the whole unpack. When keep_going returns false (checked per entry and per block)
// the unpack stops: the result is false with an empty error.
bool Extract_Zip(std::wstring const & zip, std::wstring const & folder, std::uint64_t limit, std::wstring & error, ContinueType const & keep_going = nullptr,
	std::function<bool(std::wstring const & relative)> const & wanted = nullptr);

// The name of the folder inside the Mods folder that holds the download while it installs; the folder is
// next to Mods so that the swap stays on one volume.
inline constexpr wchar_t const * const DownloadFolder = L"openyr-download.tmp";

// Lines for the log and for /CONTENTSTATE: every package, source and mod with its state.
std::vector<std::wstring> Describe(DataType const & data, PlacesType const & places, std::vector<FoundSourceType> const & sources);

// "Id=name,size,sha256" lines for the package files found in a folder, for writing a source's identifying
// files into content.ini.
std::vector<std::wstring> Identify_Lines(DataType const & data, std::wstring const & folder);

// The text for a state, used in the window and the log.
wchar_t const * State_Text(StateType state);

// A job run on a thread of its own, so the window that started it keeps handling messages. The job gets a
// Cancelled test and a Progress sink to pass on to the work (an InstallOptionsType); the window's thread asks
// Finished, takes the newest progress line with Take_Progress and calls Cancel when the player presses Cancel.
// Only the newest progress line is kept, since a window draws no more than that. The destructor waits for the job.
class WorkerType
{
	public:
		using ProgressSinkType = std::function<void(std::wstring const & stage, std::uint64_t done, std::uint64_t total)>;
		using WorkType = std::function<void(std::function<bool()> const & cancelled, ProgressSinkType const & progress)>;

		explicit WorkerType(WorkType work);
		~WorkerType();
		WorkerType(WorkerType const &) = delete;
		WorkerType & operator=(WorkerType const &) = delete;

		// Asks the job to stop; its Cancelled test returns true from then on.
		void Cancel(void);

		// True once the job has returned.
		bool Finished(void) const;

		// Gives the newest progress line posted since the last call. False when there is none.
		bool Take_Progress(std::wstring & stage, std::uint64_t & done, std::uint64_t & total);

		// Waits for the job to return.
		void Join(void);

	private:
		std::atomic<bool> CancelRequested{false};
		std::atomic<bool> IsFinished{false};
		std::mutex Lock;
		bool HasProgress = false;
		std::wstring Stage;
		std::uint64_t Done = 0;
		std::uint64_t Total = 0;
		std::thread Thread;
};

}
