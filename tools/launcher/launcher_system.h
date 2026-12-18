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
 * The launcher's Windows work: the feed and download over WinHTTP, the SHA-256 check with BCrypt,
 * the running-game check, process start and wait, temporary folders, and the dialogs. The logic is
 * in launcher_core.
 */
namespace launcher {

// Reads a file into memory, false when it cannot be read or is larger than the limit.
bool Read_Bytes(std::wstring const & path, std::string & bytes, std::uint64_t limit);

// The text of a feed: an https:// URL is fetched with short timeouts and up to `attempts` tries; a local path is
// read. False with the reason in error (the host, the step and the cause, see Describe_Net_Failure).
bool Fetch_Text(std::wstring const & source, std::string & body, std::wstring & error, unsigned attempts = 2);

// Where the download code writes what it does (each try, each redirect, each failure with its host and error code), for the install log. Pass an empty function to stop.
void Set_Network_Log(std::function<void(std::wstring const &)> const & sink);

// Receives the bytes done and the total (zero when unknown). It may pump messages.
using ProgressType = std::function<void(std::uint64_t done, std::uint64_t total)>;

// Like ProgressType, but returning false stops the work (a cancel).
using ContinueType = std::function<bool(std::uint64_t done, std::uint64_t total)>;

// Copies a download to a file, or a local file, with the retries of Download_To_File. The file is removed when the download fails.
bool Download_File(std::wstring const & source, std::wstring const & path, ProgressType const & progress, std::wstring & error);

// How Download_To_File fetches. The defaults are the update's.
struct DownloadOptionsType
{
	// The largest file accepted, in bytes. Zero means DownloadLimit.
	std::uint64_t Limit = 0;

	// Continue a partial file at the path with a range request, and keep it when the download fails or is cancelled.
	bool Resume = false;

	// Polled between blocks; the download stops with the error "Cancelled." when it returns true.
	std::function<bool()> Cancelled;

	// The longest the whole download may take. Zero means 15 minutes.
	DWORD TotalMs = 0;
};

// Fetches an https:// URL or copies a local file to the path, in blocks, so a cancel takes effect at the next one.
// A redirect is followed one hop at a time, so an error names the host that failed. A try that fails for a reason
// that can pass (a timeout, a dropped connection, a busy server) is repeated up to MaxDownloadAttempts times with
// a growing wait, continuing the part already on disk by a range request when the server allows it, and the proxy
// settings alternate between tries. Without Resume the file is removed when the download fails. With it, a failed
// download leaves the part for the next try.
bool Download_To_File(std::wstring const & source, std::wstring const & path, DownloadOptionsType const & options, ProgressType const & progress, std::wstring & error);

// The SHA-256 digest of a file, in lower-case hex. When keep_going returns false the check stops, and the
// result is false with an empty error.
bool Sha256_File(std::wstring const & path, std::string & digest, std::wstring & error, ContinueType const & keep_going = nullptr);

// The game executable of an install: OpenYRGame.exe, or the Game.exe of a build before the rename when only that is there.
std::wstring Game_Exe_Path(std::wstring const & folder);

// True when the game (OpenYRGame.exe, or the older Game.exe) is running from this folder. Other copies do not count.
bool Game_Running(std::wstring const & folder);

// The full path of this executable.
std::wstring Module_Path(void);

// The folder a path lies in, without the trailing separator.
std::wstring Folder_Of(std::wstring const & path);

// A new empty folder in the temporary folder for one update, with an unguessable name and open to this user and SYSTEM only.
bool Make_Update_Folder(std::wstring & folder, std::wstring & error);

// Starts a command line in a folder. The process handle is returned in info and must be closed.
bool Start_Process(std::wstring const & command_line, std::wstring const & folder, DWORD flags, PROCESS_INFORMATION & info, std::wstring & error);

// Handles the window messages that are waiting.
void Pump_Messages(void);

// Waits for a process while keeping the window responsive. False on timeout; code is the exit code.
bool Wait_For_Process(HANDLE process, DWORD timeout_ms, DWORD & code);

// Deletes an update folder a few seconds from now, after this process has exited. A folder that is
// not an OpenYR-Update-* folder directly in the temporary folder is left alone.
void Schedule_Folder_Removal(std::wstring const & folder);

// Writes UTF-8 text to standard output, when the process has one. Used by the check-only run.
void Write_Stdout(std::wstring const & text);

// Silent runs (/QUIET and /CHECKONLY) show no dialog. Set it before any dialog could appear; the
// callers log what they would have shown.
void Set_Silent(bool silent);

// The question before an update. True when the player chooses Yes. A silent run answers no.
bool Ask_Update(std::wstring const & question);

// Sends bytes to an https address with POST. `header` is one extra header line ending in \r\n, or empty. False with the
// reason in error when no answer came; status is the HTTP status of the answer (0 when none).
bool Http_Post(std::wstring const & url, std::string const & body, std::wstring const & content_type, std::wstring const & header, unsigned timeout_ms, unsigned & status, std::wstring & error);

// A question with a body of text and a fold-out detail, for what is about to be sent. True when the player chooses the
// first button; a silent run answers no.
bool Ask_Send(std::wstring const & instruction, std::wstring const & content, std::wstring const & detail, std::wstring const & yes_label, std::wstring const & no_label);

// A message box with the launcher's title. A silent run shows none.
void Show_Message(std::wstring const & text, bool is_error);

// What the mod picker shows and what the player chose.
struct ModPickerRequestType
{
	std::vector<std::wstring> Names;
	std::vector<std::wstring> Descriptions;

	// The row selected when the window opens, and the row chosen when the player presses Play.
	int Selected = 0;

	// The check box "Do not ask again", which starts as given.
	bool DontAskAgain = false;

	// Shows a Game files button. Pressing it closes the picker without playing, sets OpenContent and keeps
	// the selected row in Selected.
	bool ContentButton = false;
	bool OpenContent = false;
};

// Shows the mod picker and waits. True when the player presses Play, and Selected is then the chosen row.
// Cancel, the close button and Escape give false. DontAskAgain holds the check box either way.
bool Show_Mod_Picker(ModPickerRequestType & request);

// A small window with a line of text and a progress bar, shown while the update works.
class ProgressWindowType
{
	public:
		ProgressWindowType(void);
		~ProgressWindowType(void);

		ProgressWindowType(ProgressWindowType const &) = delete;
		ProgressWindowType & operator = (ProgressWindowType const &) = delete;

		bool Create(std::wstring const & title);
		void Set_Line(std::wstring const & text);

		// A percentage from 0 to 100, or -1 for a bar that only shows that work is going on.
		void Set_Percent(int percent);
		void Pump(void);
		void Close(void);

		HWND Handle(void) const { return Window; }

	private:
		HWND Window;
		HWND Line;
		HWND Bar;
		HFONT Font;
};

}
