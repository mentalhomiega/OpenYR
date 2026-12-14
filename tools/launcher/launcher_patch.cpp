/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "launcher_patch.h"

#include "launcher_core.h"
#include "setup_files.h"
#include "setup_log.h"
#include "setup_names.h"
#include "setup_system.h"

#include <bcrypt.h>
#include <miniz/miniz.h>

#include <algorithm>
#include <cwchar>
#include <filesystem>

namespace fs = std::filesystem;

namespace launcher {
namespace {

constexpr std::size_t MaxListedFiles = 5000;
constexpr std::uint64_t MaxFileBytes = 256ull << 20;
constexpr wchar_t const * const NewFolder = L"new";
constexpr wchar_t const * const OldFolder = L"old";
constexpr wchar_t const * const DoneMarker = L"done.txt";


std::wstring Join(std::wstring const & folder, std::wstring const & name)
{
	return folder + L"\\" + name;
}


bool Same_Name(std::wstring const & left, std::wstring const & right)
{
	return _wcsicmp(left.c_str(), right.c_str()) == 0;
}


std::wstring Parent_Of(std::wstring const & name)
{
	std::wstring::size_type const slash = name.find_last_of(L'\\');
	return slash == std::wstring::npos ? std::wstring() : name.substr(0, slash);
}


bool Is_Sha256_Text(std::string const & text)
{
	return text.size() == 64 && text.find_first_not_of("0123456789abcdef") == std::string::npos;
}


// Size and digest of a file, false when it is missing or cannot be read.
bool Hash_File(std::wstring const & path, std::uint64_t & size, std::string & digest)
{
	std::string bytes;
	if (!setup::Is_File(path) || !setup::Read_File_Bytes(path, bytes)) {
		return false;
	}
	size = bytes.size();
	digest = Sha256_Hex(bytes);
	return !digest.empty();
}


bool Matches(std::wstring const & path, FileEntryType const & entry)
{
	std::uint64_t size = 0;
	std::string digest;
	return Hash_File(path, size, digest) && size == entry.Size && digest == entry.Sha256;
}


// Moves a file by way of the shared file layer: retried while a scanner holds it, and logged when it fails.
bool Move_Into_Place(std::wstring const & from, std::wstring const & to, std::wstring * why = nullptr)
{
	setup::FileFailureType failure;
	if (setup::Move_File(from, to, false, setup::FileRetryMs, failure)) {
		return true;
	}
	if (why != nullptr) {
		*why = setup::Failure_Text(failure);
	}
	return false;
}


bool Make_Parent(std::wstring const & folder, std::wstring const & name)
{
	std::wstring const parent = Parent_Of(name);
	return parent.empty() || setup::Make_Folders(Join(folder, parent));
}


void Remove_Empty_Parents(std::wstring const & folder, std::wstring name)
{
	for (std::wstring parent = Parent_Of(name); !parent.empty(); parent = Parent_Of(parent)) {
		setup::Remove_Folder_If_Empty(Join(folder, parent));
	}
}


// One file the patch replaced, added or removed, with what a rollback has to undo.
struct StepType
{
	std::wstring Name;
	bool MovedOld = false;
	bool Placed = false;
};


// Puts every old file back and deletes every new file the steps placed.
void Roll_Back(std::wstring const & folder, std::wstring const & stage, std::vector<StepType> const & steps)
{
	for (auto step = steps.rbegin(); step != steps.rend(); ++step) {
		std::wstring const path = Join(folder, step->Name);
		if (step->Placed) {
			setup::Delete_File_Forced(path);
		}
		if (step->MovedOld) {
			Move_Into_Place(Join(Join(stage, OldFolder), step->Name), path);
		} else if (step->Placed) {
			Remove_Empty_Parents(folder, step->Name);
		}
	}
}


// Moves the file at the install path into the old folder, when there is one, and then the staged file in.
bool Swap_File(std::wstring const & folder, std::wstring const & stage, std::wstring const & name, bool has_new, std::vector<StepType> & steps, std::wstring & error)
{
	std::wstring const path = Join(folder, name);
	StepType step;
	step.Name = name;

	if (setup::Is_File(path)) {
		std::wstring const old_root = Join(stage, OldFolder);
		std::wstring const old_path = Join(old_root, name);
		std::wstring why;
		if (!Make_Parent(old_root, name) || !Move_Into_Place(path, old_path, &why)) {
			error = L"Could not move " + name + L" aside. " + why + L" Is OpenYR running?";
			return false;
		}
		step.MovedOld = true;
	}

	steps.push_back(step);
	if (!has_new) {
		return true;
	}

	std::wstring why;
	if (!Make_Parent(folder, name) || !Move_Into_Place(Join(Join(stage, NewFolder), name), path, &why)) {
		error = L"Could not put the new " + name + L" in place. " + why;
		return false;
	}
	steps.back().Placed = true;
	return true;
}


bool Inflate_Entry(char const * packed, std::size_t packed_size, std::size_t size, std::string & out)
{
	out.assign(size, '\0');
	std::size_t const done = tinfl_decompress_mem_to_mem(out.data(), size, packed, packed_size, 0);
	return done == size;
}


bool Fail(std::wstring & error, std::wstring const & why)
{
	error = why;
	return false;
}

}


bool Parse_File_List(std::string const & json, FileListType & list, std::wstring & error)
{
	list = FileListType();

	JsonValueType root;
	std::string why;
	if (!Json_Parse(json, root, why)) {
		return Fail(error, L"The file list is not JSON: " + Utf8_To_Wide(why) + L".");
	}

	JsonValueType const * format = root.Find("format");
	JsonValueType const * build = root.Find("build");
	JsonValueType const * files = root.Find("files");
	if (root.Kind != JsonValueType::KindType::Object || format == nullptr || format->Kind != JsonValueType::KindType::Number || format->Number != 1) {
		return Fail(error, L"The file list is not format 1.");
	}
	if (build == nullptr || build->Kind != JsonValueType::KindType::String || files == nullptr || files->Kind != JsonValueType::KindType::Array) {
		return Fail(error, L"The file list has no build or no files.");
	}
	if (files->Items.size() > MaxListedFiles) {
		return Fail(error, L"The file list names too many files.");
	}

	list.Build = Utf8_To_Wide(build->String);
	JsonValueType const * commit = root.Find("commit");
	if (commit != nullptr && commit->Kind == JsonValueType::KindType::String) {
		list.Commit = Utf8_To_Wide(commit->String);
	}

	bool has_game = false;
	for (JsonValueType const & item : files->Items) {
		JsonValueType const * path = item.Find("path");
		JsonValueType const * size = item.Find("size");
		JsonValueType const * sha = item.Find("sha256");
		if (item.Kind != JsonValueType::KindType::Object || path == nullptr || path->Kind != JsonValueType::KindType::String
			|| size == nullptr || size->Kind != JsonValueType::KindType::Number || size->Number < 0 || size->Number > static_cast<double>(MaxFileBytes)
			|| sha == nullptr || sha->Kind != JsonValueType::KindType::String) {
			return Fail(error, L"A file entry of the list is incomplete.");
		}

		FileEntryType entry;
		std::wstring const wide = Utf8_To_Wide(path->String);
		if (!setup::Clean_Package_Name(wide, entry.Path)) {
			return Fail(error, L"The file list names a path that is not allowed: " + wide);
		}
		if (!setup::Is_Record_File_Name(entry.Path)) {
			return Fail(error, L"The file list names a file that belongs to the player: " + entry.Path);
		}
		for (FileEntryType const & seen : list.Files) {
			if (Same_Name(seen.Path, entry.Path)) {
				return Fail(error, L"The file list names " + entry.Path + L" twice.");
			}
		}

		entry.Size = static_cast<std::uint64_t>(size->Number);
		entry.Sha256 = sha->String;
		std::transform(entry.Sha256.begin(), entry.Sha256.end(), entry.Sha256.begin(), [](char c) { return static_cast<char>(c >= 'A' && c <= 'F' ? c - 'A' + 'a' : c); });
		if (!Is_Sha256_Text(entry.Sha256)) {
			return Fail(error, L"The file list gives no SHA-256 digest for " + entry.Path + L".");
		}

		has_game = has_game || Same_Name(entry.Path, setup::GameExeName);
		list.Files.push_back(std::move(entry));
	}

	if (!has_game) {
		return Fail(error, L"The file list has no OpenYRGame.exe.");
	}
	return true;
}


std::string Sha256_Hex(std::string const & bytes)
{
	BCRYPT_ALG_HANDLE algorithm = nullptr;
	if (!BCRYPT_SUCCESS(BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, nullptr, 0))) {
		return std::string();
	}

	DWORD object_size = 0;
	DWORD result_size = 0;
	bool ok = BCRYPT_SUCCESS(BCryptGetProperty(algorithm, BCRYPT_OBJECT_LENGTH, reinterpret_cast<PUCHAR>(&object_size), sizeof(object_size), &result_size, 0));

	std::vector<UCHAR> object(ok ? object_size : 0);
	UCHAR sum[32] = {};
	BCRYPT_HASH_HANDLE hash = nullptr;
	ok = ok && BCRYPT_SUCCESS(BCryptCreateHash(algorithm, &hash, object.data(), object_size, nullptr, 0, 0));

	// The data goes in blocks, because the length argument is 32 bits.
	for (std::size_t at = 0; ok && at < bytes.size(); at += 1u << 20) {
		ULONG const count = static_cast<ULONG>(std::min<std::size_t>(bytes.size() - at, 1u << 20));
		ok = BCRYPT_SUCCESS(BCryptHashData(hash, reinterpret_cast<PUCHAR>(const_cast<char *>(bytes.data() + at)), count, 0));
	}
	ok = ok && BCRYPT_SUCCESS(BCryptFinishHash(hash, sum, sizeof(sum), 0));

	std::string digest;
	if (ok) {
		for (UCHAR byte : sum) {
			digest += "0123456789abcdef"[byte >> 4];
			digest += "0123456789abcdef"[byte & 15];
		}
	}

	if (hash != nullptr) {
		BCryptDestroyHash(hash);
	}
	BCryptCloseAlgorithmProvider(algorithm, 0);
	return digest;
}


PatchPlanType Plan_Patch(FileListType const & target, setup::InstalledType const & installed, std::wstring const & folder)
{
	PatchPlanType plan;

	for (FileEntryType const & entry : target.Files) {
		if (!Matches(Join(folder, entry.Path), entry)) {
			plan.Changed.push_back(entry);
		}
	}

	for (std::wstring const & name : installed.Files) {
		bool const listed = std::any_of(target.Files.begin(), target.Files.end(), [&name](FileEntryType const & entry) { return Same_Name(entry.Path, name); });
		if (!listed && !Same_Name(name, setup::UninstallerFileName)) {
			plan.Removed.push_back(name);
		}
	}
	return plan;
}


bool Load_Patch_Zip(std::string const & archive, std::vector<setup::PayloadFileType> & files, std::wstring & error)
{
	return setup::Load_Zip_Payload(archive, files, error, Inflate_Entry);
}


static bool Apply_Patch_Steps(std::wstring const & folder, FileListType const & target, PatchPlanType const & plan, std::vector<setup::PayloadFileType> const & payload, setup::InstalledType const & installed, std::wstring & error)
{
	// Nothing is written until every changed file is in the patch and matches the list.
	std::vector<setup::PayloadFileType const *> staged;
	for (FileEntryType const & entry : plan.Changed) {
		auto const found = std::find_if(payload.begin(), payload.end(), [&entry](setup::PayloadFileType const & file) { return Same_Name(file.Name, entry.Path); });
		if (found == payload.end()) {
			return Fail(error, L"The patch does not hold " + entry.Path + L".");
		}
		if (found->Data.size() != entry.Size || Sha256_Hex(found->Data) != entry.Sha256) {
			return Fail(error, entry.Path + L" in the patch does not match the file list.");
		}
		staged.push_back(&*found);
	}

	for (FileEntryType const & entry : plan.Changed) {
		if (setup::Crosses_Link(folder, entry.Path)) {
			return Fail(error, L"A folder on the way to " + entry.Path + L" is a link to another place.");
		}
	}
	for (std::wstring const & name : plan.Removed) {
		if (setup::Crosses_Link(folder, name)) {
			return Fail(error, L"A folder on the way to " + name + L" is a link to another place.");
		}
	}

	std::wstring const stage = Join(folder, PatchStageFolder);
	std::wstring stage_error;
	if (setup::Is_Directory(stage) && !setup::Remove_Tree(stage, stage_error)) {
		return Fail(error, L"The folder of an earlier update could not be removed: " + stage_error);
	}
	std::wstring const new_root = Join(stage, NewFolder);
	if (!setup::Make_Folders(new_root) || !setup::Make_Folders(Join(stage, OldFolder))) {
		return Fail(error, L"Could not make the update folder " + stage + L".");
	}

	bool ok = true;
	for (std::size_t index = 0; ok && index < staged.size(); index++) {
		std::wstring const & name = plan.Changed[index].Path;
		ok = Make_Parent(new_root, name) && setup::Write_File_Replacing(Join(new_root, name), staged[index]->Data.data(), staged[index]->Data.size(), error);
	}

	// The record lists the listed files and the uninstaller the setup wrote.
	std::vector<std::wstring> recorded;
	for (FileEntryType const & entry : target.Files) {
		recorded.push_back(entry.Path);
	}
	bool const has_uninstaller = std::any_of(installed.Files.begin(), installed.Files.end(), [](std::wstring const & name) { return Same_Name(name, setup::UninstallerFileName); });
	if (has_uninstaller) {
		recorded.push_back(setup::UninstallerFileName);
	}
	setup::BuildType build;
	build.Build = target.Build;
	build.Commit = target.Commit;
	ok = ok && setup::Write_Install_Record(new_root, build, installed.Yuri, recorded, error);

	std::vector<StepType> steps;
	for (std::size_t index = 0; ok && index < plan.Changed.size(); index++) {
		ok = Swap_File(folder, stage, plan.Changed[index].Path, true, steps, error);
	}
	for (std::size_t index = 0; ok && index < plan.Removed.size(); index++) {
		// The Game.exe of a build before the rename goes last and may stay: a file that cannot be removed is no reason to undo the update.
		if (!Same_Name(plan.Removed[index], setup::LegacyGameExeName)) {
			ok = Swap_File(folder, stage, plan.Removed[index], false, steps, error);
		}
	}
	ok = ok && Swap_File(folder, stage, setup::RecordName, true, steps, error);

	for (std::size_t index = 0; ok && index < plan.Changed.size(); index++) {
		if (!Matches(Join(folder, plan.Changed[index].Path), plan.Changed[index])) {
			ok = Fail(error, plan.Changed[index].Path + L" does not match the file list after it was written.");
		}
	}

	if (!ok) {
		if (error.empty()) {
			error = L"The files could not be written in " + stage + L".";
		}
		Roll_Back(folder, stage, steps);
		setup::Remove_Tree(stage, stage_error);
		return false;
	}

	// From here the update stands: a run killed before the stage folder is gone must not undo it.
	setup::Write_File_Replacing(Join(stage, DoneMarker), "1", 1, stage_error);
	setup::Remove_Tree(stage, stage_error);
	for (std::wstring const & name : plan.Removed) {
		if (Same_Name(name, setup::LegacyGameExeName)) {
			setup::Delete_File_Forced(Join(folder, name));
		}
		Remove_Empty_Parents(folder, name);
	}
	return true;
}


bool Recover_Patch(std::wstring const & folder)
{
	std::wstring const stage = Join(folder, PatchStageFolder);
	if (!setup::Is_Directory(stage)) {
		return false;
	}

	// An update that reached its end only has the stage folder left to remove. One that was killed earlier is undone: every
	// file it moved aside goes back over what the update placed, so the install is the old build again, record included.
	std::wstring const old_root = Join(stage, OldFolder);
	bool undone = false;
	if (!setup::Is_File(Join(stage, DoneMarker)) && setup::Is_Directory(old_root)) {
		std::error_code walk;
		std::vector<std::wstring> names;
		for (fs::recursive_directory_iterator it(fs::path(setup::Long_Path(old_root)), walk), end; !walk && it != end; it.increment(walk)) {
			std::error_code ignored;
			if (it->is_regular_file(ignored)) {
				names.push_back(fs::relative(it->path(), fs::path(setup::Long_Path(old_root))).wstring());
			}
		}
		setup::FileFailureType failure;
		for (std::wstring const & name : names) {
			std::wstring const path = Join(folder, name);
			setup::Delete_File(path, 1000, failure);
			if (!Make_Parent(folder, name) || !setup::Move_File(Join(old_root, name), path, true, setup::FileRetryMs, failure)) {
				setup::Log_Line(L"Could not put back " + name + L" after an update that was stopped.");
				return false;	// The stage folder stays, so the next run tries again.
			}
		}
		undone = true;
		setup::Log_Line(L"Undid " + std::to_wstring(names.size()) + L" file(s) of an update that was stopped.");
	}
	std::wstring ignored_error;
	setup::Remove_Tree(stage, ignored_error);
	return undone;
}


bool Apply_Patch(std::wstring const & folder, FileListType const & target, PatchPlanType const & plan, std::vector<setup::PayloadFileType> const & payload, setup::InstalledType const & installed, std::wstring & error)
{
	setup::Log_Open(folder, L"update to build " + target.Build);
	Recover_Patch(folder);

	// Nothing is touched when the folder cannot take the update: the staged copies and the old files both need room.
	setup::PreflightType check;
	check.Folder = folder;
	for (FileEntryType const & entry : plan.Changed) {
		check.NeededBytes += entry.Size * 2;
		check.LongestName = std::max(check.LongestName, entry.Path.size());
	}
	std::vector<std::wstring> const problems = setup::Preflight_Check(check);
	if (!problems.empty()) {
		error = setup::Preflight_Text(problems) + setup::Log_Pointer();
		return false;
	}

	bool const ok = Apply_Patch_Steps(folder, target, plan, payload, installed, error);
	if (ok) {
		setup::Log_Line(L"Updated to build " + target.Build);
	} else {
		setup::Log_Line(L"Update failed: " + error);
		error += setup::Log_Pointer();
	}
	return ok;
}

}
