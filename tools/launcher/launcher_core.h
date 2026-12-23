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
#include <string>
#include <vector>

/*
 * The launcher's logic that does not touch the network or the window: beta names, the release feed,
 * the update decision, OPENTS.INI and the install record, and command-line quoting. The tests drive
 * this code directly.
 */
namespace launcher {

// The feed the launcher asks when OPENTS.INI names none: the newest releases, pre-releases included.
wchar_t const * const DefaultFeedUrl = L"https://api.github.com/repos/mentalhomiega/OpenYR/releases?per_page=10";

// The name of the launcher's own log file, kept in the user directory.
wchar_t const * const LogFileName = L"OpenYR-Launcher.log";

// A release name: "beta34" is major 34 with hotfix 0, "beta34.1" is major 34 with hotfix 1. Versions
// compare by major, then by hotfix.
struct BetaVersionType
{
	unsigned Major = 0;
	unsigned Hotfix = 0;

	auto operator<=>(BetaVersionType const &) const = default;
};

// "beta23" gives 23.0 and "beta34.1" gives 34.1. The hotfix is a number of 1 or more after one dot.
// False for any other name, including "beta" with no digits, "beta34." and "beta34.1.2".
bool Parse_Beta(std::wstring const & name, BetaVersionType & version);

// "Beta 23" for hotfix 0, "Beta 34.1" otherwise, for the dialog and the log.
std::wstring Beta_Label(BetaVersionType const & version);

// A parsed JSON value. Members keep the order the document gave them; a repeated key is found first.
struct JsonValueType
{
	enum class KindType { Null, Bool, Number, String, Array, Object };

	KindType Kind = KindType::Null;
	bool Bool = false;
	double Number = 0.0;
	std::string String;
	std::vector<JsonValueType> Items;

	// Object members: Keys[index] names Values[index].
	std::vector<std::string> Keys;
	std::vector<JsonValueType> Values;

	JsonValueType const * Find(char const * key) const;
};

// Parses a whole JSON document. The text must be UTF-8. On failure, error says why.
bool Json_Parse(std::string const & text, JsonValueType & value, std::string & error);

struct AssetType
{
	std::wstring Name;
	std::wstring Url;

	// The size in bytes the release gives, or zero when it gives none.
	std::uint64_t Size = 0;
};

struct ReleaseType
{
	std::wstring Tag;
	bool Draft = false;
	bool Prerelease = false;
	std::vector<AssetType> Assets;
	// The release's page on the web (html_url), empty when the feed gives none.
	std::wstring Page;
};

// Reads a GitHub release object (or a local copy of one) into release.
bool Parse_Release(std::string const & json, ReleaseType & release, std::wstring & error);

// Reads a feed that is one release object or an array of them, as GitHub's release list is.
bool Parse_Releases(std::string const & json, std::vector<ReleaseType> & releases, std::wstring & error);

// The release's OpenYR-<tag>-Setup.exe and its .sha256. Both must be present.
bool Choose_Release_Assets(ReleaseType const & release, AssetType & setup, AssetType & checksum, std::wstring & error);

// The names of a release's file list and of its patch for an installed build. The patch holds only the
// files that differ from that build. See docs/LAUNCHER.md.
std::wstring Files_Asset_Name(std::wstring const & tag);
std::wstring Patch_Asset_Name(std::wstring const & tag, std::wstring const & installed);

// The saved-game revision a release's file list gives in "saves", or zero when it gives none.
unsigned File_List_Save_Revision(std::string const & json);

// "3.1 MB", "820 KB" or "12 bytes", for a download the player is asked to accept.
std::wstring Download_Size_Text(std::uint64_t bytes);

// The SHA-256 digest a checksum file holds, in lower-case hex. The file is one hex digest, optionally
// followed by a space and a file name, as sha256sum writes it. A second line with text, a control
// character other than tab and line ends, or a token that is not 64 hex digits makes it false.
bool Parse_Checksum(std::string const & text, std::string & digest);

struct UpdateType
{
	bool Offer = false;
	BetaVersionType Installed;
	BetaVersionType Offered;
	std::wstring Tag;
	AssetType Setup;
	AssetType Checksum;

	// The release's file list and its patch from the installed build, when both are present and the
	// patch is small enough (see DefaultPatchMaxPercent). The update then tries the patch before the setup.
	bool UsePatch = false;
	AssetType Files;
	AssetType Patch;

	// What the player downloads if all goes as planned: the patch or the setup. Zero when the feed gives no size.
	std::uint64_t DownloadBytes = 0;

	// The offered release's page on the web, as the feed gives it.
	std::wstring Page;

	// True when the offered release is a pre-release, which the player is told is experimental.
	bool Experimental = false;

	// True when the feed lists the installed build as a pre-release. Set by Evaluate_Feed only.
	bool InstalledExperimental = false;

	// Why an update is or is not offered, for the log.
	std::wstring Reason;
};

// A patch is used only when its size is at most this percent of the setup's. [Update] PatchMaxPercent=
// changes it; 0 turns patches off. A feed that gives no sizes does not limit the patch.
inline constexpr unsigned DefaultPatchMaxPercent = 80;

// Compares the installed build (beta number) with the release. An update is offered only for a newer
// beta that has both assets. A build that is not a beta name is never offered over. A draft is never
// offered; a pre-release is offered, marked Experimental, unless offer_experimental is false.
UpdateType Decide_Update(std::wstring const & installed, ReleaseType const & release, unsigned patch_max_percent = DefaultPatchMaxPercent, bool offer_experimental = true);

// Reads a feed's text and decides, for the installed build, whether to offer its release. Offer is false
// with the reason in Reason when the feed does not parse, names nothing newer, or names assets its kind
// of feed may not use (see Asset_Sources_Allowed). A feed that lists several releases offers the newest
// beta that qualifies.
UpdateType Evaluate_Feed(std::wstring const & installed, std::wstring const & feed, std::string const & body, unsigned patch_max_percent = DefaultPatchMaxPercent, bool offer_experimental = true);

// Where a feed or download comes from: an https:// URL, an absolute local path, or something refused. (The tests also
// reach a loopback http:// server when OPENYR_TEST_LOOPBACK_HTTP=1; it counts as Https.)
enum class SourceType { Https, LocalFile, Refused };
SourceType Source_Kind(std::wstring const & url);

// True when the offered assets may be fetched for this feed. A feed read over https may only name
// https assets, so a release feed cannot send the update copy to a file on the player's disk. A local
// feed, used by the tests, may name either. On false, reason says which asset was refused.
bool Asset_Sources_Allowed(std::wstring const & feed, UpdateType const & update, std::wstring & reason);

// The switch the game gives the launcher when the player presses Update. Its value is the game's
// process id, which the launcher waits for before it starts the update.
wchar_t const * const UpdateNowSwitch = L"/UPDATENOW=";

// The launcher's command line for an update the player asked for in the game.
std::wstring Update_Now_Command(std::wstring const & launcher_path, std::uint32_t game_process);

// A process id written in decimal digits only, and not zero. False for anything else.
bool Parse_Process_Id(std::wstring const & text, std::uint32_t & process);

// The largest download, in bytes, that the update copy accepts. The setup with its package is far smaller.
inline constexpr std::uint64_t DownloadLimit = 512ull * 1024 * 1024;

// True when a download of the declared length (zero when the server gave none) that has received the
// given number of bytes is within the limit and has not passed its declared length.
bool Download_Size_Allowed(std::uint64_t declared, std::uint64_t received);

// What the launcher was doing when a network request failed. The download code fills one in, and the
// functions below turn it into the line the player and the log get.
enum class NetStepType { Connect, Answer, Read, Redirect };

struct NetFailureType
{
	// The host that failed. After a redirect this is the host the redirect named, not the one in the address.
	std::wstring Host;

	// The file being fetched, for the message. May be empty.
	std::wstring Item;

	NetStepType Step = NetStepType::Connect;

	// The WinHTTP or Windows error code, or zero when the server answered.
	std::uint32_t Code = 0;

	// The HTTP status when the server answered with a refusal, or zero.
	unsigned Status = 0;
};

// The short words for a WinHTTP error code ("timed out", "the connection was reset"), or "error N" for one we do not know.
std::wstring Net_Error_Text(std::uint32_t code);

// One plain sentence for the dialog: what failed, from which host, and why. The step and error code go in the log line, see Net_Failure_Detail.
std::wstring Describe_Net_Failure(NetFailureType const & failure);

// The same failure with the step and the codes, for the log.
std::wstring Net_Failure_Detail(NetFailureType const & failure);

// True when another try can help: a timeout, a dropped or reset connection, a name that did not resolve,
// a cut-off download, or a server that is busy (408, 429, 5xx). A refusal (403, 404), a bad certificate or
// a bad address stays the same on the next try.
bool Is_Retryable_Failure(NetFailureType const & failure);

// How many tries a download gets, and the wait in milliseconds before try number `next_attempt` (2 is the
// first retry): 2 s, 6 s, then 15 s.
inline constexpr unsigned MaxDownloadAttempts = 4;
unsigned Retry_Delay_Ms(unsigned next_attempt);

// What to do with a partial file after the server answered a request that asked to continue at `have`.
enum class ResumeActionType
{
	// Write the body after the bytes already on disk.
	Append,
	// Throw the partial file away and write the body from its start: the server sent the whole file, or no usable range.
	Restart,
	// The file on disk is already the whole file.
	Complete,
	// The answer does not fit the partial file (another size or another start); the partial file must go and the download start again.
	Discard
};

struct ResumeDecisionType
{
	ResumeActionType Action = ResumeActionType::Restart;

	// The size of the whole file when the answer tells it, or zero.
	std::uint64_t Total = 0;
};

// Decides from the status of the answer (200, 206 or 416), its Content-Range header text (may be empty), the
// length the answer announced for its body (zero when none) and the bytes already on disk.
ResumeDecisionType Plan_Resume(std::uint64_t have, unsigned status, std::wstring const & content_range, std::uint64_t body_length);

// The file name at the end of a URL's path, without the query, for messages.
std::wstring Url_File_Name(std::wstring const & url);

// True for a redirect status that carries a Location (301, 302, 303, 307, 308).
bool Is_Redirect_Status(unsigned status);

// Joins a Location header to the address that sent it: an absolute https:// address is kept; a path
// beginning with / is put on the sender's host. Empty when the result is not https, so a redirect
// to plain http is refused (see Source_Kind).
std::wstring Resolve_Redirect(std::wstring const & from_url, std::wstring const & location);

// The OpenYR settings the launcher reads from OPENTS.INI.
struct ConfigType
{
	std::wstring DataDirectory;
	std::wstring UserDirectory;
	std::wstring FeedUrl;
	bool Check = true;

	// Whether the launcher asks about an update itself. By default the game offers it on its title menus.
	bool AskInLauncher = false;

	// Whether a pre-release is offered, marked as experimental. [Update] OfferExperimental=.
	bool OfferExperimental = true;

	// See DefaultPatchMaxPercent.
	unsigned PatchMaxPercent = DefaultPatchMaxPercent;
};

// Reads OPENTS.INI text. A missing key takes its default; UserDirectory is returned as the setup writes it.
ConfigType Read_Config(std::wstring const & ini_text);

// Value of key under section in INI text, trimmed. Section and key names are case-insensitive, and
// everything from a ';' to the end of a line is a comment, as the game reads it. The first match wins.
bool Ini_Value(std::wstring const & text, wchar_t const * section, wchar_t const * key, std::wstring & value);

// Converts text between encodings. Invalid bytes become replacement characters.
std::wstring Ansi_To_Wide(std::string const & text);
std::wstring Utf8_To_Wide(std::string const & text);
std::string Wide_To_Utf8(std::wstring const & text);

// The text in the system code page, the encoding the game reads its INI files in. Characters the code page lacks become '?'.
std::string Wide_To_Ansi(std::wstring const & text);

// One argument, quoted so that CommandLineToArgvW and the C runtime read it back unchanged.
std::wstring Quote_Argument(std::wstring const & arg);

// True when the folder is an update folder directly inside temp_root: a name that starts with
// "OpenYR-Update-" and has more after it. Compared without regard to case or a trailing separator.
// Only such a folder is ever removed after an update, so a launcher started by hand from the
// install, with the update switches, cannot delete the install.
bool Is_Update_Folder(std::wstring const & folder, std::wstring const & temp_root);

// True when a path can sit inside a quoted argument of "cmd.exe /c" and reach the command unchanged.
// cmd.exe expands %NAME% even inside quotes, and a quote or a line end ends the argument.
bool Is_Safe_For_Cmd(std::wstring const & path);

// Lower-case hex text of the given number of random bytes from the system's generator, or an empty
// string when the generator fails.
std::wstring Random_Hex(unsigned bytes);

// Creates the folder, whose parent must exist, so that only the current user and SYSTEM can open it
// and what is made inside it. Fails when the folder already exists, so a name another user made
// beforehand is never taken over.
bool Create_Private_Folder(std::wstring const & path, std::wstring & error);

// Appends a line to the log, prefixed with the local time. Nothing is written when the file cannot be opened.
void Append_Log(std::wstring const & path, std::wstring const & line);

}
