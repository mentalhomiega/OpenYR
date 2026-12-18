/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

/*
 * OpenYR.exe, the launcher beside OpenYRGame.exe. It starts OpenYRGame.exe, which checks the release feed for a newer
 * beta and offers it on its title menus. It never updates without the player's yes, and it does not
 * start a second game while one from this install is running. With [Update] AskInLauncher=yes in
 * OPENTS.INI it checks the feed and asks before it starts the game, as the earlier betas did.
 *
 * An update does not run from this folder. The launcher copies itself to a temporary folder and starts
 * the copy, which downloads and checks the setup, runs it silently over this install, and then starts
 * OpenYRGame.exe. The setup replaces OpenYR.exe here, so nothing in this folder may be running during it.
 *
 *   /FEED=<url or path>  the release feed for this run (default: [Update] FeedURL= in OPENTS.INI)
 *   /LOG=<file>          the log (default: user\OpenYR-Launcher.log in the install)
 *   /CHECKONLY           report what would happen; nothing is asked, downloaded, changed or started
 *   /NOGAME              do not start OpenYRGame.exe (for the tests)
 *   /QUIET               no message boxes; the log still has the text (for the tests)
 *   /NOSHORTCUTS         the setup writes no shortcuts or registry entries (for the tests)
 *   /NOPICKER            do not show the mod picker this time
 *   /PICKER              show the mod picker even when the player turned it off
 *   /SETMOD=<list>       set the player's Mods= to the list without asking ("" for no mods), then go on
 *   /CONTENT             open the content window (game packages, sources, mods) even when nothing is missing
 *   /NOCONTENT           do not open the content window this time, even when a required package is missing
 *   /CONTENTSTATE        write the state of every package, source and mod to the log and standard output, show nothing
 *                        With /NOGAME it is a way in on its own: the window closes and nothing starts, even while
 *                        the game runs (the game's Mods page and the Start menu use it)
 *   /INSTALLMODFILE=<id>,<zip or folder>  install that mod from the file when the window opens, then close it (for the tests)
 *   /CONTENTDATA=<file>  the data file for this run (default: content.ini beside the launcher)
 *   /IDENTIFY=<folder>   write the Id= lines for the package files in a folder, for content.ini
 *   /UPDATENOW=<pid>     the player pressed Update in the game with that process id: wait for it to
 *                        close, then update without asking
 *
 * Other arguments are passed to OpenYRGame.exe, and so is anything after "--". The update copy takes its own
 * switches, /UPDATE=, /SETUPURL=, /SUMURL=, /PATCHURL=, /FILESURL=, /FOLDER=, /YR= and /WAITFOR=, which the
 * launcher writes itself. /WAITFOR names the launcher's process, which the copy waits for before the
 * install changes. With /PATCHURL= and /FILESURL= the copy first tries to patch only the files that
 * differ; any failure there leaves the install as it was and the copy runs the setup instead.
 *
 * Exit codes: 0 when the launcher is done, 1 when the update copy failed.
 */

#include "dll_search.h"
#include "launcher_content.h"
#include "launcher_content_window.h"
#include "launcher_core.h"
#include "launcher_mods.h"
#include "launcher_patch.h"
#include "launcher_report.h"
#include "launcher_system.h"
#include "setup_core.h"
#include "setup_files.h"
#include "setup_log.h"
#include "setup_system.h"

#include <commctrl.h>
#include <shellapi.h>

#include <algorithm>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace {

using launcher::ConfigType;
using launcher::UpdateType;

std::uint64_t const IniLimit = 1024 * 1024;


struct OptionsType
{
	std::wstring Feed;
	std::wstring Log;
	bool CheckOnly = false;
	bool NoGame = false;
	bool Quiet = false;
	bool NoShortcuts = false;
	bool NoPicker = false;
	bool Picker = false;
	bool Content = false;
	bool NoContent = false;
	bool ContentState = false;
	std::wstring ContentData;
	std::wstring Identify;
	std::wstring Shot;
	std::wstring InstallModFile;

	// /MOVEINSTALL=<folder> moves this install there without asking. /REMOVEOLD=<folder> is what the moved install gets: it waits
	// for /WAITFOR and removes the old folder.
	std::wstring MoveTo;
	std::wstring RemoveOld;
	bool SendLog = false;
	bool Tall = false;
	std::optional<std::wstring> SetMod;
	std::vector<std::wstring> GameArgs;

	// Set when the game asked for the update: the process to wait for.
	bool UpdateNow = false;
	std::uint32_t GameProcess = 0;

	// Set in an update copy, which the launcher starts with these switches.
	bool Update = false;
	std::wstring Tag;
	std::wstring SetupUrl;
	std::wstring SumUrl;
	std::wstring PatchUrl;
	std::wstring FilesUrl;
	std::wstring Folder;
	std::wstring Yuri;
	DWORD WaitFor = 0;
};


bool Switch_Value(std::wstring const & arg, wchar_t const * name, std::wstring & value)
{
	std::wstring const prefix = name;
	if (arg.size() < prefix.size() || _wcsnicmp(arg.c_str(), prefix.c_str(), prefix.size()) != 0) {
		return false;
	}

	value = arg.substr(prefix.size());
	return true;
}


OptionsType Parse_Command_Line(int argc, wchar_t ** argv)
{
	OptionsType options;
	bool passing = false;

	for (int index = 1; argv != nullptr && index < argc; index++) {
		std::wstring const arg = argv[index];
		std::wstring value;

		if (passing) {
			options.GameArgs.push_back(arg);
		} else if (arg == L"--") {
			passing = true;
		} else if (Switch_Value(arg, L"/FEED=", value)) {
			options.Feed = value;
		} else if (Switch_Value(arg, L"/LOG=", value)) {
			options.Log = value;
		} else if (_wcsicmp(arg.c_str(), L"/CHECKONLY") == 0) {
			options.CheckOnly = true;
		} else if (_wcsicmp(arg.c_str(), L"/NOGAME") == 0) {
			options.NoGame = true;
		} else if (_wcsicmp(arg.c_str(), L"/QUIET") == 0) {
			options.Quiet = true;
		} else if (_wcsicmp(arg.c_str(), L"/NOSHORTCUTS") == 0) {
			options.NoShortcuts = true;
		} else if (_wcsicmp(arg.c_str(), L"/NOPICKER") == 0) {
			options.NoPicker = true;
		} else if (_wcsicmp(arg.c_str(), L"/PICKER") == 0) {
			options.Picker = true;
		} else if (_wcsicmp(arg.c_str(), L"/CONTENT") == 0) {
			options.Content = true;
		} else if (_wcsicmp(arg.c_str(), L"/NOCONTENT") == 0) {
			options.NoContent = true;
		} else if (_wcsicmp(arg.c_str(), L"/CONTENTSTATE") == 0) {
			options.ContentState = true;
		} else if (Switch_Value(arg, L"/CONTENTDATA=", value)) {
			options.ContentData = value;
		} else if (Switch_Value(arg, L"/IDENTIFY=", value)) {
			options.Identify = value;
		} else if (_wcsicmp(arg.c_str(), L"/CONTENTTALL") == 0) {
			options.Tall = true;
		} else if (Switch_Value(arg, L"/INSTALLMODFILE=", value)) {
			options.InstallModFile = value;
		} else if (Switch_Value(arg, L"/CONTENTSHOT=", value)) {
			options.Shot = value;
		} else if (Switch_Value(arg, L"/SETMOD=", value)) {
			options.SetMod = value;
		} else if (Switch_Value(arg, launcher::UpdateNowSwitch, value)) {
			options.UpdateNow = launcher::Parse_Process_Id(value, options.GameProcess);
		} else if (Switch_Value(arg, L"/UPDATE=", value)) {
			options.Update = true;
			options.Tag = value;
		} else if (Switch_Value(arg, L"/SETUPURL=", value)) {
			options.SetupUrl = value;
		} else if (Switch_Value(arg, L"/SUMURL=", value)) {
			options.SumUrl = value;
		} else if (Switch_Value(arg, L"/PATCHURL=", value)) {
			options.PatchUrl = value;
		} else if (Switch_Value(arg, L"/FILESURL=", value)) {
			options.FilesUrl = value;
		} else if (Switch_Value(arg, L"/FOLDER=", value)) {
			options.Folder = value;
		} else if (Switch_Value(arg, L"/YR=", value)) {
			options.Yuri = value;
		} else if (_wcsicmp(arg.c_str(), L"/SENDLOG") == 0) {
			options.SendLog = true;
		} else if (Switch_Value(arg, L"/MOVEINSTALL=", value)) {
			options.MoveTo = value;
		} else if (Switch_Value(arg, L"/REMOVEOLD=", value)) {
			options.RemoveOld = value;
		} else if (Switch_Value(arg, L"/WAITFOR=", value)) {
			options.WaitFor = static_cast<DWORD>(wcstoul(value.c_str(), nullptr, 10));
		} else {
			options.GameArgs.push_back(arg);
		}
	}

	return options;
}


// A folder for the user's files: UserDirectory from OPENTS.INI, relative to the install unless absolute.
std::wstring User_Folder(std::wstring const & folder, ConfigType const & config)
{
	std::wstring const & user = config.UserDirectory;
	bool const absolute = (user.size() >= 2 && user[1] == L':') || (user.size() >= 2 && user[0] == L'\\' && user[1] == L'\\');
	return absolute ? user : folder + L"\\" + user;
}


ConfigType Load_Config(std::wstring const & folder)
{
	std::string bytes;
	if (!launcher::Read_Bytes(folder + L"\\OPENTS.INI", bytes, IniLimit)) {
		return launcher::Read_Config(std::wstring());
	}
	return launcher::Read_Config(launcher::Ansi_To_Wide(bytes));
}


// The build the install's record names, or empty when there is no record.
std::wstring Installed_Build(std::wstring const & folder)
{
	std::string bytes;
	std::wstring build;
	if (launcher::Read_Bytes(folder + L"\\openyr-install.ini", bytes, IniLimit)) {
		launcher::Ini_Value(launcher::Utf8_To_Wide(bytes), L"OpenYR", L"Build", build);
	}
	return build;
}


void Say(OptionsType const & options, std::wstring const & log, std::wstring const & line)
{
	launcher::Append_Log(log, line);
	if (options.CheckOnly) {
		launcher::Write_Stdout(line);
	}
}


// Logs a line the player must see, and shows it in a message box unless the run is quiet or check-only.
void Tell(OptionsType const & options, std::wstring const & log, std::wstring const & text, bool is_error)
{
	Say(options, log, text);
	if (!options.Quiet && !options.CheckOnly) {
		launcher::Show_Message(text, is_error);
	}
}


// Starts the game in the install with the arguments given. The launcher does not wait for it.
int Start_Game(OptionsType const & options, std::wstring const & folder, std::wstring const & log)
{
	if (options.CheckOnly) {
		Say(options, log, L"CHECKONLY: OpenYRGame.exe would start in " + folder + L".");
		return 0;
	}
	if (options.NoGame) {
		Say(options, log, L"Not starting OpenYRGame.exe (/NOGAME).");
		return 0;
	}

	std::wstring command = launcher::Quote_Argument(launcher::Game_Exe_Path(folder));
	for (std::wstring const & arg : options.GameArgs) {
		command += L" " + launcher::Quote_Argument(arg);
	}

	PROCESS_INFORMATION info{};
	std::wstring error;
	if (!launcher::Start_Process(command, folder, 0, info, error)) {
		Tell(options, log, L"OpenYR could not start OpenYRGame.exe. " + error, true);
		return 1;
	}

	CloseHandle(info.hThread);
	CloseHandle(info.hProcess);
	Say(options, log, L"Started OpenYRGame.exe.");
	return 0;
}


// The command line that starts the update copy: its own switches, then "--" and the game's arguments.
std::wstring Update_Command(OptionsType const & options, std::wstring const & folder, std::wstring const & log, ConfigType const & config, std::wstring const & copy, std::wstring const & tag, UpdateType const & update)
{
	std::wstring command = launcher::Quote_Argument(copy);
	command += L" " + launcher::Quote_Argument(L"/UPDATE=" + tag);
	command += L" " + launcher::Quote_Argument(L"/SETUPURL=" + update.Setup.Url);
	command += L" " + launcher::Quote_Argument(L"/SUMURL=" + update.Checksum.Url);
	if (update.UsePatch) {
		command += L" " + launcher::Quote_Argument(L"/PATCHURL=" + update.Patch.Url);
		command += L" " + launcher::Quote_Argument(L"/FILESURL=" + update.Files.Url);
	}
	command += L" " + launcher::Quote_Argument(L"/FOLDER=" + folder);
	command += L" " + launcher::Quote_Argument(L"/YR=" + config.DataDirectory);
	command += L" " + launcher::Quote_Argument(L"/LOG=" + log);
	command += L" " + launcher::Quote_Argument(L"/WAITFOR=" + std::to_wstring(GetCurrentProcessId()));
	if (options.NoGame) {
		command += L" /NOGAME";
	}
	if (options.Quiet) {
		command += L" /QUIET";
	}
	if (options.NoShortcuts) {
		command += L" /NOSHORTCUTS";
	}
	command += L" --";
	for (std::wstring const & arg : options.GameArgs) {
		command += L" " + launcher::Quote_Argument(arg);
	}
	return command;
}


/*
 * Starts the update copy from a temporary folder and returns. The copy is this executable, so it can
 * replace the one here.
 */
int Start_Update(OptionsType const & options, std::wstring const & folder, std::wstring const & log, ConfigType const & config, std::wstring const & tag, UpdateType const & update)
{
	std::wstring temp;
	std::wstring error;
	if (!launcher::Make_Update_Folder(temp, error)) {
		Tell(options, log, L"The update did not start. " + error, true);
		return Start_Game(options, folder, log);
	}

	std::wstring const copy = temp + L"\\OpenYR-Update.exe";
	if (!CopyFileW(launcher::Module_Path().c_str(), copy.c_str(), FALSE)) {
		Tell(options, log, L"The update did not start: the launcher could not be copied to " + copy + L".", true);
		launcher::Schedule_Folder_Removal(temp);
		return Start_Game(options, folder, log);
	}

	PROCESS_INFORMATION info{};
	std::wstring const command = Update_Command(options, folder, log, config, copy, tag, update);
	if (!launcher::Start_Process(command, temp, 0, info, error)) {
		Tell(options, log, L"The update did not start. " + error, true);
		launcher::Schedule_Folder_Removal(temp);
		return Start_Game(options, folder, log);
	}

	CloseHandle(info.hThread);
	CloseHandle(info.hProcess);
	Say(options, log, L"Update started from " + temp + L". This launcher exits; the update copy starts the game.");
	return 0;
}


// True when the game would take its mods or its folders from an argument the picker cannot see.
bool Arguments_Decide_Mods(OptionsType const & options, std::wstring & which)
{
	for (std::wstring const & arg : options.GameArgs) {
		for (wchar_t const * name : {L"-MOD=", L"-DATADIR=", L"-USERDIR="}) {
			if (_wcsnicmp(arg.c_str(), name, wcslen(name)) == 0) {
				which = name;
				return true;
			}
		}
	}
	return false;
}


std::wstring Mods_Text(std::string const & list)
{
	return list.empty() ? std::wstring(L"no mods") : launcher::Ansi_To_Wide(list);
}


// The content data and where things are, loaded for this run.
struct ContentRunType
{
	launcher::content::DataType Data;
	launcher::content::PlacesType Places;
};


// The folder the arguments name with -DATADIR=, or empty.
std::wstring Data_Override(OptionsType const & options)
{
	for (std::wstring const & arg : options.GameArgs) {
		if (_wcsnicmp(arg.c_str(), L"-DATADIR=", 9) == 0) {
			return arg.substr(9);
		}
	}
	return std::wstring();
}


// Reads content.ini. False, with the reason logged, when there is none or it does not parse.
bool Load_Content(OptionsType const & options, std::wstring const & folder, std::wstring const & log, ContentRunType & run)
{
	std::wstring const path = options.ContentData.empty() ? folder + L"\\content.ini" : options.ContentData;
	std::string text;
	if (!launcher::Read_Bytes(path, text, IniLimit)) {
		Say(options, log, L"No content data file at " + path + L", so the content window is not available.");
		return false;
	}

	std::wstring error;
	if (!launcher::content::Parse_Data(text, run.Data, error)) {
		Say(options, log, L"The content data file " + path + L" is not usable: " + error);
		return false;
	}

	std::string ini;
	launcher::Read_Bytes(folder + L"\\OPENTS.INI", ini, IniLimit);
	run.Places = launcher::content::Work_Out_Places(ini, folder, Data_Override(options));
	return true;
}


// /INSTALLMODFILE=<id>,<zip or folder>: installs that mod from the file without a window. The scripts that check installs use it;
// players install mods from Options > Mods in the game.
void Install_Mod_File(OptionsType const & options, std::wstring const & log, ContentRunType & run)
{
	std::size_t const comma = options.InstallModFile.find(L',');
	if (comma == std::wstring::npos) {
		Tell(options, log, L"/INSTALLMODFILE needs <mod id>,<zip or folder>.", true);
		return;
	}
	std::wstring const id = options.InstallModFile.substr(0, comma);
	std::wstring const path = options.InstallModFile.substr(comma + 1);
	launcher::content::ModType const * mod = nullptr;
	for (launcher::content::ModType const & candidate : run.Data.Mods) {
		if (candidate.Id == id) {
			mod = &candidate;
		}
	}
	if (mod == nullptr) {
		Tell(options, log, L"The content data file lists no mod " + id + L".", true);
		return;
	}

	launcher::content::Recover_Mod_Installs(run.Data, run.Places);
	launcher::content::InstallOptionsType install;
	std::wstring error;
	launcher::content::ResultType const result = launcher::content::Install_Mod_From_Path(*mod, run.Places, path, install, error);
	Say(options, log, L"Install " + id + L" from " + path + (result == launcher::content::ResultType::Done ? L": done." : result == launcher::content::ResultType::Cancelled ? L": cancelled." : L": failed. " + error));
}


// Shows the content window. The choice goes to the caller, which starts the game or stops.
launcher::ContentWindowResultType Show_Content(OptionsType const & options, std::wstring const & log, ContentRunType & run)
{
	launcher::ContentWindowRequestType request;
	request.Data = &run.Data;
	request.Places = run.Places;
	request.Log = [&log](std::wstring const & line) { launcher::Append_Log(log, line); };
	request.ScreenshotPath = options.Shot;
	request.Tall = options.Tall;
	return launcher::Show_Content_Window(request);
}


// Writes the choice and logs it; false, after telling the player, when the settings file cannot be written.
bool Store_Mod_Settings(OptionsType const & options, std::wstring const & log, launcher::ModPlaceType const & place, std::optional<std::string> const & list, std::optional<bool> const & ask)
{
	std::string error;
	if (launcher::Write_Mod_Settings(place, list, ask, error)) {
		return true;
	}

	Tell(options, log, L"OpenYR could not save your mod choice. " + launcher::Ansi_To_Wide(error) + L" The game starts with the mods it had.", true);
	return false;
}


/*
 * Lets the player pick the mod before the game starts, or applies /SETMOD. The choice goes to the
 * player's settings file, where the game's Mods screen reads and writes it. Returns false when the
 * player cancelled and nothing should start.
 */
bool Choose_Mod(OptionsType const & options, std::wstring const & folder, std::wstring const & log, ContentRunType * content)
{
	std::wstring which;
	if (Arguments_Decide_Mods(options, which)) {
		Say(options, log, L"The mod picker is skipped: the arguments for the game contain " + which + L".");
		return true;
	}

	if (!options.SetMod && (options.NoPicker || options.Quiet)) {
		Say(options, log, options.NoPicker ? L"The mod picker is skipped (/NOPICKER)." : L"The mod picker is skipped (/QUIET).");
		return true;
	}

	std::string ini;
	launcher::Read_Bytes(folder + L"\\OPENTS.INI", ini, IniLimit);
	launcher::ModPlaceType const place = launcher::Mod_Place(ini, std::filesystem::path(folder));
	launcher::ModSettingsType const settings = launcher::Read_Mod_Settings(place);

	if (options.SetMod) {
		std::string const list = launcher::Wide_To_Ansi(*options.SetMod);
		if (options.CheckOnly) {
			Say(options, log, L"CHECKONLY: would set Mods= to " + Mods_Text(list) + L" in " + place.Install.wstring() + L".");
			return true;
		}
		if (Store_Mod_Settings(options, log, place, list, std::nullopt)) {
			Say(options, log, L"Mods= is set to " + Mods_Text(list) + L" in " + settings.WritePath.wstring() + L".");
		}
		return true;
	}

	if (!options.Picker && !settings.AskForMod) {
		Say(options, log, L"The mod picker is off ([Launcher] ModPicker=no in the player's settings).");
		return true;
	}

	launcher::ModPickerType picker = launcher::Build_Mod_Picker(place, settings.List);
	if (!picker.Worth_Showing() && content == nullptr) {
		Say(options, log, L"The mod picker is skipped: there is no mod folder in " + (place.Install / "Mods").wstring() + L" or " + (place.Data / "Mods").wstring() + L".");
		return true;
	}

	if (options.CheckOnly) {
		Say(options, log, L"CHECKONLY: would show the mod picker with " + std::to_wstring(picker.Options.size()) + L" choices.");
		return true;
	}

	launcher::ModPickerRequestType request;
	request.DontAskAgain = !settings.AskForMod;
	request.ContentButton = content != nullptr;
	request.Selected = picker.Selected;

	for (;;) {
		request.Names.clear();
		request.Descriptions.clear();
		for (launcher::ModOptionType const & option : picker.Options) {
			request.Names.push_back(launcher::Ansi_To_Wide(option.Name));
			request.Descriptions.push_back(launcher::Ansi_To_Wide(option.Description));
		}
		request.OpenContent = false;

		if (launcher::Show_Mod_Picker(request)) {
			break;
		}
		if (!request.OpenContent || content == nullptr) {
			Say(options, log, L"The mod picker was cancelled. Nothing is started.");
			return false;
		}

		// The content window may have installed a mod, so the picker is built again when it closes.
		launcher::ContentWindowResultType const chosen = Show_Content(options, log, *content);
		if (chosen.Play) {
			return true;
		}
		picker = launcher::Build_Mod_Picker(place, settings.List);
		request.Selected = std::min(request.Selected, static_cast<int>(picker.Options.size()) - 1);
	}

	std::string const list = launcher::Option_Mod_List(picker, request.Selected, settings.List);
	bool const keep = picker.Options[request.Selected].Kind == launcher::ModOptionType::KindType::Keep;
	bool const ask_changed = request.DontAskAgain == settings.AskForMod;

	std::optional<std::string> new_list;
	if (!keep) {
		new_list = list;
	}
	std::optional<bool> new_ask;
	if (ask_changed) {
		new_ask = !request.DontAskAgain;
	}

	if (new_list || new_ask) {
		if (Store_Mod_Settings(options, log, place, new_list, new_ask)) {
			Say(options, log, L"Mods= is " + Mods_Text(list) + (request.DontAskAgain ? L"; the picker is off." : L"."));
		}
	} else {
		Say(options, log, L"The mods stay as they were: " + Mods_Text(list) + L".");
	}
	return true;
}


/*
 * The content window and the content switches. It opens when the player asks (/CONTENT) or a required
 * package is missing, unless the run is quiet, check-only or told not to. Returns false when the run
 * is over: the player closed the window without playing, or a switch only reports. Loaded says whether
 * the data file was read, and mod_chosen that the window chose the mod to play.
 */
bool Content_Step(OptionsType const & options, std::wstring const & folder, std::wstring const & log, ContentRunType & run, bool & loaded)
{
	bool const asked = options.Content || options.ContentState || !options.Identify.empty() || !options.InstallModFile.empty();
	loaded = false;
	if (!asked && (options.NoContent || options.Quiet || options.CheckOnly)) {
		Say(options, log, L"The content window is not shown on this run.");
		return true;
	}

	if (!Load_Content(options, folder, log, run)) {
		if (asked) {
			Tell(options, log, L"OpenYR has no content data file (content.ini), so there is nothing to show.", true);
		}
		return !asked;
	}
	loaded = true;

	if (!options.InstallModFile.empty()) {
		Install_Mod_File(options, log, run);
		return false;
	}

	if (!options.Identify.empty()) {
		for (std::wstring const & line : launcher::content::Identify_Lines(run.Data, options.Identify)) {
			Say(options, log, line);
			launcher::Write_Stdout(line);
		}
		return false;
	}

	if (options.ContentState) {
		std::vector<launcher::content::FoundSourceType> const sources = launcher::content::Find_Sources(run.Data, launcher::content::DiscoverOptionsType());
		for (std::wstring const & line : launcher::content::Describe(run.Data, run.Places, sources)) {
			Say(options, log, line);
			launcher::Write_Stdout(line);
		}
		return false;
	}

	bool const missing = launcher::content::Required_Missing(launcher::content::Package_States(run.Data, run.Places));
	if (!options.Content && !missing) {
		Say(options, log, L"All required game content is installed.");
		return true;
	}

	Say(options, log, missing ? L"A required package is missing, so the content window opens." : L"The content window opens (/CONTENT).");
	launcher::ContentWindowResultType const chosen = Show_Content(options, log, run);
	if (!chosen.Play) {
		Say(options, log, L"The content window was closed. Nothing is started.");
		return false;
	}
	return true;
}


// Waits for the game that asked for the update to close, so that no game from the install is running
// when the update copy starts. A process that cannot be opened is taken to be gone already.
bool Wait_For_Game(OptionsType const & options, std::wstring const & log)
{
	HANDLE const game = OpenProcess(SYNCHRONIZE, FALSE, options.GameProcess);
	if (game == nullptr) {
		return true;
	}

	bool const closed = WaitForSingleObject(game, 60 * 1000) == WAIT_OBJECT_0;
	CloseHandle(game);
	if (closed) {
		Say(options, log, L"The game (process " + std::to_wstring(options.GameProcess) + L") has closed.");
	}
	return closed;
}


// Removes the folder an install was moved from, once the launcher that ran from it has closed. Only a folder that holds an
// install record and is not the folder this launcher runs from is removed.
void Remove_Old_Install(OptionsType const & options, std::wstring const & folder, std::wstring const & log)
{
	std::wstring const old = setup::Normalize_Path(options.RemoveOld);
	if (setup::Same_Path(old, folder) || setup::Is_Inside(folder, old) || setup::Is_Inside(old, folder) || !setup::Read_Installed(old).Present) {
		Say(options, log, L"Not removing " + old + L": it is not an old install of this one.");
		return;
	}
	HANDLE const waiting = options.WaitFor == 0 ? nullptr : OpenProcess(SYNCHRONIZE, FALSE, options.WaitFor);
	if (waiting != nullptr) {
		WaitForSingleObject(waiting, 60 * 1000);
		CloseHandle(waiting);
	}
	setup::FileFailureType failure;
	if (setup::Remove_Folder(old, 20000, failure)) {
		Say(options, log, L"Removed the old install " + old + L".");
	} else {
		Say(options, log, L"The old install " + old + L" could not be removed: " + setup::Failure_Text(failure));
	}
}


// Offers to move an install under AppData to the portable folder (or moves it, for /MOVEINSTALL=). The player's answer is
// kept for the build it was given on, so a No is not asked again until the next update. True when the install was moved and
// the launcher in the new folder has been started, so this one has nothing more to do.
bool Offer_Move(OptionsType const & options, std::wstring const & folder, std::wstring const & log)
{
	std::wstring target = options.MoveTo;
	std::wstring const declined = folder + L"\\Logs\\move-declined.txt";
	std::wstring const build = Installed_Build(folder);
	if (target.empty()) {
		if (options.Quiet || options.CheckOnly || options.NoGame || options.Content || options.UpdateNow || options.Update || options.ContentState || !setup::Same_Path(folder, setup::Legacy_Install_Folder())) {
			return false;
		}
		target = setup::Portable_Install_Folder();
		std::string kept;
		if (setup::Read_File_Bytes(declined, kept) && kept == launcher::Wide_To_Utf8(build)) {
			return false;
		}
		bool const empty_target = !setup::Is_Directory(target) || std::filesystem::is_empty(std::filesystem::path(setup::Long_Path(target)));
		if (!empty_target) {
			return false;
		}
		bool const yes = launcher::Ask_Update(L"Move OpenYR to " + target + L"?\n\nIt keeps your settings, saves and mods, and nothing is removed until the copy is checked. The folder under AppData is where antivirus and sync tools cause most install errors. Choosing Not now keeps everything where it is; OpenYR asks again after the next update.");
		if (!yes) {
			std::string const text = launcher::Wide_To_Utf8(build);
			std::wstring problem;
			setup::Make_Folders(folder + L"\\Logs");
			setup::Write_File_Replacing(declined, text.data(), text.size(), problem);
			return false;
		}
	}

	setup::MoveType move;
	move.From = folder;
	move.To = target;
	move.Shortcuts = !options.NoShortcuts;
	std::wstring error;
	Say(options, log, L"Moving the install from " + folder + L" to " + target + L".");
	if (!setup::Move_Install(move, nullptr, error)) {
		Say(options, log, L"The move failed: " + error);
		Tell(options, log, L"OpenYR could not be moved to " + target + L". It stays where it is and still works. " + error, true);
		return false;
	}

	std::wstring command = launcher::Quote_Argument(target + L"\\" + std::wstring(L"OpenYR.exe"));
	command += L" " + launcher::Quote_Argument(L"/REMOVEOLD=" + folder);
	command += L" " + launcher::Quote_Argument(L"/WAITFOR=" + std::to_wstring(GetCurrentProcessId()));
	for (std::pair<bool, wchar_t const *> const & flag : {std::pair<bool, wchar_t const *>{options.Quiet, L"/QUIET"}, {options.NoGame, L"/NOGAME"}, {options.NoPicker, L"/NOPICKER"}, {options.NoContent, L"/NOCONTENT"}, {options.NoShortcuts, L"/NOSHORTCUTS"}}) {
		if (flag.first) {
			command += L" " + std::wstring(flag.second);
		}
	}
	for (std::wstring const & arg : options.GameArgs) {
		command += L" " + launcher::Quote_Argument(arg);
	}
	PROCESS_INFORMATION info{};
	if (!launcher::Start_Process(command, target, 0, info, error)) {
		// The copy stands and works; this install is left too, so nothing is lost.
		Tell(options, log, L"OpenYR was moved to " + target + L" but could not be started from there: " + error + L" Start it from the new folder.", true);
		return true;
	}
	CloseHandle(info.hThread);
	CloseHandle(info.hProcess);
	Say(options, log, L"Started the launcher in " + target + L".");
	return true;
}


int Run_Launcher(OptionsType const & options, std::wstring const & folder, std::wstring const & log, ConfigType const & config)
{
	Say(options, log, L"Launcher in " + folder + L".");
	launcher::Set_Network_Log([&options, &log](std::wstring const & line) { Say(options, log, L"Network: " + line); });

	if (options.UpdateNow && !Wait_For_Game(options, log)) {
		Tell(options, log, L"OpenYR did not close, so the update did not start.", true);
		return 1;
	}

	// /CONTENT /NOGAME only manages content, so it also works while the game runs.
	bool const content_only = options.Content && options.NoGame;
	if (!content_only && launcher::Game_Running(folder)) {
		Say(options, log, L"OpenYRGame.exe from this install is running. Nothing is started and no update is checked.");
		Tell(options, log, L"OpenYR is already running.", false);
		return 0;
	}

	// An install or an update that was killed half way is undone before anything else uses the folder.
	std::wstring const journal_file = folder + L"\\Logs\\install-journal.txt";
	if (!options.UpdateNow && !options.Content && (setup::Is_File(journal_file) || setup::Is_Directory(folder + L"\\" + launcher::PatchStageFolder))) {
		setup::Log_Open(folder, L"launcher start: undoing an install that was stopped");
		bool const undone = setup::JournalType::Recover(journal_file) | launcher::Recover_Patch(folder);
		if (undone) {
			Say(options, log, L"An earlier install or update was stopped before it finished and has been undone.");
		}
	}

	if (options.SendLog) {
		launcher::Offer_Install_Report(folder, L"You asked to send the install log.");
		return 0;
	}

	if (!options.RemoveOld.empty()) {
		Remove_Old_Install(options, folder, log);
	} else if (Offer_Move(options, folder, log)) {
		return 0;
	}

	ContentRunType content;
	bool content_loaded = false;
	if (!options.UpdateNow && !Content_Step(options, folder, log, content, content_loaded)) {
		return 0;
	}

	if (content_only) {
		Say(options, log, L"Content only (/CONTENT /NOGAME): nothing is started.");
		return 0;
	}

	if (!options.UpdateNow && !Choose_Mod(options, folder, log, content_loaded ? &content : nullptr)) {
		return 0;
	}

	// The game offers the update on its title menus unless the player asked for the question here.
	bool const ask = config.AskInLauncher || options.CheckOnly || options.UpdateNow;
	if (!ask) {
		Say(options, log, L"The game offers updates on its title menus ([Update] AskInLauncher=no), so none is checked here.");
		return Start_Game(options, folder, log);
	}

	bool const check = config.Check || !options.Feed.empty() || options.UpdateNow;
	if (!check) {
		Say(options, log, L"Update checks are off ([Update] Check=no).");
		return Start_Game(options, folder, log);
	}

	std::wstring const build = Installed_Build(folder);
	if (build.empty()) {
		Say(options, log, L"No install record (openyr-install.ini) in this folder, so no update is checked.");
		return Start_Game(options, folder, log);
	}

	std::wstring const feed = options.Feed.empty() ? config.FeedUrl : options.Feed;
	Say(options, log, L"Checking " + feed + L" for a newer beta than " + build + L".");

	std::string body;
	std::wstring error;
	if (!launcher::Fetch_Text(feed, body, error)) {
		Tell(options, log, L"Update check skipped: " + error, options.UpdateNow);
		return Start_Game(options, folder, log);
	}

	UpdateType const update = launcher::Evaluate_Feed(build, feed, body, config.PatchMaxPercent, config.OfferExperimental);
	Say(options, log, update.Reason);
	if (!update.Offer) {
		if (options.UpdateNow) {
			Tell(options, log, L"There is no update to install now.", false);
		}
		return Start_Game(options, folder, log);
	}

	if (config.DataDirectory.empty()) {
		Say(options, log, L"OPENTS.INI names no Yuri's Revenge folder, so the update is not offered.");
		return Start_Game(options, folder, log);
	}

	std::wstring const offered = launcher::Beta_Label(update.Offered) + (update.Experimental ? L" (experimental)" : L"");
	std::wstring const installed = launcher::Beta_Label(update.Installed);
	if (options.CheckOnly) {
		Say(options, log, L"CHECKONLY: would ask to update from " + installed + L" to " + offered + L" with " + update.Setup.Name + L". Nothing was downloaded or changed.");
		Say(options, log, L"CHECKONLY: the download is " + (update.UsePatch ? update.Patch.Name : update.Setup.Name) + (update.DownloadBytes != 0 ? L", " + launcher::Download_Size_Text(update.DownloadBytes) : std::wstring()) + L".");
		Say(options, log, L"CHECKONLY: the update copy would start as: " + Update_Command(options, folder, log, config, L"<temp>\\OpenYR-Update.exe", update.Tag, update));
		return 0;
	}

	if (options.UpdateNow) {
		Say(options, log, L"Update to " + offered + L" requested in the game.");
		return Start_Update(options, folder, log, config, update.Tag, update);
	}

	if (options.Quiet) {
		Say(options, log, L"/QUIET: " + offered + L" is available, but no question is asked. OpenYR starts the version you have.");
		return Start_Game(options, folder, log);
	}

	std::wstring const size = update.DownloadBytes != 0 ? L", " + launcher::Download_Size_Text(update.DownloadBytes) + L" download" : std::wstring();
	std::wstring const experimental_note = update.Experimental
		? L"\n\nExperimental: it passed our basic checks, but the full test run is still going. You can stay on your current build."
		: std::wstring();
	if (!launcher::Ask_Update(offered + L" is available (you have " + installed + size + L"). Update now?" + experimental_note)) {
		Say(options, log, L"Update declined.");
		return Start_Game(options, folder, log);
	}

	Say(options, log, L"Update to " + offered + L" accepted.");
	return Start_Update(options, folder, log, config, update.Tag, update);
}


// Waits for the launcher that started the update copy, which has OpenYR.exe in the install open. False,
// after telling the player, when it does not close.
bool Wait_For_Launcher(OptionsType const & options, std::wstring const & label, std::wstring const & log, launcher::ProgressWindowType & window)
{
	if (options.WaitFor == 0) {
		return true;
	}

	HANDLE const launcher_process = OpenProcess(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, options.WaitFor);
	if (launcher_process == nullptr) {
		return true;
	}

	DWORD launcher_code = 0;
	bool const closed = launcher::Wait_For_Process(launcher_process, 60 * 1000, launcher_code);
	CloseHandle(launcher_process);
	if (!closed) {
		window.Close();
		Tell(options, log, L"OpenYR did not close, so the update to " + label + L" did not start.", true);
		return false;
	}
	Say(options, log, L"The launcher (process " + std::to_wstring(options.WaitFor) + L") has closed.");
	return true;
}


// Result of the patch route. Failed leaves the install as it was, and the setup takes over.
enum class PatchResultType { Applied, Failed, Aborted };


/*
 * Brings the install to the release's file list by downloading only the files that differ: the list,
 * then the patch zip when the files on disk need it. Every file is checked against the list before the
 * install changes. Aborted means the launcher did not close, and the update is over.
 */
PatchResultType Try_Patch(OptionsType const & options, std::wstring const & label, std::wstring const & log, std::wstring const & self_folder, launcher::ProgressWindowType & window)
{
	std::wstring error;
	std::string text;
	launcher::FileListType target;
	setup::InstalledType const installed = setup::Read_Installed(options.Folder);
	if (!installed.Present || !launcher::Fetch_Text(options.FilesUrl, text, error) || !launcher::Parse_File_List(text, target, error)) {
		Say(options, log, L"No patch: " + (error.empty() ? std::wstring(L"this install has no record") : error));
		return PatchResultType::Failed;
	}
	if (_wcsicmp(target.Build.c_str(), options.Tag.c_str()) != 0) {
		Say(options, log, L"No patch: the file list is for " + target.Build + L", not " + options.Tag + L".");
		return PatchResultType::Failed;
	}

	window.Set_Line(L"Checking the installed files...");
	launcher::PatchPlanType const plan = launcher::Plan_Patch(target, installed, options.Folder);
	Say(options, log, L"Patch plan: " + std::to_wstring(plan.Changed.size()) + L" file(s) to write, " + std::to_wstring(plan.Removed.size()) + L" to remove.");

	std::vector<setup::PayloadFileType> payload;
	if (!plan.Changed.empty()) {
		std::wstring const patch = self_folder + L"\\patch.zip";
		window.Set_Line(L"Downloading " + label + L"...");
		std::string archive;
		bool ok = launcher::Download_File(options.PatchUrl, patch, [&window, &label](std::uint64_t done, std::uint64_t total) {
			if (total > 0) {
				window.Set_Percent(static_cast<int>(done * 100 / total));
				window.Set_Line(L"Downloading " + label + L" (" + launcher::Download_Size_Text(done) + L" of " + launcher::Download_Size_Text(total) + L")");
			}
		}, error);
		ok = ok && launcher::Read_Bytes(patch, archive, launcher::DownloadLimit) && launcher::Load_Patch_Zip(archive, payload, error);
		if (!ok) {
			Say(options, log, L"No patch: " + (error.empty() ? std::wstring(L"the patch could not be read.") : error));
			return PatchResultType::Failed;
		}
	}

	if (!Wait_For_Launcher(options, label, log, window)) {
		return PatchResultType::Aborted;
	}

	window.Set_Line(L"Installing " + label + L"...");
	window.Set_Percent(-1);
	if (!launcher::Apply_Patch(options.Folder, target, plan, payload, installed, error)) {
		Say(options, log, L"No patch: " + error + L" The install is unchanged.");
		return PatchResultType::Failed;
	}

	if (!options.NoShortcuts) {
		setup::Update_Display_Version(setup::LocationType(), target.Build);
	}
	return PatchResultType::Applied;
}


/*
 * The update copy: patches the changed files when the release offers a patch, and otherwise downloads
 * the setup and its checksum, checks the download and runs the setup silently over the install. It
 * starts OpenYRGame.exe whether or not the update worked.
 */
int Run_Update(OptionsType const & options)
{
	launcher::BetaVersionType version;
	if (!launcher::Parse_Beta(options.Tag, version) || options.Folder.empty() || options.SetupUrl.empty() || options.SumUrl.empty()) {
		Tell(options, options.Log, L"The update did not start: the launcher was given an incomplete update request.", true);
		return 1;
	}
	std::wstring const label = launcher::Beta_Label(version);

	std::wstring const self_folder = launcher::Folder_Of(launcher::Module_Path());
	std::wstring const setup = self_folder + L"\\OpenYR-" + options.Tag + L"-Setup.exe";
	std::wstring const sum = setup + L".sha256";
	std::wstring const log = options.Log;
	std::wstring error;

	Say(options, log, L"Update copy for " + label + L" in " + self_folder + L".");
	launcher::Set_Network_Log([&options, &log](std::wstring const & line) { Say(options, log, L"Network: " + line); });

	// A quiet run draws no window; the progress methods do nothing without one.
	launcher::ProgressWindowType window;
	if (!options.Quiet) {
		window.Create(L"OpenYR update");
	}
	window.Set_Line(L"Downloading " + label + L"...");

	if (launcher::Game_Running(options.Folder)) {
		window.Close();
		Tell(options, log, L"OpenYR is running, so the update did not start. Close OpenYR and start it again to update.", false);
		launcher::Schedule_Folder_Removal(self_folder);
		return 1;
	}

	if (!options.PatchUrl.empty() && !options.FilesUrl.empty()) {
		PatchResultType const patched = Try_Patch(options, label, log, self_folder, window);
		if (patched == PatchResultType::Aborted) {
			launcher::Schedule_Folder_Removal(self_folder);
			return 1;
		}
		if (patched == PatchResultType::Applied) {
			window.Close();
			Say(options, log, L"Updated to " + label + L" (patch).");
			Start_Game(options, options.Folder, log);
			launcher::Schedule_Folder_Removal(self_folder);
			return 0;
		}
		Say(options, log, L"The update continues with the full setup.");
		window.Set_Percent(0);
		window.Set_Line(L"Downloading " + label + L"...");
	}

	bool ok = launcher::Download_File(options.SetupUrl, setup, [&window, &label](std::uint64_t done, std::uint64_t total) {
		if (total > 0) {
			window.Set_Percent(static_cast<int>(done * 100 / total));
			window.Set_Line(L"Downloading " + label + L" (" + launcher::Download_Size_Text(done) + L" of " + launcher::Download_Size_Text(total) + L")");
		}
	}, error);
	if (ok) {
		ok = launcher::Download_File(options.SumUrl, sum, [](std::uint64_t, std::uint64_t) {}, error);
	}

	std::string expected;
	std::string actual;
	std::string sum_text;
	if (ok) {
		ok = launcher::Read_Bytes(sum, sum_text, 4096) && launcher::Parse_Checksum(sum_text, expected);
		if (!ok) {
			error = L"The checksum file is not a SHA-256 digest.";
		}
	}
	if (ok) {
		ok = launcher::Sha256_File(setup, actual, error);
		if (ok && actual != expected) {
			ok = false;
			error = L"The download does not match its checksum.";
		}
	}

	if (!ok) {
		window.Close();
		Tell(options, log, L"The update to " + label + L" was not installed: " + error + L" OpenYR will start the version you have. Details are in " + log + L".", true);
		Start_Game(options, options.Folder, log);
		launcher::Schedule_Folder_Removal(self_folder);
		return 1;
	}

	// The setup replaces OpenYR.exe, which the launcher that started this copy still has open.
	if (!Wait_For_Launcher(options, label, log, window)) {
		launcher::Schedule_Folder_Removal(self_folder);
		return 1;
	}

	window.Set_Line(L"Installing " + label + L"...");
	window.Set_Percent(-1);

	std::wstring command = launcher::Quote_Argument(setup);
	command += L" /S";
	command += L" " + launcher::Quote_Argument(L"/DIR=" + options.Folder);
	command += L" " + launcher::Quote_Argument(L"/YR=" + options.Yuri);
	command += L" /DESKTOP=keep";
	command += L" " + launcher::Quote_Argument(L"/LOG=" + log);
	if (options.NoShortcuts) {
		command += L" /NOSHORTCUTS";
	}

	DWORD code = 1;
	PROCESS_INFORMATION info{};
	if (launcher::Start_Process(command, self_folder, CREATE_NO_WINDOW, info, error)) {
		if (!launcher::Wait_For_Process(info.hProcess, 15 * 60 * 1000, code)) {
			code = 1;
			error = L"The setup did not finish in time.";
		}
		CloseHandle(info.hThread);
		CloseHandle(info.hProcess);
	}

	window.Close();
	if (code == 0) {
		Say(options, log, L"Updated to " + label + L".");
		Start_Game(options, options.Folder, log);
		launcher::Schedule_Folder_Removal(self_folder);
		return 0;
	}

	std::wstring const reason = error.empty() ? L"the setup exit code is " + std::to_wstring(code) : error;
	Tell(options, log, L"The update to " + label + L" did not finish (" + reason + L"). OpenYR will start the version you have. The log is " + log + L".", true);
	launcher::Offer_Install_Report(options.Folder, L"The update to " + label + L" did not finish (" + reason + L").");
	Start_Game(options, options.Folder, log);
	launcher::Schedule_Folder_Removal(self_folder);
	return 1;
}

}


int APIENTRY wWinMain(HINSTANCE, HINSTANCE, LPWSTR, int)
{
	dll_search::Restrict_Dll_Search();

	INITCOMMONCONTROLSEX controls{sizeof(controls), ICC_PROGRESS_CLASS | ICC_STANDARD_CLASSES};
	InitCommonControlsEx(&controls);

	int argc = 0;
	LPWSTR * argv = CommandLineToArgvW(GetCommandLineW(), &argc);
	OptionsType options = Parse_Command_Line(argc, argv);
	if (argv != nullptr) {
		LocalFree(argv);
	}

	launcher::Set_Silent(options.Quiet);
	if (options.Update) {
		return Run_Update(options);
	}

	launcher::Set_Silent(options.Quiet || options.CheckOnly);

	std::wstring const folder = launcher::Folder_Of(launcher::Module_Path());
	ConfigType const config = Load_Config(folder);

	std::wstring log = options.Log;
	if (log.empty()) {
		std::wstring const user = User_Folder(folder, config);
		CreateDirectoryW(user.c_str(), nullptr);
		log = user + L"\\" + launcher::LogFileName;
	}

	return Run_Launcher(options, folder, log, config);
}
