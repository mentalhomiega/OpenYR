/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "rulescheck.h"

#include "_rules.h"
#include "autotest.h"
#include "ccfile.h"
#include "ccini.h"
#include "data.h"
#include "dbgprint.h"
#include "gamedirs.h"
#include "inicheck.h"
#include "mods.h"
#include "strutil.h"
#include "rawfile.h"

#include <windows.h>

#include <condition_variable>
#include <deque>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <sstream>
#include <stop_token>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

// The log lists at most this many findings, so a mod written for Ares does not flood it.
static int const MAX_LOGGED_FINDINGS = 200;

// How long the findings of a file wait for the log.
static unsigned const LOG_WAIT_MILLISECONDS = 10000;

// The priority of the thread that checks files beside the game.
static int const CHECK_PRIORITY = THREAD_PRIORITY_LOWEST;

static char const * const CATALOG_FILE = "inicheck-catalog.tsv";

// The outcome of each check is kept in a file in the player's folder, with a signature of everything the check
// read: the catalog and the texts. A file whose signature has not changed is not checked again; its line in the
// log then gives the counts alone. Delete the file, or change the checked file, to have the findings listed again.
static char const * const KEPT_CHECKS_FILE = "inicheck.cache";


typedef std::shared_ptr<std::string const> TextType;


static unsigned long long Signature_Of(std::string_view text, unsigned long long signature = 14695981039346656037ull)
{
	for (unsigned char byte : text) {
		signature = (signature ^ byte) * 1099511628211ull;
	}
	return(signature);
}


// One file to check, with its own copies of the texts.
struct FileCheckType {
	enum class KindType {
		RULES,
		RULES_OVERLAY,
		ART,
		MAP,
	};

	KindType Kind;
	std::string Name;
	TextType Text;
	TextType Rules;			// The rules that place the file's sections, or none for the rules file itself.
	bool IsKept = true;		// Whether the outcome is kept, and a file that has not changed gets its counts alone.

	unsigned long long Signature(void) const
	{
		return(Signature_Of(*Text, Rules != nullptr ? Signature_Of(*Rules) : Signature_Of("")));
	}

	IniCheck::Report Run(IniCheck::Catalog const & catalog, std::stop_token const & stop) const
	{
		switch (Kind) {
			case KindType::RULES_OVERLAY:
				return(IniCheck::Check_Rules_Overlay(catalog, *Text, *Rules, stop));

			case KindType::ART:
				return(IniCheck::Check_Art(catalog, *Text, *Rules, stop));

			case KindType::MAP:
				return(IniCheck::Check_Map(catalog, *Text, *Rules, stop));

			default:
				return(IniCheck::Check_Rules(catalog, *Text, "rules.ini", stop));
		}
	}
};


/// <summary>
/// The key catalog and the kept outcomes, and the checks made with them. After Set_Paths it reads nothing of the game, so
/// it can work on a thread of its own.
/// </summary>
class FileCheckerClass
{
	public:
		void Set_Paths(std::string const & catalog, std::string const & kept)
		{
			CatalogPath = catalog;
			KeptPath = kept;
		}

		// Checks the file and logs what was found. A check that is asked to stop logs and keeps nothing.
		void Check(FileCheckType const & file, std::stop_token const & stop)
		{
			if (!Read_Catalog()) {
				if (NotChecked.insert(file.Name).second) {
					DebugString("INI check: %s was not checked: %s\n", file.Name.c_str(), CatalogError.c_str());
				}
				return;
			}

			unsigned long long signature = 0;
			if (file.IsKept) {
				signature = Signature_Of(std::to_string(CatalogSignature), file.Signature());
				Read_Kept();
				auto const kept = Kept.find(file.Name);
				if (kept != Kept.end() && kept->second.Signature == signature) {
					DebugString("INI check: %s: %d findings, %d sections not checked; unchanged since its last check, so not listed again.\n", file.Name.c_str(), kept->second.Findings, kept->second.Unchecked);
					return;
				}
			}

			IniCheck::Report const report = file.Run(Catalog, stop);
			if (stop.stop_requested()) {
				return;
			}
			Log_Report(file.Name, report);
			if (file.IsKept && file.Name.find('\t') == std::string::npos) {
				Kept[file.Name] = KeptCheckType{signature, (int)report.Findings.size(), (int)report.UncheckedSections.size()};
				Write_Kept();
			}
		}

	private:
		struct KeptCheckType {
			unsigned long long Signature = 0;
			int Findings = 0;
			int Unchecked = 0;
		};

		// Reads the catalog the first time. False when there is none to check with.
		bool Read_Catalog(void)
		{
			if (!IsCatalogRead) {
				IsCatalogRead = true;
				std::ifstream in(CatalogPath, std::ios::binary);
				if (!in) {
					CatalogError = std::string(Base_Name(CatalogPath)) + " is not beside the program.";
					return(false);
				}
				std::string const bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
				CatalogSignature = Signature_Of(bytes);
				std::istringstream lines(bytes);
				std::string error;
				if (!Catalog.Load(lines, error)) {
					CatalogError = std::string(Base_Name(CatalogPath)) + ": " + error;
				}
			}
			return(CatalogError.empty());
		}

		void Read_Kept(void)
		{
			if (IsKeptRead) {
				return;
			}
			IsKeptRead = true;
			std::ifstream in(KeptPath);
			std::string name;
			KeptCheckType kept;
			while (std::getline(in, name, '\t') && (in >> kept.Signature >> kept.Findings >> kept.Unchecked)) {
				Kept[name] = kept;
				in.ignore(1, '\n');
			}
		}

		void Write_Kept(void) const
		{
			if (KeptPath.empty()) {
				return;
			}
			std::ofstream out(KeptPath, std::ios::trunc);
			for (auto const & entry : Kept) {
				out << entry.first << '\t' << entry.second.Signature << ' ' << entry.second.Findings << ' ' << entry.second.Unchecked << '\n';
			}
		}

		static void Log_Report(std::string const & name, IniCheck::Report const & report)
		{
			std::string const start = "INI check: " + name + ": ";
			std::string text;
			int logged = 0;
			for (IniCheck::Finding const & finding : report.Findings) {
				if (logged++ == MAX_LOGGED_FINDINGS) {
					break;
				}
				text += start + IniCheck::Format(finding) + '\n';
			}
			text += start + std::to_string(report.Findings.size()) + " findings, " + std::to_string(report.UncheckedSections.size()) + " sections not checked.\n";

			// The game waits for the log while the lines are written, so a thread of low priority must not be held up here.
			int const priority = GetThreadPriority(GetCurrentThread());
			SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_NORMAL);
			Debug_Log_Block(text.c_str(), LOG_WAIT_MILLISECONDS, false);
			SetThreadPriority(GetCurrentThread(), priority);
		}

		std::string CatalogPath;
		std::string KeptPath;

		IniCheck::Catalog Catalog;
		unsigned long long CatalogSignature = 0;
		std::string CatalogError;
		bool IsCatalogRead = false;

		std::map<std::string, KeptCheckType> Kept;
		bool IsKeptRead = false;
		std::set<std::string> NotChecked;
};


/// <summary>
/// Checks the files on a thread of low priority, in the order they come, so the game does not wait for a check. The
/// program's end stops a check that is under way and waits for the thread, which takes a moment.
/// </summary>
class BackgroundChecksClass
{
	public:
		// Checks on the calling thread, once the files before these are done.
		void Check_Now(std::vector<FileCheckType> const & files)
		{
			std::unique_lock<std::mutex> lock(Lock);
			if (Thread.joinable()) {
				// The caller waits for it, so its low priority ends.
				SetThreadPriority(Thread.native_handle(), THREAD_PRIORITY_NORMAL);
			}
			Idle.wait(lock, [this]() {return(Waiting.empty() && !IsBusy);});
			Prepare();
			if (Thread.joinable()) {
				SetThreadPriority(Thread.native_handle(), CHECK_PRIORITY);
			}
			for (FileCheckType const & file : files) {
				Checker.Check(file, std::stop_token());
			}
		}

		void Check_Later(std::vector<FileCheckType> && files)
		{
			std::lock_guard<std::mutex> const lock(Lock);
			Prepare();
			for (FileCheckType & file : files) {
				Waiting.push_back(std::move(file));
			}
			if (!Thread.joinable()) {
				Thread = std::jthread([this](std::stop_token stop) {Work(stop);});
			}
			Came.notify_one();
		}

	private:
		// Takes what the checker needs of the game, on the game's thread.
		void Prepare(void)
		{
			if (IsPrepared) {
				return;
			}
			IsPrepared = true;
			std::string const program = Executable_Path();
			// [IniCheck] Catalog= names another catalog beside the program, for tests.
			std::string const catalog = ConfigINI.Get_String("IniCheck", "Catalog", CATALOG_FILE);
			char const * const user = CDFileClass::User_Path();
			Checker.Set_Paths(std::string(Directory_Prefix(program)) + catalog, user != NULL ? std::string(user) + KEPT_CHECKS_FILE : std::string());
		}

		void Work(std::stop_token const & stop)
		{
			SetThreadPriority(GetCurrentThread(), CHECK_PRIORITY);
			std::unique_lock<std::mutex> lock(Lock);
			while (Came.wait(lock, stop, [this]() {return(!Waiting.empty());}) && !stop.stop_requested()) {
				FileCheckType const file = std::move(Waiting.front());
				Waiting.pop_front();
				IsBusy = true;
				lock.unlock();
				Checker.Check(file, stop);
				lock.lock();
				IsBusy = false;
				Idle.notify_all();
			}
		}

		std::mutex Lock;
		std::condition_variable_any Came;
		std::condition_variable Idle;
		std::deque<FileCheckType> Waiting;
		bool IsBusy = false;			// The thread uses the checker.
		bool IsPrepared = false;
		FileCheckerClass Checker;
		std::jthread Thread;			// The last member, so it is stopped and waited for before the ones it uses go.
};

static BackgroundChecksClass BackgroundChecks;


// A test run checks at once and lists the findings every time, since tests read them. [IniCheck] KeepInTests=yes keeps the
// outcomes in a test run too, and BackgroundInTests=yes leaves the checks to the thread as well.
static void Check_Files(std::vector<FileCheckType> && files)
{
	bool const is_test = AutoTest_Active();
	for (FileCheckType & file : files) {
		file.IsKept = !is_test || ConfigINI.Get_Bool("IniCheck", "KeepInTests", false);
	}
	if (!is_test || ConfigINI.Get_Bool("IniCheck", "BackgroundInTests", false)) {
		BackgroundChecks.Check_Later(std::move(files));
	} else {
		BackgroundChecks.Check_Now(files);
	}
}


void Wait_For_Checks(void)
{
	BackgroundChecks.Check_Now({});
}


static bool Read_Whole_File(FileClass & file, char const * filename, std::string & text)
{
	if (!file.Is_Available()) {
		DebugString("INI check: %s not found.\n", filename);
		return(false);
	}
	text.clear();
	if (file.Size() <= 0) {
		return(true);
	}
	std::vector<unsigned char> bytes;
	if (!Read_File_Bytes(file, bytes)) {
		DebugString("INI check: %s could not be read.\n", filename);
		return(false);
	}
	text.assign(bytes.begin(), bytes.end());
	return(true);
}


static bool Read_Game_File(char const * filename, std::string & text)
{
	CCFileClass file(filename);
	return(Read_Whole_File(file, filename, text));
}


// A mod's overlay is read from its own path, as the game reads it, never through the search.
static bool Read_Overlay_File(std::string const & path, std::string & text)
{
	RawFileClass file(path.c_str());
	return(Read_Whole_File(file, path.c_str(), text));
}


static TextType Shared_Text(std::string && text)
{
	return(std::make_shared<std::string const>(std::move(text)));
}


/// <summary>
/// Checks the rules file and the art file, and each active mod's rules and art overlays,
/// against the engine's key catalog and logs what the engine will not read. Each overlay's
/// findings are logged under the overlay's path.
/// </summary>
/// <param name="rulesname">The rules file, found the way the game finds any data file.</param>
/// <param name="artname">The art file; its type sections are found through the rules and the
/// mods' rules overlays.</param>
void Check_Rules_File(char const * rulesname, char const * artname)
{
	std::string text;
	if (!Read_Game_File(rulesname, text)) {
		return;
	}
	std::vector<FileCheckType> files;
	TextType rules = Shared_Text(std::move(text));
	files.push_back({FileCheckType::KindType::RULES, rulesname, rules, nullptr});

	// Each overlay's type sections are placed through the lists of everything read before it.
	for (ModClass const & mod : Active_Mods()) {
		if (!mod.RulesFile.empty() && Read_Overlay_File(mod.RulesFile, text)) {
			TextType const overlay = Shared_Text(std::move(text));
			files.push_back({FileCheckType::KindType::RULES_OVERLAY, mod.RulesFile, overlay, rules});
			rules = Shared_Text(*rules + '\n' + *overlay);
		}
	}

	if (artname != NULL) {
		if (Read_Game_File(artname, text)) {
			files.push_back({FileCheckType::KindType::ART, artname, Shared_Text(std::move(text)), rules});
		}
		for (ModClass const & mod : Active_Mods()) {
			if (!mod.ArtFile.empty() && Read_Overlay_File(mod.ArtFile, text)) {
				files.push_back({FileCheckType::KindType::ART, mod.ArtFile, Shared_Text(std::move(text)), rules});
			}
		}
	}
	Check_Files(std::move(files));
}


/// <summary>
/// Checks a map file and its rule overrides against the engine's key catalog and logs what the engine
/// will not read. The map's type sections are found through its own lists and the rules file's.
/// With no text given, the map file is read by name.
/// </summary>
void Check_Map_Rules(char const * mapname, std::string_view maptext, char const * rulesname)
{
	std::string rules;
	std::string map(maptext);
	if (!Read_Game_File(rulesname, rules)) {
		return;
	}
	if (map.empty() && !Read_Game_File(mapname, map)) {
		return;
	}
	std::vector<FileCheckType> files;
	files.push_back({FileCheckType::KindType::MAP, mapname, Shared_Text(std::move(map)), Shared_Text(std::move(rules))});
	Check_Files(std::move(files));
}
