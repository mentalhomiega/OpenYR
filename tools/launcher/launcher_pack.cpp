/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "launcher_pack.h"

#include <miniz/miniz.h>

#include <algorithm>
#include <cwchar>
#include <cwctype>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>

#include "launcher_core.h"
#include "setup_core.h"
#include "setup_files.h"
#include "setup_system.h"

namespace launcher::content {
namespace {

namespace fs = std::filesystem;

std::uint64_t const ManifestLimit = 256 * 1024;
std::uint64_t const ListLimit = 4 * 1024 * 1024;
std::uint64_t const MapLimit = 32 * 1024 * 1024;

// How many folders deep the top of the pack is looked for.
int const RootDepth = 3;


std::wstring Lower(std::wstring text)
{
	std::transform(text.begin(), text.end(), text.begin(), [](wchar_t c) { return static_cast<wchar_t>(std::towlower(c)); });
	return text;
}


std::string Upper(std::string text)
{
	std::transform(text.begin(), text.end(), text.begin(), [](char c) { return (c >= 'a' && c <= 'z') ? static_cast<char>(c - 'a' + 'A') : c; });
	return text;
}


template<class Text> Text Trimmed(Text const & text)
{
	auto const blank = [](auto c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; };
	auto const first = std::find_if_not(text.begin(), text.end(), blank);
	auto const last = std::find_if_not(text.rbegin(), typename Text::const_reverse_iterator(first), blank).base();
	return Text(first, last);
}


// The last part of a path with /, and what stands before it without the /.
std::wstring File_Of(std::wstring const & path)
{
	std::size_t const slash = path.rfind(L'/');
	return slash == std::wstring::npos ? path : path.substr(slash + 1);
}


std::wstring Folder_Of(std::wstring const & path)
{
	std::size_t const slash = path.rfind(L'/');
	return slash == std::wstring::npos ? std::wstring() : path.substr(0, slash);
}


std::wstring Extension_Of(std::wstring const & name)
{
	std::size_t const dot = name.rfind(L'.');
	return dot == std::wstring::npos ? std::wstring() : Lower(name.substr(dot + 1));
}


std::wstring Stem_Of(std::wstring const & name)
{
	return name.substr(0, name.rfind(L'.'));
}


int Depth_Of(std::wstring const & folder)
{
	return folder.empty() ? 0 : static_cast<int>(std::count(folder.begin(), folder.end(), L'/')) + 1;
}


// Whether the path is below the folder; an empty folder is the top of the source. `below` takes the rest.
bool Is_Below(std::wstring const & path, std::wstring const & folder, std::wstring & below)
{
	if (folder.empty()) {
		below = path;
		return true;
	}
	if (path.size() <= folder.size() + 1 || path[folder.size()] != L'/' || _wcsnicmp(path.c_str(), folder.c_str(), folder.size()) != 0) {
		return false;
	}
	below = path.substr(folder.size() + 1);
	return true;
}


// An INI text as sections of keys, in file order, with comments dropped. Names of sections are upper case.
using IniType = std::vector<std::pair<std::string, std::vector<std::pair<std::string, std::string>>>>;

IniType Read_Ini(std::string const & text)
{
	IniType sections;
	std::size_t start = text.compare(0, 3, "\xEF\xBB\xBF") == 0 ? 3 : 0;
	while (start < text.size()) {
		std::size_t const end = std::min(text.find('\n', start), text.size());
		std::string line = text.substr(start, end - start);
		start = end + 1;
		line = Trimmed(line.substr(0, line.find(';')));
		if (line.empty()) {
			continue;
		}
		if (line[0] == '[') {
			sections.emplace_back(Upper(Trimmed(line.substr(1, line.find(']') == std::string::npos ? std::string::npos : line.find(']') - 1))), std::vector<std::pair<std::string, std::string>>());
			continue;
		}
		std::size_t const equals = line.find('=');
		if (equals != std::string::npos && !sections.empty()) {
			sections.back().second.emplace_back(Trimmed(line.substr(0, equals)), Trimmed(line.substr(equals + 1)));
		}
	}
	return sections;
}


std::string Ini_Text(IniType const & ini, std::string const & section, std::string const & key)
{
	for (auto const & each : ini) {
		for (auto const & item : each.second) {
			if (each.first == Upper(section) && Upper(item.first) == Upper(key)) {
				return item.second;
			}
		}
	}
	return std::string();
}


bool Is_Yes(std::string const & text)
{
	return !text.empty() && std::string("yYtT1").find(text[0]) != std::string::npos;
}


// Folders the original launcher keeps its own things in, and what a PC leaves in a folder by itself.
bool Is_Launcher_Folder(std::wstring const & name)
{
	static std::set<std::wstring> const names = {L"resources", L"client", L"updater", L"saved games", L"screenshots", L"logs", L"debug",
		L"replays", L"syringe", L"cncnet", L"__macosx", L".git", L"$recycle.bin", L"system volume information"};
	return names.contains(Lower(name));
}


bool Is_Litter(std::wstring const & name)
{
	static std::set<std::wstring> const names = {L"thumbs.db", L"desktop.ini", L".ds_store", L".gitignore", L".gitattributes"};
	static std::set<std::wstring> const extensions = {L"log", L"tmp", L"bak", L"pdb", L"dmp", L"config"};
	return names.contains(Lower(name)) || extensions.contains(Extension_Of(name));
}


// The reason a file below the pack's top is not installed: a program, or something only the original launcher reads.
bool Is_Left_Out(std::wstring const & below)
{
	std::size_t const slash = below.find(L'/');
	return Is_Program_File(below) || Is_Litter(File_Of(below)) || (slash != std::wstring::npos && Is_Launcher_Folder(below.substr(0, slash)));
}


bool Is_Map_Name(std::wstring const & name)
{
	std::wstring const extension = Extension_Of(name);
	return extension == L"map" || extension == L"yrm" || extension == L"mpr";
}


bool Is_Battle_List(std::wstring const & name)
{
	return Extension_Of(name) == L"ini" && Lower(name).compare(0, 6, L"battle") == 0;
}


// The games whose own names the file or folder has.
std::vector<int> Games_Of(std::vector<PackGameType> const & games, std::wstring const & name)
{
	std::vector<int> fits;
	for (std::size_t index = 0; index < games.size(); index++) {
		auto const matches = [&name](std::wstring const & pattern) { return Name_Matches(pattern, name); };
		if (std::any_of(games[index].Names.begin(), games[index].Names.end(), matches)) {
			fits.push_back(static_cast<int>(index));
		}
	}
	return fits;
}


// How much the folder looks like the top of a pack: its maps, its archives and the files and folders a game gives names to.
struct RootScoreType
{
	int Points = 0;
	int Maps = 0;
};


std::map<std::wstring, RootScoreType> Score_Roots(SourceReaderType const & source, std::vector<PackGameType> const & games)
{
	std::map<std::wstring, RootScoreType> scores;
	std::set<std::wstring> counted;
	for (SourceReaderType::FileType const & file : source.Files()) {
		std::wstring const folder = Folder_Of(file.Name);
		std::wstring const name = File_Of(file.Name);
		if (Is_Program_File(name)) {
			continue;
		}
		if (Is_Battle_List(name) && Lower(File_Of(folder)) == L"ini") {
			// The list of the original launcher lies in the INI folder beside the pack's own files.
			scores[Folder_Of(folder)].Points += 5;
		}
		if (Is_Map_Name(name)) {
			scores[folder].Maps++;
			scores[folder].Points++;
		} else if (!Games_Of(games, name).empty() || Is_Battle_List(name)) {
			scores[folder].Points += 3;
		}
		// A folder a game gives a name to, such as MapsMO.
		for (std::wstring inner = folder; !inner.empty(); inner = Folder_Of(inner)) {
			if (!Games_Of(games, File_Of(inner)).empty() && counted.insert(Lower(inner)).second) {
				scores[Folder_Of(inner)].Points += 3;
			}
		}
	}
	return scores;
}


// The top of the pack: the folder that scores best, the one nearest the top of the source when two do.
std::wstring Find_Root(SourceReaderType const & source, std::vector<PackGameType> const & games)
{
	std::wstring best;
	int most = 0;
	for (auto const & entry : Score_Roots(source, games)) {
		int const depth = Depth_Of(entry.first);
		if (depth <= RootDepth && (entry.second.Points > most || (entry.second.Points == most && most > 0 && depth < Depth_Of(best)))) {
			best = entry.first;
			most = entry.second.Points;
		}
	}
	// Maps in folders of their own (Act 1, Act 2) belong to the folder that holds them all.
	std::set<std::wstring> map_folders;
	bool only_maps = true;
	for (auto const & entry : Score_Roots(source, games)) {
		only_maps = only_maps && entry.second.Points == entry.second.Maps;
		if (entry.second.Maps > 0) {
			map_folders.insert(entry.first);
		}
	}
	std::wstring below;
	if (only_maps && map_folders.size() > 1) {
		while (!best.empty() && !std::all_of(map_folders.begin(), map_folders.end(), [&](std::wstring const & folder) { return folder == best || Is_Below(folder, best, below); })) {
			best = Folder_Of(best);
		}
	}
	return best;
}


// What a map says of itself. A mission names the country the player has; a map for several players does not.
struct MapFactsType
{
	bool Mission = false;
	std::string Name;
	std::set<std::string> Types;
};


MapFactsType Read_Map(std::string const & text)
{
	MapFactsType facts;
	IniType const ini = Read_Ini(text);
	facts.Mission = !Ini_Text(ini, "Basic", "Player").empty() && !Is_Yes(Ini_Text(ini, "Basic", "MultiplayerOnly"));
	facts.Name = Ini_Text(ini, "Basic", "Name");

	std::set<std::string> sections;
	for (auto const & section : ini) {
		sections.insert(section.first);
	}
	static std::set<std::string> const lists = {"UNITS", "INFANTRY", "STRUCTURES", "AIRCRAFT"};
	for (auto const & section : ini) {
		if (!lists.contains(section.first)) {
			continue;
		}
		for (auto const & item : section.second) {
			// 0=Country,Type,Health,...
			std::size_t const first = item.second.find(',');
			if (first == std::string::npos) {
				continue;
			}
			std::size_t const second = item.second.find(',', first + 1);
			std::string const type = Upper(Trimmed(item.second.substr(first + 1, second == std::string::npos ? std::string::npos : second - first - 1)));
			if (!type.empty() && !sections.contains(type)) {
				facts.Types.insert(type);
			}
		}
	}
	return facts;
}


// "b2" before "b10", whatever the case.
bool Before_By_Number(std::wstring const & left, std::wstring const & right)
{
	return CompareStringEx(LOCALE_NAME_INVARIANT, NORM_IGNORECASE | SORT_DIGITSASNUMBERS, left.c_str(), -1, right.c_str(), -1, nullptr, nullptr, 0) == CSTR_LESS_THAN;
}


// The original launcher's list for maps that came without one: each map a mission, under its own name.
std::string Make_List(std::vector<std::pair<std::wstring, std::string>> const & maps)
{
	std::string battles = "; Written by OpenYR for a pack without a mission list.\r\n[Battles]\r\n";
	std::string sections;
	std::set<std::string> used;
	int number = 0;
	for (auto const & map : maps) {
		std::string section;
		for (char c : Wide_To_Utf8(Stem_Of(map.first))) {
			bool const plain = (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '-' || c == '_';
			section += plain ? c : '_';
		}
		section = Upper(section.substr(0, 20));
		if (section == "BATTLES" || !used.insert(section).second) {
			section = section.substr(0, 16) + "_" + std::to_string(number + 1);
			used.insert(section);
		}
		std::string const title = map.second.empty() ? Wide_To_Utf8(Stem_Of(map.first)) : map.second;
		battles += std::to_string(++number) + "=" + section + "\r\n";
		sections += "\r\n[" + section + "]\r\nScenario=" + Wide_To_Ansi(map.first) + "\r\nDescription=" + title + "\r\n";
	}
	return battles + sections;
}


// A shown name from a folder's or zip's own: without what a browser or a cloud folder adds to a download, and with spaces.
std::wstring Plain_Name(std::wstring name)
{
	// "Pack-20261229T182835Z-1-001" is how Google Drive names a folder it zips.
	for (std::size_t at = name.find(L"-20"); at != std::wstring::npos; at = name.find(L"-20", at + 1)) {
		std::size_t digit = at + 1;
		while (digit < name.size() && std::iswdigit(name[digit])) {
			digit++;
		}
		if (digit == at + 9 && digit < name.size() && name[digit] == L'T') {
			name = name.substr(0, at);
			break;
		}
	}
	// "Pack (1)" is a second download of Pack.
	std::size_t const open = name.rfind(L" (");
	if (open != std::wstring::npos && name.back() == L')' && std::all_of(name.begin() + open + 2, name.end() - 1, [](wchar_t c) { return std::iswdigit(c) != 0; })) {
		name = name.substr(0, open);
	}
	std::replace(name.begin(), name.end(), L'_', L' ');
	return Trimmed(name);
}


// Whether the name says nothing about which pack it is.
bool Is_General_Name(std::wstring const & name)
{
	static std::set<std::wstring> const names = {L"", L"mission pack", L"missionpack", L"missions", L"mission", L"maps", L"map", L"mod", L"mods", L"files", L"game",
		L"campaign", L"new folder", L"download", L"ra2", L"yr", L"data"};
	return names.contains(Lower(name));
}


// A folder name that Mods= can hold and every file layer can open.
std::wstring Folder_For(std::wstring const & name)
{
	std::wstring folder;
	for (wchar_t c : name) {
		bool const plain = c > 31 && c < 127 && std::wstring(L"\\/:*?\"<>|,;=%").find(c) == std::wstring::npos;
		folder += plain ? c : L'_';
	}
	folder = Trimmed(folder.substr(0, 60));
	while (!folder.empty() && (folder.back() == L'.' || folder.back() == L' ')) {
		folder.pop_back();
	}
	bool const has_letter = std::any_of(folder.begin(), folder.end(), [](wchar_t c) { return std::iswalnum(c) != 0; });
	return has_letter ? folder : std::wstring(L"Mission Pack");
}


std::string Added_Text(ModType const & mod, std::wstring const & name)
{
	for (auto const & added : mod.Added) {
		if (Lower(added.first) == Lower(name)) {
			return added.second;
		}
	}
	return std::string();
}


void Set_Added(ModType & mod, std::wstring const & name, std::string const & text)
{
	for (auto & added : mod.Added) {
		if (Lower(added.first) == Lower(name)) {
			added.second = text;
			return;
		}
	}
	mod.Added.emplace_back(name, text);
}

}


struct SourceReaderType::ZipType
{
	FILE * File = nullptr;
	mz_zip_archive Archive{};
	std::map<std::wstring, mz_uint> Places;

	~ZipType(void)
	{
		mz_zip_reader_end(&Archive);
		if (File != nullptr) {
			fclose(File);
		}
	}
};


SourceReaderType::SourceReaderType(void) = default;
SourceReaderType::~SourceReaderType(void) = default;


bool SourceReaderType::Open(std::wstring const & path, std::wstring & error)
{
	Zip.reset();
	Listed.clear();
	Folder.clear();
	if (setup::Is_Directory(path)) {
		Folder = path;
		std::error_code failed;
		for (fs::recursive_directory_iterator it(fs::path(path), failed), end; !failed && it != end; it.increment(failed)) {
			std::error_code ignored;
			if (it->is_symlink(ignored)) {
				it.disable_recursion_pending();
			} else if (it->is_regular_file(ignored)) {
				Listed.push_back(FileType{fs::relative(it->path(), fs::path(path), ignored).generic_wstring(), it->file_size(ignored)});
			}
		}
		if (failed) {
			error = L"Could not read " + path + L".";
		}
		return !failed;
	}
	if (!setup::Is_File(path)) {
		error = L"Could not find " + path + L".";
		return false;
	}

	auto zip = std::make_unique<ZipType>();
	if (_wfopen_s(&zip->File, path.c_str(), L"rb") != 0 || zip->File == nullptr) {
		error = L"Could not open " + path + L".";
		return false;
	}
	if (!mz_zip_reader_init_cfile(&zip->Archive, zip->File, 0, 0)) {
		char start[6] = {};
		rewind(zip->File);
		std::size_t const got = fread(start, 1, sizeof(start), zip->File);
		bool const is_zip = got >= 2 && start[0] == 'P' && start[1] == 'K';
		error = is_zip ? L"The zip file is damaged or only part of it was downloaded. Download it again."
			: L"That file is not a zip file. Unpack it first, then use the folder.";
		return false;
	}
	for (mz_uint index = 0; index < mz_zip_reader_get_num_files(&zip->Archive); index++) {
		mz_zip_archive_file_stat stat{};
		if (!mz_zip_reader_file_stat(&zip->Archive, index, &stat)) {
			error = L"The zip file is damaged.";
			return false;
		}
		if (mz_zip_reader_is_file_a_directory(&zip->Archive, index)) {
			continue;
		}
		if (stat.m_is_encrypted) {
			error = L"The zip file has a password. Unpack it first, then use the folder.";
			return false;
		}
		std::wstring const name = Safe_Zip_Path(stat.m_filename);
		if (name.empty()) {
			error = L"The zip file holds a path that leaves its folder, so it is not installed.";
			return false;
		}
		if (!stat.m_is_supported && !Is_Program_File(name)) {
			error = L"The zip file is packed in a way the game cannot read. Unpack it first, then use the folder.";
			return false;
		}
		zip->Places[name] = index;
		Listed.push_back(FileType{name, stat.m_uncomp_size});
	}
	Zip = std::move(zip);
	return true;
}


std::string SourceReaderType::Read(FileType const & file, std::uint64_t limit) const
{
	if (file.Size > limit || file.Size == 0) {
		return std::string();
	}
	std::string bytes(static_cast<std::size_t>(file.Size), '\0');
	if (Zip != nullptr) {
		auto const place = Zip->Places.find(file.Name);
		bool const read = place != Zip->Places.end() && mz_zip_reader_extract_to_mem(&Zip->Archive, place->second, bytes.data(), bytes.size(), 0);
		return read ? bytes : std::string();
	}
	std::ifstream stream(fs::path(Folder) / file.Name, std::ios::binary);
	stream.read(bytes.data(), static_cast<std::streamsize>(bytes.size()));
	return stream.gcount() == static_cast<std::streamsize>(bytes.size()) ? bytes : std::string();
}


bool Is_Program_File(std::wstring const & name)
{
	static std::set<std::wstring> const extensions = {L"exe", L"dll", L"com", L"bat", L"cmd", L"msi", L"msp", L"ps1", L"psm1", L"vbs", L"vbe", L"js", L"jse", L"wsf",
		L"wsh", L"hta", L"scr", L"pif", L"cpl", L"jar", L"lnk", L"url", L"reg", L"sys", L"drv", L"ocx", L"inf", L"chm", L"asi", L"sh", L"py", L"appx", L"msix", L"gadget"};
	// Windows drops dots and spaces at the end of a name, so "a.exe." is a program as well.
	std::wstring file = name;
	while (!file.empty() && (file.back() == L'.' || file.back() == L' ')) {
		file.pop_back();
	}
	return extensions.contains(Extension_Of(file));
}


std::vector<std::wstring> Pack_Game_Names(std::string const & manifest)
{
	if (manifest.empty()) {
		return {L"*MD.INI", L"EXPANDMD*.MIX", L"ECACHEMD*.MIX", L"RA2MD.CSF", L"MAPSMD*.MIX", L"THEMEMD.MIX", L"MOVMD*.MIX", L"*UMD.MAP", L"*SMD.MAP", L"*TMD.MAP"};
	}
	std::vector<std::wstring> const own = Pack_Game_Names(std::string());
	std::vector<std::wstring> names;
	auto const add = [&names, &own](std::wstring const & name, std::wstring const & pattern) {
		// A name that is Yuri's Revenge's own says nothing of the total conversion.
		bool const shared = std::any_of(own.begin(), own.end(), [&name](std::wstring const & each) { return Name_Matches(each, name); });
		if (!name.empty() && !shared) {
			names.push_back(pattern);
		}
	};

	IniType const ini = Read_Ini(manifest);
	for (auto const & section : ini) {
		if (section.first != "FILES" && section.first != "ARCHIVES") {
			continue;
		}
		for (auto const & item : section.second) {
			std::string const key = Upper(item.first);
			if (key == "THEATERSUFFIX") {
				std::wstring const suffix = Ansi_To_Wide(item.second);
				add(L"TEMPERAT" + suffix + L".INI", L"*" + suffix + L".INI");
				add(L"Maps" + suffix, L"Maps" + suffix);
			} else if (key.size() > 6 && key.compare(key.size() - 6, 6, "PREFIX") == 0) {
				std::size_t start = 0;
				while (start <= item.second.size()) {
					std::size_t const comma = std::min(item.second.find(',', start), item.second.size());
					std::wstring const prefix = Ansi_To_Wide(Trimmed(item.second.substr(start, comma - start)));
					start = comma + 1;
					if (!prefix.empty()) {
						add(prefix + L"01.MIX", prefix + L"*.MIX");
					}
				}
			} else if (item.second.find('.') != std::string::npos) {
				std::wstring const name = Ansi_To_Wide(item.second);
				add(name, name);
			}
		}
	}
	return names;
}


std::string Set_Ini_Value(std::string const & text, char const * section, char const * key, std::string const & value)
{
	std::string const line = std::string(key) + "=" + value;
	std::string const wanted = Upper(section);
	std::string result;
	bool inside = false;
	bool done = false;
	std::size_t start = 0;
	while (start < text.size()) {
		std::size_t const end = std::min(text.find('\n', start), text.size() - 1) + 1;
		std::string const whole = text.substr(start, end - start);
		start = end;
		std::string const plain = Trimmed(whole.compare(0, 3, "\xEF\xBB\xBF") == 0 ? whole.substr(3) : whole);
		if (!plain.empty() && plain[0] == '[') {
			bool const mine = Upper(Trimmed(plain.substr(1, plain.find(']') == std::string::npos ? std::string::npos : plain.find(']') - 1))) == wanted;
			result += whole;
			if (mine && !done) {
				// The key stands first in its section, where a later line of the same key is dropped.
				result += (whole.back() == '\n' ? "" : "\r\n") + line + "\r\n";
				done = true;
			}
			inside = mine;
			continue;
		}
		if (inside && Upper(Trimmed(plain.substr(0, plain.find('=')))) == Upper(key) && plain.find('=') != std::string::npos) {
			continue;
		}
		result += whole;
	}
	if (!done) {
		result += (result.empty() || result.back() == '\n' ? "" : "\r\n");
		result += std::string("[") + section + "]\r\n" + line + "\r\n";
	}
	return result;
}


bool Is_Folder_Taken(PlacesType const & places, std::wstring const & folder)
{
	return setup::Is_Directory(places.Mods + L"\\" + folder) || (!places.DataMods.empty() && setup::Is_Directory(places.DataMods + L"\\" + folder));
}


std::wstring Installed_Pack_Name(PackPlanType const & plan, PlacesType const & places)
{
	if (Added_Text(plan.Mod, L"mod.ini").empty()) {
		return std::wstring();
	}
	for (std::wstring const & root : {places.Mods, places.DataMods}) {
		std::string text;
		std::wstring name;
		if (!root.empty() && Read_Bytes(root + L"\\" + plan.Mod.Folder + L"\\mod.ini", text, 1u << 20) && Ini_Value(Utf8_To_Wide(text), L"Mod", L"Name", name) && !name.empty()) {
			return name;
		}
	}
	return std::wstring();
}


void Keep_Installed_Name(PackPlanType & plan, PlacesType const & places)
{
	std::wstring const name = Installed_Pack_Name(plan, places);
	if (!name.empty()) {
		plan.Mod.Name = name;
		Set_Added(plan.Mod, L"mod.ini", Set_Ini_Value(Added_Text(plan.Mod, L"mod.ini"), "Mod", "Name", Wide_To_Utf8(name)));
	}
}


void Set_Pack_Game(PackPlanType & plan, std::wstring const & game)
{
	plan.Games = {game};
	std::string const text = Added_Text(plan.Mod, L"mod.ini");
	if (!text.empty()) {
		Set_Added(plan.Mod, L"mod.ini", Set_Ini_Value(text, "Mod", "For", Wide_To_Ansi(game)));
	}
}


void Rename_Pack_Copy(PackPlanType & plan, PlacesType const & places)
{
	std::wstring const folder = plan.Mod.Folder;
	std::wstring const name = plan.Mod.Name;
	for (int number = 2; Is_Folder_Taken(places, plan.Mod.Folder); number++) {
		plan.Mod.Folder = folder + L" " + std::to_wstring(number);
		plan.Mod.Name = name + L" " + std::to_wstring(number);
	}
	plan.Mod.Id = plan.Mod.Folder;
	std::string const text = Added_Text(plan.Mod, L"mod.ini");
	std::string const manifest = text.empty() ? plan.Mod.Manifest : text;
	Set_Added(plan.Mod, L"mod.ini", Set_Ini_Value(manifest, "Mod", "Name", Wide_To_Utf8(plan.Mod.Name)));
}


bool Identify_Pack(DataType const & data, std::vector<PackGameType> const & games, std::wstring const & path, PackPlanType & plan, bool & is_mod, std::wstring & error)
{
	plan = PackPlanType();
	is_mod = false;
	error.clear();

	SourceReaderType source;
	if (!source.Open(path, error)) {
		return false;
	}

	// A mod the data file knows brings its own file list and mod.ini.
	ModType known;
	std::wstring not_known;
	bool const identified = Identify_Mod(data, path, std::wstring(), known, not_known);
	if (identified && !known.Files.empty()) {
		if (Lower(known.Type) != L"missions") {
			is_mod = true;
			error = known.Name + L" is a mod, not a mission pack. Install it on the Mods screen.";
			return false;
		}
		plan.Mod = known;
		plan.HasList = true;
		plan.GameIsNamed = true;
		if (!known.Needs.empty()) {
			ModType const * const needed = data.Find_Mod(known.Needs.front());
			plan.Games = {needed != nullptr ? needed->Folder : known.Needs.front()};
		} else {
			plan.Games = {std::wstring()};
		}
		for (SourceReaderType::FileType const & file : source.Files()) {
			bool const wanted = setup::Path_Matches_Below(known.Files, fs::path(file.Name).make_preferred().wstring()) && !Is_Program_File(file.Name);
			if (wanted) {
				plan.Bytes += file.Size;
				if (Is_Map_Name(file.Name)) {
					plan.Maps.push_back(File_Of(file.Name));
				}
			} else {
				plan.LeftOut.push_back(file.Name);
			}
		}
		return true;
	}

	// The top of the pack is where its mod.ini is, and else the folder that looks most like it.
	std::wstring root;
	std::string manifest;
	int manifest_depth = RootDepth + 1;
	for (SourceReaderType::FileType const & file : source.Files()) {
		int const depth = Depth_Of(Folder_Of(file.Name));
		if (Lower(File_Of(file.Name)) != L"mod.ini" || depth >= manifest_depth) {
			continue;
		}
		std::string const text = source.Read(file, ManifestLimit);
		IniType const ini = Read_Ini(text);
		if (std::any_of(ini.begin(), ini.end(), [](auto const & section) { return section.first == "MOD"; })) {
			manifest = text;
			manifest_depth = depth;
			root = Folder_Of(file.Name);
		}
	}
	std::string const type = Upper(Ini_Text(Read_Ini(manifest), "Mod", "Type"));
	if (type == "TOTAL" || type == "SUBMOD") {
		is_mod = true;
		error = L"That is a mod, not a mission pack. Install it on the Mods screen.";
		return false;
	}
	if (manifest.empty()) {
		root = Find_Root(source, games);
	}

	// What the pack holds below its top, and which games its names fit.
	std::vector<SourceReaderType::FileType> files;
	std::vector<int> points(games.size());
	int archives = 0;
	for (SourceReaderType::FileType const & file : source.Files()) {
		std::wstring below;
		if (!Is_Below(file.Name, root, below) || Is_Left_Out(below)) {
			plan.LeftOut.push_back(file.Name);
			continue;
		}
		files.push_back(SourceReaderType::FileType{below, file.Size});
		plan.Bytes += file.Size;
		std::wstring const folder = Folder_Of(below);
		if (!folder.empty() && Depth_Of(folder) > 2) {
			continue;
		}
		archives += folder.empty() && Extension_Of(below) == L"mix" ? 1 : 0;
		std::vector<int> fits = folder.empty() ? Games_Of(games, below) : Games_Of(games, folder.substr(0, folder.find(L'/')));
		for (int game : fits) {
			points[game]++;
		}
	}
	int const most = points.empty() ? 0 : *std::max_element(points.begin(), points.end());
	for (std::size_t index = 0; index < games.size() && most > 0; index++) {
		if (points[index] == most) {
			plan.Games.push_back(games[index].Folder);
		}
	}

	// The list of the original launcher, which names the missions: in INI, else at the top.
	auto const full = [&root](std::wstring const & below) { return root.empty() ? below : root + L"/" + below; };
	std::set<std::wstring> listed_maps;
	std::wstring list_file;
	static std::vector<std::wstring> const list_names = {L"ini/battleclient.ini", L"ini/battle.ini"};
	auto const list_rank = [](std::wstring const & below) {
		auto const at = std::find(list_names.begin(), list_names.end(), Lower(below));
		return static_cast<int>(at - list_names.begin()) + (Folder_Of(below).empty() ? 1 : 0);
	};
	for (SourceReaderType::FileType const & file : files) {
		std::wstring const folder = Lower(Folder_Of(file.Name));
		if (!Is_Battle_List(File_Of(file.Name)) || (!folder.empty() && folder != L"ini") || (!list_file.empty() && list_rank(list_file) <= list_rank(file.Name))) {
			continue;
		}
		std::set<std::wstring> maps;
		IniType const ini = Read_Ini(source.Read(SourceReaderType::FileType{full(file.Name), file.Size}, ListLimit));
		for (auto const & section : ini) {
			for (auto const & item : section.second) {
				if (Upper(item.first) == "SCENARIO" && !item.second.empty()) {
					maps.insert(Lower(Ansi_To_Wide(item.second)));
				}
			}
		}
		if (!maps.empty()) {
			list_file = file.Name;
			listed_maps = maps;
		}
	}

	// Mission maps: those the list names, and any other that gives the player a country.
	std::vector<std::pair<std::wstring, std::string>> found;
	std::set<std::string> types;
	for (SourceReaderType::FileType const & file : files) {
		if (!Is_Map_Name(file.Name)) {
			continue;
		}
		MapFactsType const facts = Read_Map(source.Read(SourceReaderType::FileType{full(file.Name), file.Size}, MapLimit));
		if (facts.Mission || listed_maps.contains(Lower(File_Of(file.Name)))) {
			found.emplace_back(File_Of(file.Name), facts.Name);
			types.insert(facts.Types.begin(), facts.Types.end());
		}
	}
	std::stable_sort(found.begin(), found.end(), [](auto const & left, auto const & right) { return Before_By_Number(left.first, right.first); });
	for (auto const & map : found) {
		plan.Maps.push_back(map.first);
	}
	for (std::string const & each : types) {
		plan.Types.push_back(Ansi_To_Wide(each));
	}

	if (type != "MISSIONS" && found.empty() && list_file.empty() && archives == 0) {
		is_mod = !manifest.empty();
		error = is_mod ? std::wstring(L"That is a mod, not a mission pack. Install it on the Mods screen.")
			: std::wstring(L"No missions were found in it: it has no mission maps, no mission list and no game archives.");
		return false;
	}
	if (type != "MISSIONS" && !manifest.empty() && found.empty() && list_file.empty()) {
		is_mod = true;
		error = L"That is a mod, not a mission pack. Install it on the Mods screen.";
		return false;
	}

	// The name: the mod.ini's, else the pack's own folder in the zip, else the zip's.
	std::string const given = Ini_Text(Read_Ini(manifest), "Mod", "Name");
	fs::path const chosen = setup::Normalize_Path(path);
	std::wstring const source_name = Plain_Name(setup::Is_Directory(path) ? chosen.filename().wstring() : chosen.stem().wstring());
	std::wstring const root_name = Plain_Name(File_Of(root));
	std::wstring name = !given.empty() ? Utf8_To_Wide(given) : !Is_General_Name(root_name) ? root_name : source_name;
	if (name.empty()) {
		name = L"Mission Pack";
	}
	plan.Mod.Name = name;
	plan.Mod.Folder = Folder_For(!manifest.empty() && !root_name.empty() ? File_Of(root) : name);
	plan.Mod.Id = plan.Mod.Folder;
	plan.Mod.Type = L"missions";
	plan.Mod.Root = root;
	plan.Mod.LeaveOut = Is_Left_Out;

	// The mod.ini and, for maps alone, the list.
	IniType const own = Read_Ini(manifest);
	std::string text = manifest.empty() ? std::string("; Written by OpenYR from what the pack holds.\r\n[Mod]\r\nType=missions\r\n") : manifest;
	if (type != "MISSIONS") {
		text = Set_Ini_Value(text, "Mod", "Type", "missions");
	}
	if (given.empty()) {
		text = Set_Ini_Value(text, "Mod", "Name", Wide_To_Utf8(name));
	}
	bool const names_list = !Ini_Text(own, "Missions", "List").empty() || !Ini_Text(own, "Files", "Battle").empty();
	plan.HasList = names_list || !list_file.empty();
	if (!plan.HasList && !found.empty()) {
		Set_Added(plan.Mod, L"INI/Battle.ini", Make_List(found));
		plan.HasList = true;
	} else if (!names_list && !list_file.empty() && std::find(list_names.begin(), list_names.end(), Lower(list_file)) == list_names.end()) {
		std::wstring own_path = list_file;
		std::replace(own_path.begin(), own_path.end(), L'/', L'\\');
		text = Set_Ini_Value(text, "Missions", "List", Wide_To_Ansi(own_path));
	}

	std::string const parent = Ini_Text(own, "Mod", "For");
	if (!parent.empty()) {
		plan.Games = {Ansi_To_Wide(parent)};
		plan.GameIsNamed = true;
	} else if (type == "MISSIONS") {
		plan.Games = {std::wstring()};
		plan.GameIsNamed = true;
	}
	bool const changed = manifest.empty() || text != manifest;
	if (changed) {
		Set_Added(plan.Mod, L"mod.ini", text);
	}
	plan.Mod.Manifest = text;
	if (!plan.GameIsNamed && plan.Games.size() == 1) {
		Set_Pack_Game(plan, plan.Games.front());
	}
	return true;
}

}
