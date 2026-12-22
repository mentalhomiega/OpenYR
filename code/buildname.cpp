/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "buildname.h"

#include "launcher_core.h"
#include "opents_build.h"

#include <fstream>
#include <iterator>

#if defined(_WIN32)
#include <windows.h>
#endif


namespace {

std::string Trimmed(std::string const & text)
{
	std::string::size_type const first = text.find_first_not_of(" \t\r\n");
	if (first == std::string::npos) {
		return(std::string());
	}
	return(text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1));
}

}


std::string Build_Label(std::string const & name)
{
	std::string const trimmed = Trimmed(name);
	launcher::BetaVersionType version;
	if (launcher::Parse_Beta(launcher::Utf8_To_Wide(trimmed), version)) {
		return(launcher::Wide_To_Utf8(launcher::Beta_Label(version)));
	}
	return(trimmed);
}


std::string Build_Name_Choose(std::string const & installed, std::string const & packaged, std::string const & baked)
{
	for (std::string const * name : {&installed, &packaged, &baked}) {
		std::string const label = Build_Label(*name);
		if (!label.empty()) {
			return(label);
		}
	}
	return(std::string());
}


std::string Build_Title(std::string const & name, std::string const & nightly, std::string const & base)
{
	if (!name.empty()) {
		return(name);
	}
	if (!nightly.empty()) {
		return(nightly);
	}
	return(base.empty() ? std::string("Dev build") : "Dev build after " + base);
}


std::string Build_Display_Text(std::string const & name, std::string const & nightly, std::string const & base,
	std::string const & commit, bool modified, std::string const & arch)
{
	std::string detail;
	if (!commit.empty() && commit != "unknown") {
		detail = commit;
	}
	if (modified) {
		detail += detail.empty() ? "modified" : ", modified";
	}
	detail += detail.empty() ? arch : ", " + arch;
	return(Build_Title(name, nightly, base) + " (" + detail + ")");
}


std::string Build_File_Value(std::string const & text)
{
	std::string::size_type start = 0;
	while (start < text.size()) {
		std::string::size_type end = text.find('\n', start);
		if (end == std::string::npos) {
			end = text.size();
		}
		std::string const line = Trimmed(text.substr(start, end - start));
		if (line.compare(0, 6, "Build=") == 0) {
			return(Trimmed(line.substr(6)));
		}
		start = end + 1;
	}
	return(std::string());
}


#if defined(_WIN32)

namespace {

std::size_t const FileLimit = 64 * 1024;

bool Read_Small(std::wstring const & path, std::string & text)
{
	std::ifstream file(path, std::ios::binary);
	if (!file) {
		return(false);
	}
	text.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
	return(text.size() <= FileLimit);
}

}


std::wstring Game_Folder(void)
{
	wchar_t path[MAX_PATH * 2] = {};
	GetModuleFileNameW(nullptr, path, static_cast<DWORD>(sizeof(path) / sizeof(path[0])));
	std::wstring const folder = path;
	std::wstring::size_type const cut = folder.find_last_of(L"\\/");
	return(cut == std::wstring::npos ? std::wstring() : folder.substr(0, cut));
}


std::wstring Install_Record_Build(std::wstring const & folder)
{
	std::string bytes;
	std::wstring build;
	if (!Read_Small(folder + L"\\openyr-install.ini", bytes)
		|| !launcher::Ini_Value(launcher::Utf8_To_Wide(bytes), L"OpenYR", L"Build", build)) {
		return(std::wstring());
	}
	return(build);
}


std::string Build_Name_Running(void)
{
	static std::string const name = []() {
		std::wstring const folder = Game_Folder();
		std::string packaged;
		std::string text;
		if (Read_Small(folder + L"\\OPENYR-BUILD.txt", text)) {
			packaged = Build_File_Value(text);
		}
		return(Build_Name_Choose(launcher::Wide_To_Utf8(Install_Record_Build(folder)), packaged, OPENTS_BUILD_NAME));
	}();
	return(name);
}

#endif
