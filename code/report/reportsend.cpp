/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "report/reportsend.h"

#include "_rules.h"
#include "ccini.h"
#include "data.h"
#include "diskfile.h"
#include "cncnet/cncnethttp.h"
#include "dbgprint.h"
#include "gamedirs.h"
#include "language/language.h"
#include "msgbox.h"
#include "opents_build.h"
#include "replay.h"
#include "report/reportupload.h"
#include "voc.h"
#include "wallclock.h"

#include <cstdio>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <set>
#include <string>
#include <thread>
#include <vector>

#if defined(_WIN32)
#include <windows.h>
#include <shlobj.h>
#endif


namespace fs = std::filesystem;


namespace {

// The out-of-sync report this seat wrote during the match now running, if any.
std::string PendingDesyncPath;

// Every out-of-sync report this seat wrote during this run.
std::vector<fs::path> RunDesyncPaths;

// When this run began, to tell its crash and freeze folders from older ones.
fs::file_time_type const RunStart = fs::file_time_type::clock::now();

// These are never freed: the sender thread may still be inside an upload when the game exits.

// Whether the sender is working through the waiting folder, and whether it was asked for again meanwhile.
ReportRoundsClass & Rounds = *new ReportRoundsClass();

// The reports whose send failed during this run. The sender thread is the only user.
std::set<std::string> & FailedThisRun = *new std::set<std::string>();

// What the player is still to be told about the reports he chose to send.
ReportResultsClass & Results = *new ReportResultsClass();

// How long one upload may take before it is left for the next start.
constexpr int SEND_TIMEOUT_MS = 30000;


struct SettingsType
{
	ReportPolicy Policy = ReportPolicy::Ask;
	std::string URL;
	ReportDecision Decision = ReportDecision::Skip;		// Report_Decide(Policy, URL), set by Read_Settings.
};


SettingsType Read_Settings(void)
{
	char text[512];
	SettingsType settings;
	ConfigINI.Get_String("Options", "ReportUpload", "ask", text, sizeof(text));
	settings.Policy = Report_Policy_From_Text(text);
	ConfigINI.Get_String("Options", "ReportURL", REPORT_DEFAULT_URL, text, sizeof(text));
	settings.URL = text;
	settings.Decision = Report_Decide(settings.Policy, settings.URL);
	return(settings);
}


fs::path Pending_Folder(void)
{
	return(fs::path(User_Directory()) / "Reports" / "pending");
}


// Zips the player can hand over: those they saved, and those that could not be sent.
fs::path Kept_Folder(void)
{
	return(fs::path(User_Directory()) / "Reports");
}


// The crash handler writes its folders beside the executable, not in the user folder.
fs::path Exceptions_Folder(void)
{
#if defined(_WIN32)
	std::string const exe = Executable_Path();
	if (!exe.empty()) {
		return(fs::path(exe).parent_path() / "Exceptions");
	}
#endif
	return(fs::path("Exceptions"));
}


std::string Utc_Text(char const * format)
{
	std::time_t const now = std::time(nullptr);
	std::tm parts{};
	Utc_Time(now, parts);
	char text[32];
	std::strftime(text, sizeof(text), format, &parts);
	return(text);
}


// A name for the report that sorts by age and cannot clash with another seat's.
std::string New_Report_Id(ReportKind kind)
{
	unsigned long process = 0;
#if defined(_WIN32)
	process = GetCurrentProcessId();
#endif
	static int count = 0;
	char id[96];
	std::snprintf(id, sizeof(id), "%s-%s-%lu-%d", Utc_Text("%Y%m%d-%H%M%S").c_str(), Report_Kind_Name(kind), process, ++count);
	return(id);
}


char const * Kind_Text(ReportKind kind)
{
	switch (kind) {
		case ReportKind::Hang:		return(Fetch_String(TXT_REPORT_KIND_HANG));
		case ReportKind::Desync:	return(Fetch_String(TXT_REPORT_KIND_DESYNC));
		default:					return(Fetch_String(TXT_REPORT_KIND_CRASH));
	}
}


// Puts the file on the clipboard as a copied file, which a chat program takes as an attachment on Ctrl+V.
bool Copy_File_To_Clipboard(fs::path const & path)
{
#if defined(_WIN32)
	std::error_code error;
	std::wstring const name = fs::absolute(path, error).wstring();
	std::size_t const bytes = sizeof(DROPFILES) + (name.size() + 2) * sizeof(wchar_t);
	HGLOBAL const memory = GlobalAlloc(GHND, bytes);
	if (memory == nullptr) {
		return(false);
	}
	DROPFILES * const drop = static_cast<DROPFILES *>(GlobalLock(memory));
	drop->pFiles = sizeof(DROPFILES);
	drop->fWide = TRUE;
	std::memcpy(drop + 1, name.data(), name.size() * sizeof(wchar_t));
	GlobalUnlock(memory);

	bool copied = false;
	if (OpenClipboard(nullptr)) {
		EmptyClipboard();
		copied = SetClipboardData(CF_HDROP, memory) != nullptr;
		CloseClipboard();
	}
	if (!copied) {
		GlobalFree(memory);
	}
	return(copied);
#else
	(void)path;
	return(false);
#endif
}


void Tell_Player(int text, std::string const & detail)
{
	std::vector<char> message(detail.size() + 1024);
	std::snprintf(message.data(), message.size(), Fetch_String(text), detail.c_str());
	WWMessageBox().Process(message.data(), TXT_OK);
}


// The folder in full, as the player would look for it.
std::string Shown_Folder(fs::path const & folder)
{
	std::error_code error;
	fs::path const full = fs::absolute(folder, error);
	return((error ? folder : full).lexically_normal().string());
}


/// <summary>
/// Writes the zip to the kept folder, copies it to the clipboard and tells the player where it is.
/// Returns false, after telling the player why, when the file cannot be written.
/// </summary>
bool Hand_Over(std::string const & id, std::string const & zip)
{
	std::error_code error;
	fs::create_directories(Kept_Folder(), error);
	fs::path const path = Kept_Folder() / (id + ".zip");
	if (!Write_Disk_File(path, zip)) {
		DebugString("Report: could not save %s\n", id.c_str());
		Tell_Player(TXT_REPORT_SAVE_FAILED, path.string());
		return(false);
	}
	bool const copied = Copy_File_To_Clipboard(path);
	DebugString("Report: saved %s (%u bytes), %s\n", id.c_str(), static_cast<unsigned>(zip.size()), copied ? "copied" : "not copied");
	Tell_Player(TXT_REPORT_SAVED, path.string());
	return(true);
}


/// <summary>
/// Settles one report: builds its zip, asks if the settings say to, then queues it. Returns
/// true when it was queued.
/// </summary>
bool Offer_Report(SettingsType const & settings, ReportKind kind, std::vector<ReportFileType> const & files, std::string const & session_key)
{
	ReportDecision const decision = settings.Decision;
	if (decision == ReportDecision::Skip || files.empty()) {
		return(false);
	}

	// The zip is built before the dialog, because the files it leaves out are part of what the dialog lists.
	std::vector<ReportFileType> kept;
	std::vector<ReportFileType> left_out;
	std::string zip;
	std::string error;
	if (!Report_Build_Zip(files, REPORT_MAX_BYTES, kept, left_out, zip, error)) {
		DebugString("Report: could not build the %s report: %s\n", Report_Kind_Name(kind), error.c_str());
		return(false);
	}
	if (kept.empty()) {
		return(false);
	}

	if (decision == ReportDecision::Ask) {
		std::string const list = Report_File_List_Text(kept, left_out, zip.size());
		std::vector<char> message(list.size() + 1024);
		std::snprintf(message.data(), message.size(), Fetch_String(TXT_REPORT_ASK), Kind_Text(kind), list.c_str());
		int const choice = WWMessageBox().Process(message.data(), TXT_REPORT_SEND, TXT_REPORT_DONT_SEND, TXT_REPORT_SAVE);
		if (choice == 2) {
			Hand_Over(New_Report_Id(kind), zip);
			return(false);
		}
		if (choice != 0) {
			DebugString("Report: the player chose not to send the %s report\n", Report_Kind_Name(kind));
			return(false);
		}
	}

	std::string const id = New_Report_Id(kind);
	std::string const meta = Report_Meta_Json(OPENTS_COMMIT, kind, Utc_Text("%Y-%m-%dT%H:%M:%SZ"), id, session_key);
	if (!Report_Queue(Pending_Folder(), id, zip, meta, error)) {
		DebugString("Report: could not queue the %s report: %s\n", Report_Kind_Name(kind), error.c_str());
		return(false);
	}
	DebugString("Report: queued %s (%u bytes)\n", id.c_str(), static_cast<unsigned>(zip.size()));
	if (decision == ReportDecision::Ask) {
		Results.Expect(id);
	}
	return(true);
}


void Offer_Folders(SettingsType const & settings)
{
	for (fs::path const & folder : Report_Undecided_Folders(Exceptions_Folder())) {
		bool const queued = Offer_Report(settings, Report_Kind_From_Folder(folder), Report_Folder_Files(folder), std::string());
		// With no receiver set the folder is left unanswered, so that setting one later still
		// offers it.
		if (settings.Decision != ReportDecision::Skip) {
			Report_Mark_Decided(folder, queued);
		}
	}
}


// Sends the reports that wait now, oldest first, until one fails in a way that is worth another try.
void Send_Round(std::string const & url, fs::path const & pending, fs::path const & kept)
{
	std::vector<std::string> const waiting = Report_Pending_Ids(pending);
	for (std::string const & id : waiting) {
		std::string zip;
		std::string meta;
		{
			// Closed before the files are removed, since Windows keeps an open file.
			Read_Disk_File(pending / (id + ".zip"), zip);
			Read_Disk_File(pending / (id + ".json"), meta);
		}
		std::string answer;
		std::string error;
		int status = 0;
		CnCNet_Http_Post(url, zip, "application/zip", "X-OpenYR-Report: " + meta + "\r\n", SEND_TIMEOUT_MS, 4096, answer, error, &status);
		ReportSendResult const result = Report_Classify_Send(status);
		if (result == ReportSendResult::Sent) {
			DebugString("Report: sent %s\n", id.c_str());
			Report_Remove_Pending(pending, id);
			Results.Settle(id, result);
			continue;
		}
		if (result == ReportSendResult::Refused) {
			DebugString("Report: %s refused, kept in the Reports folder: %s\n", id.c_str(), error.c_str());
			Report_Keep_Unsent(pending, kept, id);
			Results.Settle(id, result);
			continue;
		}
		// A failure counts once per run, so a run that sends several times is still one game start.
		if (FailedThisRun.insert(id).second && Report_Count_Failed_Start(pending, id) >= REPORT_MAX_FAILED_STARTS) {
			DebugString("Report: %s not sent after %d game starts, kept in the Reports folder: %s\n", id.c_str(), REPORT_MAX_FAILED_STARTS, error.c_str());
			Report_Keep_Unsent(pending, kept, id);
			continue;
		}
		DebugString("Report: %s not sent, will try again next start: %s\n", id.c_str(), error.c_str());
		break;
	}
	// Whatever this round did not reach waits for the next start too.
	for (std::string const & id : waiting) {
		Results.Settle(id, ReportSendResult::Retry);
	}
}


/// <summary>
/// Sends what is waiting, oldest first, on a thread of its own. A retryable failure stops the
/// round, and what is left goes at the next start. A call while the thread is still sending has it
/// look for new reports once it is done.
/// </summary>
void Start_Sender(SettingsType const & settings)
{
	if (settings.Decision == ReportDecision::Skip || !Rounds.Ask()) {
		return;
	}
	// The thread works on its own copies, so that nothing it reads goes away under it at exit.
	std::thread([url = settings.URL, pending = Pending_Folder(), kept = Kept_Folder()]() {
		do {
			Send_Round(url, pending, kept);
		} while (Rounds.Next());
	}).detach();
}

}


void Report_Startup(void)
{
	SettingsType const settings = Read_Settings();
	// The last run ended before these were sent, so the player has not heard about them.
	if (settings.Decision == ReportDecision::Ask) {
		for (std::string const & id : Report_Pending_Ids(Pending_Folder())) {
			if (Report_Never_Failed(Pending_Folder(), id)) {
				Results.Expect(id);
			}
		}
	}
	Offer_Folders(settings);
	Start_Sender(settings);
}


bool Report_Result_Waiting(void)
{
	return(Results.Ready());
}


void Report_Tell_Result(void)
{
	if (!Results.Ready()) {
		return;
	}
	switch (Results.Take()) {
		case ReportSendResult::Sent:
			Tell_Player(TXT_REPORT_SENT, std::string());
			break;

		case ReportSendResult::Refused:
			Tell_Player(TXT_REPORT_REFUSED, Shown_Folder(Kept_Folder()));
			break;

		case ReportSendResult::Retry:
			Tell_Player(TXT_REPORT_UNSENT, Shown_Folder(Pending_Folder()));
			break;
	}
}


void Report_Note_Desync(char const * sync_path)
{
	if (sync_path != NULL) {
		PendingDesyncPath = sync_path;
		RunDesyncPaths.push_back(sync_path);
	}
}


void Report_Save_For_Player(void)
{
	// The sounds since the last count, so a report made while a sound repeats says what plays it.
	Log_Sound_Counts(true);

	std::vector<ReportFileType> files;
	Report_Add_File(files, fs::path(Debug_Log_File_Name()));
	for (fs::path const & path : RunDesyncPaths) {
		Report_Add_File(files, path);
	}
	if (!RunDesyncPaths.empty()) {
		Report_Add_File(files, fs::path(Replay_Last_Recording()));
	}
	std::error_code error;
	for (fs::directory_iterator it(Exceptions_Folder(), error), end; !error && it != end; it.increment(error)) {
		std::error_code time_error;
		if (it->is_directory(time_error) && it->last_write_time(time_error) >= RunStart && !time_error) {
			for (ReportFileType const & file : Report_Folder_Files(it->path())) {
				files.push_back(file);
			}
		}
	}

	std::vector<ReportFileType> kept;
	std::vector<ReportFileType> left_out;
	std::string zip;
	std::string reason;
	if (!Report_Build_Zip(files, REPORT_MAX_BYTES, kept, left_out, zip, reason) || kept.empty()) {
		DebugString("Report: could not build the player's report: %s\n", reason.c_str());
		Tell_Player(TXT_REPORT_SAVE_FAILED, reason);
		return;
	}
	Hand_Over("OpenYR-report-" + Utc_Text("%Y%m%d-%H%M%S"), zip);
}


void Report_After_Match(void)
{
	SettingsType const settings = Read_Settings();

	if (!PendingDesyncPath.empty()) {
		std::vector<ReportFileType> files;
		for (fs::path const path : { fs::path(PendingDesyncPath), fs::path(Debug_Log_File_Name()) }) {
			ReportFileType file;
			if (Report_File_Entry(path, file)) {
				files.push_back(file);
			}
		}
		// Last, so that it is the one left out when the report is too large.
		Report_Add_File(files, fs::path(Replay_Last_Recording()));
		std::string const session_key = Report_Desync_Session_Key(Report_Read_Session_Head(PendingDesyncPath));
		Offer_Report(settings, ReportKind::Desync, files, session_key);
		PendingDesyncPath.clear();
	}

	// A hang the game came back from leaves its folder too.
	Offer_Folders(settings);
	Start_Sender(settings);
}
