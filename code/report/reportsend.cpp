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
#include "autotest.h"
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
#include "strutil.h"
#include "ui/screens/report/uireport.h"
#include "voc.h"
#include "wallclock.h"

#include <cstdio>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <optional>
#include <set>
#include <string>
#include <thread>
#include <utility>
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

// How long one receiver may take before the next one is tried.
constexpr int SEND_TIMEOUT_MS = 30000;


struct SettingsType
{
	ReportPolicy Policy = ReportPolicy::Ask;
	std::vector<std::string> Addresses;
	ReportDecision Decision = ReportDecision::Skip;		// Report_Decide(Policy, Addresses), set by Read_Settings.
};


SettingsType Read_Settings(void)
{
	char text[512];
	SettingsType settings;
	ConfigINI.Get_String("Options", "ReportUpload", "ask", text, sizeof(text));
	settings.Policy = Report_Policy_From_Text(text);
	ConfigINI.Get_String("Options", "ReportURL", "", text, sizeof(text));
	settings.Addresses = Report_Addresses(text);
	if (AutoTest_Active() && settings.Addresses == Report_Addresses(std::string())) {
		settings.Addresses.clear();	// A test script must name its own receiver, so that no test reaches the real ones.
	}
	settings.Decision = Report_Decide(settings.Policy, settings.Addresses);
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


fs::path Kept_Zip(std::string const & id)
{
	return(Kept_Folder() / (id + ".zip"));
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


char const * Kind_Title(ReportKind kind)
{
	switch (kind) {
		case ReportKind::Hang:		return(Fetch_String(TXT_REPORT_KIND_HANG));
		case ReportKind::Desync:	return(Fetch_String(TXT_REPORT_KIND_DESYNC));
		default:					return(Fetch_String(TXT_REPORT_KIND_CRASH));
	}
}


// Puts the files on the clipboard as copied files, which a chat program takes as attachments on Ctrl+V.
bool Copy_Files_To_Clipboard(std::vector<fs::path> const & paths)
{
	if (AutoTest_Active()) {
		DebugString("Report: an unattended run leaves the clipboard alone\n");
		return(true);
	}
#if defined(_WIN32)
	// The list is each name with its end, then one more end.
	std::wstring names;
	for (fs::path const & path : paths) {
		std::error_code error;
		names += fs::absolute(path, error).wstring();
		names += L'\0';
	}
	names += L'\0';
	HGLOBAL const memory = GlobalAlloc(GHND, sizeof(DROPFILES) + names.size() * sizeof(wchar_t));
	if (memory == nullptr) {
		return(false);
	}
	DROPFILES * const drop = static_cast<DROPFILES *>(GlobalLock(memory));
	drop->pFiles = sizeof(DROPFILES);
	drop->fWide = TRUE;
	std::memcpy(drop + 1, names.data(), names.size() * sizeof(wchar_t));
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
	return(false);
#endif
}


// Opens the file manager on the file's folder with the file picked.
bool Show_In_Folder(fs::path const & path)
{
	if (AutoTest_Active()) {
		DebugString("Report: an unattended run opens no folder\n");
		return(true);
	}
#if defined(_WIN32)
	std::error_code error;
	bool const initialized = SUCCEEDED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED));
	PIDLIST_ABSOLUTE const item = ILCreateFromPathW(fs::absolute(path, error).lexically_normal().c_str());
	bool const opened = item != nullptr && SUCCEEDED(SHOpenFolderAndSelectItems(item, 0, nullptr, 0));
	ILFree(item);
	if (initialized) {
		CoUninitialize();
	}
	return(opened);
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


void Start_Sender(SettingsType const & settings);


UIReportStage Stage_Of(ReportSendResult result)
{
	switch (result) {
		case ReportSendResult::Sent:	return(UIReportStage::Sent);
		case ReportSendResult::Refused:	return(UIReportStage::Refused);
		default:						return(UIReportStage::Waiting);
	}
}


// Copy and Open Folder of the report window, over the zips that Save puts in the kept folder.
class HandOverClass : public UIReportServiceClass
{
	public:
		virtual bool Copy(std::string const & words) override
		{
			std::vector<fs::path> const zips = Save(words);
			return(!zips.empty() && Copy_Files_To_Clipboard(zips));
		}

		virtual bool Open_Folder(std::string const & words) override
		{
			std::vector<fs::path> const zips = Save(words);
			return(!zips.empty() && Show_In_Folder(zips.front()));
		}

	protected:
		// Returns the zips as they now lie in the kept folder; empty when one could not be written.
		virtual std::vector<fs::path> Save(std::string const & words) = 0;
};


// One report that the player can still send.
class NewReportClass : public HandOverClass
{
	public:
		NewReportClass(SettingsType settings, ReportKind kind, std::vector<ReportFileType> files, std::string session_key, bool by_player) :
			Settings(std::move(settings)),
			Kind(kind),
			Files(std::move(files)),
			SessionKey(std::move(session_key)),
			ByPlayer(by_player),
			Id(New_Report_Id(kind))
		{
		}

		// Makes the zip with the player's words first, so that a report that is too large loses a log and not them.
		bool Build(std::string const & words)
		{
			std::vector<ReportFileType> files;
			if (std::optional<ReportFileType> entry = Report_Words_Entry(words)) {
				files.push_back(std::move(*entry));
			}
			files.insert(files.end(), Files.begin(), Files.end());
			if (!Report_Build_Zip(files, REPORT_MAX_BYTES, Kept, LeftOut, Zip, Error)) {
				DebugString("Report: could not build the %s report: %s\n", Report_Kind_Name(Kind), Error.c_str());
				return(false);
			}
			return(!Kept.empty());
		}

		// Puts the built zip in the waiting folder. The sender still has to be started.
		bool Queue(void)
		{
			std::string const meta = Report_Meta_Json(OPENTS_COMMIT, Kind, Utc_Text("%Y-%m-%dT%H:%M:%SZ"), Id, SessionKey, ByPlayer);
			Queued = Report_Queue(Pending_Folder(), Id, Zip, meta, Error);
			if (Queued) {
				DebugString("Report: queued %s (%u bytes)\n", Id.c_str(), static_cast<unsigned>(Zip.size()));
			} else {
				DebugString("Report: could not queue the %s report: %s\n", Report_Kind_Name(Kind), Error.c_str());
			}
			return(Queued);
		}

		virtual bool Send(std::string const & words) override
		{
			// Expected first, since the sender can settle the report before this returns.
			Results.Expect(Id);
			if (!Build(words) || !Queue()) {
				Results.Settle(Id, ReportSendResult::Retry);
				Results.Take_One(Id);
				return(false);
			}
			Start_Sender(Settings);
			return(true);
		}

		virtual std::optional<UIReportStage> Outcome(void) override
		{
			std::optional<ReportSendResult> const result = Results.Take_One(Id);
			return(result ? std::optional<UIReportStage>(Stage_Of(*result)) : std::nullopt);
		}

		std::vector<std::string> File_Lines(void) const
		{
			return(Split_List(Report_File_List_Text(Kept, LeftOut, Zip.size()), '\n', "", true));
		}

		bool Was_Queued(void) const { return(Queued); }
		std::string const & Error_Text(void) const { return(Error); }

	protected:
		virtual std::vector<fs::path> Save(std::string const & words) override
		{
			// A queued report is handed over as it was queued.
			if (!Queued && !Build(words)) {
				return{};
			}
			std::error_code error;
			fs::create_directories(Kept_Folder(), error);
			if (!Write_Disk_File(Kept_Zip(Id), Zip)) {
				DebugString("Report: could not save %s\n", Id.c_str());
				return{};
			}
			DebugString("Report: saved %s (%u bytes)\n", Id.c_str(), static_cast<unsigned>(Zip.size()));
			return{ Kept_Zip(Id) };
		}

	private:
		SettingsType Settings;
		ReportKind Kind;
		std::vector<ReportFileType> Files;
		std::string SessionKey;
		bool ByPlayer;
		std::string Id;
		std::vector<ReportFileType> Kept;
		std::vector<ReportFileType> LeftOut;
		std::string Zip;
		std::string Error;
		bool Queued = false;
};


// Reports whose result came after their window was closed.
class OldReportsClass : public HandOverClass
{
	public:
		explicit OldReportsClass(std::vector<std::string> ids) : Ids(std::move(ids)) {}

		virtual bool Send(std::string const &) override { return(false); }
		virtual std::optional<UIReportStage> Outcome(void) override { return(std::nullopt); }

	protected:
		virtual std::vector<fs::path> Save(std::string const &) override
		{
			std::vector<fs::path> zips;
			for (std::string const & id : Ids) {
				// A waiting report stays in the queue, so the player gets a copy.
				std::error_code error;
				if (!fs::exists(Kept_Zip(id), error) && !fs::copy_file(Pending_Folder() / (id + ".zip"), Kept_Zip(id), error)) {
					DebugString("Report: could not save %s\n", id.c_str());
					return{};
				}
				zips.push_back(Kept_Zip(id));
			}
			return(zips);
		}

	private:
		std::vector<std::string> Ids;
};


void Show_Report(NewReportClass & report, SettingsType const & settings, char const * title)
{
	UIReportState state;
	state.Title = title;
	state.Files = report.File_Lines();
	state.CanSend = settings.Decision != ReportDecision::Skip;
	UI_Report_Dialog(std::move(state), report);
}


/// <summary>
/// Settles one report: builds its zip, then queues it or shows it to the player, as the settings say. Returns true when
/// it was queued.
/// </summary>
bool Offer_Report(SettingsType const & settings, ReportKind kind, std::vector<ReportFileType> const & files, std::string const & session_key)
{
	if (settings.Decision == ReportDecision::Skip || files.empty()) {
		return(false);
	}
	// The zip is built before the window, because the files it leaves out are part of what the window lists.
	NewReportClass report(settings, kind, files, session_key, false);
	if (!report.Build(std::string())) {
		return(false);
	}
	if (settings.Decision == ReportDecision::Send) {
		return(report.Queue());
	}
	Show_Report(report, settings, Kind_Title(kind));
	if (!report.Was_Queued()) {
		DebugString("Report: the player chose not to send the %s report\n", Report_Kind_Name(kind));
	}
	return(report.Was_Queued());
}


void Offer_Folders(SettingsType const & settings)
{
	fs::path const logs = fs::path(Debug_Log_File_Name()).parent_path();
	for (fs::path const & folder : Report_Undecided_Folders(Exceptions_Folder())) {
		bool const queued = Offer_Report(settings, Report_Kind_From_Folder(folder), Report_Folder_Files_With_Log(folder, logs), std::string());
		// With no receiver set the folder is left unanswered, so that setting one later still
		// offers it.
		if (settings.Decision != ReportDecision::Skip) {
			Report_Mark_Decided(folder, queued);
		}
	}
}


// Sends the reports that wait now, oldest first, until one fails in a way that is worth another try.
void Send_Round(std::vector<std::string> const & addresses, fs::path const & pending, fs::path const & kept)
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
		std::string error;
		ReportSendResult const result = Report_Send_In_Turn(addresses, [&](std::string const & address) {
			ReportAnswerType answer;
			error.clear();
			CnCNet_Http_Post(address, zip, "application/zip", "X-OpenYR-Report: " + meta + "\r\n", SEND_TIMEOUT_MS, 4096, answer.Text, error, &answer.Status);
			DebugString("Report: %s: %s\n", id.c_str(), error.empty() ? (address + " took it.").c_str() : error.c_str());
			return(answer);
		});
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
	std::thread([addresses = settings.Addresses, pending = Pending_Folder(), kept = Kept_Folder()]() {
		do {
			Send_Round(addresses, pending, kept);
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
	ReportResultsTaken const taken = Results.Take();
	UIReportState state;
	state.Title = Fetch_String(TXT_REPORT_PROBLEM);
	state.Late = true;
	state.Stage = Stage_Of(taken.Result);
	for (std::string const & id : taken.Ids) {
		state.Files.push_back(id + ".zip");
	}
	OldReportsClass reports(taken.Ids);
	UI_Report_Dialog(std::move(state), reports);
}


bool Report_Is_Offered(void)
{
	return(Read_Settings().Decision != ReportDecision::Skip);
}


void Report_Note_Desync(char const * sync_path)
{
	if (sync_path != NULL) {
		PendingDesyncPath = sync_path;
		RunDesyncPaths.push_back(sync_path);
	}
}


void Report_Problem(void)
{
	// The sounds since the last count, so a report made while a sound repeats says what plays it.
	Log_Sound_Counts(true);

	std::vector<ReportFileType> files;
	ReportKind kind = ReportKind::Crash;
	std::string session_key;
	Report_Add_File(files, fs::path(Debug_Log_File_Name()));
	std::error_code error;
	for (fs::directory_iterator it(Exceptions_Folder(), error), end; !error && it != end; it.increment(error)) {
		std::error_code time_error;
		if (it->is_directory(time_error) && it->last_write_time(time_error) >= RunStart && !time_error) {
			kind = Report_Kind_From_Folder(it->path());
			for (ReportFileType const & file : Report_Folder_Files(it->path())) {
				files.push_back(file);
			}
		}
	}
	for (fs::path const & path : RunDesyncPaths) {
		Report_Add_File(files, path);
	}
	if (!RunDesyncPaths.empty()) {
		Report_Add_File(files, fs::path(Replay_Last_Recording()));
		kind = ReportKind::Desync;
		session_key = Report_Desync_Session_Key(Report_Read_Session_Head(RunDesyncPaths.back()));
	}

	SettingsType const settings = Read_Settings();
	NewReportClass report(settings, kind, std::move(files), std::move(session_key), true);
	if (!report.Build(std::string())) {
		Tell_Player(TXT_REPORT_SAVE_FAILED, report.Error_Text());
		return;
	}
	Show_Report(report, settings, Fetch_String(TXT_REPORT_PROBLEM));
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
