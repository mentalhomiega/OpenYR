/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "updatecheck.h"

#if defined(_WIN32)

#include "buildname.h"
#include "cncnet/cncnethttp.h"
#include "dbgprint.h"
#include "launcher_core.h"
#include "modinstall.h"
#include "savever.h"

#include <atomic>
#include <cstddef>
#include <fstream>
#include <iterator>
#include <memory>
#include <thread>

#include <shellapi.h>


namespace {

std::size_t const FileLimit = 1024 * 1024;
int const FeedTimeoutMs = 5000;

// What the worker thread hands back. The game thread reads Body and Error only after Done is set.
struct FeedJobType
{
	std::atomic<bool> Done{false};
	std::string Body;
	std::string Error;
};

std::shared_ptr<FeedJobType> Pending;

// The offered release's file list, fetched to learn whether this build's saved games load in it.
std::shared_ptr<FeedJobType> PendingFiles;
bool SavesChange = false;
bool InlineFeed = false;
bool Started = false;
bool Dismissed = false;
std::wstring InstalledBuild;
std::wstring Feed;
unsigned PatchMaxPercent = launcher::DefaultPatchMaxPercent;
bool OfferExperimental = true;
launcher::UpdateType Update;
std::string FailureText;
bool InstalledExperimental = false;


bool Read_File(std::wstring const & path, std::string & bytes)
{
	std::ifstream file(path, std::ios::binary);
	if (!file) {
		return(false);
	}
	bytes.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
	return(bytes.size() <= FileLimit);
}


void Fetch(std::shared_ptr<FeedJobType> job, std::wstring feed)
{
	switch (launcher::Source_Kind(feed)) {
		case launcher::SourceType::Https:
			if (!CnCNet_Http_Get(launcher::Wide_To_Utf8(feed), FeedTimeoutMs, FileLimit, job->Body, job->Error) && job->Error.empty()) {
				job->Error = "The feed could not be read.";
			}
			break;

		case launcher::SourceType::LocalFile:
			if (!Read_File(feed, job->Body)) {
				job->Error = "Could not read " + launcher::Wide_To_Utf8(feed) + ".";
			}
			break;

		case launcher::SourceType::Refused:
			job->Error = "The feed address must start with https://, or be a full local path.";
			break;
	}
	job->Done = true;
}


// Fetches source on a worker thread, or takes inline_body as the answer when there is one.
std::shared_ptr<FeedJobType> Start_Fetch(std::wstring const & source, std::string const * inline_body)
{
	std::shared_ptr<FeedJobType> job = std::make_shared<FeedJobType>();
	if (inline_body != nullptr) {
		job->Body = *inline_body;
		job->Done = true;
	} else {
		std::thread(Fetch, job, source).detach();
	}
	return(job);
}


void Begin(std::wstring const & build, std::wstring const & feed, std::string const * inline_body = nullptr)
{
	Started = true;
	Dismissed = false;
	Update = launcher::UpdateType();
	InstalledBuild = build;
	Feed = feed;
	InlineFeed = (inline_body != nullptr);
	PendingFiles.reset();
	SavesChange = false;
	Pending = Start_Fetch(feed, inline_body);
}


// Starts the fetch of the offered release's file list. A web feed may only name an https list.
void Begin_File_List(void)
{
	PendingFiles.reset();
	SavesChange = false;
	std::wstring const & url = Update.Files.Url;
	if (!Update.Offer || url.empty()) {
		return;
	}
	// An inline feed may give the list's text in place of its address.
	if (InlineFeed && url.front() == L'{') {
		std::string const body = launcher::Wide_To_Utf8(url);
		PendingFiles = Start_Fetch(url, &body);
	} else if (launcher::Source_Kind(Feed) != launcher::SourceType::Https || launcher::Source_Kind(url) == launcher::SourceType::Https) {
		PendingFiles = Start_Fetch(url, nullptr);
	}
}

}


void Update_Check_Begin(void)
{
	if (Started) {
		return;
	}

	std::wstring const folder = Game_Folder();
	std::wstring const build = Install_Record_Build(folder);
	if (build.empty()) {
		return;
	}

	std::string bytes;
	Read_File(folder + L"\\OPENTS.INI", bytes);
	launcher::ConfigType const config = launcher::Read_Config(launcher::Ansi_To_Wide(bytes));
	if (!config.Check || config.DataDirectory.empty()) {
		return;
	}

	PatchMaxPercent = config.PatchMaxPercent;
	OfferExperimental = config.OfferExperimental;
	Begin(build, config.FeedUrl);
}


void Update_Check_Begin(std::string const & build, std::string const & feed)
{
	// A feed that starts with '{' or '[' is the release text itself, which the scripted tests give inline.
	if (!feed.empty() && (feed[0] == '{' || feed[0] == '[')) {
		Begin(launcher::Utf8_To_Wide(build), L"C:\\inline-feed.json", &feed);
		return;
	}
	Begin(launcher::Utf8_To_Wide(build), launcher::Utf8_To_Wide(feed));
}


// The feed is downloaded text, so only a web address is handed to Windows to open.
static bool Is_Web_Page(std::wstring const & page)
{
	return(page.starts_with(L"https://"));
}


UpdateOfferType Update_Offer(void)
{
	if (Pending && Pending->Done) {
		std::shared_ptr<FeedJobType> const job = std::move(Pending);
		if (!job->Error.empty()) {
			DebugString("UPDATE feed failed: %s\n", job->Error.c_str());
		} else {
			Update = launcher::Evaluate_Feed(InstalledBuild, Feed, job->Body, PatchMaxPercent, OfferExperimental);
			InstalledExperimental = Update.InstalledExperimental;
			std::string const reason = launcher::Wide_To_Utf8(Update.Reason);
			DebugString("UPDATE %s: %s\n", Update.Offer ? "offered" : "not offered", reason.c_str());
			Begin_File_List();
		}
	}

	if (PendingFiles && PendingFiles->Done) {
		std::shared_ptr<FeedJobType> const job = std::move(PendingFiles);
		if (!job->Error.empty()) {
			DebugString("UPDATE file list failed: %s\n", job->Error.c_str());
		} else {
			unsigned const revision = launcher::File_List_Save_Revision(job->Body);
			SavesChange = revision != 0 && revision != SaveVersionInfo::REVISION;
			DebugString("UPDATE save revision %u, this build %d\n", revision, SaveVersionInfo::REVISION);
		}
	}

	UpdateOfferType offer;
	offer.InstalledExperimental = InstalledExperimental;
	if (Update.Offer && !Dismissed) {
		offer.Visible = true;
		offer.Experimental = Update.Experimental;
		offer.Title = launcher::Wide_To_Utf8(launcher::Beta_Label(Update.Offered)) + (Update.Experimental ? " (experimental)" : "") + " is available";
		offer.Line = "You have " + launcher::Wide_To_Utf8(launcher::Beta_Label(Update.Installed));
		if (Update.DownloadBytes != 0) {
			offer.Line += ", " + launcher::Wide_To_Utf8(launcher::Download_Size_Text(Update.DownloadBytes)) + " download";
		}
		if (SavesChange) {
			offer.Note = "Your saved games will not load in this version.";
		}
		if (Update.Experimental) {
			offer.Note += offer.Note.empty() ? "" : " ";
			offer.Note += "Experimental build: it passed our basic checks; the full test run is still going. You can stay on your current build.";
		}
		offer.Error = FailureText;
		if (Is_Web_Page(Update.Page)) {
			offer.Page = launcher::Wide_To_Utf8(Update.Page);
		}
	}
	return(offer);
}


void Update_Open_Notes(void)
{
	if (Update.Offer && Is_Web_Page(Update.Page)) {
		Open_Link(Update.Page);
	}
}


void Update_Later(void)
{
	Dismissed = true;
}


bool Update_Now(void)
{
	std::wstring const folder = Game_Folder();
	std::wstring const launcher_path = folder + L"\\OpenYR.exe";
	if (GetFileAttributesW(launcher_path.c_str()) == INVALID_FILE_ATTRIBUTES) {
		FailureText = "OpenYR.exe is missing from the game folder.";
		DebugString("UPDATE %s\n", FailureText.c_str());
		return(false);
	}

	std::wstring command = launcher::Update_Now_Command(launcher_path, GetCurrentProcessId());
	STARTUPINFOW startup{};
	startup.cb = sizeof(startup);
	PROCESS_INFORMATION info{};
	if (!CreateProcessW(nullptr, command.data(), nullptr, nullptr, FALSE, 0, nullptr, folder.c_str(), &startup, &info)) {
		FailureText = "The launcher could not start (error " + std::to_string(GetLastError()) + ").";
		DebugString("UPDATE %s\n", FailureText.c_str());
		return(false);
	}

	CloseHandle(info.hThread);
	CloseHandle(info.hProcess);
	DebugString("UPDATE launcher started; the game closes for the update\n");
	return(true);
}


bool Content_Window_Available(void)
{
	return(GetFileAttributesW((Game_Folder() + L"\\OpenYR.exe").c_str()) != INVALID_FILE_ATTRIBUTES);
}


bool Content_Window_Open(void)
{
	std::wstring const folder = Game_Folder();
	std::wstring const launcher_path = folder + L"\\OpenYR.exe";
	if (!Content_Window_Available()) {
		DebugString("CONTENT OpenYR.exe is missing from the game folder\n");
		return(false);
	}

	HINSTANCE const result = ShellExecuteW(nullptr, L"open", launcher_path.c_str(), L"/CONTENT /NOGAME", folder.c_str(), SW_SHOWNORMAL);
	return(reinterpret_cast<INT_PTR>(result) > 32);
}

#else

bool Content_Window_Available(void) { return(false); }
bool Content_Window_Open(void) { return(false); }
void Update_Check_Begin(void) {}
void Update_Check_Begin(std::string const &, std::string const &) {}
UpdateOfferType Update_Offer(void) { return(UpdateOfferType()); }
void Update_Later(void) {}
void Update_Open_Notes(void) {}
bool Update_Now(void) { return(false); }

#endif
