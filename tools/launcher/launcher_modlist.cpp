/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "launcher_modlist.h"

#include <windows.h>

#include <algorithm>
#include <cwchar>
#include <cwctype>

namespace launcher::content {
namespace {

std::size_t const ScanLimit = 5000;

std::wstring Lower_Text(std::wstring text)
{
	for (wchar_t & c : text) {
		c = static_cast<wchar_t>(std::towlower(c));
	}
	return text;
}


bool Ends_With(std::wstring const & name, wchar_t const * suffix)
{
	std::size_t const length = wcslen(suffix);
	return name.size() >= length && name.compare(name.size() - length, length, suffix) == 0;
}


std::uint64_t Join(DWORD high, DWORD low)
{
	return (static_cast<std::uint64_t>(high) << 32) | low;
}

}


bool Mod_Matches_Search(ModType const & mod, std::wstring const & query)
{
	std::wstring const haystack = Lower_Text(mod.Name + L"\n" + mod.Author + L"\n" + mod.Description + L"\n" + mod.Id);
	std::wstring::size_type start = 0;
	while (start < query.size()) {
		std::wstring::size_type end = query.find_first_of(L" \t", start);
		if (end == std::wstring::npos) {
			end = query.size();
		}
		std::wstring const word = Lower_Text(query.substr(start, end - start));
		if (!word.empty() && haystack.find(word) == std::wstring::npos) {
			return false;
		}
		start = end + 1;
	}
	return true;
}


int Newest_List(std::vector<std::uint64_t> const & versions)
{
	int best = -1;
	for (int index = 0; index < (int)versions.size(); index++) {
		if (best < 0 || versions[index] > versions[best]) {
			best = index;
		}
	}
	return best;
}


DownloadKindType Classify_Download(std::wstring const & file_name)
{
	std::wstring const name = Lower_Text(file_name);
	for (wchar_t const * suffix : {L".crdownload", L".part", L".tmp", L".partial", L".download", L".opdownload", L".!ut", L".aria2"}) {
		if (Ends_With(name, suffix)) {
			return DownloadKindType::Partial;
		}
	}
	if (Ends_With(name, L".zip")) {
		return DownloadKindType::Zip;
	}
	if (Ends_With(name, L".7z") || Ends_With(name, L".rar")) {
		return DownloadKindType::Packed;
	}
	if (Ends_With(name, L".exe") || Ends_With(name, L".msi")) {
		return DownloadKindType::Installer;
	}
	return DownloadKindType::Ignored;
}


void DownloadWatchType::Begin(std::wstring const & folder, std::uint64_t since)
{
	Folder = folder;
	Start = since;
	Seen.clear();
	Dismissed.clear();
}


void DownloadWatchType::Dismiss(std::wstring const & path)
{
	Dismissed.insert(Lower_Text(path));
}


bool DownloadWatchType::Poll(std::uint64_t now_ms, FoundDownloadType & found, bool & active)
{
	active = false;
	found = FoundDownloadType();
	if (Folder.empty()) {
		return false;
	}

	WIN32_FIND_DATAW entry;
	HANDLE const search = FindFirstFileExW((Folder + L"\\*").c_str(), FindExInfoBasic, &entry, FindExSearchNameMatch, nullptr, 0);
	if (search == INVALID_HANDLE_VALUE) {
		return false;
	}

	std::uint64_t newest = 0;
	std::size_t scanned = 0;
	do {
		if ((entry.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) != 0 || ++scanned > ScanLimit) {
			continue;
		}
		DownloadKindType const kind = Classify_Download(entry.cFileName);
		std::uint64_t const created = Join(entry.ftCreationTime.dwHighDateTime, entry.ftCreationTime.dwLowDateTime);
		if (kind == DownloadKindType::Ignored || created < Start) {
			continue;
		}
		if (kind == DownloadKindType::Partial) {
			active = true;
			continue;
		}

		std::wstring const path = Folder + L"\\" + entry.cFileName;
		std::uint64_t const size = Join(entry.nFileSizeHigh, entry.nFileSizeLow);
		std::uint64_t const written = Join(entry.ftLastWriteTime.dwHighDateTime, entry.ftLastWriteTime.dwLowDateTime);
		SeenType & seen = Seen[Lower_Text(path)];
		if (seen.Since == 0 || seen.Size != size || seen.Written != written) {
			seen.Size = size;
			seen.Written = written;
			seen.Since = now_ms + 1;
		}
		if (size == 0 || now_ms + 1 - seen.Since < StableMs || Dismissed.count(Lower_Text(path)) != 0) {
			continue;
		}
		if (created >= newest) {
			newest = created;
			found.Path = path;
			found.Size = size;
			found.Kind = kind;
		}
	} while (FindNextFileW(search, &entry));
	FindClose(search);
	return !found.Path.empty();
}

}
