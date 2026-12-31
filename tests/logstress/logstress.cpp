/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Exercises the debug logger without the engine or any game data: many threads writing at
// once, the size limit, and the console sink.

#include <windows.h>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <thread>
#include <vector>

#include "dbgprint.h"
#include "testscratch.h"

namespace {

constexpr int THREAD_COUNT = 4;
constexpr int MESSAGES_PER_THREAD = 20000;

int Failures = 0;

// The console sink test detaches this program from the console it started with, so the
// report is written to a file as well as to whatever standard output is by then.
FILE * Report = NULL;

void Say(char const * text)
{
	std::fputs(text, stdout);
	if (Report != NULL) {
		std::fputs(text, Report);
		std::fflush(Report);
	}
}


void Check(bool condition, char const * what)
{
	char line[256];
	std::snprintf(line, sizeof(line), "%-52s %s\n", what, condition ? "ok" : "FAILED");
	Say(line);

	if (!condition) {
		Failures++;
	}
}


std::string Log_Directory(void)
{
	char path[MAX_PATH];
	char drive[_MAX_DRIVE];
	char dir[_MAX_DIR];

	GetModuleFileNameA(GetModuleHandleA(NULL), path, sizeof(path));
	_splitpath(path, drive, dir, NULL, NULL);

	return(std::string(drive) + dir + "Debug");
}


// Every line this harness writes has the same shape, so a torn or interleaved write shows up
// as a line that does not match.
bool Line_Is_Intact(std::string const & raw)
{
	int thread_id = 0;
	int sequence = 0;
	char tail[64] = { 0 };

	// Every line opens with the "[hh:mm:ss.mmm] " stamp that DebugString writes.
	std::string::size_type const stamp = raw.find("] ");
	if (raw.empty() || raw[0] != '[' || stamp == std::string::npos) {
		return(false);
	}
	std::string const line = raw.substr(stamp + 2);

	if (std::sscanf(line.c_str(), "thread %d message %d %63s", &thread_id, &sequence, tail) == 3) {
		return(thread_id >= 0 && thread_id < THREAD_COUNT
				&& sequence >= 0 && sequence < MESSAGES_PER_THREAD
				&& std::strcmp(tail, "0123456789abcdef0123456789abcdef") == 0);
	}

	if (std::sscanf(line.c_str(), "solo message %d %63s", &sequence, tail) == 2) {
		return(sequence >= 0 && sequence < MESSAGES_PER_THREAD
				&& std::strcmp(tail, "0123456789abcdef") == 0);
	}

	return(false);
}


std::string Read_File(std::string const & path)
{
	std::ifstream file(path, std::ios::binary);
	return(std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()));
}


int Count_Of(std::string const & text, std::string const & part)
{
	int count = 0;
	for (std::string::size_type place = text.find(part); place != std::string::npos; place = text.find(part, place + part.size())) {
		count++;
	}
	return(count);
}


// While the whole log file is locked, every write to it fails at once, as on a full disk.
class LogFileLockClass
{
	public:
		explicit LogFileLockClass(std::string const & path) :
			File(CreateFileA(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL))
		{
			OVERLAPPED start = {};
			IsLocked = LockFileEx(File, LOCKFILE_EXCLUSIVE_LOCK | LOCKFILE_FAIL_IMMEDIATELY, 0, MAXDWORD, MAXDWORD, &start) != FALSE;
		}
		~LogFileLockClass(void) { CloseHandle(File); }

		bool IsLocked = false;

	private:
		HANDLE File;
};


void Test_Refused_Writes(std::string const & log)
{
	{
		LogFileLockClass const lock(log);
		Check(lock.IsLocked, "log file locked against writes");
		for (int message = 0; message < 100; message++) {
			DebugString("refused short %d.\n", message);
		}
		Check(!Debug_Log_Settle(1000), "settling reports the refused write");
	}
	Check(Debug_Log_Settle(5000), "settling writes once the disk takes writes again");
	std::string text = Read_File(log);
	bool ordered = true;
	std::string::size_type place = 0;
	for (int message = 0; message < 100; message++) {
		place = text.find("refused short " + std::to_string(message) + ".", place);
		ordered = ordered && place != std::string::npos;
	}
	Check(ordered && Count_Of(text, "refused short ") == 100, "refused lines arrive later, once and in order");
	Check(Count_Of(text, "messages are missing here") == 0, "nothing is reported missing while the queue had room");

	std::string const filler(1000, 'x');
	auto const before = std::chrono::steady_clock::now();
	{
		LogFileLockClass const lock(log);
		for (int message = 0; message < 3000; message++) {
			DebugString("refused long %d. %s\n", message, filler.c_str());
		}
	}
	auto const spent = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - before).count();
	Check(spent < 2000, "a full queue does not hold the caller while writes fail");
	Debug_Log_Settle(5000);
	DebugString("after the full disk\n");
	Debug_Log_Settle(5000);
	text = Read_File(log);
	int const kept = Count_Of(text, "refused long ");
	Check(kept > 900 && kept < 3000, "the queue keeps about 1 MB of refused text");
	Check(text.find("\n*** " + std::to_string(3000 - kept) + " messages are missing here") != std::string::npos, "the log says how many messages are missing");
	Check(text.find("after the full disk") > text.find("messages are missing here"), "logging goes on after the gap");
}


class LateLoggerClass
{
	public:
		~LateLoggerClass(void) { if (IsActive) DebugString("child late line\n"); }
		bool IsActive = false;
};

LateLoggerClass LateLogger;

constexpr int CHILD_LINES = 2000;


// The child of Test_Process_Ends: logs, then ends the way the test names.
int Run_Child(std::string const & ending, char const * name_file)
{
	LateLogger.IsActive = true;
	std::ofstream(name_file, std::ios::binary) << Debug_Log_File_Name();
	for (int message = 0; message < CHILD_LINES; message++) {
		DebugString("child line %d.\n", message);
	}
	if (ending == "settle") {
		Debug_Log_Settle(LOG_SETTLE_WAIT_MILLISECONDS);
		TerminateProcess(GetCurrentProcess(), 0);
	}
	if (ending == "failfast") {
		__fastfail(FAST_FAIL_FATAL_APP_EXIT);
	}
	if (ending == "killed") {
		TerminateProcess(GetCurrentProcess(), 0);
	}
	return(0);
}


void Test_Process_Ends(std::string const & directory)
{
	char self[MAX_PATH];
	GetModuleFileNameA(NULL, self, sizeof(self));
	for (std::string const ending : {"return", "settle", "failfast", "killed"}) {
		std::string const name_file = directory + "\\child-" + TestScratch::Run_Id() + ".txt";
		std::string command = "\"" + std::string(self) + "\" child " + ending + " \"" + name_file + "\"";
		STARTUPINFOA startup = {};
		startup.cb = sizeof(startup);
		PROCESS_INFORMATION process = {};
		bool const started = CreateProcessA(NULL, command.data(), NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &startup, &process) != FALSE;
		if (started) {
			WaitForSingleObject(process.hProcess, 60000);
			CloseHandle(process.hThread);
			CloseHandle(process.hProcess);
		}
		std::string const child_log = Read_File(name_file);
		std::string const text = Read_File(child_log);
		int const lines = Count_Of(text, "child line ");
		char line[128];
		std::snprintf(line, sizeof(line), "child ended by %s: %d of %d lines\n", ending.c_str(), lines, CHILD_LINES);
		Say(line);
		if (ending == "return" || ending == "settle") {
			Check(lines == CHILD_LINES, "every line of an ended child is in its log");
		}
		if (ending == "return") {
			Check(text.find("child late line") != std::string::npos, "a static object logs as the program ends");
		}
		DeleteFileA(name_file.c_str());
		DeleteFileA(child_log.c_str());
	}
}

}	// namespace

int main(int argc, char * argv[])
{
	if (argc == 4 && std::strcmp(argv[1], "child") == 0) {
		return(Run_Child(argv[2], argv[3]));
	}

	std::string const directory = Log_Directory();
	std::string const report_path = directory + "\\logstress-report.txt";

	CreateDirectoryA(directory.c_str(), NULL);
	Report = std::fopen(report_path.c_str(), "wb");

	// The timings below describe the sinks a released game actually runs with, so the console
	// stays shut until they are done.
	Debug_Init();

	std::string const log = Debug_Log_File_Name();
	Check(!log.empty(), "log file opened");

	// A record assembled from several calls must come out as one stamped line.
	DebugString("fragment-test:");
	DebugStringNoPrefix(" part1");
	DebugStringNoPrefix(" part2\n");

	// The game loop logs from one thread, so the per-call cost it actually pays is measured
	// on its own. The threaded run that follows is about correctness and throughput.
	{
		std::vector<long long> solo(MESSAGES_PER_THREAD);
		for (int message = 0; message < MESSAGES_PER_THREAD; message++) {
			auto const before = std::chrono::steady_clock::now();
			DebugString("solo message %d 0123456789abcdef\n", message);
			auto const after = std::chrono::steady_clock::now();
			solo[message] = std::chrono::duration_cast<std::chrono::nanoseconds>(after - before).count();
		}

		long long solo_total = 0;
		for (long long value : solo) {
			solo_total += value;
		}
		std::sort(solo.begin(), solo.end());

		double const solo_mean_us = double(solo_total) / double(solo.size()) / 1000.0;
		double const solo_p999_us = double(solo[size_t(double(solo.size()) * 0.999)]) / 1000.0;

		char line[256];
		std::snprintf(line, sizeof(line),
						"\nuncontended latency: mean %.2f us, p99.9 %.2f us, worst %.2f us\n",
						solo_mean_us, solo_p999_us, double(solo.back()) / 1000.0);
		Say(line);

		Check(solo_mean_us <= 10.0, "uncontended mean call latency within 10 us");
		Check(solo_p999_us <= 1000.0, "uncontended p99.9 call latency within 1 ms");
	}

	std::vector<long long> latencies(THREAD_COUNT * MESSAGES_PER_THREAD);

	auto const started = std::chrono::steady_clock::now();

	std::vector<std::thread> threads;
	for (int index = 0; index < THREAD_COUNT; index++) {
		threads.emplace_back([index, &latencies]() {
			for (int message = 0; message < MESSAGES_PER_THREAD; message++) {
				auto const before = std::chrono::steady_clock::now();
				DebugString("thread %d message %d 0123456789abcdef0123456789abcdef\n", index, message);
				auto const after = std::chrono::steady_clock::now();
				latencies[index * MESSAGES_PER_THREAD + message] =
					std::chrono::duration_cast<std::chrono::nanoseconds>(after - before).count();
			}
		});
	}

	for (std::thread & thread : threads) {
		thread.join();
	}

	auto const elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
								std::chrono::steady_clock::now() - started).count();

	long long total = 0;
	for (long long value : latencies) {
		total += value;
	}

	std::sort(latencies.begin(), latencies.end());
	double const mean_us = double(total) / double(latencies.size()) / 1000.0;
	double const p999_us = double(latencies[size_t(double(latencies.size()) * 0.999)]) / 1000.0;
	double const worst_us = double(latencies.back()) / 1000.0;

	char summary[512];
	std::snprintf(summary, sizeof(summary),
					"\n%d threads x %d messages in %lld ms (%.0f messages/second)\n"
					"latency: mean %.2f us, p99.9 %.2f us, worst %.2f us (worst is informational)\n\n",
					THREAD_COUNT, MESSAGES_PER_THREAD, elapsed,
					elapsed > 0 ? double(latencies.size()) * 1000.0 / double(elapsed) : 0.0,
					mean_us, p999_us, worst_us);
	Say(summary);

	// Under contention the lock serialises the writes, so the useful guarantee is that the
	// logger keeps up in aggregate rather than that any one call stays quick. The tail budget
	// only has to rule out a pathological stall: a shared CI runner preempts a lock holder
	// often enough to put p99.9 into the several-millisecond range with nothing wrong here.
	Check(latencies.size() * 1000 / size_t(elapsed > 0 ? elapsed : 1) >= 20000,
			"sustains at least 20000 messages per second");
	Check(p999_us <= 50000.0, "contended p99.9 call latency within 50 ms");

	// Every line must have survived intact, and every message must be present.
	Check(Debug_Log_Settle(30000), "the queue empties");
	FILE * handle = std::fopen(log.c_str(), "rb");
	Check(handle != NULL, "log readable while the game holds it open");

	int intact = 0;
	int broken = 0;
	int fragments_joined = 0;
	int banner_lines = 0;
	int banner_stamped = 0;
	bool banner_named_version = false;
	bool banner_named_commit = false;
	bool in_banner = true;
	if (handle != NULL) {
		char line[512];
		while (std::fgets(line, sizeof(line), handle) != NULL) {
			std::string text(line);
			while (!text.empty() && (text.back() == '\n' || text.back() == '\r')) {
				text.pop_back();
			}
			if (text.empty()) {
				continue;
			}

			// The banner heads the log and ends at its rule.
			if (in_banner) {
				if (text.compare(0, 3, "---") == 0) {
					in_banner = false;
					continue;
				}
				banner_lines++;
				if (text[0] == '[') {
					banner_stamped++;
				}
				if (text.compare(0, 8, "Version ") == 0) {
					banner_named_version = true;
				}
				if (text.compare(0, 7, "Commit ") == 0) {
					banner_named_commit = true;
				}
				continue;
			}

			if (text.find("fragment-test:") != std::string::npos) {
				std::string::size_type const stamp = text.find("] ");
				if (stamp != std::string::npos
					&& text.substr(stamp + 2) == "fragment-test: part1 part2") {
					fragments_joined++;
				}
				continue;
			}

			if (Line_Is_Intact(text)) {
				intact++;
			} else {
				broken++;
			}
		}
		std::fclose(handle);
	}

	Check(fragments_joined == 1, "continued line is one record with one stamp");
	Check(banner_lines > 0 && !in_banner, "log opens with a banner closed by its rule");
	Check(banner_stamped == 0, "banner lines carry no timestamp");
	Check(banner_named_version && banner_named_commit, "banner names the version and commit");

	char counts[128];
	std::snprintf(counts, sizeof(counts), "lines: %d intact, %d malformed\n", intact, broken);
	Say(counts);
	Check(broken == 0, "no torn or interleaved lines");
	Check(intact == (THREAD_COUNT + 1) * MESSAGES_PER_THREAD, "every message reached the log");

	Test_Refused_Writes(log);
	Test_Process_Ends(directory);

	// Pruning must leave a file that is younger than the threshold alone.
	// Named for this run: the Debug folder is shared, and another copy of this test prunes it too.
	std::string const keep = directory + "\\DEBUG_keepme-" + TestScratch::Run_Id() + ".LOG";
	FILE * young = std::fopen(keep.c_str(), "wb");
	if (young != NULL) {
		std::fputs("young\n", young);
		std::fclose(young);
	}
	Delete_Files_Older_Than(directory.c_str(), "DEBUG_*.LOG", 14);
	Check(GetFileAttributesA(keep.c_str()) != INVALID_FILE_ATTRIBUTES, "pruning keeps a recent file");
	DeleteFileA(keep.c_str());

	Check(!Delete_Files_Older_Than(directory.c_str(), "DEBUG_*.LOG", 91), "pruning refuses an absurd age");
	Check(!Delete_Files_Older_Than(NULL, "DEBUG_*.LOG", 14), "pruning refuses a null directory");

	// The console check opens a new console window, which Windows brings to the front of whatever the person at
	// the computer is doing. It runs only when OPENYR_TEST_CONSOLE is set.
	if (std::getenv("OPENYR_TEST_CONSOLE") != NULL) {
		// A console subsystem program already owns a console, which would turn AllocConsole away.
		FreeConsole();
		Debug_Init_Console();
		DebugString("the console sink is reachable\n");

		HWND const console = GetConsoleWindow();
		Check(console != NULL, "console allocated after detaching");

		// A missing SC_CLOSE proves the window was set up rather than merely allocated.
		bool close_removed = false;
		if (console != NULL) {
			close_removed = GetMenuState(GetSystemMenu(console, FALSE), SC_CLOSE, MF_BYCOMMAND) == UINT(-1);
		}
		Check(close_removed, "console close button disabled");
	}

	Say(Failures == 0 ? "\nPASSED\n" : "\nFAILED\n");

	if (Report != NULL) {
		std::fclose(Report);
	}

	return(Failures == 0 ? 0 : 1);
}
