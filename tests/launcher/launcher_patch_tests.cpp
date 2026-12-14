/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Drives the launcher's file-level update: the file list, the plan against what is on disk, the patch
// zip, and the swap with its rollback. Everything runs in temporary folders; no network, window or
// game process is used.

#include <windows.h>

#include <miniz/miniz.h>

#include "launcher_core.h"
#include "launcher_patch.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace {

namespace fs = std::filesystem;

int Failures = 0;

void Check(bool condition, char const * what)
{
	std::printf("%-72s %s\n", what, condition ? "ok" : "FAILED");

	if (!condition) {
		Failures++;
	}
}


using FilesType = std::map<std::wstring, std::string>;


std::string Json_For(std::wstring const & build, FilesType const & files)
{
	std::string json = "{\"format\":1,\"build\":\"" + launcher::Wide_To_Utf8(build) + "\",\"commit\":\"abc1234\",\"files\":[";
	bool first = true;
	for (auto const & [name, data] : files) {
		std::string path = launcher::Wide_To_Utf8(name);
		for (char & c : path) {
			if (c == '\\') {
				c = '/';
			}
		}
		json += std::string(first ? "" : ",") + "{\"path\":\"" + path + "\",\"size\":" + std::to_string(data.size()) + ",\"sha256\":\"" + launcher::Sha256_Hex(data) + "\"}";
		first = false;
	}
	return json + "]}";
}


launcher::FileListType List_For(std::wstring const & build, FilesType const & files)
{
	launcher::FileListType list;
	std::wstring error;
	bool const ok = launcher::Parse_File_List(Json_For(build, files), list, error);
	if (!ok) {
		std::printf("test setup: %ls\n", error.c_str());
	}
	return list;
}


void Write(fs::path const & path, std::string const & data)
{
	fs::create_directories(path.parent_path());
	std::ofstream(path, std::ios::binary) << data;
}


std::string Read(fs::path const & path)
{
	std::ifstream file(path, std::ios::binary);
	return std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}


// An install folder holding the given files, a record naming them (and the uninstaller) and a player's save.
fs::path Make_Install(char const * name, std::wstring const & build, FilesType const & files)
{
	fs::path const folder = fs::temp_directory_path() / (std::string("openyr-patch-test-") + name + "-" + std::to_string(GetCurrentProcessId()));
	fs::remove_all(folder);
	fs::create_directories(folder);

	std::vector<std::wstring> names;
	for (auto const & [file, data] : files) {
		Write(folder / file, data);
		names.push_back(file);
	}
	Write(folder / L"Uninstall OpenYR.exe", "uninstaller");
	names.push_back(L"Uninstall OpenYR.exe");
	Write(folder / L"user" / L"Saved Games" / L"a.sav", "save");
	Write(folder / L"OPENTS.INI", "[Paths]\r\nDataDirectory=C:\\Yuri\r\n");

	setup::BuildType record;
	record.Build = build;
	record.Commit = L"old";
	std::wstring error;
	setup::Write_Install_Record(folder.wstring(), record, L"C:\\Yuri", names, error);
	return folder;
}


// Every file under the folder with its bytes, for before and after comparisons.
FilesType Snapshot(fs::path const & folder)
{
	FilesType all;
	for (auto const & entry : fs::recursive_directory_iterator(folder)) {
		// The install log under Logs is written by every attempt and is not part of the install.
		if (entry.is_regular_file() && fs::relative(entry.path(), folder).begin()->wstring() != L"Logs") {
			all[fs::relative(entry.path(), folder).wstring()] = Read(entry.path());
		}
	}
	return all;
}


std::string Make_Zip(std::vector<std::pair<std::string, std::string>> const & entries, mz_uint level)
{
	mz_zip_archive zip{};
	mz_zip_writer_init_heap(&zip, 0, 0);
	for (auto const & [name, data] : entries) {
		mz_zip_writer_add_mem(&zip, name.c_str(), data.data(), data.size(), level);
	}

	void * buffer = nullptr;
	std::size_t size = 0;
	mz_zip_writer_finalize_heap_archive(&zip, &buffer, &size);
	std::string const archive(static_cast<char const *>(buffer), size);
	mz_zip_writer_end(&zip);
	mz_free(buffer);
	return archive;
}


std::vector<setup::PayloadFileType> Payload_Of(FilesType const & files)
{
	std::vector<setup::PayloadFileType> payload;
	for (auto const & [name, data] : files) {
		payload.push_back({name, data});
	}
	return payload;
}


bool Record_Has(fs::path const & folder, std::string const & line)
{
	return Read(folder / L"openyr-install.ini").find(line) != std::string::npos;
}


void Test_File_List(void)
{
	launcher::FileListType list;
	std::wstring error;
	FilesType const files = {{L"OpenYRGame.exe", "engine"}, {L"ui\\a.rml", "page"}};
	Check(launcher::Parse_File_List(Json_For(L"beta35", files), list, error), "a file list reads");
	Check(list.Build == L"beta35" && list.Commit == L"abc1234" && list.Files.size() == 2, "its build, commit and files are read");
	Check(list.Files.size() == 2 && list.Files[1].Path == L"ui\\a.rml" && list.Files[1].Size == 4, "a path with / becomes a backslash path, with its size");
	Check(launcher::Sha256_Hex("abc") == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad", "SHA-256 of abc is the known digest");

	std::string const game = "{\"path\":\"OpenYRGame.exe\",\"size\":1,\"sha256\":\"" + launcher::Sha256_Hex("x") + "\"}";
	auto const with = [&game](std::string const & extra) { return "{\"format\":1,\"build\":\"beta35\",\"files\":[" + game + extra + "]}"; };
	std::string const sha = launcher::Sha256_Hex("x");
	auto const entry = [&sha](std::string const & path) { return ",{\"path\":\"" + path + "\",\"size\":1,\"sha256\":\"" + sha + "\"}"; };

	Check(launcher::Parse_File_List(with(""), list, error), "a list with just OpenYRGame.exe reads");
	Check(!launcher::Parse_File_List(with(entry("user/RA2MD.INI")), list, error), "a path under user\\ is refused");
	Check(!launcher::Parse_File_List(with(entry("OPENTS.INI")), list, error), "OPENTS.INI is refused");
	Check(!launcher::Parse_File_List(with(entry("openyr-install.ini")), list, error), "the install record is refused");
	Check(!launcher::Parse_File_List(with(entry("../evil.dll")), list, error), "a path with .. is refused");
	Check(!launcher::Parse_File_List(with(entry("C:/evil.dll")), list, error), "a path with a drive is refused");
	Check(!launcher::Parse_File_List(with(entry("openyrgame.EXE")), list, error), "a name twice, in another case, is refused");
	Check(!launcher::Parse_File_List(with(",{\"path\":\"b.dll\",\"size\":1,\"sha256\":\"1234\"}"), list, error), "a digest that is not 64 hex digits is refused");
	Check(!launcher::Parse_File_List(with(",{\"path\":\"b.dll\",\"size\":-1,\"sha256\":\"" + sha + "\"}"), list, error), "a negative size is refused");
	Check(!launcher::Parse_File_List("{\"format\":2,\"build\":\"b\",\"files\":[]}", list, error), "another format number is refused");
	Check(!launcher::Parse_File_List("{\"format\":1,\"build\":\"beta35\",\"files\":[" + game.substr(0, 20) + "]}", list, error), "a cut-off file entry is refused");
	Check(!launcher::Parse_File_List("{\"format\":1,\"build\":\"beta35\",\"files\":[{\"path\":\"ui/a\",\"size\":1,\"sha256\":\"" + sha + "\"}]}", list, error), "a list without OpenYRGame.exe is refused");
	Check(!launcher::Parse_File_List("not json", list, error), "text that is not JSON is refused");
}


void Test_Plan(void)
{
	FilesType const old_files = {{L"OpenYRGame.exe", "engine1"}, {L"Language.dll", "lang"}, {L"ui\\a.rml", "page"}, {L"ui\\gone.rml", "gone"}};
	fs::path const folder = Make_Install("plan", L"beta34", old_files);
	setup::InstalledType const installed = setup::Read_Installed(folder.wstring());

	FilesType const new_files = {{L"OpenYRGame.exe", "engine2"}, {L"Language.dll", "lang"}, {L"ui\\a.rml", "page"}, {L"ui\\new.rml", "new"}};
	launcher::PatchPlanType plan = launcher::Plan_Patch(List_For(L"beta35", new_files), installed, folder.wstring());
	Check(plan.Changed.size() == 2 && plan.Changed[0].Path == L"OpenYRGame.exe" && plan.Changed[1].Path == L"ui\\new.rml", "the plan writes the changed and the new file, in list order");
	Check(plan.Removed.size() == 1 && plan.Removed[0] == L"ui\\gone.rml", "it removes the recorded file the list lacks, and keeps the uninstaller");

	// The record says beta34, but a file on disk is damaged: the plan finds it from the bytes.
	Write(folder / L"Language.dll", "damaged!");
	fs::remove(folder / L"ui" / L"a.rml");
	plan = launcher::Plan_Patch(List_For(L"beta35", new_files), installed, folder.wstring());
	Check(plan.Changed.size() == 4, "a damaged file and a missing file are in the plan whatever the record says");
	fs::remove_all(folder);
}


void Test_Zip(void)
{
	std::string const page(5000, 'p');
	std::string const archive = Make_Zip({{"OpenYRGame.exe", std::string(8000, 'g') + "end"}, {"ui/a.rml", page}}, 6);
	std::vector<setup::PayloadFileType> files;
	std::wstring error;
	Check(launcher::Load_Patch_Zip(archive, files, error) && files.size() == 2, "a deflated patch zip reads");
	Check(files.size() == 2 && files[0].Name == L"OpenYRGame.exe" && files[0].Data == std::string(8000, 'g') + "end" && files[1].Name == L"ui\\a.rml" && files[1].Data == page, "its files come back whole, with backslash names");
	Check(archive.size() < 2000, "the entries are deflated, not stored");

	std::string const stored = Make_Zip({{"OpenYRGame.exe", "plain"}}, 0);
	Check(launcher::Load_Patch_Zip(stored, files, error) && files.size() == 1 && files[0].Data == "plain", "a stored entry reads too");

	std::string damaged = archive;
	// The first entry's data starts after the 30-byte local header and its name.
	std::size_t const damaged_at = 30 + std::string("OpenYRGame.exe").size() + 2;
	damaged[damaged_at] = static_cast<char>(damaged[damaged_at] ^ 0x5A);
	Check(!launcher::Load_Patch_Zip(damaged, files, error), "a patch zip with a damaged entry is refused");
	Check(!setup::Load_Zip_Payload(archive, files, error), "the setup's own reader, with no inflater, still refuses deflated entries");
}


void Test_Apply(void)
{
	FilesType const old_files = {{L"OpenYRGame.exe", "engine1"}, {L"Language.dll", "lang"}, {L"ui\\a.rml", "page"}, {L"ui\\gone.rml", "gone"}};
	FilesType const new_files = {{L"OpenYRGame.exe", "engine2 is longer"}, {L"Language.dll", "lang"}, {L"ui\\a.rml", "page"}, {L"ui\\new\\n.rml", "new"}};
	launcher::FileListType const target = List_For(L"beta35", new_files);
	FilesType const patch = {{L"OpenYRGame.exe", "engine2 is longer"}, {L"ui\\new\\n.rml", "new"}};

	// The patch applies.
	fs::path folder = Make_Install("apply", L"beta34", old_files);
	setup::InstalledType installed = setup::Read_Installed(folder.wstring());
	launcher::PatchPlanType plan = launcher::Plan_Patch(target, installed, folder.wstring());
	std::wstring error;
	Check(launcher::Apply_Patch(folder.wstring(), target, plan, Payload_Of(patch), installed, error), "a patch with every changed file applies");
	Check(Read(folder / L"OpenYRGame.exe") == "engine2 is longer" && Read(folder / L"ui" / L"new" / L"n.rml") == "new", "the changed and the new file hold the new bytes");
	Check(!fs::exists(folder / L"ui" / L"gone.rml") && Read(folder / L"ui" / L"a.rml") == "page", "the removed file is gone and an unchanged file stays");
	Check(Record_Has(folder, "Build=beta35") && Record_Has(folder, "Commit=abc1234") && Record_Has(folder, "Yuri=C:\\Yuri") && Record_Has(folder, "ui\\new\\n.rml") && Record_Has(folder, "Uninstall OpenYR.exe") && !Record_Has(folder, "gone.rml"), "the record names beta35, its files and the uninstaller, and not the removed file");
	Check(setup::Read_Installed(folder.wstring()).Files.size() == 5, "the record reads back with five files");
	Check(Read(folder / L"user" / L"Saved Games" / L"a.sav") == "save" && Read(folder / L"OPENTS.INI").find("DataDirectory") != std::string::npos, "saves and OPENTS.INI are untouched");
	Check(!fs::exists(folder / launcher::PatchStageFolder), "the stage folder is gone");
	plan = launcher::Plan_Patch(target, setup::Read_Installed(folder.wstring()), folder.wstring());
	Check(plan.Changed.empty() && plan.Removed.empty(), "a new plan against the patched install is empty");
	fs::remove_all(folder);

	// A file that does not match the list stops the patch before anything is written.
	folder = Make_Install("badhash", L"beta34", old_files);
	installed = setup::Read_Installed(folder.wstring());
	plan = launcher::Plan_Patch(target, installed, folder.wstring());
	FilesType const before = Snapshot(folder);
	FilesType wrong = patch;
	wrong[L"OpenYRGame.exe"] = "engine2 is longeR";
	Check(!launcher::Apply_Patch(folder.wstring(), target, plan, Payload_Of(wrong), installed, error) && error.find(L"OpenYRGame.exe") != std::wstring::npos, "a file whose digest does not match the list stops the patch");
	Check(Snapshot(folder) == before, "and the install, its record included, is exactly as it was");

	FilesType missing = patch;
	missing.erase(L"ui\\new\\n.rml");
	Check(!launcher::Apply_Patch(folder.wstring(), target, plan, Payload_Of(missing), installed, error) && Snapshot(folder) == before, "a patch that lacks a changed file stops with the install unchanged");

	FilesType short_file = patch;
	short_file[L"OpenYRGame.exe"] = "engine2";
	Check(!launcher::Apply_Patch(folder.wstring(), target, plan, Payload_Of(short_file), installed, error) && Snapshot(folder) == before, "a file of the wrong size stops it as well");

	// A failed swap puts the files already replaced back. ui\zz.rml is held open, so it cannot be moved aside.
	FilesType const lock_old = {{L"OpenYRGame.exe", "engine1"}, {L"Language.dll", "lang"}, {L"ui\\zz.rml", "locked"}};
	FilesType const lock_new = {{L"OpenYRGame.exe", "engine2 is longer"}, {L"Language.dll", "lang2"}, {L"ui\\zz.rml", "locked, new"}};
	launcher::FileListType const lock_target = List_For(L"beta35", lock_new);
	fs::remove_all(folder);
	folder = Make_Install("rollback", L"beta34", lock_old);
	installed = setup::Read_Installed(folder.wstring());
	plan = launcher::Plan_Patch(lock_target, installed, folder.wstring());
	FilesType const lock_before = Snapshot(folder);
	HANDLE const held = CreateFileW((folder / L"ui" / L"zz.rml").c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
	bool const applied = launcher::Apply_Patch(folder.wstring(), lock_target, plan, Payload_Of(lock_new), installed, error);
	CloseHandle(held);
	Check(!applied && plan.Changed.size() == 3, "a file that cannot be replaced fails the patch");
	Check(Snapshot(folder) == lock_before, "every file already replaced is back, and the record is the old one");
	Check(!fs::exists(folder / launcher::PatchStageFolder), "and the stage folder is removed");

	// The same patch applies once nothing holds the file.
	Check(launcher::Apply_Patch(folder.wstring(), lock_target, plan, Payload_Of(lock_new), installed, error) && Read(folder / L"ui" / L"zz.rml") == "locked, new", "the patch applies on a second try, once the file is free");
	fs::remove_all(folder);

	// An install from before the rename holds Game.exe. The patch writes OpenYRGame.exe first and removes Game.exe.
	FilesType const legacy_old = {{L"Game.exe", "engine1"}, {L"Language.dll", "lang"}, {L"ui\\a.rml", "page"}};
	FilesType const legacy_new = {{L"OpenYRGame.exe", "engine2"}, {L"Language.dll", "lang"}, {L"ui\\a.rml", "page"}};
	launcher::FileListType const legacy_target = List_For(L"beta36", legacy_new);
	folder = Make_Install("legacy", L"beta35", legacy_old);
	installed = setup::Read_Installed(folder.wstring());
	plan = launcher::Plan_Patch(legacy_target, installed, folder.wstring());
	Check(plan.Changed.size() == 1 && plan.Removed.size() == 1 && plan.Removed[0] == L"Game.exe", "the plan from an older install writes OpenYRGame.exe and removes Game.exe");
	Check(launcher::Apply_Patch(folder.wstring(), legacy_target, plan, Payload_Of({{L"OpenYRGame.exe", "engine2"}}), installed, error), "the patch over an older install applies");
	Check(Read(folder / L"OpenYRGame.exe") == "engine2" && !fs::exists(folder / L"Game.exe") && !Record_Has(folder, "\nGame.exe"), "OpenYRGame.exe is in place, Game.exe is gone and the record does not name it");
	fs::remove_all(folder);

	// An older Game.exe that cannot be removed stays, and the update still counts.
	folder = Make_Install("legacylocked", L"beta35", legacy_old);
	installed = setup::Read_Installed(folder.wstring());
	plan = launcher::Plan_Patch(legacy_target, installed, folder.wstring());
	HANDLE const held_game = CreateFileW((folder / L"Game.exe").c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
	bool const kept = launcher::Apply_Patch(folder.wstring(), legacy_target, plan, Payload_Of({{L"OpenYRGame.exe", "engine2"}}), installed, error);
	CloseHandle(held_game);
	Check(kept && Read(folder / L"OpenYRGame.exe") == "engine2" && Read(folder / L"Game.exe") == "engine1", "a Game.exe that is in use is left, and OpenYRGame.exe is installed");
	fs::remove_all(folder);

	// A patch with nothing to write still moves the record to the new build.
	folder = Make_Install("recordonly", L"beta34", new_files);
	installed = setup::Read_Installed(folder.wstring());
	plan = launcher::Plan_Patch(target, installed, folder.wstring());
	Check(plan.Changed.empty() && launcher::Apply_Patch(folder.wstring(), target, plan, {}, installed, error) && Record_Has(folder, "Build=beta35"), "a list that already matches the disk only updates the record");
	fs::remove_all(folder);
}

}

// An update killed half way is undone by the next run; one that had finished is left standing.
void Test_Recover(void)
{
	fs::path folder = Make_Install("recover", L"beta34", {{L"OpenYRGame.exe", "engine1"}, {L"ui\\a.rml", "page"}});
	fs::path const stage = folder / launcher::PatchStageFolder;
	Write(folder / "OpenYRGame.exe", "engine2 half placed");
	Write(stage / "old" / "OpenYRGame.exe", "engine1");
	Write(stage / "old" / "ui" / "a.rml", "page");
	Write(folder / "ui" / "a.rml", "new page");
	Check(launcher::Recover_Patch(folder.wstring()) && Read(folder / "OpenYRGame.exe") == "engine1" && Read(folder / "ui" / "a.rml") == "page" && !fs::exists(stage), "a stopped update is undone: the old files are back and the stage folder is gone");
	Check(!launcher::Recover_Patch(folder.wstring()), "and a second run finds nothing to undo");

	Write(folder / "OpenYRGame.exe", "engine2");
	Write(stage / "old" / "OpenYRGame.exe", "engine1");
	Write(stage / "done.txt", "1");
	Check(!launcher::Recover_Patch(folder.wstring()) && Read(folder / "OpenYRGame.exe") == "engine2" && !fs::exists(stage), "a finished update is kept and only its stage folder is removed");
}


int main()
{
	Test_File_List();
	Test_Plan();
	Test_Zip();
	Test_Apply();
	Test_Recover();

	if (Failures != 0) {
		std::printf("%d check(s) failed.\n", Failures);
		return 1;
	}
	std::printf("All launcher patch checks passed.\n");
	return 0;
}
