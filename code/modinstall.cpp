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

#include "buildname.h"
#include "dbgprint.h"
#include "gamedirs.h"
#include "launcher_content.h"
#include "launcher_core.h"
#include "launcher_system.h"
#include "mods.h"

#include <algorithm>
#include <memory>

#include <shellapi.h>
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
		return("Not installed. Get it from its page, then install the zip or folder you downloaded.");
	}
	return("Not installed. Get it from its author, then install the zip or folder you downloaded.");
}


bool Start(content::ModType const & mod, content::PlacesType const & places, std::wstring const & path)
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
	job->Worker = std::make_unique<content::WorkerType>([job](std::function<bool()> const & cancelled, content::WorkerType::ProgressSinkType const & progress) {
		content::InstallOptionsType options;
		options.Cancelled = cancelled;
		options.Progress = progress;
		job->Result = job->Path.empty()
			? content::Install_Mod(job->Mod, job->Places, options, job->Error)
			: content::Install_Mod_From_Path(job->Mod, job->Places, job->Path, options, job->Error);
	});
	return(true);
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


void Mod_Pick_Next(std::string const & path)
{
	NextPick = path;
}


/// <summary>
/// Shows the Windows dialog for a zip, or for a folder, over the game window and waits for it.
/// </summary>
/// <returns>The chosen path, or an empty string when the player cancels.</returns>
std::string Mod_Pick_Source(bool folder)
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
	if (!content::Identify_Mod(setup.Data, Utf8_To_Wide(path), Utf8_To_Wide(preferred), mod, error)) {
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


bool Mod_Install_From(std::string const & path, std::string const & preferred)
{
	SetupType const setup = Read_Setup();
	content::ModType mod;
	std::wstring error;
	if (!content::Identify_Mod(setup.Data, Utf8_To_Wide(path), Utf8_To_Wide(preferred), mod, error) || (Is_Installed(setup.Places, mod.Folder) && Is_Active(mod.Folder))) {
		return(false);
	}
	return(Start(mod, setup.Places, Utf8_To_Wide(path)));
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

#else

std::vector<ModOfferType> Mod_Offers(void) { return(std::vector<ModOfferType>()); }
bool Mod_Open_Page(std::string const &) { return(false); }
std::string Mod_Pick_Source(bool) { return(std::string()); }
void Mod_Pick_Next(std::string const &) {}
ModSourceType Mod_Identify_Source(std::string const & path, std::string const &)
{
	ModSourceType source;
	source.Path = path;
	source.Error = "Mods cannot be installed from the game on this system yet. Put the mod's folder in the Mods folder.";
	return(source);
}
bool Mod_Install_From(std::string const &, std::string const &) { return(false); }
bool Mod_Install_Download(std::string const &) { return(false); }
void Mod_Install_Cancel(void) {}
ModInstallStateType Mod_Install_State(void) { return(ModInstallStateType()); }
bool Mod_Install_Take_Result(ModInstallResultType &) { return(false); }

#endif
