/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "setup_log.h"

#include "setup_files.h"
#include "setup_system.h"

#include <tlhelp32.h>

#include <mutex>

namespace setup {
namespace {

std::mutex LogLock;
std::wstring LogFile;

// The game reads paths as ANSI, so a file path over MAX_PATH cannot be opened by it.
constexpr std::size_t GamePathLimit = 259;


std::string To_Utf8_Text(std::wstring const & text)
{
	if (text.empty()) {
		return(std::string());
	}
	int const size = WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
	std::string bytes(static_cast<std::size_t>(size), '\0');
	WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), bytes.data(), size, nullptr, nullptr);
	return(bytes);
}


std::wstring Stamp(bool with_time)
{
	SYSTEMTIME now{};
	GetLocalTime(&now);
	wchar_t text[32] = {};
	if (with_time) {
		swprintf(text, 32, L"%04u-%02u-%02u %02u:%02u:%02u", now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute, now.wSecond);
	} else {
		swprintf(text, 32, L"%04u%02u%02u", now.wYear, now.wMonth, now.wDay);
	}
	return(text);
}


bool Append(std::wstring const & path, std::string const & bytes)
{
	std::wstring const wide = Long_Path(path);
	HANDLE const file = CreateFileW(wide.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (file == INVALID_HANDLE_VALUE) {
		return(false);
	}
	DWORD wrote = 0;
	bool const ok = WriteFile(file, bytes.data(), static_cast<DWORD>(bytes.size()), &wrote, nullptr) && wrote == bytes.size();
	CloseHandle(file);
	return(ok);
}


// The nearest folder at or above the path that exists.
std::wstring Existing_Ancestor(std::wstring path)
{
	path = Normalize_Path(path);
	while (!path.empty() && !Is_Directory(Long_Path(path))) {
		std::wstring::size_type const cut = path.find_last_of(L'\\');
		if (cut == std::wstring::npos || cut < 2) {
			return(std::wstring());
		}
		path.resize(cut);
		if (path.size() == 2) {
			path += L'\\';
		}
	}
	return(path);
}


std::wstring Describe_Mebibytes(std::uint64_t bytes)
{
	return(std::to_wstring((bytes + (1u << 20) - 1) >> 20) + L" MB");
}

}


namespace {

std::vector<std::string> Held;
std::wstring LogName;


std::wstring Temp_Log_Path(void)
{
	wchar_t temp[MAX_PATH + 1] = {};
	GetTempPathW(MAX_PATH, temp);
	return(std::wstring(temp) + L"OpenYR-" + LogName);
}


// Writes the held lines to the file and makes it the log. False (and nothing changed) when the file cannot be written.
bool Flush_Held(std::wstring const & path)
{
	std::string all;
	for (std::string const & line : Held) {
		all += line;
	}
	if (!Append(path, all)) {
		return(false);
	}
	Held.clear();
	LogFile = path;
	return(true);
}

}


std::wstring Log_Open(std::wstring const & folder, std::wstring const & who)
{
	std::lock_guard<std::mutex> guard(LogLock);
	LogName = L"install-" + Stamp(false) + L".log";
	LogFile.clear();
	Held.clear();
	Held.push_back(To_Utf8_Text(Stamp(true) + L"  ---- " + who + L" ----\r\n"));

	if (!folder.empty() && Is_Directory(Long_Path(folder))) {
		std::wstring const logs = Normalize_Path(folder) + L"\\Logs";
		if (Make_Folders(Long_Path(logs)) && Flush_Held(logs + L"\\" + LogName)) {
			return(LogFile);
		}
		if (Flush_Held(Temp_Log_Path())) {
			return(LogFile);
		}
	}
	return(std::wstring());
}


void Log_Attach(std::wstring const & folder)
{
	std::lock_guard<std::mutex> guard(LogLock);
	if (!LogFile.empty() || Held.empty()) {
		return;
	}
	std::wstring const logs = Normalize_Path(folder) + L"\\Logs";
	if (Make_Folders(Long_Path(logs))) {
		Flush_Held(logs + L"\\" + LogName);
	}
}


void Log_Line(std::wstring const & line)
{
	std::lock_guard<std::mutex> guard(LogLock);
	std::string const bytes = To_Utf8_Text(Stamp(true) + L"  " + line + L"\r\n");
	if (!LogFile.empty()) {
		Append(LogFile, bytes);
	} else if (!LogName.empty()) {
		Held.push_back(bytes);
	}
}


std::wstring Log_Path(void)
{
	std::lock_guard<std::mutex> guard(LogLock);
	return(LogFile);
}


std::wstring Log_Pointer(void)
{
	std::lock_guard<std::mutex> guard(LogLock);
	if (LogFile.empty() && !Held.empty()) {
		Flush_Held(Temp_Log_Path());
	}
	return(LogFile.empty() ? std::wstring() : L" The log is " + LogFile + L".");
}


std::uint64_t Free_Space(std::wstring const & path)
{
	std::wstring const place = Existing_Ancestor(path);
	if (place.empty()) {
		return(~static_cast<std::uint64_t>(0));
	}
	ULARGE_INTEGER available{};
	std::wstring const wide = Long_Path(place);
	if (!GetDiskFreeSpaceExW(wide.c_str(), &available, nullptr, nullptr)) {
		return(~static_cast<std::uint64_t>(0));
	}
	return(available.QuadPart);
}


std::vector<std::wstring> Preflight_Check(PreflightType const & request)
{
	std::vector<std::wstring> problems;
	std::wstring const folder = Normalize_Path(request.Folder);
	Log_Line(L"Pre-flight check for " + folder);

	if (folder.empty()) {
		problems.push_back(L"No folder was chosen for OpenYR.");
		return(problems);
	}

	// Writable: make the folder and create then delete a probe file in it.
	bool const existed = Is_Directory(Long_Path(folder));
	if (!existed && !Make_Folders(Long_Path(folder))) {
		problems.push_back(L"OpenYR cannot create " + folder + L" (Windows error " + std::to_wstring(GetLastError()) + L"). Choose a folder you can write to, such as C:\\Games\\OpenYR.");
	} else {
		std::wstring const probe = folder + L"\\.openyr-probe-" + std::to_wstring(GetTickCount64());
		std::wstring const probe_wide = Long_Path(probe);
		HANDLE const file = CreateFileW(probe_wide.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
		if (file == INVALID_HANDLE_VALUE) {
			DWORD const error = GetLastError();
			problems.push_back(L"OpenYR cannot write to " + folder + L" (Windows error " + std::to_wstring(error) + L"). The folder is read-only or protected; choose another folder or drive.");
		} else {
			CloseHandle(file);
		}
	}

	// Free space on the volume of the folder.
	std::uint64_t const free_bytes = Free_Space(folder);
	if (request.NeededBytes != 0 && free_bytes < request.NeededBytes) {
		problems.push_back(L"There is not enough free space for OpenYR on that drive: " + Describe_Mebibytes(request.NeededBytes) + L" are needed and " + Describe_Mebibytes(free_bytes) + L" are free.");
	}

	// Path length the game can still open.
	if (folder.size() + 1 + request.LongestName > GamePathLimit) {
		problems.push_back(L"The folder path is too long: the game cannot open files whose path is over " + std::to_wstring(GamePathLimit) + L" characters. Choose a shorter folder, such as C:\\Games\\OpenYR.");
	}

	for (std::wstring const & source : request.Sources) {
		HANDLE const file = CreateFileW(Long_Path(source).c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (file == INVALID_HANDLE_VALUE) {
			problems.push_back(L"OpenYR cannot read " + source + L" (Windows error " + std::to_wstring(GetLastError()) + L").");
		} else {
			CloseHandle(file);
		}
	}

	// OpenYR running from the folder holds its files open.
	if (request.CheckRunning) {
		HANDLE const snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
		if (snapshot != INVALID_HANDLE_VALUE) {
			PROCESSENTRY32W entry{};
			entry.dwSize = sizeof(entry);
			for (BOOL more = Process32FirstW(snapshot, &entry); more; more = Process32NextW(snapshot, &entry)) {
				if (entry.th32ProcessID == request.IgnoreProcess || entry.th32ProcessID == GetCurrentProcessId()) {
					continue;
				}
				HANDLE const process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, entry.th32ProcessID);
				if (process == nullptr) {
					continue;
				}
				wchar_t image[32768] = {};
				DWORD size = static_cast<DWORD>(sizeof(image) / sizeof(image[0]));
				if (QueryFullProcessImageNameW(process, 0, image, &size) && Is_Inside(image, folder)) {
					problems.push_back(L"OpenYR is running (" + std::wstring(entry.szExeFile) + L"). Close it, then try again.");
				}
				CloseHandle(process);
			}
			CloseHandle(snapshot);
		}
	}

	// Leave no folder behind; the install creates it again. Only an empty folder can be removed.
	if (!existed) {
		RemoveDirectoryW(Long_Path(folder).c_str());
	}

	for (std::wstring const & problem : problems) {
		Log_Line(L"Pre-flight problem: " + problem);
	}
	if (problems.empty()) {
		Log_Line(L"Pre-flight check passed.");
	}
	return(problems);
}


std::wstring Preflight_Text(std::vector<std::wstring> const & problems)
{
	std::wstring text = L"OpenYR cannot go on yet:\r\n";
	for (std::wstring const & problem : problems) {
		text += L"\r\n- " + problem;
	}
	return(text + L"\r\n\r\nFix the problems above and run it again. Nothing was changed.");
}

}
