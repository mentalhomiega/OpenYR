/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "modinstall.h"

#if defined(_WIN32)

#include "win.h"

#include "_deploymentconfig.h"
#include "_rules.h"
#include "autotest.h"
#include "buildname.h"
#include "campaign.h"
#include "ccfile.h"
#include "ccini.h"
#include "dbgprint.h"
#include "deploymentconfig.h"
#include "data.h"
#include "gamedirs.h"
#include "globals.h"
#include "hangwatch.h"
#include "launcher_content.h"
#include "launcher_core.h"
#include "launcher_modlist.h"
#include "launcher_pack.h"
#include "launcher_system.h"
#include "mods.h"
#include "packcontent.h"
#include "setup_files.h"
#include "setup_log.h"
#include "strutil.h"

#include <algorithm>
#include <atomic>
#include <filesystem>
#include <memory>
#include <thread>

#include <knownfolders.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shobjidl.h>


namespace {

namespace content = launcher::content;
using launcher::Utf8_To_Wide;
using launcher::Wide_To_Ansi;
using launcher::Wide_To_Utf8;

std::uint64_t const DataLimit = 8 * 1024 * 1024;

struct SetupType
{
	content::DataType Data;
	content::PlacesType Places;
};

// One install. The worker writes Result and Error, which are read only after it has finished.
struct JobType
{
	content::ModType Mod;
	content::PlacesType Places;
	std::wstring Path;
	content::ResultType Result = content::ResultType::Failed;
	std::wstring Error;
	ModInstallStateType Shown;
	std::unique_ptr<content::WorkerType> Worker;

	~JobType(void)
	{
		if (Worker) {
			Worker->Cancel();
		}
	}
};

std::unique_ptr<JobType> Job;
std::string NextPick;


bool Is_Running(void)
{
	return(Job && !Job->Worker->Finished());
}


// The data file and the folders, read again for each use so that a file the player adds counts. Without a data file
// there are no known mods, and a zip or folder with a mod.ini still installs.
SetupType Read_Setup(void)
{
	SetupType setup;
	std::wstring const folder = Game_Folder();

	std::string text;
	std::wstring error;
	if (!launcher::Read_Bytes(folder + L"\\content.ini", text, DataLimit) || !content::Parse_Data(text, setup.Data, error)) {
		DebugString("MODS no known mods: %s\n", error.empty() ? "content.ini is missing" : Wide_To_Utf8(error).c_str());
		setup.Data = content::DataType();
	}

	std::string ini;
	launcher::Read_Bytes(folder + L"\\OPENTS.INI", ini, DataLimit);
	setup.Places = content::Work_Out_Places(ini, folder, launcher::Ansi_To_Wide(Data_Directory()));

	static bool recovered = false;
	if (!recovered && !Is_Running()) {
		recovered = true;
		if (content::Recover_Mod_Installs(setup.Data, setup.Places)) {
			DebugString("MODS cleaned up after an install that was cut off\n");
		}
	}
	return(setup);
}


bool Is_Active(std::wstring const & folder)
{
	std::string const name = Wide_To_Ansi(folder);
	std::vector<ModClass> const & mods = Active_Mods();
	return(std::any_of(mods.begin(), mods.end(), [&name](ModClass const & mod) {
		return(_stricmp(Mod_Folder_Own_Name(mod.Folder).c_str(), name.c_str()) == 0);
	}));
}


bool Is_Installed(content::PlacesType const & places, std::wstring const & folder)
{
	DWORD const attributes = GetFileAttributesW((places.Mods + L"\\" + folder).c_str());
	return(attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0);
}


std::string In_Use_Text(std::wstring const & name)
{
	return(Wide_To_Utf8(name) + " is on, so its files are in use. Turn it off, restart, then install it again.");
}


// The download or page a known mod that is not installed is got from, then the buttons that install it.
std::string Offer_Note(content::ModType const & mod)
{
	if (!mod.Url.empty()) {
		return("Not installed. Press Download to get it.");
	}
	if (!content::Mod_Page(mod).empty()) {
		return("Not installed. Get it from its page, then install the zip or folder you downloaded. In parts? Install the full one first.");
	}
	return("Not installed. Get it from its author, then install the zip or folder you downloaded.");
}


// The mod a chosen zip or folder holds, or else the installed one it adds to.
bool Identify(SetupType const & setup, std::string const & path, std::string const & preferred, content::ModType & mod, std::wstring & error)
{
	std::wstring const wide = Utf8_To_Wide(path);
	std::wstring const wanted = Utf8_To_Wide(preferred);
	return(content::Identify_Mod(setup.Data, wide, wanted, mod, error) || content::Identify_Addition(setup.Data, setup.Places, wide, wanted, mod));
}


bool Start(content::ModType const & mod, content::PlacesType const & places, std::wstring const & path, bool add = false)
{
	if (Is_Running()) {
		return(false);
	}

	DebugString("MODS installing %s from %s\n", Wide_To_Utf8(mod.Name).c_str(), path.empty() ? "its download" : Wide_To_Utf8(path).c_str());
	Job = std::make_unique<JobType>();
	Job->Mod = mod;
	Job->Places = places;
	Job->Path = path;
	Job->Shown.Busy = true;
	Job->Shown.Stage = "Installing " + Wide_To_Utf8(mod.Name);

	JobType * const job = Job.get();
	job->Worker = std::make_unique<content::WorkerType>([job, add](std::function<bool()> const & cancelled, content::WorkerType::ProgressSinkType const & progress) {
		content::InstallOptionsType options;
		options.Add = add;
		options.Cancelled = cancelled;
		options.Progress = progress;
		job->Result = job->Path.empty()
			? content::Install_Mod(job->Mod, job->Places, options, job->Error)
			: content::Install_Mod_From_Path(job->Mod, job->Places, job->Path, options, job->Error);
	});
	return(true);
}

}


namespace {

// The mod a submod or mission pack goes on: the first mod its Needs names that the lists know.
content::ModType const * Find_Parent(content::DataType const & first, content::DataType const & second, content::ModType const & mod)
{
	for (std::wstring const & need : mod.Needs) {
		if (content::ModType const * const parent = first.Find_Mod(need)) {
			return(parent);
		}
		if (content::ModType const * const parent = second.Find_Mod(need)) {
			return(parent);
		}
	}
	return(nullptr);
}


std::string Parent_Folder(content::DataType const & data, content::ModType const & mod)
{
	content::ModType const * const parent = Find_Parent(data, data, mod);
	return((parent != nullptr) ? Wide_To_Ansi(parent->Folder) : std::string());
}

}


/// <summary>
/// Lists the mods content.ini names, installed or not, in the file's order.
/// </summary>
std::vector<ModOfferType> Mod_Offers(void)
{
	SetupType const setup = Read_Setup();
	std::vector<ModOfferType> offers;
	for (content::ModStatusType const & status : content::Mod_States(setup.Data, setup.Places)) {
		content::ModType const & mod = *status.Mod;
		ModOfferType offer;
		offer.Id = Wide_To_Utf8(mod.Id);
		offer.Name = Wide_To_Utf8(mod.Name);
		offer.Description = Wide_To_Utf8(mod.Description);
		offer.Folder = Wide_To_Ansi(mod.Folder);
		offer.Note = Offer_Note(mod);
		offer.Kind = Mod_Kind_From_Text(Wide_To_Utf8(mod.Type));
		offer.For = Parent_Folder(setup.Data, mod);
		offer.Installed = status.State != content::StateType::Missing;
		offer.Update = status.State == content::StateType::UpdateAvailable;
		offer.CanDownload = !mod.Url.empty();
		offer.HasPage = !content::Mod_Page(mod).empty();
		offers.push_back(offer);
	}
	return(offers);
}


bool Mod_Open_Page(std::string const & id)
{
	SetupType const setup = Read_Setup();
	content::ModType const * const mod = setup.Data.Find_Mod(Utf8_To_Wide(id));
	std::wstring const page = (mod != nullptr) ? content::Mod_Page(*mod) : std::wstring();
	if (page.empty()) {
		return(false);
	}
	DebugString("MODS opening %s\n", Wide_To_Utf8(page).c_str());
	return(reinterpret_cast<INT_PTR>(ShellExecuteW(MainWindow, L"open", page.c_str(), nullptr, nullptr, SW_SHOWNORMAL)) > 32);
}


namespace {

// The online list, fetched on a thread. The game thread reads Body and Error only after Done is set.
struct ListFetchType
{
	std::atomic<bool> Done{false};
	std::string Body;
	std::string Error;
};

struct BrowseType
{
	std::shared_ptr<ListFetchType> Fetch;
	bool HaveOnline = false;
	content::ModListType Online;
	content::ModListType Saved;
	content::ModListType Shipped;
	bool HaveSaved = false;
	bool HaveShipped = false;
	std::string Problem;
	std::string TestUrl;
	bool TestLinks = false;
	std::wstring TestDownloads;
	content::DownloadWatchType Watch;
	bool Watching = false;
	ModDownloadType LastPoll;
	ULONGLONG PolledAt = 0;
};

BrowseType Browse;

std::wstring const ShippedListName = L"modlist.ini";


// The tests keep their own saved copy, so that a test run leaves the player's alone.
std::wstring Saved_List_Path(void)
{
	return Game_Folder() + (Browse.TestUrl.empty() ? L"\\modlist-saved.ini" : L"\\modlist-saved-test.ini");
}

// The copy of the list that is shown: the highest version, the online copy first on a tie.
content::ModListType const * Chosen_List(std::string & source)
{
	content::ModListType const * const lists[] = {Browse.HaveOnline ? &Browse.Online : nullptr, Browse.HaveSaved ? &Browse.Saved : nullptr, Browse.HaveShipped ? &Browse.Shipped : nullptr};
	char const * const names[] = {"online list", "saved copy of the list", "list that came with the game"};
	std::vector<std::uint64_t> versions;
	for (content::ModListType const * list : lists) {
		versions.push_back(list != nullptr ? list->Version : 0);
	}
	int const best = content::Newest_List(versions);
	if (best < 0 || lists[best] == nullptr) {
		source.clear();
		return nullptr;
	}
	source = std::string(names[best]) + ", version " + std::to_string(lists[best]->Version);
	return lists[best];
}


bool Read_List_File(std::wstring const & path, content::ModListType & list)
{
	std::string text;
	std::wstring error;
	if (!launcher::Read_Bytes(path, text, content::ModListMaxBytes) || !content::Parse_Mod_List(text, list, error)) {
		return false;
	}
	for (std::wstring const & warning : list.Warnings) {
		DebugString("MODS list %s\n", Wide_To_Utf8(warning).c_str());
	}
	return true;
}


// Writes a file through a temporary one, so that a failure leaves the old copy.
bool Save_Text(std::wstring const & path, std::string const & text)
{
	std::wstring const temporary = path + L".tmp";
	HANDLE const file = CreateFileW(temporary.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (file == INVALID_HANDLE_VALUE) {
		return(false);
	}
	DWORD written = 0;
	bool const ok = WriteFile(file, text.data(), (DWORD)text.size(), &written, nullptr) && written == text.size();
	CloseHandle(file);
	if (!ok || !MoveFileExW(temporary.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) {
		DeleteFileW(temporary.c_str());
		return(false);
	}
	return(true);
}


std::wstring Downloads_Folder(void)
{
	if (!Browse.TestDownloads.empty()) {
		return Browse.TestDownloads;
	}
	PWSTR known = nullptr;
	std::wstring folder;
	if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Downloads, KF_FLAG_DEFAULT, nullptr, &known))) {
		folder = known;
	}
	CoTaskMemFree(known);
	return folder;
}


std::string Size_Text(std::uint64_t bytes)
{
	return bytes == 0 ? std::string() : Wide_To_Utf8(launcher::Download_Size_Text(bytes));
}


}


bool Open_Link(std::wstring const & url)
{
	if (Browse.TestLinks || AutoTest_Active()) {
		DebugString("LINK would open %s\n", Wide_To_Utf8(url).c_str());
		return true;
	}
	DebugString("LINK opening %s\n", Wide_To_Utf8(url).c_str());
	return reinterpret_cast<INT_PTR>(ShellExecuteW(MainWindow, L"open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL)) > 32;
}


void Mod_Pick_Next(std::string const & path)
{
	NextPick = path;
}


/// <summary>
/// Reads the shipped and saved copies of the mod list and starts fetching the online copy. Calling it again starts a new fetch.
/// </summary>
void Mod_List_Begin(void)
{
	SetupType const setup = Read_Setup();
	std::wstring const folder = Game_Folder();
	Browse.HaveOnline = false;
	Browse.Problem.clear();
	Browse.HaveShipped = Read_List_File(folder + L"\\" + ShippedListName, Browse.Shipped);
	Browse.HaveSaved = Read_List_File(Saved_List_Path(), Browse.Saved);

	std::wstring const url = Browse.TestUrl.empty() ? setup.Data.ListUrl : Utf8_To_Wide(Browse.TestUrl);
	Browse.Fetch.reset();
	if (url.empty()) {
		Browse.Problem = "No online list is set up.";
		return;
	}

	auto const fetch = std::make_shared<ListFetchType>();
	Browse.Fetch = fetch;
	std::thread([fetch, url]() {
		std::string body;
		std::wstring error;
		if (!launcher::Fetch_Text(url, body, error, 2)) {
			fetch->Error = Wide_To_Utf8(error).empty() ? "The list could not be read." : Wide_To_Utf8(error);
		} else {
			fetch->Body = std::move(body);
		}
		fetch->Done = true;
	}).detach();
}


/// <summary>
/// Gives the mod list with each mod's state in the Mods folder. An online copy that arrives is used when its version is not
/// below the others and is kept as the saved copy; a broken or unreachable one leaves the others and says why.
/// </summary>
ModListViewType Mod_List_View(std::string const & search)
{
	if (Browse.Fetch && Browse.Fetch->Done) {
		std::shared_ptr<ListFetchType> const fetch = std::move(Browse.Fetch);
		std::wstring error = Utf8_To_Wide(fetch->Error);
		if (error.empty() && !content::Parse_Mod_List(fetch->Body, Browse.Online, error)) {
			error = L"The online list was not usable: " + error;
		}
		if (!error.empty()) {
			Browse.Problem = Wide_To_Utf8(error);
			DebugString("MODS online list failed: %s\n", Browse.Problem.c_str());
		} else {
			Browse.HaveOnline = true;
			for (std::wstring const & warning : Browse.Online.Warnings) {
				DebugString("MODS online list %s\n", Wide_To_Utf8(warning).c_str());
			}
			if (!Browse.HaveSaved || Browse.Online.Version >= Browse.Saved.Version) {
				Save_Text(Saved_List_Path(), fetch->Body);
				Browse.Saved = Browse.Online;
				Browse.HaveSaved = true;
			}
		}
	}

	ModListViewType view;
	view.Loading = Browse.Fetch != nullptr;
	view.Problem = Browse.Problem;
	content::ModListType const * const list = Chosen_List(view.Source);
	if (list == nullptr) {
		return view;
	}

	SetupType const setup = Read_Setup();
	content::DataType listed;
	listed.Mods = list->Mods;
	view.Total = (int)list->Mods.size();
	std::wstring const words = Utf8_To_Wide(search);
	for (content::ModStatusType const & status : content::Mod_States(listed, setup.Places)) {
		content::ModType const & mod = *status.Mod;
		if (!content::Mod_Matches_Search(mod, words)) {
			continue;
		}
		ModListEntryType entry;
		entry.Id = Wide_To_Utf8(mod.Id);
		entry.Name = Wide_To_Utf8(mod.Name);
		entry.Author = Wide_To_Utf8(mod.Author);
		entry.Version = Wide_To_Utf8(mod.Version);
		entry.Description = Wide_To_Utf8(mod.Description);
		entry.Size = Size_Text(mod.Size != 0 ? mod.Size : mod.ListSize);
		for (content::LinkType const & link : mod.Links) {
			entry.Links += (entry.Links.empty() ? "" : ", ") + Wide_To_Utf8(link.Label);
			entry.HasWebsite = entry.HasWebsite || link.Label == L"Website";
		}
		entry.Kind = Mod_Kind_From_Text(Wide_To_Utf8(mod.Type));
		if (content::ModType const * const parent = Find_Parent(listed, setup.Data, mod)) {
			entry.For = Wide_To_Ansi(parent->Folder);
			entry.ForName = Wide_To_Utf8(parent->Name);
			entry.ForInstalled = Is_Installed(setup.Places, parent->Folder);
		}
		entry.Tested = mod.Tested;
		entry.Installed = status.State != content::StateType::Missing;
		entry.Update = status.State == content::StateType::UpdateAvailable;
		entry.CanDownload = !mod.Url.empty();
		entry.HasPage = !content::Mod_Page(mod).empty();
		view.Entries.push_back(entry);
	}
	return view;
}


/// <summary>
/// Gives the kind of each mod content.ini and the mod list (the chosen copy, else the one that came with the game) know.
/// content.ini comes first, so it wins where both name a folder.
/// </summary>
std::vector<ModKindEntryType> Mod_Kinds(void)
{
	SetupType const setup = Read_Setup();
	content::DataType listed;
	std::string source;
	if (content::ModListType const * const list = Chosen_List(source)) {
		listed.Mods = list->Mods;
	} else {
		content::ModListType shipped;
		if (Read_List_File(Game_Folder() + L"\\" + ShippedListName, shipped)) {
			listed.Mods = shipped.Mods;
		}
	}

	std::vector<ModKindEntryType> kinds;
	auto add = [&kinds](content::DataType const & first, content::DataType const & second) {
		for (content::ModType const & mod : first.Mods) {
			ModKindEntryType entry;
			entry.Folder = Wide_To_Ansi(mod.Folder);
			bool const seen = std::any_of(kinds.begin(), kinds.end(), [&entry](ModKindEntryType const & other) { return(_stricmp(other.Folder.c_str(), entry.Folder.c_str()) == 0); });
			if (seen) {
				continue;
			}
			entry.Kind = Mod_Kind_From_Text(Wide_To_Utf8(mod.Type));
			if (content::ModType const * const parent = Find_Parent(first, second, mod)) {
				entry.For = Wide_To_Ansi(parent->Folder);
			}
			kinds.push_back(entry);
		}
	};
	add(setup.Data, listed);
	add(listed, setup.Data);
	return(kinds);
}


bool Mod_List_Open(std::string const & id, bool website)
{
	std::string source;
	content::ModListType const * const list = Chosen_List(source);
	if (list == nullptr) {
		return false;
	}
	for (content::ModType const & mod : list->Mods) {
		if (Wide_To_Utf8(mod.Id) != id) {
			continue;
		}
		std::wstring page = content::Mod_Page(mod);
		if (website) {
			page.clear();
			for (content::LinkType const & link : mod.Links) {
				if (link.Label == L"Website") {
					page = link.Url;
				}
			}
		}
		return !page.empty() && Open_Link(page);
	}
	return false;
}


bool Mod_Install_Listed(std::string const & id)
{
	std::string source;
	content::ModListType const * const list = Chosen_List(source);
	if (list == nullptr) {
		return false;
	}
	SetupType const setup = Read_Setup();
	for (content::ModType listed : list->Mods) {
		if (Wide_To_Utf8(listed.Id) != id || listed.Url.empty()) {
			continue;
		}
		// content.ini holds what the list leaves out: markers, the manifest and the file list.
		content::ModType mod = listed;
		if (content::ModType const * const known = setup.Data.Find_Mod(listed.Id)) {
			mod = *known;
			mod.Url = listed.Url;
			mod.Size = listed.Size;
			mod.Sha256 = listed.Sha256;
		}
		if (Is_Installed(setup.Places, mod.Folder) && Is_Active(mod.Folder)) {
			return false;
		}
		return Start(mod, setup.Places, std::wstring());
	}
	return false;
}


void Mod_Downloads_Begin(void)
{
	FILETIME now;
	GetSystemTimeAsFileTime(&now);
	Browse.Watch.Begin(Downloads_Folder(), (static_cast<std::uint64_t>(now.dwHighDateTime) << 32) | now.dwLowDateTime);
	Browse.Watching = true;
	Browse.PolledAt = 0;
	DebugString("MODS watching %s\n", Wide_To_Utf8(Downloads_Folder()).c_str());
}


void Mod_Downloads_End(void)
{
	Browse.Watching = false;
}


ModDownloadType Mod_Downloads_Poll(void)
{
	// The folder is read twice a second at most; between reads the last answer stands.
	ULONGLONG const now = GetTickCount64();
	if (!Browse.Watching) {
		return ModDownloadType();
	}
	if (Browse.PolledAt != 0 && now - Browse.PolledAt < 500) {
		return Browse.LastPoll;
	}
	Browse.PolledAt = now;
	Browse.LastPoll = ModDownloadType();
	ModDownloadType & result = Browse.LastPoll;
	content::FoundDownloadType found;
	if (!Browse.Watch.Poll(now, found, result.Active)) {
		return result;
	}
	result.Kind = found.Kind == content::DownloadKindType::Zip ? ModDownloadType::ZIP : found.Kind == content::DownloadKindType::Packed ? ModDownloadType::PACKED : ModDownloadType::INSTALLER;
	result.Path = Wide_To_Utf8(found.Path);
	result.Name = Wide_To_Utf8(std::wstring(found.Path, found.Path.find_last_of(L'\\') + 1));
	result.Size = Size_Text(found.Size);
	return result;
}


void Mod_Downloads_Dismiss(std::string const & path)
{
	Browse.Watch.Dismiss(Utf8_To_Wide(path));
	Browse.PolledAt = 0;
}


void Mod_List_Test(std::string const & url)
{
	if (url == "forget") {
		DeleteFileW(Saved_List_Path().c_str());
		return;
	}
	Browse.TestUrl = url;
	Browse.TestLinks = !url.empty();
}


void Mod_Downloads_Test(std::string const & folder)
{
	Browse.TestDownloads = Utf8_To_Wide(folder);
}


/// <summary>
/// Shows the Windows dialog for a zip, or for a folder, over the game window and waits for it.
/// </summary>
/// <returns>The chosen path, or an empty string when the player cancels.</returns>
std::string Mod_Pick_Source(bool folder, bool in_downloads)
{
	if (!NextPick.empty()) {
		std::string const path = NextPick;
		NextPick.clear();
		return(path);
	}

	bool const initialized = SUCCEEDED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED));
	std::string path;
	IFileOpenDialog * dialog = nullptr;
	if (SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dialog)))) {
		FILEOPENDIALOGOPTIONS options = 0;
		dialog->GetOptions(&options);
		dialog->SetOptions(options | FOS_FORCEFILESYSTEM | FOS_NOCHANGEDIR | (folder ? FOS_PICKFOLDERS : FOS_FILEMUSTEXIST));
		dialog->SetTitle(folder ? L"Choose the unpacked mod folder" : L"Choose the mod's zip file");
		if (!folder) {
			COMDLG_FILTERSPEC const types[] = { { L"Zip files", L"*.zip" }, { L"All files", L"*.*" } };
			dialog->SetFileTypes(2, types);
		}

		IShellItem * start = nullptr;
		if (in_downloads && SUCCEEDED(SHCreateItemFromParsingName(Downloads_Folder().c_str(), nullptr, IID_PPV_ARGS(&start)))) {
			dialog->SetDefaultFolder(start);
			start->Release();
		}

		HangWatchDialogScope const waiting;
		IShellItem * item = nullptr;
		if (SUCCEEDED(dialog->Show(MainWindow)) && SUCCEEDED(dialog->GetResult(&item))) {
			PWSTR name = nullptr;
			if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &name))) {
				path = Wide_To_Utf8(name);
				CoTaskMemFree(name);
			}
			item->Release();
		}
		dialog->Release();
	}
	if (initialized) {
		CoUninitialize();
	}
	return(path);
}


/// <summary>
/// Looks into a zip or folder without installing it. A mod that is in use cannot be replaced, so that is an error too.
/// </summary>
ModSourceType Mod_Identify_Source(std::string const & path, std::string const & preferred)
{
	SetupType const setup = Read_Setup();
	ModSourceType source;
	source.Path = path;

	content::ModType mod;
	std::wstring error;
	if (!Identify(setup, path, preferred, mod, error)) {
		source.Error = Wide_To_Utf8(error);
		return(source);
	}
	source.Name = Wide_To_Utf8(mod.Name);
	source.Replaces = Is_Installed(setup.Places, mod.Folder);
	if (source.Replaces && Is_Active(mod.Folder)) {
		source.Error = In_Use_Text(mod.Name);
	}
	return(source);
}


bool Mod_Install_From(std::string const & path, std::string const & preferred, bool add)
{
	SetupType const setup = Read_Setup();
	content::ModType mod;
	std::wstring error;
	if (!Identify(setup, path, preferred, mod, error) || (Is_Installed(setup.Places, mod.Folder) && Is_Active(mod.Folder))) {
		return(false);
	}
	return(Start(mod, setup.Places, Utf8_To_Wide(path), add));
}


bool Mod_Install_Download(std::string const & id)
{
	SetupType const setup = Read_Setup();
	content::ModType const * const mod = setup.Data.Find_Mod(Utf8_To_Wide(id));
	if (mod == nullptr || mod->Url.empty() || (Is_Installed(setup.Places, mod->Folder) && Is_Active(mod->Folder))) {
		return(false);
	}
	return(Start(*mod, setup.Places, std::wstring()));
}


void Mod_Install_Cancel(void)
{
	if (Job) {
		Job->Worker->Cancel();
	}
}


ModInstallStateType Mod_Install_State(void)
{
	if (!Job) {
		return(ModInstallStateType());
	}

	std::wstring stage;
	std::uint64_t done = 0;
	std::uint64_t total = 0;
	if (Job->Worker->Take_Progress(stage, done, total)) {
		Job->Shown.Stage = Wide_To_Utf8(stage + L" " + Job->Mod.Name);
		Job->Shown.Percent = (total > 0) ? (int)(std::min(done, total) * 100 / total) : -1;
	}
	return(Job->Shown);
}


bool Mod_Install_Take_Result(ModInstallResultType & result)
{
	if (!Job || Is_Running()) {
		return(false);
	}

	std::unique_ptr<JobType> const job = std::move(Job);
	result = ModInstallResultType();
	result.Name = Wide_To_Utf8(job->Mod.Name);
	result.Folder = Wide_To_Ansi(job->Mod.Folder);
	result.Error = Wide_To_Utf8(job->Error);
	if (job->Result == content::ResultType::Done) {
		result.Result = ModInstallResultType::DONE;
		SetupType const setup = Read_Setup();
		for (content::ModStatusType const & status : content::Mod_States(setup.Data, setup.Places)) {
			if (status.Mod->Id != job->Mod.Id) {
				continue;
			}
			for (std::wstring const & need : status.MissingNeeds) {
				result.MissingNeeds += (result.MissingNeeds.empty() ? "" : ", ") + Wide_To_Utf8(need);
			}
		}
	} else if (job->Result == content::ResultType::Cancelled) {
		result.Result = ModInstallResultType::CANCELLED;
	}
	DebugString("MODS install of %s %s%s\n", result.Name.c_str(),
		result.Result == ModInstallResultType::DONE ? "done" : result.Result == ModInstallResultType::CANCELLED ? "cancelled" : "failed: ", result.Error.c_str());
	return(true);
}

namespace {

// The pack that is being looked at, or that waits for its install. The worker writes Plan and the rest, which are read only
// after it has finished.
struct PackJobType
{
	std::wstring Path;
	SetupType Setup;
	std::vector<content::PackGameType> Games;
	content::PackPlanType Plan;
	bool Found = false;
	bool IsMod = false;
	bool Taken = false;
	std::wstring Error;
	std::unique_ptr<content::WorkerType> Worker;
};

std::unique_ptr<PackJobType> Pack;


// Yuri's Revenge, the total conversions in the Mods folders and those the data file knows.
std::vector<content::PackGameType> Pack_Games(SetupType const & setup)
{
	std::vector<content::PackGameType> games;
	games.push_back({std::wstring(), L"Yuri's Revenge", content::Pack_Game_Names(std::string()), true});

	std::vector<ModKindEntryType> const kinds = Mod_Kinds();
	for (ModClass const & mod : Find_Mods(Data_Directory())) {
		std::string const own = Mod_Folder_Own_Name(mod.Folder);
		auto const listed = std::find_if(kinds.begin(), kinds.end(), [&own](ModKindEntryType const & entry) { return(Equals_No_Case(entry.Folder, own)); });
		ModKindType const kind = !mod.Declared && listed != kinds.end() ? listed->Kind : mod.Kind;
		std::string manifest;
		if (kind != ModKindType::TOTAL || !launcher::Read_Bytes(launcher::Ansi_To_Wide(mod.Folder) + L"mod.ini", manifest, DataLimit)) {
			continue;
		}
		games.push_back({launcher::Ansi_To_Wide(own), Utf8_To_Wide(mod.Name), content::Pack_Game_Names(manifest + "\n"), true});
	}

	for (content::ModType const & mod : setup.Data.Mods) {
		bool const present = std::any_of(games.begin(), games.end(), [&mod](content::PackGameType const & game) { return(_wcsicmp(game.Folder.c_str(), mod.Folder.c_str()) == 0); });
		if (!present && Mod_Kind_From_Text(Wide_To_Utf8(mod.Type)) == ModKindType::TOTAL) {
			games.push_back({mod.Folder, mod.Name, content::Pack_Game_Names(mod.Manifest + "\n"), false});
		}
	}
	return(games);
}


PackGameChoiceType Game_Choice(content::PackGameType const & game)
{
	return(PackGameChoiceType{Wide_To_Ansi(game.Folder), Wide_To_Utf8(game.Name), game.Installed});
}


// Whether the rules in force have a section for every type. Maps of another game name types of its own.
bool Rules_Have(std::vector<std::wstring> const & types)
{
	return(!types.empty() && std::all_of(types.begin(), types.end(), [](std::wstring const & type) { return(RuleINI->Section_Present(Wide_To_Ansi(type).c_str())); }));
}


// The pack's folder without the separator at its end.
std::wstring Plain_Folder(std::string const & folder)
{
	std::wstring path = launcher::Ansi_To_Wide(folder);
	while (!path.empty() && (path.back() == L'\\' || path.back() == L'/')) {
		path.pop_back();
	}
	return(path);
}


std::vector<unsigned char> Bytes_Of(char const * name)
{
	std::vector<unsigned char> bytes;
	CCFileClass file(name);
	if (!file.Is_Available() || !Read_File_Bytes(file, bytes)) {
		bytes.clear();
	}
	return(bytes);
}

}


bool Pack_Look_Begin(std::string const & path)
{
	if (Is_Running() || (Pack && Pack->Worker && !Pack->Worker->Finished())) {
		return(false);
	}
	Pack = std::make_unique<PackJobType>();
	Pack->Path = Utf8_To_Wide(path);
	Pack->Setup = Read_Setup();
	Pack->Games = Pack_Games(Pack->Setup);
	DebugString("MODS looking for a mission pack in %s\n", path.c_str());

	PackJobType * const pack = Pack.get();
	pack->Worker = std::make_unique<content::WorkerType>([pack](std::function<bool()> const &, content::WorkerType::ProgressSinkType const &) {
		pack->Found = content::Identify_Pack(pack->Setup.Data, pack->Games, pack->Path, pack->Plan, pack->IsMod, pack->Error);
	});
	return(true);
}


bool Pack_Look_Take(PackLookType & look)
{
	if (!Pack || Pack->Taken || !Pack->Worker->Finished()) {
		return(false);
	}
	Pack->Taken = true;
	content::PackPlanType const & plan = Pack->Plan;
	look = PackLookType();
	look.Name = Wide_To_Utf8(plan.Mod.Name);
	if (!Pack->Found) {
		look.Error = Wide_To_Utf8(Pack->Error);
		look.IsMod = Pack->IsMod;
		DebugString("MODS no mission pack: %s\n", look.Error.c_str());
		return(true);
	}

	for (content::PackGameType const & game : Pack->Games) {
		look.Known.push_back(Game_Choice(game));
	}
	for (std::wstring const & folder : plan.Games) {
		auto const known = std::find_if(Pack->Games.begin(), Pack->Games.end(), [&folder](content::PackGameType const & game) { return(_wcsicmp(game.Folder.c_str(), folder.c_str()) == 0); });
		look.Games.push_back(known != Pack->Games.end() ? Game_Choice(*known) : PackGameChoiceType{Wide_To_Ansi(folder), Wide_To_Utf8(folder), false});
	}
	look.Named = plan.GameIsNamed;
	look.FitsRunning = Rules_Have(plan.Types);
	look.Exists = content::Is_Folder_Taken(Pack->Setup.Places, plan.Mod.Folder);
	std::wstring const installed_name = content::Installed_Pack_Name(plan, Pack->Setup.Places);
	if (look.Exists && !installed_name.empty()) {
		look.Name = Wide_To_Utf8(installed_name);
	}
	look.LeftOut = (int)plan.LeftOut.size();
	look.Bytes = plan.Bytes;

	std::string games;
	for (PackGameChoiceType const & game : look.Games) {
		games += (games.empty() ? "" : ", ") + game.Name;
	}
	DebugString("MODS mission pack %s, folder %s, for %s%s: %d mission maps, %s list, %llu bytes, %d files left out\n", look.Name.c_str(), Wide_To_Utf8(plan.Mod.Folder).c_str(),
		games.empty() ? "a game it does not say" : games.c_str(), look.Named ? " (named)" : "", (int)plan.Maps.size(), plan.HasList ? "a" : "no",
		(unsigned long long)plan.Bytes, look.LeftOut);
	return(true);
}


void Pack_Choose_Game(std::string const & folder)
{
	if (Pack) {
		content::Set_Pack_Game(Pack->Plan, launcher::Ansi_To_Wide(folder));
	}
}


std::string Pack_Keep_Both(void)
{
	if (!Pack) {
		return(std::string());
	}
	content::Rename_Pack_Copy(Pack->Plan, Pack->Setup.Places);
	return(Wide_To_Utf8(Pack->Plan.Mod.Name));
}


std::uint64_t Pack_Free_Space(std::string & disk)
{
	std::wstring const mods = Read_Setup().Places.Mods;
	disk = Wide_To_Utf8(mods.substr(0, 2));
	return(setup::Free_Space(mods));
}


bool Pack_Unpack_Begin(void)
{
	if (!Pack || !Pack->Found || !Pack->Worker->Finished()) {
		return(false);
	}
	content::Keep_Installed_Name(Pack->Plan, Pack->Setup.Places);
	return(Start(Pack->Plan.Mod, Pack->Setup.Places, Pack->Path));
}


void Pack_Look_End(void)
{
	Pack.reset();
}


bool Pack_Is_Ours(std::string const & folder)
{
	std::wstring const path = Plain_Folder(folder);
	std::size_t const slash = path.find_last_of(L"\\/");
	DWORD const attributes = GetFileAttributesW(path.c_str());
	if (slash == std::wstring::npos || attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0) {
		return(false);
	}
	std::error_code error;
	return(std::filesystem::equivalent(std::filesystem::path(path.substr(0, slash)), Read_Setup().Places.Mods, error));
}


bool Pack_Rename(std::string const & folder, std::string const & name, std::string & error)
{
	std::wstring const path = Plain_Folder(folder) + L"\\mod.ini";
	std::string text;
	launcher::Read_Bytes(path, text, DataLimit);
	if (!Pack_Is_Ours(folder) || !Save_Text(path, content::Set_Ini_Value(text, "Mod", "Name", name))) {
		error = "The name could not be written in " + Wide_To_Utf8(path) + ".";
		return(false);
	}
	return(true);
}


bool Pack_Remove(std::string const & folder, std::string & error)
{
	std::wstring const path = Plain_Folder(folder);
	setup::FileFailureType failure;
	if (!Pack_Is_Ours(folder) || !setup::Remove_Folder(path, setup::FileRetryMs, failure)) {
		error = "Not every file in " + Wide_To_Utf8(path) + " could be deleted. " + Wide_To_Utf8(setup::Failure_Text(failure));
		return(false);
	}
	DebugString("MODS removed %s\n", Wide_To_Utf8(path).c_str());
	return(true);
}


bool Pack_Write_List(std::string const & folder)
{
	ModClass const * const pack = Installed_Mission_Pack(folder);
	if (pack == nullptr || !pack->BattleFile.empty()) {
		return(pack != nullptr);
	}

	// What the same names lead to without the pack.
	std::string const own_name = DeploymentConfig.BattleFile;
	std::vector<unsigned char> const own_list = Bytes_Of(own_name.c_str());
	struct MapType
	{
		int Campaign;
		std::vector<unsigned char> Bytes;
	};
	std::vector<MapType> maps;
	for (int index = 0; index < Campaigns.Count(); index++) {
		if (Campaigns[index] != NULL && Campaigns[index]->Pack.empty() && !Campaigns[index]->DebugOnly) {
			maps.push_back(MapType{index, Bytes_Of(Campaigns[index]->ScenarioName)});
		}
	}

	std::string text;
	{
		PackFilesScope const files(folder);
		std::vector<unsigned char> const list = Bytes_Of(DeploymentConfig.BattleFile.c_str());
		if (!list.empty() && list != own_list) {
			text.assign(list.begin(), list.end());
		} else {
			std::string battles = "; Written by OpenYR from the missions of the game that the pack replaces.\r\n[Battles]\r\n";
			std::string sections;
			int count = 0;
			for (MapType const & map : maps) {
				CampaignClass const & campaign = *Campaigns[map.Campaign];
				std::vector<unsigned char> const bytes = Bytes_Of(campaign.ScenarioName);
				if (!bytes.empty() && bytes != map.Bytes) {
					battles += std::to_string(++count) + "=" + campaign.Name() + "\r\n";
					sections += std::string("\r\n[") + campaign.Name() + "]\r\nScenario=" + campaign.ScenarioName + "\r\nDescription=" + campaign.Description + "\r\n";
				}
			}
			if (count > 0) {
				text = battles + sections;
			}
		}
	}
	std::wstring const path = Plain_Folder(folder) + L"\\INI";
	CreateDirectoryW(path.c_str(), nullptr);
	bool const written = !text.empty() && Save_Text(path + L"\\Battle.ini", text);
	DebugString("MODS %s %s a list of its missions\n", folder.c_str(), written ? "was given" : "has nothing for");
	return(written);
}

#else

std::vector<ModOfferType> Mod_Offers(void) { return(std::vector<ModOfferType>()); }
std::vector<ModKindEntryType> Mod_Kinds(void) { return(std::vector<ModKindEntryType>()); }
void Mod_List_Begin(void) {}
ModListViewType Mod_List_View(std::string const &) { return(ModListViewType()); }
bool Mod_List_Open(std::string const &, bool) { return(false); }
bool Mod_Install_Listed(std::string const &) { return(false); }
void Mod_Downloads_Begin(void) {}
void Mod_Downloads_End(void) {}
ModDownloadType Mod_Downloads_Poll(void) { return(ModDownloadType()); }
void Mod_Downloads_Dismiss(std::string const &) {}
void Mod_List_Test(std::string const &) {}
void Mod_Downloads_Test(std::string const &) {}
bool Mod_Open_Page(std::string const &) { return(false); }
std::string Mod_Pick_Source(bool, bool) { return(std::string()); }
void Mod_Pick_Next(std::string const &) {}
ModSourceType Mod_Identify_Source(std::string const & path, std::string const &)
{
	ModSourceType source;
	source.Path = path;
	source.Error = "Mods cannot be installed from the game on this system yet. Put the mod's folder in the Mods folder.";
	return(source);
}
bool Mod_Install_From(std::string const &, std::string const &, bool) { return(false); }
bool Mod_Install_Download(std::string const &) { return(false); }
void Mod_Install_Cancel(void) {}
ModInstallStateType Mod_Install_State(void) { return(ModInstallStateType()); }
bool Mod_Install_Take_Result(ModInstallResultType &) { return(false); }
bool Pack_Look_Begin(std::string const &) { return(false); }
bool Pack_Look_Take(PackLookType &) { return(false); }
void Pack_Choose_Game(std::string const &) {}
std::string Pack_Keep_Both(void) { return(std::string()); }
std::uint64_t Pack_Free_Space(std::string &) { return(0); }
bool Pack_Unpack_Begin(void) { return(false); }
void Pack_Look_End(void) {}
bool Pack_Is_Ours(std::string const &) { return(false); }
bool Pack_Rename(std::string const &, std::string const &, std::string &) { return(false); }
bool Pack_Remove(std::string const &, std::string &) { return(false); }
bool Pack_Write_List(std::string const &) { return(false); }

#endif
