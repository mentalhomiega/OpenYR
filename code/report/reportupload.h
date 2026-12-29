/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The parts of report sending that need no game: whether to ask, what goes in a
// report, the zip it travels in, the note that rides with it, and the folder of
// reports still waiting to go.

#pragma once

#include <cstddef>
#include <cstdint>
#include <ctime>
#include <filesystem>
#include <functional>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <vector>


// [Options] ReportUpload: ask before each report, send each one, or never send.
enum class ReportPolicy
{
	Ask,
	Always,
	Never,
};

// What went wrong. A hang is a stall the watchdog caught; the game may have
// carried on after it.
enum class ReportKind
{
	Crash,
	Hang,
	Desync,
	Install,	// An install, update or mod install log sent by the launcher, with the player's click.
};

// What to do with a report once it exists.
enum class ReportDecision
{
	Skip,		// No receiver is set, or the player said never.
	Ask,		// Show the Send / Don't send dialog.
	Send,		// Queue it without asking.
};

// What the receiver's answer to a send does to the queued report.
enum class ReportSendResult
{
	Sent,		// 2xx: the receiver has it, so it leaves the queue.
	Refused,	// 4xx, or an answer that is neither 2xx nor 5xx: it leaves the queue with no retry.
	Retry,		// No answer, which a bad certificate gives too, 5xx, or a 429 from the host: it stays queued for a later start.
};

// A receiver's answer to a send. Status is 0 when no answer arrived.
struct ReportAnswerType
{
	int Status = 0;
	std::string Text;
};

// Both receivers begin their own 429 with this. A 429 without it comes from the service that hosts a receiver, whose
// limit says nothing about the report.
constexpr char const REPORT_TOO_MANY_TEXT[] = "too many reports";

// One file of a report.
struct ReportFileType
{
	std::string Name;				// The name inside the zip.
	std::filesystem::path Path;
	std::uintmax_t Size = 0;
	std::uintmax_t Sent = 0;		// Bytes in the zip; set for each kept file, and below Size when only the end was read.
	std::optional<std::string> Text;	// The content, for an entry that is no file on the disk; Path is then empty.
};

// The receiver that reports go to first, unless [Options] ReportURL names others.
constexpr char const REPORT_DEFAULT_URL[] = "https://94-237-94-104.sslip.io/report";

// The receiver tried when the first gives no answer or 5xx: tools/report-worker. Empty is skipped.
constexpr char const REPORT_SECOND_URL[] = "https://reports.openyr-game.workers.dev/report";

static_assert(std::string_view(REPORT_DEFAULT_URL).starts_with("https://")
	&& (std::string_view(REPORT_SECOND_URL).empty() || std::string_view(REPORT_SECOND_URL).starts_with("https://")),
	"reports hold player names, so the built-in receivers take them over HTTPS only");

// The zip entry that holds the player's answer to "What went wrong?".
constexpr char const REPORT_WORDS_FILE[] = "what-went-wrong.txt";

// The largest report as sent: the zip, with its files deflated, in bytes. A file whose
// entry would take the zip past it is left out, and named in the dialog as left out.
constexpr std::uintmax_t REPORT_MAX_BYTES = 4 * 1024 * 1024;

// A file larger than this is not read whole. A log that large is zipped from its last
// REPORT_MAX_BYTES; any other file that large is left out without being read.
constexpr std::uintmax_t REPORT_WHOLE_READ_MAX = 2 * REPORT_MAX_BYTES;

// The lines of a SYNC file that the session key reads.
constexpr int REPORT_SESSION_HEAD_LINES = 64;

// A report that fails with a retryable result is dropped once this many game starts
// have each failed to send it.
constexpr int REPORT_MAX_FAILED_STARTS = 3;

// How long before a report the player writes a crash or hang may lie and still be what the report is about.
constexpr int REPORT_RECENT_SECONDS = 5 * 60;

// The name of the marker a crash folder gets once the player has answered for
// it, so that it is not asked about again.
constexpr char const REPORT_DECIDED_MARKER[] = "report-decided.txt";


// Reads the [Options] ReportUpload text. Anything unknown asks.
ReportPolicy Report_Policy_From_Text(std::string const & text);

// The receivers to try, in order: those of the [Options] ReportURL text, separated by commas, or the built-in ones when
// the text is empty. Empty entries are left out, so ReportURL=, gives no receiver at all.
std::vector<std::string> Report_Addresses(std::string const & setting);

// Settles what to do. No receiver always skips, whatever the policy.
ReportDecision Report_Decide(ReportPolicy policy, std::vector<std::string> const & addresses);

// Offers one report to the receivers in order. post sends it to one address and returns the HTTP status, or 0 when no
// answer arrived. The next address is tried only after a result of Retry, so a refusal ends it.
ReportSendResult Report_Send_In_Turn(std::vector<std::string> const & addresses, std::function<ReportAnswerType(std::string const &)> const & post);

// The name the receiver files a report under: crash, hang or desync.
char const * Report_Kind_Name(ReportKind kind);

// The kind of a folder the crash handler wrote: exception-hang-* is a hang, any
// other exception-* is a crash.
ReportKind Report_Kind_From_Folder(std::filesystem::path const & folder);

// The crash and hang folders under the Exceptions folder that the player has
// not answered for yet, oldest first.
std::vector<std::filesystem::path> Report_Undecided_Folders(std::filesystem::path const & exceptions);

// Marks a folder as answered for, noting whether the report was queued.
bool Report_Mark_Decided(std::filesystem::path const & folder, bool queued);

// Whether a file goes in a report. Only the minidump, the .txt and .log files and a match's
// replay do: a full memory dump and every other file stay out.
bool Report_Wanted_File(std::string const & name);

// Fills the name, path and size of a report file from its path. Returns false, and leaves
// out unchanged, when the path is empty, is not a regular file, or is not a file a report takes.
bool Report_File_Entry(std::filesystem::path const & path, ReportFileType & out);

// The files of a crash or hang folder that go in a report, in name order.
std::vector<ReportFileType> Report_Folder_Files(std::filesystem::path const & folder);

// The debug log of the session that wrote a crash or hang folder: the last DEBUG_*.LOG of the logs folder that was begun by
// the time in the folder's name and written to until about then. Empty when that log is gone.
std::filesystem::path Report_Session_Log(std::filesystem::path const & logs, std::filesystem::path const & folder);

// The files of a crash or hang folder with its session's debug log. The log comes before the minidump of a hang and after
// that of a crash, so that a report which is too large loses the less useful one.
std::vector<ReportFileType> Report_Folder_Files_With_Log(std::filesystem::path const & folder, std::filesystem::path const & logs);

// Adds what the crash and hang folders of this run hold to a report the player writes at the time given. The newest folder
// of the last REPORT_RECENT_SECONDS gives all its files, and its kind is returned. Any other folder is not what the player
// writes about, so only its text files go along, with the folder's time in their names. Without a recent folder the kind is
// Crash, which the receivers title a problem report when the player wrote it.
ReportKind Report_Add_Run_Folders(std::vector<ReportFileType> & files, std::filesystem::path const & exceptions,
	std::time_t run_start, std::time_t now);

// The zip entry for what the player typed, or nothing when it is blank.
std::optional<ReportFileType> Report_Words_Entry(std::string const & words);

// Deflates the files into a zip, in order. A file whose entry would take the zip past
// max_bytes goes to left_out, and the files after it are still tried. A file over
// REPORT_WHOLE_READ_MAX goes to left_out unread unless it is a log, which is zipped from
// its end. Returns false with the reason in error when a file cannot be read.
bool Report_Build_Zip(std::vector<ReportFileType> const & files, std::uintmax_t max_bytes,
	std::vector<ReportFileType> & kept, std::vector<ReportFileType> & left_out, std::string & zip, std::string & error);

// The CRC-32 a zip stores (the reflected 0xEDB88320 polynomial).
std::uint32_t Report_Crc32(void const * data, std::size_t length, std::uint32_t crc = 0);

// The lines the dialog lists: each kept file's name and size, the total and the zip's
// size, then each file left out.
std::string Report_File_List_Text(std::vector<ReportFileType> const & kept, std::vector<ReportFileType> const & left_out,
	std::uintmax_t zip_bytes);

// The session key that groups every seat's out-of-sync report from one match:
// the game id and the random seed from the head of a SYNC_H*.LOG. Empty when
// the text has neither.
std::string Report_Desync_Session_Key(std::string const & sync_text);

// The first REPORT_SESSION_HEAD_LINES lines of a SYNC file, which is all the session key
// reads. Empty when the file cannot be opened.
std::string Report_Read_Session_Head(std::filesystem::path const & sync_file);

// The note that rides with a report. timestamp is UTC, as 2026-10-24T01:02:03Z. by_player marks a report from Report
// Problem; its kind only says which files it holds.
std::string Report_Meta_Json(std::string const & commit, ReportKind kind, std::string const & timestamp,
	std::string const & id, std::string const & session_key, bool by_player = false);

// Puts a report in the waiting folder as <id>.zip and <id>.json. The zip is
// written first and the note last, so a note always has its zip.
bool Report_Queue(std::filesystem::path const & pending, std::string const & id, std::string const & zip,
	std::string const & meta, std::string & error);

// The ids waiting in the folder, oldest first: each has both its files.
std::vector<std::string> Report_Pending_Ids(std::filesystem::path const & pending);

// Moves a report that cannot be sent from the waiting folder to the kept folder as <id>.zip, so that the player can
// still hand it over. When the move fails the report stays in the waiting folder.
bool Report_Keep_Unsent(std::filesystem::path const & pending, std::filesystem::path const & kept, std::string const & id);

// Adds a file to the list unless it is already there, or is not one a report takes. Returns whether it was added.
bool Report_Add_File(std::vector<ReportFileType> & files, std::filesystem::path const & path);

// Removes a report from the waiting folder, with its count of failed starts.
void Report_Remove_Pending(std::filesystem::path const & pending, std::string const & id);

// Maps the answer to a send to what happens to the report.
ReportSendResult Report_Classify_Send(ReportAnswerType const & answer);

// Records one game start in which the waiting report failed to send, and returns how
// many such starts there have been.
int Report_Count_Failed_Start(std::filesystem::path const & pending, std::string const & id);

// Whether no send of the waiting report has failed in any game start so far.
bool Report_Never_Failed(std::filesystem::path const & pending, std::string const & id);


// The results the player has not been told, and the reports with the worst of them.
struct ReportResultsTaken
{
	ReportSendResult Result = ReportSendResult::Sent;
	std::vector<std::string> Ids;
};


// What became of the reports the player chose to send, so that he is told once. The sender thread settles a
// report and the game thread takes the result.
class ReportResultsClass
{
	public:
		// The player is to hear what becomes of this report.
		void Expect(std::string const & id);

		// Notes the result of one send. A report nobody expects to hear about is ignored.
		void Settle(std::string const & id, ReportSendResult result);

		// Whether every expected report has a result that the player has not been told.
		bool Ready(void) const;

		// The result to tell, which is the worst of them: Retry, then Refused, then Sent. Forgets the results.
		// Call it only when Ready.
		ReportResultsTaken Take(void);

		// The result of one report, which is then forgotten, or nothing while it is on its way.
		std::optional<ReportSendResult> Take_One(std::string const & id);

	private:
		mutable std::mutex Lock;
		std::map<std::string, std::optional<ReportSendResult>> Expected;
};


// Runs one sender at a time without losing a request that comes while it works. Safe from any thread.
class ReportRoundsClass
{
	public:
		// Asks for a round. Returns true when the caller has to start the sender, which then calls Next after each round.
		bool Ask(void)
		{
			std::lock_guard<std::mutex> const guard(Lock);
			bool const start = !Running;
			Running = true;
			Wanted = !start;
			return(start);
		}

		// Whether the sender has another round to do; false ends it.
		bool Next(void)
		{
			std::lock_guard<std::mutex> const guard(Lock);
			Running = Wanted;
			Wanted = false;
			return(Running);
		}

	private:
		std::mutex Lock;
		bool Running = false;
		bool Wanted = false;
};
