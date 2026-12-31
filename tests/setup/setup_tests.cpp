/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Drives the setup's find, install, update and uninstall code against temporary folders. The
// Yuri's Revenge folder is a fake holding two dummy archives, the package is a fake too, and the
// shortcut folders and the Apps & Features key belong to the test. Nothing here reads a real
// install or changes the player's desktop, Start Menu or registry.

#include <windows.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "setup_core.h"
#include "setup_files.h"
#include "setup_log.h"
#include "setup_names.h"
#include "setup_system.h"
#include "setup_wizard.h"
#include "testscratch.h"

namespace {

int Failures = 0;

using setup::PayloadFileType;

std::wstring Root;
std::wstring Yuri;
std::wstring Desktop;
std::wstring Programs;
std::wstring Installs;
std::wstring Steam;

// The registry key is named for this run: a second copy of the test would otherwise delete it from under us.
std::wstring TestKeyRoot;
std::wstring TestKey;


void Check(bool condition, char const * what)
{
	std::printf("%-72s %s\n", what, condition ? "ok" : "FAILED");

	if (!condition) {
		Failures++;
	}
}


std::wstring Path_Of(std::wstring const & folder, wchar_t const * name)
{
	return(setup::Normalize_Path(folder) + L"\\" + name);
}


// The fixtures' paths are plain ASCII, so a narrow copy is exact.
std::string Narrow(std::wstring const & text)
{
	std::string out;
	for (wchar_t character : text) {
		out += static_cast<char>(character);
	}
	return(out);
}


void Make_File(std::wstring const & path, std::string const & contents)
{
	setup::Make_Folders(path.substr(0, path.find_last_of(L'\\')));
	std::wstring error;
	setup::Write_File_Replacing(path, contents.data(), contents.size(), error);
}


bool Exists(std::wstring const & path)
{
	return(setup::Is_File(path));
}


std::string Read_Text(std::wstring const & path)
{
	std::string bytes;
	setup::Read_File_Bytes(path, bytes);
	return(bytes);
}


/*
 * The names, sizes and write times of everything under a folder, as one string. Comparing two of
 * these shows whether anything was added, removed or rewritten.
 */
void Snapshot_Into(std::wstring const & folder, std::wstring const & prefix, std::string & out)
{
	WIN32_FIND_DATAW found{};
	HANDLE const search = FindFirstFileW((folder + L"\\*").c_str(), &found);
	if (search == INVALID_HANDLE_VALUE) {
		return;
	}

	do {
		std::wstring const name = found.cFileName;
		if (name == L"." || name == L"..") {
			continue;
		}

		std::wstring const path = folder + L"\\" + name;
		char line[1024];
		std::snprintf(line, sizeof(line), "%ls|%lu|%08lx%08lx|%lu\n", (prefix + name).c_str(),
			static_cast<unsigned long>(found.nFileSizeLow), static_cast<unsigned long>(found.ftLastWriteTime.dwHighDateTime),
			static_cast<unsigned long>(found.ftLastWriteTime.dwLowDateTime), static_cast<unsigned long>(found.dwFileAttributes));
		out += line;

		if ((found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
			Snapshot_Into(path, prefix + name + L"\\", out);
		}
	} while (FindNextFileW(search, &found));

	FindClose(search);
}


std::string Snapshot(std::wstring const & folder)
{
	std::string out;
	Snapshot_Into(folder, L"", out);
	return(out);
}


// CRC-32 as ZIP stores it.
std::uint32_t Crc(std::string const & data)
{
	std::uint32_t crc = 0xFFFFFFFFu;
	for (unsigned char byte : data) {
		crc ^= byte;
		for (int bit = 0; bit < 8; bit++) {
			crc = (crc & 1) ? (0xEDB88320u ^ (crc >> 1)) : (crc >> 1);
		}
	}
	return(crc ^ 0xFFFFFFFFu);
}


void Put16(std::string & out, std::uint32_t value)
{
	out += static_cast<char>(value & 0xFF);
	out += static_cast<char>((value >> 8) & 0xFF);
}


void Put32(std::string & out, std::uint32_t value)
{
	Put16(out, value & 0xFFFF);
	Put16(out, value >> 16);
}


// A stored zip of the entries. method_eight marks each entry as deflated, which the reader refuses.
std::string Make_Zip(std::vector<std::pair<std::string, std::string>> const & entries, bool method_eight = false)
{
	std::string body;
	std::string central;
	for (auto const & entry : entries) {
		std::uint32_t const offset = static_cast<std::uint32_t>(body.size());
		std::uint32_t const size = static_cast<std::uint32_t>(entry.second.size());
		std::uint32_t const crc = Crc(entry.second);
		std::uint32_t const method = method_eight ? 8 : 0;

		Put32(body, 0x04034b50);
		Put16(body, 20);
		Put16(body, 0);
		Put16(body, 0);
		Put16(body, 0);
		Put16(body, 0);
		Put32(body, crc);
		Put32(body, size);
		Put32(body, size);
		Put16(body, static_cast<std::uint32_t>(entry.first.size()));
		Put16(body, 0);
		body += entry.first;
		body += entry.second;

		Put32(central, 0x02014b50);
		Put16(central, 20);
		Put16(central, 20);
		Put16(central, 0);
		Put16(central, method);
		Put16(central, 0);
		Put16(central, 0);
		Put32(central, crc);
		Put32(central, size);
		Put32(central, size);
		Put16(central, static_cast<std::uint32_t>(entry.first.size()));
		Put16(central, 0);
		Put16(central, 0);
		Put16(central, 0);
		Put16(central, 0);
		Put32(central, 0);
		Put32(central, offset);
		central += entry.first;
	}

	std::uint32_t const directory = static_cast<std::uint32_t>(body.size());
	body += central;
	Put32(body, 0x06054b50);
	Put16(body, 0);
	Put16(body, 0);
	Put16(body, static_cast<std::uint32_t>(entries.size()));
	Put16(body, static_cast<std::uint32_t>(entries.size()));
	Put32(body, static_cast<std::uint32_t>(central.size()));
	Put32(body, directory);
	Put16(body, 0);
	return(body);
}


// The package a version of OpenYR ships, as the packager would lay it out.
std::vector<PayloadFileType> Package(char const * engine, char const * build, bool with_new_file, bool with_old_licence)
{
	std::vector<PayloadFileType> files;
	auto add = [&files](char const * name, std::string const & data) {
		PayloadFileType file;
		file.Name = std::wstring(name, name + std::strlen(name));
		file.Data = data;
		files.push_back(file);
	};

	add("OpenYRGame.exe", engine);
	add("OpenYR.exe", "launcher");
	add("content.ini", "content");
	add("modlist.ini", "modlist");
	add("inicheck-catalog.tsv", "catalog");
	add("Language.dll", "language");
	add("LICENSE.md", "licence");
	add("TESTERS.md", "testers");
	add("CnCNet setup.bat", "cncnet");
	add("OPENYR-BUILD.txt", std::string("Build=") + build + "\r\nCommit=abc1234\r\n");
	add("README.txt", "readme");
	add("Play.bat", "launcher");
	add("ui\\theme.txt", "theme");
	add("user\\RA2MD.INI", "[Intro]\r\nPlay=no\r\n");
	add("user\\SPAWN.INI", "[Settings]\r\nName=Player\r\n");
	if (with_old_licence) {
		add("licenses\\old-library.txt", "old licence");
	}
	if (with_new_file) {
		add("ui\\new-panel.txt", "new panel");
	}
	return(files);
}


setup::LocationType Where(void)
{
	setup::LocationType where;
	where.DesktopFolder = Desktop;
	where.ProgramsFolder = Programs;
	where.UninstallKey = TestKey.c_str();
	return(where);
}


setup::InstallType Request(std::wstring const & folder, bool desktop)
{
	setup::InstallType request;
	request.Yuri = Yuri;
	request.Folder = folder;
	request.Desktop = desktop;
	request.Where = Where();
	return(request);
}


bool Install(std::wstring const & folder, std::vector<PayloadFileType> const & files, bool desktop, std::wstring & error)
{
	setup::InstallType request = Request(folder, desktop);
	// The uninstaller copies only the stub, which here is a fake executable of 4096 bytes.
	request.UninstallerSource = Path_Of(Root, L"stub.exe");
	request.UninstallerBytes = 4096;
	return(setup::Install_Package(request, files, nullptr, error));
}


void Make_Fixtures(void)
{
	Make_File(Path_Of(Yuri, L"ra2md.mix"), "dummy archive");
	Make_File(Path_Of(Yuri, L"ra2.mix"), "dummy archive");
	Make_File(Path_Of(Yuri, L"gamemd.exe"), "original executable, never run");
	Make_File(Path_Of(Yuri, L"RA2MD.INI"), "[Video]\r\nScreenWidth=800\r\n");
	Make_File(Path_Of(Yuri, L"Mods\\readme.txt"), "a mod");

	std::string stub(4096, 'S');
	Make_File(Path_Of(Root, L"stub.exe"), stub);
}


/*
 * Writes a Steam folder whose libraryfolders.vdf names a second library, with the game in it.
 */
void Make_Steam_Fixture(void)
{
	std::wstring const library = Root + L"\\steamlib";
	Make_File(Path_Of(library + L"\\steamapps\\common\\Command & Conquer Red Alert II", L"ra2md.mix"), "dummy");
	Make_File(Path_Of(library + L"\\steamapps\\common\\Command & Conquer Red Alert II", L"ra2.mix"), "dummy");
	Make_File(Path_Of(library + L"\\steamapps\\common\\Red Alert 2", L"ra2md.mix"), "missing its partner");

	std::string escaped;
	for (wchar_t character : library) {
		if (character == L'\\') {
			escaped += "\\\\";
		} else {
			escaped += static_cast<char>(character);
		}
	}

	std::string vdf = "\"libraryfolders\"\r\n{\r\n\t\"0\"\r\n\t{\r\n\t\t\"path\"\t\t\"" + escaped + "\"\r\n\t}\r\n}\r\n";
	std::wstring const steam_root = Steam;
	Make_File(Path_Of(steam_root + L"\\steamapps", L"libraryfolders.vdf"), vdf);
}


void Remove_Test_Keys(void)
{
	setup::Registry_Delete_Tree(HKEY_CURRENT_USER, TestKeyRoot.c_str());
}


void Test_Normalize(void)
{
	Check(setup::Normalize_Path(L"C:/Games/OpenYR\\") == L"C:\\Games\\OpenYR", "a path is normalized to backslashes without a trailing one");
	Check(setup::Normalize_Path(L"C:\\") == L"C:\\", "a drive root keeps its separator");
	Check(setup::Is_Inside(L"C:\\A\\B", L"c:\\a"), "a path below a folder is inside it, ignoring case");
	Check(setup::Is_Inside(L"C:\\A", L"C:\\A"), "a folder is inside itself");
	Check(!setup::Is_Inside(L"C:\\AB", L"C:\\A"), "a sibling with the same start is not inside");
}


// The uninstaller removes itself through cmd.exe, so a path cmd.exe would read differently is refused.
void Test_Cmd_Paths(void)
{
	Check(setup::Is_Safe_For_Cmd(L"C:\\Users\\Player One\\AppData\\Local\\Programs\\OpenYR\\Uninstall OpenYR.exe"), "an ordinary path with spaces can go inside a cmd.exe argument");
	Check(setup::Is_Safe_For_Cmd(L"C:\\Games\\A&B (x86)\\OpenYR"), "an ampersand or a parenthesis inside quotes is literal");
	Check(!setup::Is_Safe_For_Cmd(L"C:\\Games\\%TEMP%\\OpenYR"), "a path with a percent sign is refused, since cmd.exe expands it");
	Check(!setup::Is_Safe_For_Cmd(L"C:\\Games\\a\"b"), "a path with a quote is refused");
	Check(!setup::Is_Safe_For_Cmd(L"C:\\Games\\a\nb") && !setup::Is_Safe_For_Cmd(L""), "a path with a line end, or no path, is refused");
}


void Test_Zip(void)
{
	std::string const engine = "engine bytes";
	std::string const zip = Make_Zip({{"OpenYRGame.exe", engine}, {"ui/theme.txt", "theme"}, {"../escape.txt", "x"}, {"sub/", ""}});

	std::vector<PayloadFileType> files;
	std::wstring error;
	bool const ok = setup::Load_Zip_Payload(zip, files, error);
	Check(ok, "a stored zip reads");
	Check(files.size() == 2, "entries with a '..' step are skipped and directories hold no file");
	Check(files.size() == 2 && files[0].Name == L"OpenYRGame.exe" && files[0].Data == engine, "a stored file comes back with its bytes");
	Check(files.size() == 2 && files[1].Name == L"ui\\theme.txt", "a name with forward slashes is read with backslashes");

	std::string corrupt = zip;
	corrupt[corrupt.find("engine")] = 'E';
	std::vector<PayloadFileType> broken;
	Check(!setup::Load_Zip_Payload(corrupt, broken, error), "an entry failing its checksum is refused");

	std::string const deflated = Make_Zip({{"OpenYRGame.exe", engine}}, true);
	std::vector<PayloadFileType> compressed;
	Check(!setup::Load_Zip_Payload(deflated, compressed, error), "a compressed entry is refused, since the setup reads stored entries");

	std::vector<PayloadFileType> none;
	Check(!setup::Load_Zip_Payload(std::string("not a zip at all, nowhere near one"), none, error), "bytes without an end record are refused");
}


// A package entry whose name could reach outside the install folder, or that Windows would read as
// something other than a plain file, is skipped; the entries around it still read.
void Test_Zip_Hostile_Names(void)
{
	std::vector<std::pair<std::string, std::string>> entries = {
		{"OpenYRGame.exe", "engine"},
		{"C:/evil.txt", "x"},
		{"C:evil.txt", "x"},
		{"/absolute.txt", "x"},
		{"\\\\server\\share\\x.txt", "x"},
		{"ui/../../escape.txt", "x"},
		{"ui\\..\\..\\escape.txt", "x"},
		{"ui/..", "x"},
		{"OpenYRGame.exe:stream", "x"},
		{"ui//double.txt", "x"},
		{"ui/dot.", "x"},
		{"ui/space ", "x"},
		{"ui/con", "x"},
		{"ui/NUL.txt", "x"},
		{"ui/bell\a.txt", "x"},
		{"ui/star*.txt", "x"},
		{std::string("ui/nul\0byte.txt", 15), "x"},
		{"ui/ok.txt", "theme"},
	};

	std::vector<PayloadFileType> files;
	std::wstring error;
	Check(setup::Load_Zip_Payload(Make_Zip(entries), files, error), "a zip with hostile names still reads");
	Check(files.size() == 2, "only the two plain names are kept");
	Check(files.size() == 2 && files[0].Name == L"OpenYRGame.exe" && files[1].Name == L"ui\\ok.txt", "and they are the plain ones");

	// An entry whose data header is placed near the top of the 32-bit range must not be read, even
	// where adding the header size to the offset would wrap around.
	std::string damaged = Make_Zip({{"OpenYRGame.exe", "engine"}});
	std::string::size_type const central = damaged.find("PK\x01\x02");
	Check(central != std::string::npos, "the test zip has a directory entry to damage");
	if (central != std::string::npos) {
		for (int byte = 0; byte < 4; byte++) {
			damaged[central + 42 + byte] = static_cast<char>(byte == 0 ? 0xF0 : 0xFF);
		}
		std::vector<PayloadFileType> wrapped;
		Check(!setup::Load_Zip_Payload(damaged, wrapped, error), "an entry whose data header lies beyond the archive is refused");
	}

	std::vector<PayloadFileType> dotted;
	Check(setup::Load_Zip_Payload(Make_Zip({{"./OpenYRGame.exe", "engine"}}), dotted, error) && dotted.size() == 1 && dotted[0].Name == L"OpenYRGame.exe", "a leading './' is dropped from a name");
}


void Test_Embedded(void)
{
	std::string const stub(4096, 'M');
	std::string const zip = Make_Zip({{"OpenYRGame.exe", "engine"}});

	std::string trailer;
	std::uint64_t const offset = stub.size();
	std::uint64_t const length = zip.size();
	for (std::uint64_t value : {offset, length}) {
		for (int byte = 0; byte < 8; byte++) {
			trailer += static_cast<char>((value >> (8 * byte)) & 0xFF);
		}
	}
	trailer += "OPYRPAY1";

	std::wstring const with_package = Path_Of(Root, L"with-package.exe");
	std::wstring const plain = Path_Of(Root, L"plain.exe");
	Make_File(with_package, stub + zip + trailer);
	Make_File(plain, stub);

	std::string archive;
	std::uint64_t stub_bytes = 0;
	std::wstring error;
	Check(setup::Read_Embedded_Archive(with_package, archive, stub_bytes, error) && archive == zip, "a package appended to the executable is read back");
	Check(stub_bytes == stub.size(), "and the bytes before it are the executable's own");
	Check(!setup::Read_Embedded_Archive(plain, archive, stub_bytes, error) && error.empty(), "an executable with no package reports no package and no error");

	// A trailer whose offset and length add up to the file size only by wrapping around is damaged.
	std::string wrapping;
	for (std::uint64_t value : {static_cast<std::uint64_t>(0x8000000000000000ull), static_cast<std::uint64_t>(0x8000000000000000ull + stub.size())}) {
		for (int byte = 0; byte < 8; byte++) {
			wrapping += static_cast<char>((value >> (8 * byte)) & 0xFF);
		}
	}
	wrapping += "OPYRPAY1";
	std::wstring const wrapped = Path_Of(Root, L"wrapping-trailer.exe");
	Make_File(wrapped, stub + wrapping);
	archive.clear();
	Check(!setup::Read_Embedded_Archive(wrapped, archive, stub_bytes, error) && !error.empty() && archive.empty(), "a trailer whose offset and length wrap around is refused with an error");
}


void Test_Find(void)
{
	Make_Steam_Fixture();

	setup::FindOptionsType options;
	options.UseRegistry = false;
	options.UseDefaultFolders = false;
	options.SteamFolder = Steam;

	auto const libraries = setup::Steam_Library_Folders(Steam);
	Check(libraries.size() == 2, "libraryfolders.vdf adds the library it names to the Steam folder");

	auto const found = setup::Find_Yuri_Installs(options);
	Check(found.size() == 1, "one valid install is found, and the folder missing ra2.mix is not");
	Check(found.size() == 1 && found[0].Source == L"Steam", "the install is reported with its source");
	Check(found.size() == 1 && setup::Same_Path(found[0].Folder, Root + L"\\steamlib\\steamapps\\common\\Command & Conquer Red Alert II"), "the folder found is the one with both archives");

	Check(setup::Is_Yuri_Folder(Yuri), "a folder with both archives is a Yuri's Revenge folder");
	Check(!setup::Is_Yuri_Folder(Root), "a folder without them is not");

	auto const has = [](std::wstring const & text, wchar_t const * part) { return(text.find(part) != std::wstring::npos); };
	Check(setup::Yuri_Folder_Problem(Yuri).empty(), "a Yuri's Revenge folder has nothing wrong");
	std::wstring const base_only = Root + L"\\ra2only";
	Make_File(base_only + L"\\ra2.mix", "x");
	Check(has(setup::Yuri_Folder_Problem(base_only), L"Red Alert 2 only") && has(setup::Yuri_Folder_Problem(base_only), L"expansion"), "a folder with Red Alert 2 alone says the expansion is needed");
	std::wstring const expansion_only = Root + L"\\yronly";
	Make_File(expansion_only + L"\\ra2md.mix", "x");
	Check(has(setup::Yuri_Folder_Problem(expansion_only), L"no ra2.mix"), "a folder without ra2.mix names it");
	Check(has(setup::Yuri_Folder_Problem(Root + L"\\empty"), L"is not in that folder"), "any other folder says what to choose");
}


void Test_Check_Folder(void)
{
	Check(setup::Check_Install_Folder(Installs + L"\\OpenYR", Yuri).empty(), "a folder beside the Yuri's Revenge folder is accepted");
	Check(setup::Check_Install_Folder(Root, Yuri).empty(), "the folder above both is accepted");
	Check(!setup::Check_Install_Folder(L"relative\\OpenYR", Yuri).empty(), "a relative folder is refused");
	Check(!setup::Check_Install_Folder(L"C:\\", Yuri).empty(), "a drive root is refused");
	Check(!setup::Check_Install_Folder(Yuri, Yuri).empty(), "the Yuri's Revenge folder itself is refused");
	Check(!setup::Check_Install_Folder(Yuri + L"\\OpenYR", Yuri).empty(), "a folder inside the Yuri's Revenge folder is refused");
	Check(!setup::Check_Install_Folder(Installs + L"\\a;b", Yuri).empty(), "a semicolon in the folder name is refused, since OPENTS.INI cannot hold it");
	Check(!setup::Is_Plain_Text(L"\xD83D\xDE00"), "a name the ANSI code page cannot hold is not plain text");
	Check(setup::Is_Plain_Text(L"Games"), "an ordinary name is plain text");

	std::wstring const folder_with_yuri = Installs + L"\\holds-yuri";
	Make_File(Path_Of(folder_with_yuri, L"ra2md.mix"), "dummy");
	Make_File(Path_Of(folder_with_yuri, L"ra2.mix"), "dummy");
	Check(!setup::Check_Install_Folder(folder_with_yuri, Yuri).empty(), "a folder that already holds the archives is refused");
}


void Test_Install_And_Uninstall(void)
{
	std::wstring const folder = Installs + L"\\OpenYR";
	std::wstring error;
	auto const version1 = Package("engine v1", "2026-10-14i", false, true);

	std::string const yuri_before = Snapshot(Yuri);
	std::string const yuri_ini_before = Read_Text(Path_Of(Yuri, L"RA2MD.INI"));

	setup::Make_Folders(Path_Of(Programs, L"OpenYR"));
	Check(setup::Create_Shortcut(Path_Of(Programs, L"OpenYR\\OpenYR content and mods.lnk"), Path_Of(folder, L"OpenYR.exe"), folder, Path_Of(folder, L"OpenYR.exe"), 0, L"old", error, L"/CONTENT /NOGAME"), "the entry of an earlier setup is in place");
	Check(Install(folder, version1, true, error), "a fresh install succeeds");
	Check(Read_Text(Path_Of(folder, L"OpenYRGame.exe")) == "engine v1", "OpenYRGame.exe is the package's");
	Check(Exists(Path_Of(folder, L"Language.dll")) && Exists(Path_Of(folder, L"ui\\theme.txt")), "Language.dll and ui are installed");
	Check(Exists(Path_Of(folder, L"licenses\\old-library.txt")), "licences are installed");
	Check(Exists(Path_Of(folder, L"LICENSE.md")) && Exists(Path_Of(folder, L"TESTERS.md")), "LICENSE.md and TESTERS.md are installed");
	Check(Exists(Path_Of(folder, L"CnCNet setup.bat")), "CnCNet setup.bat is installed");
	Check(Exists(Path_Of(folder, L"content.ini")), "the launcher's content list is installed");
	Check(Exists(Path_Of(folder, L"modlist.ini")), "the shipped mod list is installed");
	Check(Exists(Path_Of(folder, L"inicheck-catalog.tsv")), "the key catalog of the INI check is installed");
	Check(!Exists(Path_Of(folder, L"Play.bat")) && !Exists(Path_Of(folder, L"README.txt")), "the launchers and README are not installed");
	Check(!Exists(Path_Of(folder, L"OPENYR-BUILD.txt")), "the build line is read from the package, not installed");
	Check(Read_Text(Path_Of(folder, L"user\\RA2MD.INI")) == "[Intro]\r\nPlay=no\r\n", "the default settings are installed under user");

	std::string const config = Read_Text(Path_Of(folder, L"OPENTS.INI"));
	Check(config.find("DataDirectory=" + Narrow(Yuri) + "\r\n") != std::string::npos, "OPENTS.INI points the data directory at the Yuri's Revenge folder");
	Check(config.find("UserDirectory=user\r\n") != std::string::npos, "OPENTS.INI keeps the user directory under the install");

	setup::InstalledType record = setup::Read_Installed(folder);
	Check(record.Present && record.Build == L"2026-10-14i" && record.Commit == L"abc1234", "the record holds the build and commit");
	Check(record.Files.size() == 12, "the record lists the eleven program files and the uninstaller");
	Check(Exists(Path_Of(folder, L"OpenYR.exe")), "the launcher is installed beside OpenYRGame.exe");

	std::wstring target;
	Check(setup::Shortcut_Target(Path_Of(Programs, L"OpenYR\\OpenYR.lnk"), target) && setup::Same_Path(target, Path_Of(folder, L"OpenYR.exe")), "the Start Menu entry starts the launcher");
	Check(setup::Shortcut_Target(Path_Of(Desktop, L"OpenYR.lnk"), target) && setup::Same_Path(target, Path_Of(folder, L"OpenYR.exe")), "the desktop shortcut starts the launcher");
	std::wstring arguments;
	Check(setup::Shortcut_Target(Path_Of(Programs, L"OpenYR\\OpenYR game files.lnk"), target, &arguments) && setup::Same_Path(target, Path_Of(folder, L"OpenYR.exe")) && arguments == L"/CONTENT /NOGAME", "the Start Menu has an entry that opens the game files window without the game");
	Check(!Exists(Path_Of(Programs, L"OpenYR\\OpenYR content and mods.lnk")), "an entry named OpenYR content and mods from an earlier setup is removed by the update");
	Check(Read_Text(Path_Of(folder, L"Uninstall OpenYR.exe")).size() == 4096, "the uninstaller is the stub's bytes, without a package");
	Check(Exists(Path_Of(Desktop, L"OpenYR.lnk")), "the desktop shortcut is made when asked for");

	std::wstring version;
	Check(setup::Registry_String(HKEY_CURRENT_USER, 0, TestKey.c_str(), L"DisplayVersion", version) && version == L"2026-10-14i", "the Apps & Features entry names the build");
	std::wstring uninstall;
	Check(setup::Registry_String(HKEY_CURRENT_USER, 0, TestKey.c_str(), L"UninstallString", uninstall) && uninstall.find(L"/UNINSTALL") != std::wstring::npos, "the entry's uninstall command runs the uninstaller");

	// Settings the player changed survive an update, and so do the new defaults' absence of a change.
	Make_File(Path_Of(folder, L"user\\RA2MD.INI"), "[Video]\r\nScreenWidth=1920\r\n");
	Make_File(Path_Of(folder, L"user\\Saved Games\\mission.sav"), "a save");

	auto const version2 = Package("engine v2 with more", "2026-10-15a", true, false);
	Check(setup::Read_Installed(folder).Build == L"2026-10-14i", "before an update the install reports the old build");
	Check(Install(folder, version2, true, error), "an update over the install succeeds");
	Check(Read_Text(Path_Of(folder, L"OpenYRGame.exe")) == "engine v2 with more", "the update replaces OpenYRGame.exe");
	Check(Exists(Path_Of(folder, L"ui\\new-panel.txt")), "a file new in the update is installed");
	Check(!Exists(Path_Of(folder, L"licenses\\old-library.txt")), "a file the update no longer ships is removed");
	Check(Read_Text(Path_Of(folder, L"user\\RA2MD.INI")) == "[Video]\r\nScreenWidth=1920\r\n", "an update keeps the player's settings");
	Check(Read_Text(Path_Of(folder, L"user\\Saved Games\\mission.sav")) == "a save", "an update keeps saves");
	Check(setup::Read_Installed(folder).Build == L"2026-10-15a", "after an update the install reports the new build");

	// Uninstall keeps settings and saves by default.
	setup::UninstallType uninstall_request;
	uninstall_request.Folder = folder;
	uninstall_request.DeleteData = false;
	uninstall_request.Where = Where();
	std::vector<std::wstring> left;
	Check(setup::Uninstall_Package(uninstall_request, nullptr, error, left), "uninstall keeping the data succeeds");
	Check(!Exists(Path_Of(folder, L"OpenYRGame.exe")) && !Exists(Path_Of(folder, L"Language.dll")), "uninstall removes the program files");
	Check(!Exists(Path_Of(folder, L"OPENTS.INI")) && !Exists(Path_Of(folder, L"openyr-install.ini")), "uninstall removes the configuration and the record");
	Check(!Exists(Path_Of(Desktop, L"OpenYR.lnk")), "uninstall removes the desktop shortcut");
	Check(!Exists(Path_Of(Programs, L"OpenYR\\OpenYR.lnk")), "uninstall removes the Start Menu entry");
	Check(!Exists(Path_Of(Programs, L"OpenYR\\OpenYR game files.lnk")) && !Exists(Path_Of(Programs, L"OpenYR")), "uninstall removes the content entry and the empty Start Menu folder");
	Check(!setup::Registry_String(HKEY_CURRENT_USER, 0, TestKey.c_str(), L"DisplayName", version), "uninstall removes the Apps & Features entry");
	Check(Read_Text(Path_Of(folder, L"user\\RA2MD.INI")) == "[Video]\r\nScreenWidth=1920\r\n", "uninstall keeps the player's settings");
	Check(Read_Text(Path_Of(folder, L"user\\Saved Games\\mission.sav")) == "a save", "uninstall keeps the player's saves");
	Check(!setup::Read_Installed(folder).Present, "without its record the folder no longer counts as an install");

	// A reinstall keeps the player's settings, and leaves the desktop shortcut out when unchecked.
	Check(Install(folder, version1, true, error), "a reinstall after keeping the data succeeds");
	Check(Read_Text(Path_Of(folder, L"user\\RA2MD.INI")) == "[Video]\r\nScreenWidth=1920\r\n", "the reinstall keeps the settings from before the uninstall");
	Check(Exists(Path_Of(Desktop, L"OpenYR.lnk")), "a reinstall with the desktop box makes the shortcut again");
	Check(Install(folder, version1, false, error), "an update with the desktop box cleared succeeds");
	Check(!Exists(Path_Of(Desktop, L"OpenYR.lnk")), "and that update removes the desktop shortcut it made");

	// Deleting the data as well leaves the folder gone.
	left.clear();
	uninstall_request.DeleteData = true;
	Check(setup::Uninstall_Package(uninstall_request, nullptr, error, left), "uninstall deleting the data succeeds");
	Check(!setup::Is_Directory(folder), "deleting the data removes the install folder");

	// The Yuri's Revenge folder is never written to.
	Check(Snapshot(Yuri) == yuri_before, "the Yuri's Revenge folder is unchanged after every step");
	Check(Read_Text(Path_Of(Yuri, L"RA2MD.INI")) == yuri_ini_before, "its own settings file is unchanged");
}


// A record whose [Files] list was damaged or written by hand must not make an update or an uninstall
// delete anything outside the install folder, or the player's settings, saves and log.
void Test_Damaged_Record(void)
{
	std::wstring const folder = Installs + L"\\damaged";
	std::wstring error;
	auto const files = Package("engine v1", "2026-10-14i", false, false);
	Check(Install(folder, files, false, error), "an install to hold a damaged record succeeds");

	std::wstring const outside = Path_Of(Installs, L"outside-the-install.txt");
	Make_File(outside, "keep me");
	Make_File(Path_Of(folder, L"user\\RA2MD.INI"), "settings");
	Make_File(Path_Of(folder, L"Debug\\log.txt"), "log");

	std::string record = Read_Text(Path_Of(folder, L"openyr-install.ini"));
	record += "..\\outside-the-install.txt\r\n";
	record += "ui\\..\\..\\outside-the-install.txt\r\n";
	record += Narrow(outside) + "\r\n";
	record += "user\\RA2MD.INI\r\n";
	record += "Debug\\log.txt\r\n";
	record += "ui/theme.txt\r\n";
	Make_File(Path_Of(folder, L"openyr-install.ini"), record);

	setup::InstalledType const info = setup::Read_Installed(folder);
	Check(info.Present && info.Files.size() == 11, "the record's ten program files and the uninstaller are still read");
	Check(info.Refused.size() == 6, "and the six damaged lines are set aside");

	Check(Install(folder, files, false, error), "an update over a damaged record succeeds");
	Check(Read_Text(outside) == "keep me", "an update deletes nothing outside the install folder");
	Check(Read_Text(Path_Of(folder, L"user\\RA2MD.INI")) == "settings" && Read_Text(Path_Of(folder, L"Debug\\log.txt")) == "log", "and keeps the settings and the log a damaged line named");
	Check(setup::Read_Installed(folder).Refused.empty(), "the update writes a clean record");

	Make_File(Path_Of(folder, L"openyr-install.ini"), record);
	setup::UninstallType request;
	request.Folder = folder;
	request.DeleteData = false;
	request.Where = Where();
	std::vector<std::wstring> left;
	Check(setup::Uninstall_Package(request, nullptr, error, left), "an uninstall over a damaged record succeeds");
	Check(Read_Text(outside) == "keep me", "an uninstall deletes nothing outside the install folder");
	Check(Read_Text(Path_Of(folder, L"user\\RA2MD.INI")) == "settings" && Read_Text(Path_Of(folder, L"Debug\\log.txt")) == "log", "and keeps the settings and the log a damaged line named");
	Check(!Exists(Path_Of(folder, L"OpenYRGame.exe")), "while the program files are removed");
}


// Makes a link to a folder: a junction from the system's own mklink, which needs no elevation, or
// where that fails a symbolic link. False when neither can be made.
bool Make_Junction(std::wstring const & link, std::wstring const & target)
{
	wchar_t system[MAX_PATH] = {};
	GetSystemDirectoryW(system, MAX_PATH);

	std::wstring line = std::wstring(system) + L"\\cmd.exe /d /s /c \"mklink /J \"" + link + L"\" \"" + target + L"\" >nul 2>nul\"";
	std::vector<wchar_t> buffer(line.begin(), line.end());
	buffer.push_back(L'\0');

	STARTUPINFOW startup{};
	startup.cb = sizeof(startup);
	PROCESS_INFORMATION process{};
	if (CreateProcessW(nullptr, buffer.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &startup, &process)) {
		WaitForSingleObject(process.hProcess, 30000);
		DWORD code = 1;
		GetExitCodeProcess(process.hProcess, &code);
		CloseHandle(process.hThread);
		CloseHandle(process.hProcess);
		if (code == 0 && setup::Is_Directory(link)) {
			return(true);
		}
	}

	// SYMBOLIC_LINK_FLAG_DIRECTORY, with SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE where Windows knows it.
	bool made = CreateSymbolicLinkW(link.c_str(), target.c_str(), 0x1 | 0x2) != 0 || CreateSymbolicLinkW(link.c_str(), target.c_str(), 0x1) != 0;
	return(made && setup::Is_Directory(link));
}


// A folder of the install that was swapped for a junction must not carry an update or an uninstall
// to the folder it points at.
void Test_Junction(void)
{
	std::wstring const folder = Installs + L"\\junction";
	std::wstring const target = Root + L"\\junction-target";
	std::wstring error;
	auto const files = Package("engine v1", "2026-10-14i", false, false);
	Check(Install(folder, files, false, error), "an install to hold a junction succeeds");

	Make_File(Path_Of(target, L"theme.txt"), "precious");
	Check(setup::Remove_Tree(folder + L"\\ui", error), "the install's ui folder is removed to make room for a link");
	if (!Make_Junction(folder + L"\\ui", target)) {
		std::printf("%-72s skipped\n", "a junction could not be made here, so the link checks are skipped");
		return;
	}

	Check(setup::Crosses_Link(folder, L"ui\\theme.txt"), "a file below a junction is reported as crossing a link");
	Check(!setup::Crosses_Link(folder, L"ui") && !setup::Crosses_Link(folder, L"OpenYRGame.exe") && !setup::Crosses_Link(folder, L"other\\file.txt"), "a link itself, a plain file and a missing folder are not crossings");

	Check(!Install(folder, files, false, error) && !error.empty(), "an update refuses to write through a junction");
	Check(Read_Text(Path_Of(target, L"theme.txt")) == "precious", "and the folder the junction points at is unchanged");

	setup::UninstallType request;
	request.Folder = folder;
	request.DeleteData = true;
	request.Where = Where();
	std::vector<std::wstring> left;
	Check(!setup::Uninstall_Package(request, nullptr, error, left), "an uninstall reports the file it left behind a junction");
	Check(Read_Text(Path_Of(target, L"theme.txt")) == "precious", "and deletes nothing in the folder the junction points at");
	Check(setup::Is_Directory(folder + L"\\ui"), "and the junction itself is kept");
	Check(!Exists(Path_Of(folder, L"OpenYRGame.exe")), "while the program files beside it are removed");

	// DeleteData removes a junction at user\ as a link, without emptying what it points at.
	Make_File(Path_Of(Root + L"\\user-target", L"saves.sav"), "a save");
	Make_File(Path_Of(folder, L"openyr-install.ini"), "[OpenYR]\r\nBuild=x\r\n[Files]\r\n");
	setup::Remove_Tree(folder + L"\\user", error);
	if (Make_Junction(folder + L"\\user", Root + L"\\user-target")) {
		left.clear();
		error.clear();
		setup::Uninstall_Package(request, nullptr, error, left);
		Check(Read_Text(Path_Of(Root + L"\\user-target", L"saves.sav")) == "a save", "deleting the data removes a junction named user without emptying its target");
	}
}


void Test_Config_File(void)
{
	std::wstring error;
	std::wstring const folder = Installs + L"\\Config";
	std::wstring const config = Path_Of(folder, L"OPENTS.INI");

	// The player's keys survive an install over the file, and only the setup's own [Paths] keys change.
	Make_File(config, "; my note\r\n[Paths]\r\nDataDirectory=C:\\old\r\nMods=Mods\\extra\r\n\r\n[Update]\r\nCheck=no\r\nFeedURL=https://example.test/feed\r\n");
	Check(Install(folder, Package("engine", "beta22", false, false), false, error), "an install over an existing OPENTS.INI succeeds");
	std::string text = Read_Text(config);
	Check(text.find("DataDirectory=" + Narrow(Yuri) + "\r\n") != std::string::npos && text.find("C:\\old") == std::string::npos, "the setup replaces DataDirectory and nothing else under [Paths]");
	Check(text.find("Mods=Mods\\extra\r\n") != std::string::npos, "a key the player set under [Paths] is kept");
	Check(text.find("[Update]\r\nCheck=no\r\nFeedURL=https://example.test/feed\r\n") != std::string::npos, "a section the setup does not own is kept as it was");
	Check(text.find("; my note\r\n") != std::string::npos, "a comment the player wrote is kept");
	Check(text.find("[Paths]") == text.rfind("[Paths]") && text.find("UserDirectory=user\r\n") == text.rfind("UserDirectory=user\r\n"), "the file has one [Paths] section and one of each key");

	// A second install does not add lines; it keeps the file the first one left.
	Check(Install(folder, Package("engine", "beta23", false, false), false, error), "an update over the merged file succeeds");
	Check(Read_Text(config) == text, "an update that changes nothing in the file leaves its text as it was");
	Check(Install(folder, Package("engine", "beta23.1", false, false), false, error), "a hotfix build installs over the beta");
	Check(Read_Text(Path_Of(folder, L"openyr-install.ini")).find("Build=beta23.1\r\n") != std::string::npos, "the install record names the hotfix build");

	// Uninstall keeps the player's keys, and removes the setup's own lines from the file.
	setup::UninstallType request;
	request.Folder = folder;
	request.DeleteData = false;
	request.Where = Where();
	std::vector<std::wstring> left;
	Check(setup::Uninstall_Package(request, nullptr, error, left), "uninstall keeping the data succeeds over the merged file");
	std::string kept = Read_Text(config);
	Check(Exists(config) && kept.find("DataDirectory") == std::string::npos && kept.find("[Update]\r\nCheck=no") != std::string::npos, "uninstall keeps the player's keys and drops the setup's paths");

	// A reinstall merges into the kept keys again, and deleting the data removes the file with them.
	Check(Install(folder, Package("engine", "beta23", false, false), false, error), "a reinstall over the kept keys succeeds");
	Check(Read_Text(config).find("Check=no") != std::string::npos, "the reinstall keeps the player's keys");
	left.clear();
	request.DeleteData = true;
	Check(setup::Uninstall_Package(request, nullptr, error, left), "uninstall deleting the data succeeds");
	Check(!Exists(config), "deleting the data removes OPENTS.INI with the player's keys");
	setup::Remove_Tree(folder, error);
}


// An install with the launcher left out, or with KeepDesktop set, as the launcher's update sends it.
bool Install_Keeping_Desktop(std::wstring const & folder, std::vector<PayloadFileType> const & files, bool keep_desktop, std::wstring & error)
{
	setup::InstallType request = Request(folder, true);
	request.KeepDesktop = keep_desktop;
	request.UninstallerSource = Path_Of(Root, L"stub.exe");
	request.UninstallerBytes = 4096;
	return(setup::Install_Package(request, files, nullptr, error));
}


void Test_Shortcuts(void)
{
	std::wstring error;
	std::wstring const folder = Installs + L"\\Shortcuts";
	std::wstring const desktop_link = Path_Of(Desktop, L"OpenYR.lnk");
	std::wstring const launcher = Path_Of(folder, L"OpenYR.exe");
	std::wstring const game = Path_Of(folder, L"OpenYRGame.exe");
	std::wstring target;

	std::vector<PayloadFileType> no_launcher;
	for (PayloadFileType const & file : Package("engine", "beta22", false, false)) {
		if (file.Name != L"OpenYR.exe") {
			no_launcher.push_back(file);
		}
	}

	setup::Delete_File_Forced(desktop_link);
	Check(Install_Keeping_Desktop(folder, no_launcher, false, error), "a package without the launcher installs");
	Check(setup::Shortcut_Target(desktop_link, target) && setup::Same_Path(target, game), "without a launcher the shortcut starts OpenYRGame.exe");
	Check(!Exists(Path_Of(Programs, L"OpenYR\\OpenYR game files.lnk")), "without a launcher there is no content entry");

	Check(Install_Keeping_Desktop(folder, Package("engine", "beta23", false, false), true, error), "an update that keeps the desktop shortcut succeeds");
	Check(setup::Shortcut_Target(desktop_link, target) && setup::Same_Path(target, launcher), "the kept shortcut is refreshed to start the launcher");

	setup::Delete_File_Forced(desktop_link);
	Check(Install_Keeping_Desktop(folder, Package("engine", "beta23", false, false), true, error), "an update with no desktop shortcut succeeds");
	Check(!Exists(desktop_link), "an update that keeps the desktop shortcut adds none when there was none");

	Check(setup::Create_Shortcut(desktop_link, Path_Of(Root, L"stub.exe"), Root, Path_Of(Root, L"stub.exe"), 0, L"player", error), "a shortcut the player made is in place");
	Check(Install_Keeping_Desktop(folder, Package("engine", "beta23", false, false), true, error), "an update over a player's shortcut succeeds");
	Check(setup::Shortcut_Target(desktop_link, target) && setup::Same_Path(target, Path_Of(Root, L"stub.exe")), "and leaves a shortcut that does not start this install alone");

	setup::Delete_File_Forced(desktop_link);
	setup::Remove_Tree(folder, error);

	setup::Delete_File_Forced(Path_Of(Programs, L"OpenYR\\OpenYR.lnk"));
	setup::InstallType quiet = Request(folder, true);
	quiet.Shortcuts = false;
	quiet.UninstallerSource = Path_Of(Root, L"stub.exe");
	quiet.UninstallerBytes = 4096;
	Check(setup::Install_Package(quiet, Package("engine", "beta23", false, false), nullptr, error), "an install with no shortcuts succeeds");
	Check(!Exists(Path_Of(Programs, L"OpenYR\\OpenYR.lnk")) && !Exists(desktop_link), "and it writes no Start Menu or desktop entry");
	setup::Remove_Tree(folder, error);

	// An uninstall with no shortcuts leaves the shortcuts and the Apps & Features key as they are.
	Check(Install_Keeping_Desktop(folder, Package("engine", "beta23", false, false), false, error), "an install with shortcuts succeeds before the quiet uninstall");
	setup::UninstallType quiet_uninstall;
	quiet_uninstall.Folder = folder;
	quiet_uninstall.Where = Where();
	quiet_uninstall.Shortcuts = false;
	std::vector<std::wstring> left;
	Check(setup::Uninstall_Package(quiet_uninstall, nullptr, error, left), "an uninstall with no shortcuts succeeds");
	std::wstring version;
	Check(Exists(desktop_link) && setup::Registry_String(HKEY_CURRENT_USER, 0, TestKey.c_str(), L"DisplayName", version), "and it leaves the desktop shortcut and the Apps & Features entry in place");

	// An install made before the rename holds Game.exe, lists it in the record and has a desktop shortcut that starts it.
	Check(Install_Keeping_Desktop(folder, Package("engine", "beta23", false, false), false, error), "an install to turn into an older one succeeds");
	std::wstring const legacy = Path_Of(folder, L"Game.exe");
	Make_File(legacy, "old engine");
	setup::InstalledType older = setup::Read_Installed(folder);
	older.Files.push_back(L"Game.exe");
	setup::BuildType old_build;
	old_build.Build = L"beta22";
	Check(setup::Write_Install_Record(folder, old_build, older.Yuri, older.Files, error), "the older install's record lists Game.exe");
	setup::Delete_File_Forced(desktop_link);
	Check(setup::Create_Shortcut(desktop_link, legacy, folder, legacy, 0, L"OpenYR", error), "a shortcut to the older Game.exe is in place");
	Check(Install_Keeping_Desktop(folder, Package("engine", "beta24", false, false), true, error), "an update over the older install succeeds");
	Check(Exists(game) && !Exists(legacy), "it installs OpenYRGame.exe and removes the older Game.exe");
	Check(setup::Shortcut_Target(desktop_link, target) && setup::Same_Path(target, launcher), "the older shortcut is refreshed to start the launcher");

	// A Game.exe the record does not name is not ours to remove.
	Make_File(legacy, "someone else's file");
	Check(Install_Keeping_Desktop(folder, Package("engine", "beta25", false, false), true, error) && Exists(legacy), "an update leaves a Game.exe that the record does not list");
	setup::Delete_File_Forced(legacy);
	setup::Delete_File_Forced(desktop_link);
	setup::Remove_Tree(folder, error);
}


void Test_Refusals(void)
{
	std::wstring error;
	std::vector<PayloadFileType> files = Package("engine", "2026-10-14i", false, false);

	Check(!Install(Yuri + L"\\inside", files, false, error), "an install inside the Yuri's Revenge folder is refused");
	Check(!Exists(Path_Of(Yuri + L"\\inside", L"OpenYRGame.exe")), "and nothing is written there");

	std::vector<PayloadFileType> no_engine;
	for (PayloadFileType const & file : files) {
		if (file.Name != L"OpenYRGame.exe") {
			no_engine.push_back(file);
		}
	}
	Check(!Install(Installs + L"\\no-engine", no_engine, false, error), "a package without OpenYRGame.exe is refused");
	Check(!setup::Is_Directory(Installs + L"\\no-engine"), "and the folder is not created for it");

	std::wstring folder_error;
	setup::UninstallType none;
	none.Folder = Installs + L"\\never-installed";
	none.Where = Where();
	std::vector<std::wstring> left;
	Check(!setup::Uninstall_Package(none, nullptr, folder_error, left) && !folder_error.empty(), "uninstalling a folder with no install says so");
}


}

// An install is moved to a new folder with its settings, saves and mods; the old folder stays whole.
void Test_Move_Install(void)
{
	std::wstring const old_folder = Installs + L"\\move-old";
	std::wstring const new_folder = Installs + L"\\move-new";
	std::wstring error;
	setup::InstallType quiet = Request(old_folder, false);
	quiet.Shortcuts = false;
	Check(setup::Install_Package(quiet, Package("engine", "beta23", false, false), nullptr, error), "an install to move is made");
	Make_File(old_folder + L"\\user\\saves.sav", "a save");
	Make_File(old_folder + L"\\Mods\\MentalOmega\\mod.ini", "[Mod]");
	std::string config = Read_Text(old_folder + L"\\OPENTS.INI");
	config += "\r\n[Extra]\r\nWhere=" + Narrow(old_folder) + "\\Mods\r\n";
	Make_File(old_folder + L"\\OPENTS.INI", config);

	setup::MoveType request;
	request.From = old_folder;
	request.To = new_folder;
	request.Shortcuts = false;
	request.Where = Where();
	std::vector<std::wstring> lines;
	Check(setup::Move_Install(request, [&lines](int, std::wstring const & line) { lines.push_back(line); }, error), "the install moves");
	Check(Read_Text(new_folder + L"\\user\\saves.sav") == "a save" && Exists(new_folder + L"\\Mods\\MentalOmega\\mod.ini") && Exists(new_folder + L"\\OpenYRGame.exe"), "settings, saves, mods and the game are in the new folder");
	Check(setup::Read_Installed(new_folder).Present && setup::Read_Installed(new_folder).Build == setup::Read_Installed(old_folder).Build, "with its install record");
	std::string const moved_config = Read_Text(new_folder + L"\\OPENTS.INI");
	Check(moved_config.find(Narrow(new_folder) + "\\Mods") != std::string::npos && moved_config.find("move-old") == std::string::npos, "and a path in OPENTS.INI that named the old folder names the new one");
	Check(Exists(old_folder + L"\\OpenYRGame.exe") && Read_Text(old_folder + L"\\user\\saves.sav") == "a save", "the old folder is left whole for the caller to remove");

	// A folder that has files in it is refused, and nothing is changed.
	Make_File(Installs + L"\\move-busy\\x.txt", "x");
	request.To = Installs + L"\\move-busy";
	Check(!setup::Move_Install(request, nullptr, error) && error.find(L"already has files") != std::wstring::npos && Exists(Installs + L"\\move-busy\\x.txt"), "a target with files in it is refused");

	setup::Remove_Tree(old_folder, error);
	setup::Remove_Tree(new_folder, error);
	setup::Remove_Tree(Installs + L"\\move-busy", error);
}


// The shared file layer: long paths, retries while a file is held, the folder move, rollback, pre-flight and the log.
void Test_File_Layer(void)
{
	std::wstring const base = Root + L"\\layer";
	setup::Make_Folders(base);

	Check(setup::Long_Path(L"C:\\a\\b") == L"\\\\?\\C:\\a\\b" && setup::Long_Path(L"\\\\?\\C:\\a") == L"\\\\?\\C:\\a" && setup::Long_Path(L"\\\\host\\share\\x") == L"\\\\?\\UNC\\host\\share\\x", "long paths get the extended prefix once");

	// A path over MAX_PATH is written, moved and removed.
	std::wstring deep = base + L"\\deep";
	for (int level = 0; level < 12; level++) {
		deep += L"\\twenty-characters-ok";
	}
	setup::Make_Folders(setup::Long_Path(deep));
	std::wstring error;
	Check(deep.size() > MAX_PATH && setup::Write_File_Replacing(deep + L"\\f.txt", "deep", 4, error), "a file below a path over 260 characters is written");
	setup::FileFailureType failure;
	Check(setup::Move_File(deep + L"\\f.txt", deep + L"\\g.txt", false, 100, failure) && setup::Is_File(setup::Long_Path(deep + L"\\g.txt")), "and moved");
	Check(setup::Remove_Folder(base + L"\\deep", 1000, failure) && !setup::Is_Directory(base + L"\\deep"), "and the long tree is removed");

	// A filter keeps the listed files, case ignored, and removes the rest with the folders it empties.
	std::vector<std::wstring> const keep = {L"*.mix", L"INI\\Maps.ini", L"a?.map"};
	Check(setup::Path_Matches(keep, L"Sub/X.MIX") && setup::Path_Matches(keep, L"ini/maps.INI") && setup::Path_Matches(keep, L"A1.map") && !setup::Path_Matches(keep, L"a12.map") && !setup::Path_Matches(keep, L"INI\\other.ini"), "paths match the patterns with either slash and any case");
	Check(setup::Path_Matches_Below({L"INI\\Maps.ini"}, L"Mod\\INI\\Maps.ini") && !setup::Path_Matches_Below({L"INI\\Maps.ini"}, L"Mod\\Maps.ini"), "a path also matches below a folder");
	for (wchar_t const * name : {L"\\a.mix", L"\\INI\\maps.ini", L"\\INI\\other.ini", L"\\Pack\\p.map", L"\\keep.txt"}) {
		Make_File(base + L"\\filter" + name, "x");
	}
	setup::FilterResultType filtered;
	Check(setup::Keep_Matching_Files(base + L"\\filter", keep, {L"keep.txt"}, filtered, failure) && filtered.Kept == 3 && filtered.Skipped.size() == 2 && setup::Is_File(base + L"\\filter\\a.mix") && setup::Is_File(base + L"\\filter\\keep.txt") && !setup::Is_File(base + L"\\filter\\INI\\other.ini") && !setup::Is_Directory(base + L"\\filter\\Pack"), "a folder keeps the listed files and loses the others");

	// The default folder is portable: not under AppData and not in Program Files (an install an earlier setup made is the one exception).
	std::wstring const default_folder = setup::Default_Install_Folder();
	Check(default_folder == setup::Legacy_Install_Folder() || default_folder.substr(1) == L":\\Games\\OpenYR", "the default install folder is <drive>:\\Games\\OpenYR");
	std::wstring const program_files = setup::Known_Folder(FOLDERID_ProgramFiles);
	Check(program_files.empty() || !setup::Check_Install_Folder(program_files + L"\\OpenYR", Yuri).empty(), "Program Files is refused as an install folder");

	// A file another program holds is retried until it is released, then moved.
	Make_File(base + L"\\held.txt", "held");
	HANDLE held = CreateFileW((base + L"\\held.txt").c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
	Check(!setup::Move_File(base + L"\\held.txt", base + L"\\moved.txt", false, 200, failure) && setup::Is_Busy_Error(failure.Error) && failure.File == base + L"\\held.txt", "a held file fails after the retry time, naming the file and the error");
	std::wstring const text = setup::Failure_Text(failure);
	Check(text.find(L"held.txt") != std::wstring::npos && text.find(L"Windows error " + std::to_wstring(failure.Error)) != std::wstring::npos, "the failure text has the file and the Windows error");
	std::thread release([&held] { Sleep(400); CloseHandle(held); });
	Check(setup::Move_File(base + L"\\held.txt", base + L"\\moved.txt", false, 5000, failure) && Exists(base + L"\\moved.txt"), "a file released while the move retries is moved");
	release.join();

	// Replacing keeps going over a read-only target.
	Make_File(base + L"\\ro.txt", "old");
	SetFileAttributesW((base + L"\\ro.txt").c_str(), FILE_ATTRIBUTE_READONLY);
	std::wstring write_ro;
	Check((setup::Write_File_Replacing(base + L"\\ro.txt", "new", 3, write_ro) && Read_Text(base + L"\\ro.txt") == "new"), "a read-only file is replaced");

	// A folder move: rename, then the copy fallback for a folder a scanner holds.
	Make_File(base + L"\\src\\a\\1.txt", "one");
	Make_File(base + L"\\src\\2.txt", "two");
	Check(setup::Move_Folder(base + L"\\src", base + L"\\dst", 100, true, failure) && !setup::Is_Directory(base + L"\\src") && Read_Text(base + L"\\dst\\a\\1.txt") == "one", "a folder is moved");
	HANDLE lock = CreateFileW((base + L"\\dst\\2.txt").c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
	Check(!setup::Move_Folder(base + L"\\dst", base + L"\\dst2", 150, false, failure) && failure.File == L"2.txt", "a locked file stops the rename and is named");
	Check(setup::Move_Folder(base + L"\\dst", base + L"\\dst2", 150, true, failure) && Read_Text(base + L"\\dst2\\2.txt") == "two" && Read_Text(base + L"\\dst2\\a\\1.txt") == "one", "the copy fallback moves a folder whose file is held");
	CloseHandle(lock);
	Check(setup::Copy_Folder(base + L"\\dst2", base + L"\\copy", failure) && Read_Text(base + L"\\copy\\2.txt") == "two", "a folder tree is copied and checked");

	// The journal puts replaced files back and removes created ones.
	Make_File(base + L"\\j\\keep.txt", "before");
	setup::JournalType journal;
	Check(journal.Back_Up_File(base + L"\\j\\keep.txt", failure), "a file is backed up");
	std::wstring write_error;
	setup::Write_File_Replacing(base + L"\\j\\keep.txt", "after", 5, write_error);
	Check(journal.Back_Up_File(base + L"\\j\\new.txt", failure), "a new file is journaled");
	setup::Write_File_Replacing(base + L"\\j\\new.txt", "n", 1, write_error);
	journal.Rollback();
	Check(Read_Text(base + L"\\j\\keep.txt") == "before" && !Exists(base + L"\\j\\new.txt") && !Exists(base + L"\\j\\keep.txt.openyr-old"), "a rollback restores the old file and removes the new one");
	setup::JournalType committed;
	committed.Back_Up_File(base + L"\\j\\keep.txt", failure);
	setup::Write_File_Replacing(base + L"\\j\\keep.txt", "kept", 4, write_error);
	committed.Commit();
	Check(Read_Text(base + L"\\j\\keep.txt") == "kept" && !Exists(base + L"\\j\\keep.txt.openyr-old"), "a commit keeps the new file and drops the backup");

	// A journal that was written to a file survives a killed run: the next run undoes it.
	Make_File(base + L"\\k\\keep.txt", "before");
	std::wstring const journal_file = base + L"\\k\\journal.txt";
	{
		setup::JournalType killed;
		killed.Persist(journal_file);
		Check(killed.Back_Up_File(base + L"\\k\\keep.txt", failure), "a persisted journal backs a file up");
		setup::Write_File_Replacing(base + L"\\k\\keep.txt", "after", 5, write_error);
		killed.Back_Up_File(base + L"\\k\\fresh.txt", failure);
		setup::Write_File_Replacing(base + L"\\k\\fresh.txt", "f", 1, write_error);
		// The process dies here: no Rollback and no Commit.
	}
	Check(Exists(journal_file) && Read_Text(base + L"\\k\\keep.txt") == "after", "a killed run leaves its journal and its half-done files");
	Check(setup::JournalType::Recover(journal_file) && Read_Text(base + L"\\k\\keep.txt") == "before" && !Exists(base + L"\\k\\fresh.txt") && !Exists(journal_file), "the next run puts the old file back, removes the new one and drops the journal");
	Check(!setup::JournalType::Recover(journal_file), "with no journal there is nothing to undo");

	// A run that is killed while Commit removes the backups has installed everything, so the next run keeps the new files.
	{
		setup::JournalType killed;
		killed.Persist(journal_file);
		killed.Back_Up_File(base + L"\\k\\keep.txt", failure);
		setup::Write_File_Replacing(base + L"\\k\\keep.txt", "after", 5, write_error);
		killed.Back_Up_File(base + L"\\k\\fresh.txt", failure);
		setup::Write_File_Replacing(base + L"\\k\\fresh.txt", "f", 1, write_error);
		// The backup and the journal are held, so Commit leaves both, as a kill between its start and its end does.
		HANDLE const held_backup = CreateFileW((base + L"\\k\\keep.txt.openyr-old").c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
		HANDLE const held_journal = CreateFileW(journal_file.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
		killed.Commit();
		CloseHandle(held_backup);
		CloseHandle(held_journal);
	}
	Check(Exists(journal_file) && Exists(base + L"\\k\\keep.txt.openyr-old"), "a killed commit leaves its journal and a backup");
	Check(!setup::JournalType::Recover(journal_file) && Read_Text(base + L"\\k\\keep.txt") == "after" && Exists(base + L"\\k\\fresh.txt") && !Exists(base + L"\\k\\keep.txt.openyr-old") && !Exists(journal_file), "the next run keeps the new files and drops the backup and the journal");

	// The log is held while its folder does not exist, then written there.
	std::wstring const logged = base + L"\\logged";
	Check(setup::Log_Open(logged, L"test").empty(), "a log for a missing folder is held");
	setup::Log_Line(L"first line");
	setup::Make_Folders(logged);
	setup::Log_Attach(logged);
	setup::Log_Line(L"second line");
	std::string const log = Read_Text(setup::Log_Path());
	Check(setup::Log_Path().find(logged + L"\\Logs\\install-") == 0 && log.find("first line") != std::string::npos && log.find("second line") != std::string::npos, "held lines are written to <folder>\\Logs\\install-<date>.log");

	// Pre-flight: all problems at once, in words.
	setup::PreflightType check;
	check.Folder = base + L"\\ro.txt\\inside";
	check.NeededBytes = ~static_cast<std::uint64_t>(0) / 2;
	check.LongestName = 400;
	check.Sources.push_back(base + L"\\missing-source.zip");
	std::vector<std::wstring> const problems = setup::Preflight_Check(check);
	Check(problems.size() == 4, "a folder in a file, no room, a long path and a missing source are four problems");
	std::wstring const words = setup::Preflight_Text(problems);
	Check(words.find(L"Nothing was changed") != std::wstring::npos && words.find(L"missing-source.zip") != std::wstring::npos, "and they are told together");
	setup::PreflightType good;
	good.Folder = base + L"\\fresh";
	good.NeededBytes = 1000;
	Check(setup::Preflight_Check(good).empty() && !setup::Is_Directory(base + L"\\fresh"), "a usable folder passes and is not left behind");
	good.Folder = base;
	Check(setup::Preflight_Check(good).empty(), "an existing folder passes");

	// A setup run that fails its pre-flight changes nothing and names the log.
	setup::InstallType request;
	request.Yuri = Yuri;
	request.Folder = base + L"\\ro.txt\\inside";
	request.Shortcuts = false;
	std::vector<PayloadFileType> files = {{L"OpenYRGame.exe", "exe"}};
	std::wstring install_error;
	Check(!setup::Install_Package(request, files, nullptr, install_error) && install_error.find(L"cannot") != std::wstring::npos, "an install into a place that cannot be made stops at the pre-flight");

	std::wstring tree_error;
	setup::Remove_Tree(base, tree_error);
}


// The windowed setup and uninstall write the Start Menu, desktop and Apps & Features entries unless /NOSHORTCUTS cleared
// Shortcuts, so the switch has to reach the requests they hand to the install and uninstall code.
void Test_No_Shortcuts_Switch(void)
{
	wchar_t program[] = L"OpenYR-Setup.exe";
	wchar_t plain[] = L"/DIR=C:\\Games\\OpenYR";
	wchar_t off[] = L"/NOSHORTCUTS";
	wchar_t off_dash[] = L"-noshortcuts";
	wchar_t * with_switch[] = {program, plain, off};
	wchar_t * with_dash[] = {program, off_dash};
	wchar_t * without_switch[] = {program, plain};

	setup::AppOptionsType const kept = setup::Parse_Command_Line(2, without_switch);
	Check(kept.Shortcuts, "without /NOSHORTCUTS the setup writes its shortcuts");
	Check(setup::Install_Request(kept, L"C:\\Yuri", L"C:\\Games\\OpenYR", true).Shortcuts, "the install request keeps shortcuts on");

	// Git Bash turns /NOSHORTCUTS into a path; the parser keeps what it did not know, and the setup refuses to start with it.
	wchar_t mangled[] = L"C:/Program Files/Git/NOSHORTCUTS";
	wchar_t * with_mangled[] = {program, mangled};
	setup::AppOptionsType const unknown = setup::Parse_Command_Line(2, with_mangled);
	Check(unknown.Shortcuts && unknown.Unknown.size() == 1, "an argument the parser does not know is kept in Unknown");
	wchar_t shot[] = L"/SHOTDIR=C:\\Shots";
	wchar_t * with_shot[] = {program, shot};
	Check(!setup::Parse_Command_Line(2, with_shot).Shortcuts, "a picture run never writes shortcuts");

	for (setup::AppOptionsType const & options : {setup::Parse_Command_Line(3, with_switch), setup::Parse_Command_Line(2, with_dash)}) {
		Check(!options.Shortcuts, "/NOSHORTCUTS clears Shortcuts");
		Check(!setup::Install_Request(options, L"C:\\Yuri", L"C:\\Games\\OpenYR", true).Shortcuts, "/NOSHORTCUTS reaches the install request");
		Check(!setup::Uninstall_Request(options, L"C:\\Games\\OpenYR", false).Shortcuts, "/NOSHORTCUTS reaches the uninstall request");
	}
}

int main()
{
	char temp[MAX_PATH];
	if (GetTempPathA(sizeof(temp), temp) == 0) {
		std::printf("No temporary folder.\n");
		return 1;
	}

	char name[MAX_PATH];
	std::snprintf(name, sizeof(name), "%sopenyr-setup-tests-%lu", temp, GetCurrentProcessId());
	std::wstring wide(name, name + std::strlen(name));
	std::string const run = TestScratch::Run_Id();
	TestKeyRoot = L"Software\\OpenYRSetupTests-" + std::wstring(run.begin(), run.end());
	TestKey = TestKeyRoot + L"\\Uninstall\\OpenYR";
	Root = wide;
	Yuri = Root + L"\\Yuri";
	Desktop = Root + L"\\desktop";
	Programs = Root + L"\\programs";
	Installs = Root + L"\\installs";
	Steam = Root + L"\\steam";

	setup::Make_Folders(Root);
	setup::Make_Folders(Yuri);
	setup::Make_Folders(Desktop);
	setup::Make_Folders(Programs);
	setup::Make_Folders(Installs);
	setup::Make_Folders(Steam);
	Make_Fixtures();
	Remove_Test_Keys();

	Test_Normalize();
	Test_Cmd_Paths();
	Test_Zip();
	Test_Zip_Hostile_Names();
	Test_Embedded();
	Test_Find();
	Test_Check_Folder();
	Test_Install_And_Uninstall();
	Test_Damaged_Record();
	Test_Junction();
	Test_Shortcuts();
	Test_Config_File();
	Test_Refusals();
	Test_File_Layer();
	Test_Move_Install();
	Test_No_Shortcuts_Switch();

	Remove_Test_Keys();
	std::wstring error;
	setup::Remove_Tree(Root, error);

	if (Failures != 0) {
		std::printf("%d check(s) failed.\n", Failures);
		return 1;
	}
	std::printf("All setup checks passed.\n");
	return 0;
}
