/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "setup_core.h"

#include "setup_files.h"
#include "setup_log.h"
#include "setup_names.h"
#include "setup_system.h"

#include <shellapi.h>
#include <shlobj.h>

#include <algorithm>
#include <cctype>
#include <cwctype>
#include <cwchar>
#include <string>
#include <vector>

namespace setup {
namespace {

wchar_t const * const GameName = GameExeName;
wchar_t const * const LauncherName = L"OpenYR.exe";
wchar_t const * const ShortcutName = L"OpenYR.lnk";
wchar_t const * const UninstallShortcutName = L"Uninstall OpenYR.lnk";
wchar_t const * const ContentShortcutName = L"OpenYR content and mods.lnk";
wchar_t const * const ProgramsFolderName = L"OpenYR";
wchar_t const * const DefaultUninstallKey = L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\OpenYR";
wchar_t const * const HelpUrl = L"https://github.com/mentalhomiega/OpenYR";


enum class KindType
{
	Ignored,
	Program,
	UserDefault,
};

/*
 * The files of a package that an install copies: the engine, its launcher and its content list, its interface, the
 * licences and the notes, and the CnCNet setup script. The Play scripts and README are left out,
 * because they assume the package sits next to Yuri's Revenge. Settings under user\ are copied
 * only when missing.
 */
KindType Classify(std::wstring const & name)
{
	static wchar_t const * const Programs[] = {
		GameExeName,
		L"OpenYR.exe",
		L"content.ini",
		L"Language.dll",
		L"LICENSE.md",
		L"TESTERS.md",
		L"CnCNet setup.bat",
	};

	for (wchar_t const * program : Programs) {
		if (_wcsicmp(name.c_str(), program) == 0) {
			return(KindType::Program);
		}
	}

	if (_wcsnicmp(name.c_str(), L"ui\\", 3) == 0 || _wcsnicmp(name.c_str(), L"licenses\\", 9) == 0) {
		return(KindType::Program);
	}

	if (_wcsnicmp(name.c_str(), L"user\\", 5) == 0) {
		return(KindType::UserDefault);
	}

	return(KindType::Ignored);
}


std::wstring Parent_Of(std::wstring const & name)
{
	std::wstring::size_type slash = name.find_last_of(L'\\');
	return(slash == std::wstring::npos ? std::wstring() : name.substr(0, slash));
}


std::wstring With_Separator_Of(std::wstring const & folder)
{
	if (!folder.empty() && folder.back() == L'\\') {
		return(folder);
	}
	return(folder + L'\\');
}


std::wstring Join(std::wstring const & folder, std::wstring const & name)
{
	return(With_Separator_Of(folder) + name);
}


// Creates the folder a package file sits in, when the file is not at the top of the install folder.
bool Make_Parent_Folders(std::wstring const & folder, std::wstring const & name)
{
	std::wstring const parent = Parent_Of(name);
	return(parent.empty() || Make_Folders(Join(folder, parent)));
}


bool Contains_Name(std::vector<std::wstring> const & names, std::wstring const & name)
{
	for (std::wstring const & seen : names) {
		if (_wcsicmp(seen.c_str(), name.c_str()) == 0) {
			return(true);
		}
	}
	return(false);
}


void Say(ReportType const & report, int percent, std::wstring const & line)
{
	Log_Line(line);
	if (report) {
		report(percent, line);
	}
}


std::string To_Utf8(std::wstring const & text)
{
	if (text.empty()) {
		return(std::string());
	}

	int const length = WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
	std::string bytes(static_cast<std::size_t>(length > 0 ? length : 0), '\0');
	if (length > 0) {
		WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), bytes.data(), length, nullptr, nullptr);
	}
	return(bytes);
}


/*
 * The bytes of a text for OPENTS.INI, which the game reads with the ANSI code page. A text the
 * code page cannot hold is refused rather than written wrongly.
 */
bool To_Ansi(std::wstring const & text, std::string & bytes)
{
	bytes.clear();
	if (text.empty()) {
		return(true);
	}

	BOOL used_default = FALSE;
	int const length = WideCharToMultiByte(CP_ACP, WC_NO_BEST_FIT_CHARS, text.data(), static_cast<int>(text.size()), nullptr, 0, nullptr, &used_default);
	if (length <= 0 || used_default) {
		return(false);
	}

	bytes.assign(static_cast<std::size_t>(length), '\0');
	WideCharToMultiByte(CP_ACP, WC_NO_BEST_FIT_CHARS, text.data(), static_cast<int>(text.size()), bytes.data(), length, nullptr, &used_default);
	return(!used_default);
}


std::wstring From_Utf8(std::string const & text)
{
	if (text.empty()) {
		return(std::wstring());
	}

	int const length = MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
	std::wstring wide(static_cast<std::size_t>(length > 0 ? length : 0), L'\0');
	if (length > 0) {
		MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), wide.data(), length);
	}
	return(wide);
}


std::wstring Program_Shortcut_Folder(LocationType const & where)
{
	std::wstring programs = where.ProgramsFolder;
	if (programs.empty()) {
		programs = Known_Folder(FOLDERID_Programs);
	}
	return(programs + L"\\" + ProgramsFolderName);
}


std::wstring Desktop_Folder(LocationType const & where)
{
	return(where.DesktopFolder.empty() ? Known_Folder(FOLDERID_Desktop) : where.DesktopFolder);
}


std::wstring Uninstall_Key(LocationType const & where)
{
	return(where.UninstallKey.empty() ? std::wstring(DefaultUninstallKey) : where.UninstallKey);
}


bool Shortcut_Starts(std::wstring const & link, std::wstring const & target)
{
	std::wstring found;
	return(Is_File(link) && Shortcut_Target(link, found) && Same_Path(found, target));
}


/*
 * True when the shortcut starts this install's launcher or game. A shortcut the player made under
 * the same name does not count. Shortcuts from earlier builds start Game.exe, which is OpenYRGame.exe now.
 */
bool Own_Shortcut(std::wstring const & link, std::wstring const & folder)
{
	return(Shortcut_Starts(link, Join(folder, LauncherName)) || Shortcut_Starts(link, Join(folder, GameName)) || Shortcut_Starts(link, Join(folder, LegacyGameExeName)));
}


void Remove_Shortcut_To(std::wstring const & link, std::wstring const & target)
{
	if (Shortcut_Starts(link, target)) {
		Delete_File_Forced(link);
	}
}


void Remove_Own_Shortcut(std::wstring const & link, std::wstring const & folder)
{
	if (Own_Shortcut(link, folder)) {
		Delete_File_Forced(link);
	}
}


std::wstring Build_Text(std::wstring const & build)
{
	return(build.empty() ? std::wstring(L"unknown") : build);
}


/*
 * Writes what an install holds, so an update and an uninstall know which files are the install's.
 */
bool Write_Record(std::wstring const & folder, BuildType const & build, std::wstring const & yuri, std::vector<std::wstring> const & files, std::wstring & error)
{
	std::wstring text = L"[OpenYR]\r\n";
	text += L"Build=" + build.Build + L"\r\n";
	text += L"Commit=" + build.Commit + L"\r\n";
	text += L"Yuri=" + yuri + L"\r\n";
	text += L"[Files]\r\n";
	for (std::wstring const & name : files) {
		text += name + L"\r\n";
	}

	std::string const bytes = To_Utf8(text);
	return(Write_File_Replacing(Join(folder, RecordName), bytes.data(), bytes.size(), error));
}


std::uint64_t Estimated_Kilobytes(std::vector<PayloadFileType const *> const & files)
{
	std::uint64_t total = 0;
	for (PayloadFileType const * file : files) {
		total += file->Data.size();
	}
	return((total + 1023) / 1024);
}


std::string Trim_Ascii(std::string const & text)
{
	std::string::size_type first = text.find_first_not_of(" \t");
	if (first == std::string::npos) {
		return(std::string());
	}
	std::string::size_type last = text.find_last_not_of(" \t");
	return(text.substr(first, last - first + 1));
}


std::string Lower_Ascii(std::string text)
{
	for (char & character : text) {
		character = static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
	}
	return(text);
}


/*
 * The lines of an OPENTS.INI the setup does not own: its header comment, and the DataDirectory and
 * UserDirectory keys under [Paths], are left out. Every other line is kept as it was written.
 */
std::vector<std::string> Player_Config_Lines(std::string const & existing)
{
	std::vector<std::string> kept;
	std::string section;

	std::string::size_type start = 0;
	while (start < existing.size()) {
		std::string::size_type end = existing.find('\n', start);
		if (end == std::string::npos) {
			end = existing.size();
		}

		std::string line = existing.substr(start, end - start);
		if (!line.empty() && line.back() == '\r') {
			line.pop_back();
		}
		start = end + 1;

		std::string const text = Trim_Ascii(line);
		if (text.rfind("; Written by the OpenYR setup.", 0) == 0) {
			continue;
		}

		if (!text.empty() && text[0] == '[') {
			std::string::size_type close = text.find(']');
			section = Lower_Ascii(text.substr(1, close == std::string::npos ? std::string::npos : close - 1));
		} else if (section == "paths") {
			std::string::size_type equals = text.find('=');
			if (equals != std::string::npos) {
				std::string const key = Lower_Ascii(Trim_Ascii(text.substr(0, equals)));
				if (key == "datadirectory" || key == "userdirectory") {
					continue;
				}
			}
		}

		kept.push_back(line);
	}

	return(kept);
}


// True when some line holds a key, so a file of comments and empty sections counts as holding nothing.
bool Has_Key_Line(std::vector<std::string> const & lines)
{
	for (std::string const & line : lines) {
		std::string const text = Trim_Ascii(line);
		if (!text.empty() && text[0] != ';' && text[0] != '[' && text.find('=') != std::string::npos) {
			return(true);
		}
	}
	return(false);
}


/*
 * The OPENTS.INI an install writes. The setup's [Paths] keys are set, and the player's own lines are
 * kept, so a key the player added under another section survives an install or an update.
 */
std::string Merged_Config(std::string const & existing, std::string const & yuri_ansi)
{
	std::string const data_line = std::string("DataDirectory=") + yuri_ansi + "\r\n";
	std::string const user_line = "UserDirectory=user\r\n";

	std::string body;
	bool placed = false;
	for (std::string const & line : Player_Config_Lines(existing)) {
		body += line + "\r\n";
		if (!placed && Lower_Ascii(Trim_Ascii(line)) == "[paths]") {
			body += data_line + user_line;
			placed = true;
		}
	}

	std::string config = "; Written by the OpenYR setup. Each install and update sets DataDirectory and UserDirectory in its Paths section; other lines are kept.\r\n";
	if (!placed) {
		config += "[Paths]\r\n" + data_line + user_line;
	}
	return(config + body);
}

}


bool Is_Plain_Text(std::wstring const & text)
{
	std::string bytes;
	return(To_Ansi(text, bytes));
}


std::wstring Legacy_Install_Folder(void)
{
	std::wstring const local = Known_Folder(FOLDERID_LocalAppData);
	if (local.empty()) {
		return(std::wstring());
	}
	return(local + L"\\Programs\\OpenYR");
}


std::wstring Default_Install_Folder(void)
{
	// An install an earlier setup made under AppData keeps being updated where it is.
	std::wstring const legacy = Legacy_Install_Folder();
	if (!legacy.empty() && Read_Installed(legacy).Present) {
		return(legacy);
	}

	// Otherwise one folder on the system drive, away from AppData, Program Files and anything that needs administrator rights.
	std::wstring drive = Known_Folder(FOLDERID_Windows).substr(0, 2);
	if (drive.size() != 2 || drive[1] != L':') {
		drive = L"C:";
	}
	return(drive + L"\\Games\\OpenYR");
}


std::wstring Check_Install_Folder(std::wstring const & folder_text, std::wstring const & yuri_text)
{
	std::wstring const folder = Normalize_Path(folder_text);
	std::wstring const yuri = Normalize_Path(yuri_text);

	if (folder.empty()) {
		return(L"Choose a folder for OpenYR.");
	}

	if (folder.size() < 3 || folder[1] != L':' || folder[2] != L'\\') {
		return(L"Choose a full path on a drive, such as C:\\Games\\OpenYR.");
	}

	if (folder.size() == 3) {
		return(L"Choose a folder inside a drive, not the drive itself.");
	}

	if (!Is_Plain_Text(folder)) {
		return(L"The folder name has characters that OpenYR cannot read yet. Choose a folder whose name uses letters of the Windows language.");
	}

	if (folder.find_first_of(L";\r\n") != std::wstring::npos) {
		return(L"The folder name has a semicolon, which OPENTS.INI cannot hold. Choose another folder.");
	}

	if (!yuri.empty()) {
		if (!Is_Plain_Text(yuri) || yuri.find_first_of(L";\r\n") != std::wstring::npos) {
			return(L"The Yuri's Revenge folder name has characters that OpenYR cannot read yet.");
		}

		if (Same_Path(folder, yuri) || Is_Inside(folder, yuri)) {
			return(L"OpenYR cannot be installed inside the Yuri's Revenge folder. Choose another folder.");
		}
	}

	for (REFKNOWNFOLDERID id : {FOLDERID_ProgramFiles, FOLDERID_ProgramFilesX86, FOLDERID_Windows}) {
		std::wstring const protected_folder = Known_Folder(id);
		if (!protected_folder.empty() && (Is_Inside(folder, protected_folder))) {
			return(L"Program Files and Windows need administrator rights. Choose a folder such as C:\\Games\\OpenYR.");
		}
	}

	if (Is_Yuri_Folder(folder)) {
		return(L"That is a Yuri's Revenge folder. Choose another folder for OpenYR.");
	}

	if (Is_File(folder)) {
		return(L"A file with that name is in the way. Choose another folder.");
	}

	return(std::wstring());
}


InstalledType Read_Installed(std::wstring const & folder)
{
	InstalledType info;

	std::string bytes;
	if (!Read_File_Bytes(Join(folder, RecordName), bytes)) {
		return(info);
	}

	enum class SectionType { None, Build, Files };
	SectionType section = SectionType::None;

	std::string::size_type start = 0;
	while (start <= bytes.size()) {
		std::string::size_type end = bytes.find('\n', start);
		if (end == std::string::npos) {
			end = bytes.size();
		}

		std::wstring line = From_Utf8(bytes.substr(start, end - start));
		while (!line.empty() && (line.back() == L'\r' || line.back() == L' ' || line.back() == L'\t')) {
			line.pop_back();
		}

		if (line == L"[OpenYR]") {
			section = SectionType::Build;
			info.Present = true;
		} else if (line == L"[Files]") {
			section = SectionType::Files;
			info.Present = true;
		} else if (section == SectionType::Files && !line.empty()) {
			if (Is_Record_File_Name(line)) {
				info.Files.push_back(line);
			} else {
				info.Refused.push_back(line);
			}
		} else if (section == SectionType::Build) {
			std::wstring::size_type equals = line.find(L'=');
			if (equals != std::wstring::npos) {
				std::wstring const key = line.substr(0, equals);
				std::wstring const value = line.substr(equals + 1);
				if (key == L"Build") {
					info.Build = value;
				} else if (key == L"Commit") {
					info.Commit = value;
				} else if (key == L"Yuri") {
					info.Yuri = value;
				}
			}
		}

		if (end == bytes.size()) {
			break;
		}
		start = end + 1;
	}

	return(info);
}


// Installs into the folder; a failure rolls back what was written. See Install_Package for the log and the checks around it.
static bool Install_Package_Steps(InstallType const & request, std::vector<PayloadFileType> const & files, ReportType const & report, std::wstring & error)
{
	std::wstring const folder = Normalize_Path(request.Folder);
	std::wstring const yuri = Normalize_Path(request.Yuri);

	error = Check_Install_Folder(folder, yuri);
	if (!error.empty()) {
		return(false);
	}

	if (!Is_Yuri_Folder(yuri)) {
		error = L"Yuri's Revenge was not found in " + yuri + L". Choose the folder that holds ra2md.mix and ra2.mix.";
		return(false);
	}

	std::vector<PayloadFileType const *> programs;
	std::vector<PayloadFileType const *> defaults;
	bool has_game = false;
	for (PayloadFileType const & file : files) {
		switch (Classify(file.Name)) {
			case KindType::Program:
				programs.push_back(&file);
				has_game = has_game || _wcsicmp(file.Name.c_str(), GameName) == 0;
				break;

			case KindType::UserDefault:
				defaults.push_back(&file);
				break;

			default:
				break;
		}
	}

	if (!has_game) {
		error = L"This setup's package has no OpenYRGame.exe. Download the setup again.";
		return(false);
	}

	// The game reads these two values from OPENTS.INI. The ANSI check refuses a path it cannot hold.
	// The file is read before anything is written, so a file that cannot be read stops the install.
	std::string yuri_ansi;
	if (!To_Ansi(yuri, yuri_ansi)) {
		error = L"The Yuri's Revenge folder name has characters that OpenYR cannot read yet.";
		return(false);
	}

	std::wstring const config_path = Join(folder, ConfigName);
	std::string existing;
	if (Is_File(config_path) && !Read_File_Bytes(config_path, existing)) {
		error = L"Could not read " + config_path + L". Close anything using it, then run this setup again.";
		return(false);
	}
	std::string const config = Merged_Config(existing, yuri_ansi);

	// A junction or symbolic link inside the install folder would send a write to another place.
	for (std::vector<PayloadFileType const *> const * list : {&programs, &defaults}) {
		for (PayloadFileType const * file : *list) {
			if (Crosses_Link(folder, file->Name)) {
				error = L"A folder on the way to " + Join(folder, file->Name) + L" is a link to another place. Remove the link, then run this setup again.";
				return(false);
			}
		}
	}

	BuildType const build = Package_Build(files);
	InstalledType const previous = Read_Installed(folder);

	// Everything that can be known in advance is checked before the first file is written, and all problems are told at once.
	PreflightType check;
	check.Folder = folder;
	for (std::vector<PayloadFileType const *> const * list : {&programs, &defaults}) {
		for (PayloadFileType const * file : *list) {
			check.NeededBytes += file->Data.size() * 2;
			check.LongestName = std::max(check.LongestName, file->Name.size());
		}
	}
	if (!request.UninstallerSource.empty()) {
		check.Sources.push_back(request.UninstallerSource);
	}
	std::vector<std::wstring> const problems = Preflight_Check(check);
	if (!problems.empty()) {
		error = Preflight_Text(problems);
		return(false);
	}

	JournalType journal;
	std::wstring const journal_file = Join(folder, L"Logs\\install-journal.txt");

	Say(report, 0, previous.Present ? L"Updating OpenYR in " + folder : L"Installing OpenYR to " + folder);
	for (std::wstring const & name : previous.Refused) {
		Say(report, -1, L"Ignored a line of the install record that is not one of OpenYR's files: " + name);
	}
	if (!Make_Folders(folder)) {
		error = L"Could not create " + folder + L".";
		return(false);
	}
	Log_Attach(folder);
	journal.Persist(journal_file);

	FileFailureType step_failure;
	std::vector<std::wstring> written;
	std::size_t index = 0;
	for (PayloadFileType const * file : programs) {
		std::wstring const path = Join(folder, file->Name);
		int const percent = 5 + static_cast<int>(80 * index / (programs.size() + 1));
		Say(report, percent, L"Copying " + file->Name);

		if (!Make_Parent_Folders(folder, file->Name)) {
			error = L"Could not create the folder for " + file->Name + L".";
			return(false);
		}

		if (!journal.Back_Up_File(path, step_failure)) {
			error = Failure_Text(step_failure) + L" Close OpenYR if it is running, then run this setup again.";
			journal.Rollback();
			return(false);
		}

		if (!Write_File_Replacing(path, file->Data.data(), file->Data.size(), error)) {
			if (_wcsicmp(file->Name.c_str(), GameName) == 0) {
				error += L" Close OpenYR if it is running, then run this setup again.";
			}
			journal.Rollback();
			return(false);
		}

		written.push_back(file->Name);
		index++;
	}

	// Settings and saves are the player's. A file that already exists is kept, as it is.
	for (PayloadFileType const * file : defaults) {
		std::wstring const path = Join(folder, file->Name);
		if (Is_File(path)) {
			continue;
		}

		if (!Make_Parent_Folders(folder, file->Name)) {
			error = L"Could not create the folder for " + file->Name + L".";
			return(false);
		}

		journal.Created_File(path);
		if (!Write_File_Replacing(path, file->Data.data(), file->Data.size(), error)) {
			journal.Rollback();
			return(false);
		}
	}

	// The uninstaller is this setup without its package, so it is a little over half a megabyte.
	std::wstring const uninstaller = Join(folder, UninstallerFileName);
	if (!request.UninstallerSource.empty()) {
		if (!Same_Path(request.UninstallerSource, uninstaller)) {
			std::string source;
			if (!Read_File_Bytes(request.UninstallerSource, source)) {
				error = L"Could not read " + request.UninstallerSource + L" to copy the uninstaller.";
				return(false);
			}

			std::size_t size = source.size();
			if (request.UninstallerBytes != 0 && request.UninstallerBytes < size) {
				size = static_cast<std::size_t>(request.UninstallerBytes);
			}

			Say(report, 88, L"Writing the uninstaller");
			if (!journal.Back_Up_File(uninstaller, step_failure) || !Write_File_Replacing(uninstaller, source.data(), size, error)) {
				if (error.empty()) {
					error = Failure_Text(step_failure);
				}
				journal.Rollback();
				return(false);
			}
		}
		written.push_back(UninstallerFileName);
	}

	Say(report, 90, L"Writing " + std::wstring(ConfigName));
	if (!journal.Back_Up_File(config_path, step_failure) || !Write_File_Replacing(config_path, config.data(), config.size(), error)) {
		if (error.empty()) {
			error = Failure_Text(step_failure);
		}
		journal.Rollback();
		return(false);
	}

	// The record goes last: an install that stops before it is simply run again.
	Say(report, 92, L"Recording the install");
	if (!journal.Back_Up_File(Join(folder, RecordName), step_failure) || !Write_Record(folder, build, yuri, written, error)) {
		if (error.empty()) {
			error = Failure_Text(step_failure);
		}
		journal.Rollback();
		return(false);
	}
	journal.Commit();

	// Files the previous build wrote that this one does not are removed, now that the new build is in place.
	for (std::wstring const & old : previous.Files) {
		if (Contains_Name(written, old) || Crosses_Link(folder, old)) {
			continue;
		}

		Delete_File_Forced(Join(folder, old));

		std::wstring parent = Parent_Of(old);
		while (!parent.empty()) {
			Remove_Folder_If_Empty(Join(folder, parent));
			parent = Parent_Of(parent);
		}
	}

	// Shortcuts start the launcher, which checks for updates first. A package without one starts OpenYRGame.exe.
	// A shortcut or entry that cannot be made is reported, not fatal.
	std::wstring const game = Join(folder, GameName);
	std::wstring const start = Is_File(Join(folder, LauncherName)) ? Join(folder, LauncherName) : game;
	LocationType const where = request.Where;
	std::wstring const start_folder = Program_Shortcut_Folder(where);
	std::wstring const desktop_link = Desktop_Folder(where) + L"\\" + ShortcutName;
	std::wstring shortcut_error;

	if (request.Shortcuts) {
		Say(report, 94, L"Adding the Start Menu entry");
		if (Make_Folders(start_folder)) {
			if (!Create_Shortcut(start_folder + L"\\" + ShortcutName, start, folder, start, 0, L"OpenYR", shortcut_error)) {
				Say(report, -1, shortcut_error);
			}
			if (Is_File(Join(folder, LauncherName))
				&& !Create_Shortcut(start_folder + L"\\" + ContentShortcutName, start, folder, start, 0, L"Get game content and mods", shortcut_error, L"/CONTENT /NOGAME")) {
				Say(report, -1, shortcut_error);
			}
			if (!Create_Shortcut(start_folder + L"\\" + UninstallShortcutName, uninstaller, folder, uninstaller, 0, L"Uninstall OpenYR", shortcut_error)) {
				Say(report, -1, shortcut_error);
			}
		} else {
			Say(report, -1, L"Could not create the Start Menu folder " + start_folder + L".");
		}

		// KeepDesktop refreshes a shortcut this install already has and never adds one.
		bool const desktop_wanted = request.KeepDesktop ? Own_Shortcut(desktop_link, folder) : request.Desktop;
		if (desktop_wanted) {
			if (!Create_Shortcut(desktop_link, start, folder, start, 0, L"OpenYR", shortcut_error)) {
				Say(report, -1, shortcut_error);
			}
		} else {
			Remove_Own_Shortcut(desktop_link, folder);
		}
	}

	if (request.Shortcuts) {
		std::wstring const key = Uninstall_Key(where);
		SYSTEMTIME now{};
		GetLocalTime(&now);
		wchar_t date[16] = {};
		swprintf(date, 16, L"%04u%02u%02u", static_cast<unsigned>(now.wYear), static_cast<unsigned>(now.wMonth), static_cast<unsigned>(now.wDay));

		bool registered = true;
		registered = registered && Registry_Set_String(HKEY_CURRENT_USER, key.c_str(), L"DisplayName", L"OpenYR");
		registered = registered && Registry_Set_String(HKEY_CURRENT_USER, key.c_str(), L"DisplayVersion", Build_Text(build.Build));
		registered = registered && Registry_Set_String(HKEY_CURRENT_USER, key.c_str(), L"Publisher", L"OpenYR");
		registered = registered && Registry_Set_String(HKEY_CURRENT_USER, key.c_str(), L"InstallLocation", folder);
		registered = registered && Registry_Set_String(HKEY_CURRENT_USER, key.c_str(), L"DisplayIcon", game + L",0");
		registered = registered && Registry_Set_String(HKEY_CURRENT_USER, key.c_str(), L"UninstallString", L"\"" + uninstaller + L"\" /UNINSTALL");
		registered = registered && Registry_Set_String(HKEY_CURRENT_USER, key.c_str(), L"QuietUninstallString", L"\"" + uninstaller + L"\" /UNINSTALL /S");
		registered = registered && Registry_Set_String(HKEY_CURRENT_USER, key.c_str(), L"URLInfoAbout", HelpUrl);
		registered = registered && Registry_Set_String(HKEY_CURRENT_USER, key.c_str(), L"InstallDate", date);
		registered = registered && Registry_Set_Dword(HKEY_CURRENT_USER, key.c_str(), L"EstimatedSize", static_cast<DWORD>(Estimated_Kilobytes(programs)));
		registered = registered && Registry_Set_Dword(HKEY_CURRENT_USER, key.c_str(), L"NoModify", 1);
		registered = registered && Registry_Set_Dword(HKEY_CURRENT_USER, key.c_str(), L"NoRepair", 1);
		if (!registered) {
			Say(report, -1, L"Could not write the Apps & Features entry.");
		}
	}

	Say(report, 100, previous.Present ? L"OpenYR was updated" : L"OpenYR was installed");
	return(true);
}


bool Install_Package(InstallType const & request, std::vector<PayloadFileType> const & files, ReportType const & report, std::wstring & error)
{
	std::wstring const folder = Normalize_Path(request.Folder);
	BuildType const build = Package_Build(files);
	// The log goes in the folder only when the folder is one OpenYR may use; otherwise (a folder inside the game's, say) in %TEMP%.
	bool const usable = Check_Install_Folder(folder, request.Yuri).empty();
	Log_Open(usable ? folder : std::wstring(), L"setup: install or update to build " + build.Build);

	// What an earlier run that was killed left half done is undone first.
	if (usable) {
		JournalType::Recover(Join(folder, L"Logs\\install-journal.txt"));
	}

	bool const ok = Install_Package_Steps(request, files, report, error);
	if (ok) {
		Log_Line(L"Install finished.");
	} else {
		Log_Line(L"Install failed: " + error);
		error += Log_Pointer();
	}
	return(ok);
}


bool Uninstall_Package(UninstallType const & request, ReportType const & report, std::wstring & error, std::vector<std::wstring> & left)
{
	std::wstring const folder = Normalize_Path(request.Folder);
	InstalledType const info = Read_Installed(folder);
	if (!info.Present) {
		error = L"OpenYR is not installed in " + folder + L".";
		return(false);
	}

	for (std::wstring const & name : info.Refused) {
		Say(report, -1, L"Ignored a line of the install record that is not one of OpenYR's files: " + name);
	}

	LocationType const where = request.Where;
	std::wstring const start_folder = Program_Shortcut_Folder(where);

	if (request.Shortcuts) {
		Say(report, 2, L"Removing the shortcuts");
		Remove_Own_Shortcut(Desktop_Folder(where) + L"\\" + ShortcutName, folder);
		Remove_Own_Shortcut(start_folder + L"\\" + ShortcutName, folder);
		Remove_Shortcut_To(start_folder + L"\\" + ContentShortcutName, Join(folder, LauncherName));
		Remove_Shortcut_To(start_folder + L"\\" + UninstallShortcutName, Join(folder, UninstallerFileName));
		Remove_Folder_If_Empty(start_folder);
	}

	std::size_t index = 0;
	for (std::wstring const & name : info.Files) {
		int const percent = 5 + static_cast<int>(80 * index / (info.Files.size() + 1));
		Say(report, percent, L"Removing " + name);
		if (Crosses_Link(folder, name)) {
			Say(report, -1, L"Left " + name + L" because a folder on the way to it is a link to another place.");
			left.push_back(name);
		} else if (!Delete_File_Forced(Join(folder, name)) && Is_File(Join(folder, name))) {
			left.push_back(name);
		}
		index++;
	}

	// OPENTS.INI keeps the player's own keys unless DeleteData is set. It is rewritten without the setup's
	// [Paths] keys, and removed only when no other key is left in it.
	std::wstring const config_path = Join(folder, ConfigName);
	bool config_kept = false;
	if (!request.DeleteData && Is_File(config_path)) {
		std::string bytes;
		if (!Read_File_Bytes(config_path, bytes)) {
			config_kept = true;
		} else {
			std::vector<std::string> const kept = Player_Config_Lines(bytes);
			if (Has_Key_Line(kept)) {
				config_kept = true;
				std::string text;
				for (std::string const & line : kept) {
					text += line + "\r\n";
				}
				std::wstring problem;
				Write_File_Replacing(config_path, text.data(), text.size(), problem);
			}
		}
	}
	if (!config_kept && !Delete_File_Forced(config_path) && Is_File(config_path)) {
		left.push_back(ConfigName);
	}

	if (!Delete_File_Forced(Join(folder, RecordName)) && Is_File(Join(folder, RecordName))) {
		left.push_back(RecordName);
	}

	// The player's own files stay unless asked for. Debug holds the game's log, which goes with them.
	if (request.DeleteData) {
		Say(report, 88, L"Removing settings and saves");
		for (wchar_t const * name : {UserFolder, DebugFolder, LogsFolder}) {
			std::wstring problem;
			if (!Remove_Tree(Join(folder, name), problem)) {
				error = problem;
				left.push_back(name);
			}
		}
	}

	// Folders the install made, deepest first, and the install folder itself when nothing else is in it.
	std::vector<std::wstring> parents;
	for (std::wstring const & name : info.Files) {
		for (std::wstring parent = Parent_Of(name); !parent.empty(); parent = Parent_Of(parent)) {
			if (!Contains_Name(parents, parent)) {
				parents.push_back(parent);
			}
		}
	}
	std::sort(parents.begin(), parents.end(), [](std::wstring const & left_name, std::wstring const & right_name) {
		return(std::count(left_name.begin(), left_name.end(), L'\\') > std::count(right_name.begin(), right_name.end(), L'\\'));
	});
	for (std::wstring const & parent : parents) {
		Remove_Folder_If_Empty(Join(folder, parent));
	}
	Remove_Folder_If_Empty(folder);

	if (request.Shortcuts) {
		Say(report, 96, L"Removing the Apps & Features entry");
		Registry_Delete_Tree(HKEY_CURRENT_USER, Uninstall_Key(where).c_str());
	}

	Say(report, 100, L"OpenYR was removed");
	return(left.empty() && error.empty());
}


bool Write_Install_Record(std::wstring const & folder, BuildType const & build, std::wstring const & yuri, std::vector<std::wstring> const & files, std::wstring & error)
{
	return(Write_Record(folder, build, yuri, files, error));
}


void Update_Display_Version(LocationType const & where, std::wstring const & build)
{
	std::wstring const key = Uninstall_Key(where);
	std::wstring current;
	if (Registry_String(HKEY_CURRENT_USER, 0, key.c_str(), L"DisplayVersion", current)) {
		Registry_Set_String(HKEY_CURRENT_USER, key.c_str(), L"DisplayVersion", Build_Text(build));
	}
}


bool Launch_Game(std::wstring const & folder, std::wstring & error)
{
	std::wstring const launcher = Join(folder, LauncherName);
	std::wstring const target = Is_File(launcher) ? launcher : Join(folder, GameName);
	HINSTANCE const result = ShellExecuteW(nullptr, L"open", target.c_str(), nullptr, Normalize_Path(folder).c_str(), SW_SHOWNORMAL);
	if (reinterpret_cast<INT_PTR>(result) <= 32) {
		error = L"Could not start " + target + L".";
		return(false);
	}
	return(true);
}

}
