/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "setup_files.h"

#include "setup_log.h"
#include "setup_system.h"

#include <filesystem>
#include <system_error>

namespace fs = std::filesystem;

namespace setup {
namespace {

void Clear_Read_Only_Flag(std::wstring const & path)
{
	std::wstring const wide = Long_Path(path);
	DWORD const attributes = GetFileAttributesW(wide.c_str());
	if (attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_READONLY) != 0) {
		SetFileAttributesW(wide.c_str(), attributes & ~FILE_ATTRIBUTE_READONLY);
	}
}


// Runs the operation until it works, fails with an error that is not busy, or retry_ms has passed.
template <typename OperationType>
bool Retry_Busy(unsigned retry_ms, FileFailureType & failure, OperationType const & operation)
{
	ULONGLONG const start = GetTickCount64();
	for (;;) {
		SetLastError(ERROR_SUCCESS);
		if (operation()) {
			return(true);
		}
		failure.Error = GetLastError();
		if (!Is_Busy_Error(failure.Error) || GetTickCount64() - start >= retry_ms) {
			return(false);
		}
		Sleep(100);
	}
}


std::uint64_t File_Size(std::wstring const & path)
{
	WIN32_FILE_ATTRIBUTE_DATA data{};
	std::wstring const wide = Long_Path(path);
	if (!GetFileAttributesExW(wide.c_str(), GetFileExInfoStandard, &data)) {
		return(~static_cast<std::uint64_t>(0));
	}
	return((static_cast<std::uint64_t>(data.nFileSizeHigh) << 32) | data.nFileSizeLow);
}


void Note_Failure(FileFailureType const & failure)
{
	Log_Line(Failure_Text(failure));
}

}


std::wstring Long_Path(std::wstring const & path)
{
	std::wstring text = Normalize_Path(path);
	if (text.rfind(L"\\\\?\\", 0) == 0) {
		return(text);
	}
	if (text.size() >= 3 && text[1] == L':' && text[2] == L'\\') {
		return(L"\\\\?\\" + text);
	}
	if (text.rfind(L"\\\\", 0) == 0 && text.size() > 2) {
		return(L"\\\\?\\UNC\\" + text.substr(2));
	}
	return(text);
}


bool Is_Busy_Error(DWORD error)
{
	return(error == ERROR_ACCESS_DENIED || error == ERROR_SHARING_VIOLATION || error == ERROR_LOCK_VIOLATION);
}


std::wstring Failure_Text(FileFailureType const & failure)
{
	wchar_t * message = nullptr;
	DWORD const length = FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr, failure.Error, 0, reinterpret_cast<wchar_t *>(&message), 0, nullptr);
	std::wstring system_text;
	if (length != 0 && message != nullptr) {
		system_text.assign(message, length);
		while (!system_text.empty() && (system_text.back() == L'\r' || system_text.back() == L'\n' || system_text.back() == L' ' || system_text.back() == L'.')) {
			system_text.pop_back();
		}
	}
	if (message != nullptr) {
		LocalFree(message);
	}

	std::wstring text = failure.Action.empty() ? std::wstring(L"Could not finish") : (L"Could not " + failure.Action);
	if (!failure.File.empty()) {
		text += L" " + failure.File;
	}
	text += L": ";
	if (!system_text.empty()) {
		text += system_text + L" ";
	}
	text += L"(Windows error " + std::to_wstring(failure.Error) + L")";
	if (Is_Busy_Error(failure.Error)) {
		text += L". Another program may be holding the file; antivirus software often does after a download";
	}
	return(text + L".");
}


bool Move_File(std::wstring const & from, std::wstring const & to, bool replace, unsigned retry_ms, FileFailureType & failure)
{
	failure = FileFailureType();
	failure.Action = L"move";
	failure.File = from;
	std::wstring const source = Long_Path(from);
	std::wstring const target = Long_Path(to);
	DWORD const flags = MOVEFILE_COPY_ALLOWED | MOVEFILE_WRITE_THROUGH | (replace ? MOVEFILE_REPLACE_EXISTING : 0);
	if (replace) {
		Clear_Read_Only_Flag(to);
	}
	if (Retry_Busy(retry_ms, failure, [&] { return(MoveFileExW(source.c_str(), target.c_str(), flags) != FALSE); })) {
		return(true);
	}
	Note_Failure(failure);
	return(false);
}


bool Delete_File(std::wstring const & path, unsigned retry_ms, FileFailureType & failure)
{
	failure = FileFailureType();
	failure.Action = L"delete";
	failure.File = path;
	std::wstring const wide = Long_Path(path);
	Clear_Read_Only_Flag(path);
	bool const ok = Retry_Busy(retry_ms, failure, [&] { return(DeleteFileW(wide.c_str()) != FALSE); });
	if (ok || failure.Error == ERROR_FILE_NOT_FOUND || failure.Error == ERROR_PATH_NOT_FOUND) {
		failure = FileFailureType();
		return(true);
	}
	Note_Failure(failure);
	return(false);
}


bool Copy_File(std::wstring const & from, std::wstring const & to, unsigned retry_ms, FileFailureType & failure)
{
	failure = FileFailureType();
	failure.Action = L"copy";
	failure.File = from;
	std::wstring const source = Long_Path(from);
	std::wstring const target = Long_Path(to);
	Clear_Read_Only_Flag(to);
	if (!Retry_Busy(retry_ms, failure, [&] { return(CopyFileW(source.c_str(), target.c_str(), FALSE) != FALSE); })) {
		Note_Failure(failure);
		return(false);
	}
	if (File_Size(from) != File_Size(to)) {
		failure.Error = ERROR_WRITE_FAULT;
		failure.Action = L"verify the copy of";
		Note_Failure(failure);
		return(false);
	}
	return(true);
}


bool Copy_Folder(std::wstring const & from, std::wstring const & to, FileFailureType & failure)
{
	failure = FileFailureType();
	bool const existed = Is_Directory(Long_Path(to));
	std::error_code walk;
	fs::path const source_root(Long_Path(from));
	fs::path const target_root(Long_Path(to));

	auto fail = [&](DWORD error, std::wstring const & file, wchar_t const * action) {
		failure.Error = error;
		failure.File = file;
		failure.Action = action;
		Note_Failure(failure);
		if (!existed) {
			FileFailureType ignored;
			Remove_Folder(to, 1000, ignored);
		}
		return(false);
	};

	fs::create_directories(target_root, walk);
	if (walk) {
		return(fail(static_cast<DWORD>(walk.value()), to, L"create"));
	}
	for (fs::recursive_directory_iterator it(source_root, walk), end; !walk && it != end; it.increment(walk)) {
		std::error_code step;
		fs::path const relative = fs::relative(it->path(), source_root, step);
		fs::path const target = target_root / relative;
		if (it->is_directory(step)) {
			fs::create_directories(target, step);
			if (step) {
				return(fail(static_cast<DWORD>(step.value()), relative.wstring(), L"create"));
			}
			continue;
		}
		FileFailureType file_failure;
		if (!Copy_File(it->path().wstring(), target.wstring(), FileRetryMs, file_failure)) {
			return(fail(file_failure.Error, relative.wstring(), L"copy"));
		}
	}
	if (walk) {
		return(fail(static_cast<DWORD>(walk.value()), from, L"read"));
	}
	return(true);
}


std::wstring Find_Blocked_File(std::wstring const & folder)
{
	std::error_code failed;
	fs::path const root(Long_Path(folder));
	for (fs::recursive_directory_iterator it(root, failed), end; !failed && it != end; it.increment(failed)) {
		std::error_code ignored;
		if (!it->is_regular_file(ignored)) {
			continue;
		}
		HANDLE const file = CreateFileW(it->path().c_str(), DELETE | GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (file == INVALID_HANDLE_VALUE) {
			return(fs::relative(it->path(), root, ignored).wstring());
		}
		CloseHandle(file);
	}
	return(std::wstring());
}


bool Remove_Folder(std::wstring const & folder, unsigned retry_ms, FileFailureType & failure)
{
	failure = FileFailureType();
	failure.Action = L"remove";
	failure.File = folder;
	std::wstring const wide = Long_Path(folder);
	ULONGLONG const start = GetTickCount64();
	for (;;) {
		std::error_code error;
		// Read-only files stop a delete; clear the flag on the way.
		for (fs::recursive_directory_iterator it(fs::path(wide), error), end; !error && it != end; it.increment(error)) {
			std::error_code ignored;
			if (it->is_regular_file(ignored)) {
				Clear_Read_Only_Flag(it->path().wstring());
			}
		}
		error.clear();
		fs::remove_all(fs::path(wide), error);
		if (!error) {
			failure = FileFailureType();
			return(true);
		}
		failure.Error = static_cast<DWORD>(error.value());
		if (!Is_Busy_Error(failure.Error) || GetTickCount64() - start >= retry_ms) {
			break;
		}
		Sleep(100);
	}
	failure.File = folder;
	Note_Failure(failure);
	return(false);
}


bool Move_Folder(std::wstring const & from, std::wstring const & to, unsigned retry_ms, bool copy_fallback, FileFailureType & failure)
{
	failure = FileFailureType();
	failure.Action = L"move";
	failure.File = from;
	std::wstring const source = Long_Path(from);
	std::wstring const target = Long_Path(to);

	bool cross_drive = false;
	ULONGLONG const start = GetTickCount64();
	for (;;) {
		if (MoveFileExW(source.c_str(), target.c_str(), MOVEFILE_WRITE_THROUGH)) {
			return(true);
		}
		failure.Error = GetLastError();
		cross_drive = failure.Error == ERROR_NOT_SAME_DEVICE;
		if (cross_drive || !Is_Busy_Error(failure.Error) || GetTickCount64() - start >= retry_ms) {
			break;
		}
		Sleep(100);
	}
	Log_Line(L"Renaming " + from + L" to " + to + L" failed with Windows error " + std::to_wstring(failure.Error));

	DWORD const rename_error = failure.Error;
	failure.File = Find_Blocked_File(from);
	if (!copy_fallback) {
		Note_Failure(failure);
		return(false);
	}

	// A scanner can hold the folder while its files can still be read, and a rename cannot cross drives: copy, then drop the source.
	FileFailureType copy_failure;
	if (!Copy_Folder(from, to, copy_failure)) {
		failure = copy_failure;
		if (failure.Error == 0) {
			failure.Error = rename_error;
		}
		return(false);
	}
	FileFailureType removed;
	if (!Remove_Folder(from, retry_ms, removed)) {
		Log_Line(L"The copy is in place; the old folder " + from + L" could not be removed and is left for the next clean-up.");
	}
	failure = FileFailureType();
	return(true);
}


void JournalType::Created_File(std::wstring const & path)
{
	Steps.push_back(StepType{path, std::wstring(), false});
}


void JournalType::Created_Folder(std::wstring const & path)
{
	Steps.push_back(StepType{path, std::wstring(), true});
}


bool JournalType::Back_Up_File(std::wstring const & path, FileFailureType & failure)
{
	failure = FileFailureType();
	std::wstring const wide = Long_Path(path);
	if (GetFileAttributesW(wide.c_str()) == INVALID_FILE_ATTRIBUTES) {
		Created_File(path);
		return(true);
	}
	std::wstring const backup = path + L".openyr-old";
	if (!Move_File(path, backup, true, FileRetryMs, failure)) {
		failure.Action = L"move aside";
		return(false);
	}
	Steps.push_back(StepType{path, backup, false});
	return(true);
}


void JournalType::Rollback(void)
{
	FileFailureType ignored;
	for (auto step = Steps.rbegin(); step != Steps.rend(); ++step) {
		if (step->IsFolder) {
			std::wstring const wide = Long_Path(step->Path);
			RemoveDirectoryW(wide.c_str());
			continue;
		}
		Delete_File(step->Path, 1000, ignored);
		if (!step->Backup.empty()) {
			if (!Move_File(step->Backup, step->Path, true, FileRetryMs, ignored)) {
				Log_Line(L"Could not put back " + step->Path + L" from " + step->Backup);
			}
		}
	}
	if (!Steps.empty()) {
		Log_Line(L"Rolled back " + std::to_wstring(Steps.size()) + L" step(s).");
	}
	Steps.clear();
}


void JournalType::Commit(void)
{
	FileFailureType ignored;
	for (StepType const & step : Steps) {
		if (!step.Backup.empty()) {
			Delete_File(step.Backup, 1000, ignored);
		}
	}
	Steps.clear();
}

}
