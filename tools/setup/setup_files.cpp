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

#include <cwctype>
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


static std::wstring Slash_Lower(std::wstring text)
{
	for (wchar_t & c : text) {
		c = c == L'/' ? L'\\' : static_cast<wchar_t>(std::towlower(c));
	}
	return text;
}


static bool Wild_Match(std::wstring const & p, std::wstring const & n)
{
	std::size_t pi = 0, ni = 0, star = std::wstring::npos, mark = 0;
	while (ni < n.size()) {
		if (pi < p.size() && (p[pi] == L'?' || p[pi] == n[ni])) {
			pi++;
			ni++;
		} else if (pi < p.size() && p[pi] == L'*') {
			star = pi++;
			mark = ni;
		} else if (star != std::wstring::npos) {
			pi = star + 1;
			ni = ++mark;
		} else {
			return false;
		}
	}
	while (pi < p.size() && p[pi] == L'*') {
		pi++;
	}
	return pi == p.size();
}


bool Path_Matches(std::vector<std::wstring> const & patterns, std::wstring const & relative)
{
	std::wstring const path = Slash_Lower(relative);
	for (std::wstring const & pattern : patterns) {
		if (Wild_Match(Slash_Lower(pattern), path)) {
			return true;
		}
	}
	return false;
}


bool Path_Matches_Below(std::vector<std::wstring> const & patterns, std::wstring const & relative)
{
	std::wstring path = relative;
	for (;;) {
		if (Path_Matches(patterns, path)) {
			return true;
		}
		std::size_t const cut = path.find_first_of(L"\\/");
		if (cut == std::wstring::npos) {
			return false;
		}
		path = path.substr(cut + 1);
	}
}


bool Keep_Matching_Files(std::wstring const & folder, std::vector<std::wstring> const & patterns, std::vector<std::wstring> const & always, FilterResultType & result, FileFailureType & failure)
{
	result = FilterResultType();
	failure = FileFailureType();
	std::vector<std::wstring> doomed;
	std::error_code error;
	fs::path const base(Long_Path(folder));
	for (fs::recursive_directory_iterator it(base, error), end; !error && it != end; it.increment(error)) {
		std::error_code ignored;
		if (!it->is_regular_file(ignored)) {
			continue;
		}
		std::wstring const relative = fs::relative(it->path(), base, ignored).wstring();
		bool keep = Path_Matches(patterns, relative);
		for (std::wstring const & name : always) {
			keep = keep || Slash_Lower(name) == Slash_Lower(relative);
		}
		if (keep) {
			result.Kept++;
		} else {
			doomed.push_back(relative);
		}
	}
	for (std::wstring const & relative : doomed) {
		if (!Delete_File((base / relative).wstring(), FileRetryMs, failure)) {
			return false;
		}
		result.Skipped.push_back(relative);
	}
	// Folders left empty, children before parents.
	std::vector<fs::path> folders;
	for (fs::recursive_directory_iterator it(base, error), end; !error && it != end; it.increment(error)) {
		std::error_code ignored;
		if (it->is_directory(ignored)) {
			folders.push_back(it->path());
		}
	}
	for (auto it = folders.rbegin(); it != folders.rend(); ++it) {
		std::error_code ignored;
		if (fs::is_empty(*it, ignored)) {
			fs::remove(*it, ignored);
		}
	}
	return true;
}


bool Flatten_Matching_Files(std::wstring const & folder, std::vector<std::wstring> const & patterns, std::vector<std::wstring> & moved, std::vector<std::wstring> & kept, FileFailureType & failure)
{
	moved.clear();
	kept.clear();
	failure = FileFailureType();
	std::vector<std::wstring> found;
	std::error_code error;
	fs::path const base(Long_Path(folder));
	for (fs::recursive_directory_iterator it(base, error), end; !error && it != end; it.increment(error)) {
		std::error_code ignored;
		if (it->is_regular_file(ignored) && it->path().parent_path() != base && Path_Matches(patterns, fs::relative(it->path(), base, ignored).wstring())) {
			found.push_back(fs::relative(it->path(), base, ignored).wstring());
		}
	}
	for (std::wstring const & relative : found) {
		fs::path const to = base / fs::path(relative).filename();
		std::error_code ignored;
		if (fs::exists(to, ignored)) {
			kept.push_back(relative);
		} else if (!Move_File((base / relative).wstring(), to.wstring(), false, FileRetryMs, failure)) {
			return false;
		} else {
			moved.push_back(relative);
		}
	}
	std::vector<fs::path> folders;
	for (fs::recursive_directory_iterator it(base, error), end; !error && it != end; it.increment(error)) {
		std::error_code ignored;
		if (it->is_directory(ignored)) {
			folders.push_back(it->path());
		}
	}
	for (auto it = folders.rbegin(); it != folders.rend(); ++it) {
		std::error_code ignored;
		if (fs::is_empty(*it, ignored)) {
			fs::remove(*it, ignored);
		}
	}
	return true;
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


namespace {

std::string To_Utf8_Line(std::wstring const & text)
{
	int const size = WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
	std::string bytes(static_cast<std::size_t>(size), '\0');
	WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), bytes.data(), size, nullptr, nullptr);
	return(bytes);
}


std::wstring From_Utf8_Line(std::string const & text)
{
	int const size = MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
	std::wstring wide(static_cast<std::size_t>(size), L'\0');
	MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), wide.data(), size);
	return(wide);
}


// The kind of the journal line that says the install is complete. It has no path, so a setup that does not know it passes over it.
constexpr char CommitMark = 'C';


// Appends a line and flushes it to disk, so that a kill right after cannot lose it.
void Append_Journal_Line(std::wstring const & file, std::string const & line)
{
	std::wstring const wide = Long_Path(file);
	HANDLE const handle = CreateFileW(wide.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (handle == INVALID_HANDLE_VALUE) {
		return;
	}
	DWORD wrote = 0;
	WriteFile(handle, line.data(), static_cast<DWORD>(line.size()), &wrote, nullptr);
	FlushFileBuffers(handle);
	CloseHandle(handle);
}

}


void JournalType::Add(StepType const & step)
{
	Steps.push_back(step);
	if (File.empty()) {
		return;
	}
	// One line per step: kind, path and backup separated by tabs. Names with tabs or line breaks cannot occur in the install folder.
	std::string const kind = step.IsFolder ? "D" : (step.Backup.empty() ? "N" : "B");
	Append_Journal_Line(File, kind + "\t" + To_Utf8_Line(step.Path) + "\t" + To_Utf8_Line(step.Backup) + "\r\n");
}


void JournalType::Persist(std::wstring const & file)
{
	File = file;
	FileFailureType ignored;
	Delete_File(File, 0, ignored);
}


bool JournalType::Recover(std::wstring const & file)
{
	std::string bytes;
	{
		std::wstring const wide = Long_Path(file);
		HANDLE const handle = CreateFileW(wide.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (handle == INVALID_HANDLE_VALUE) {
			return(false);
		}
		char buffer[4096];
		DWORD read = 0;
		while (ReadFile(handle, buffer, sizeof(buffer), &read, nullptr) && read != 0) {
			bytes.append(buffer, read);
		}
		CloseHandle(handle);
	}

	JournalType journal;
	bool committed = false;
	std::string::size_type start = 0;
	while (start < bytes.size()) {
		std::string::size_type end = bytes.find('\n', start);
		if (end == std::string::npos) {
			break;	// A half-written last line is dropped: its step had not happened yet.
		}
		std::string line = bytes.substr(start, end - start);
		start = end + 1;
		while (!line.empty() && line.back() == '\r') {
			line.pop_back();
		}
		std::string::size_type const first = line.find('\t');
		std::string::size_type const second = first == std::string::npos ? first : line.find('\t', first + 1);
		if (second == std::string::npos) {
			continue;
		}
		committed = committed || line[0] == CommitMark;
		StepType step;
		step.Path = From_Utf8_Line(line.substr(first + 1, second - first - 1));
		step.Backup = From_Utf8_Line(line.substr(second + 1));
		step.IsFolder = line[0] == 'D';
		if (!step.Path.empty()) {
			journal.Steps.push_back(step);
		}
	}

	if (committed) {
		Log_Line(L"An earlier install was complete but stopped before it had cleaned up; removing its backups.");
		journal.Commit();
		FileFailureType ignored;
		Delete_File(file, 1000, ignored);
		return(false);
	}

	Log_Line(L"An earlier install was stopped before it finished; undoing its " + std::to_wstring(journal.Steps.size()) + L" step(s).");
	journal.Rollback();
	FileFailureType ignored;
	Delete_File(file, 1000, ignored);
	return(true);
}


void JournalType::Created_File(std::wstring const & path)
{
	Add(StepType{path, std::wstring(), false});
}


void JournalType::Created_Folder(std::wstring const & path)
{
	Add(StepType{path, std::wstring(), true});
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
	// Written before the move: a kill between the two leaves a journal line whose backup does not exist, which a rollback skips.
	Add(StepType{path, backup, false});
	if (!Move_File(path, backup, true, FileRetryMs, failure)) {
		Steps.pop_back();
		failure.Action = L"move aside";
		return(false);
	}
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
		bool const has_backup = !step->Backup.empty() && GetFileAttributesW(Long_Path(step->Backup).c_str()) != INVALID_FILE_ATTRIBUTES;
		if (!step->Backup.empty() && !has_backup) {
			continue;	// The old file was never moved aside, so the file in place is still the old one.
		}
		Delete_File(step->Path, 1000, ignored);
		if (has_backup && !Move_File(step->Backup, step->Path, true, FileRetryMs, ignored)) {
			Log_Line(L"Could not put back " + step->Path + L" from " + step->Backup);
		}
	}
	if (!Steps.empty()) {
		Log_Line(L"Rolled back " + std::to_wstring(Steps.size()) + L" step(s).");
	}
	Steps.clear();
	if (!File.empty()) {
		Delete_File(File, 1000, ignored);
	}
}


void JournalType::Commit(void)
{
	FileFailureType ignored;
	// Written before the first backup goes: without them a rollback would leave a mix of old and new files.
	if (!File.empty()) {
		Append_Journal_Line(File, std::string(1, CommitMark) + "\t\t\r\n");
	}
	for (StepType const & step : Steps) {
		if (!step.Backup.empty()) {
			Delete_File(step.Backup, 1000, ignored);
		}
	}
	Steps.clear();
	if (!File.empty()) {
		Delete_File(File, 1000, ignored);
	}
}

}
