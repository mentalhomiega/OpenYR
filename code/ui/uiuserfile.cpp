/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "ui/uiuserfile.h"

#include <cctype>
#include <charconv>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <system_error>


namespace
{

std::string_view Trim(std::string_view text)
{
	while (!text.empty() && std::isspace((unsigned char)text.front())) {
		text.remove_prefix(1);
	}
	while (!text.empty() && std::isspace((unsigned char)text.back())) {
		text.remove_suffix(1);
	}
	return(text);
}

bool Same_Name(std::string_view one, std::string_view other)
{
	if (one.size() != other.size()) {
		return(false);
	}
	for (std::size_t index = 0; index < one.size(); index++) {
		if (std::tolower((unsigned char)one[index]) != std::tolower((unsigned char)other[index])) {
			return(false);
		}
	}
	return(true);
}

}


UIUserFileClass::SectionType * UIUserFileClass::Mutable_Section(std::string_view name)
{
	for (SectionType & section : Sections) {
		if (Same_Name(section.Name, name)) {
			return(&section);
		}
	}
	return(nullptr);
}


bool UIUserFileClass::Parse(std::string_view text)
{
	Sections.clear();
	SectionType * current = nullptr;

	while (!text.empty()) {
		std::size_t const end = text.find('\n');
		std::string_view const line = Trim(text.substr(0, end));
		text = end == std::string_view::npos ? std::string_view() : text.substr(end + 1);

		if (line.empty() || line.front() == ';') {
			continue;
		}
		if (line.front() == '[') {
			std::string_view const name = Trim(line.substr(1, line.size() - 2));
			if (line.back() != ']' || name.empty()) {
				Sections.clear();
				return(false);
			}
			Put(name, std::string_view(), std::string_view());
			current = Mutable_Section(name);
			continue;
		}

		std::size_t const equals = line.find('=');
		std::string_view const key = equals == std::string_view::npos ? std::string_view() : Trim(line.substr(0, equals));
		if (current == nullptr || key.empty()) {
			Sections.clear();
			return(false);
		}
		Put(current->Name, key, Trim(line.substr(equals + 1)));
	}
	return(true);
}


std::string UIUserFileClass::Write(void) const
{
	std::string text;
	for (SectionType const & section : Sections) {
		text += "[" + section.Name + "]\n";
		for (auto const & entry : section.Entries) {
			text += entry.first + "=" + entry.second + "\n";
		}
		text += "\n";
	}
	return(text);
}


void UIUserFileClass::Put(std::string_view section, std::string_view key, std::string_view value)
{
	SectionType * target = Mutable_Section(section);
	if (target == nullptr) {
		Sections.push_back(SectionType{std::string(section), {}});
		target = &Sections.back();
	}
	if (key.empty()) {
		return;
	}
	for (auto & entry : target->Entries) {
		if (Same_Name(entry.first, key)) {
			entry.second = std::string(value);
			return;
		}
	}
	target->Entries.emplace_back(std::string(key), std::string(value));
}


UIUserFileClass::SectionType const * UIUserFileClass::Section(std::string_view section) const
{
	return(const_cast<UIUserFileClass *>(this)->Mutable_Section(section));
}


std::string const * UIUserFileClass::Find(std::string_view section, std::string_view key) const
{
	SectionType const * const found = Section(section);
	if (found == nullptr) {
		return(nullptr);
	}
	for (auto const & entry : found->Entries) {
		if (Same_Name(entry.first, key)) {
			return(&entry.second);
		}
	}
	return(nullptr);
}


UIUserFileRead UI_User_File_Read(std::string const & path, UIUserFileClass & file)
{
	file.Sections.clear();
	std::error_code error;
	if (!std::filesystem::exists(std::filesystem::path(path), error)) {
		return(UIUserFileRead::MISSING);
	}

	std::ifstream in(std::filesystem::path(path), std::ios::binary);
	std::string const text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
	if (!in.good() && !in.eof()) {
		return(UIUserFileRead::DAMAGED);
	}
	return(file.Parse(text) ? UIUserFileRead::OK : UIUserFileRead::DAMAGED);
}


bool UI_User_File_Write(std::string const & path, UIUserFileClass const & file)
{
	std::string const text = file.Write();
	std::filesystem::path const destination(path);
	std::filesystem::path const temporary = destination.string() + ".tmp";
	{
		std::ofstream out(temporary, std::ios::binary | std::ios::trunc);
		out.write(text.data(), (std::streamsize)text.size());
		out.flush();
		if (!out.good()) {
			out.close();
			std::error_code ignored;
			std::filesystem::remove(temporary, ignored);
			return(false);
		}
	}

	std::error_code error;
	std::filesystem::rename(temporary, destination, error);
	if (error) {
		std::filesystem::remove(temporary, error);
		return(false);
	}
	return(true);
}


std::string UI_User_File_Set_Aside(std::string const & path)
{
	for (int attempt = 1; attempt < 1000; attempt++) {
		std::string const aside = path + ".damaged" + (attempt == 1 ? std::string() : std::to_string(attempt));
		std::error_code error;
		if (std::filesystem::exists(std::filesystem::path(aside), error)) {
			continue;
		}
		std::filesystem::rename(std::filesystem::path(path), std::filesystem::path(aside), error);
		return(error ? std::string() : aside);
	}
	return(std::string());
}


std::string UI_User_File_Keep_Unreadable(std::string const & path)
{
	std::error_code error;
	std::uintmax_t const size = std::filesystem::file_size(std::filesystem::path(path), error);
	return(!error && size > 0 ? UI_User_File_Set_Aside(path) : std::string());
}


bool UI_User_File_Parse_Count(std::string_view text, long long & value)
{
	if (text.empty() || !std::isdigit((unsigned char)text.front())) {
		return(false);
	}
	long long parsed = 0;
	auto const result = std::from_chars(text.data(), text.data() + text.size(), parsed);
	if (result.ec != std::errc() || result.ptr != text.data() + text.size()) {
		return(false);
	}
	value = parsed;
	return(true);
}
