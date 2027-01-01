/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "launcher_content.h"

#include "launcher_core.h"
#include "launcher_pack.h"
#include "launcher_system.h"
#include "setup_core.h"
#include "setup_files.h"
#include "setup_log.h"
#include "setup_system.h"

#include <miniz/miniz.h>

#include <algorithm>
#include <cwchar>
#include <cwctype>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <set>

namespace launcher::content {
namespace {

namespace fs = std::filesystem;

std::uint64_t const DefaultUnpackedLimit = 16ull * 1024 * 1024 * 1024;

// A mod.ini larger than this is not read when a chosen file is looked into.
std::uint64_t const ManifestLimit = 256 * 1024;

// How many folders deep a mod's marker files are looked for.
int const MarkerDepth = 3;
wchar_t const * const PartSuffix = L".openyr-part";


std::wstring Lower(std::wstring text)
{
	for (wchar_t & c : text) {
		c = static_cast<wchar_t>(std::towlower(c));
	}
	return text;
}


bool Same_Text(std::wstring const & left, std::wstring const & right)
{
	return Lower(left) == Lower(right);
}


std::wstring Trim(std::wstring const & text)
{
	std::wstring::size_type const first = text.find_first_not_of(L" \t\r\n");
	if (first == std::wstring::npos) {
		return std::wstring();
	}
	return text.substr(first, text.find_last_not_of(L" \t\r\n") - first + 1);
}


std::vector<std::wstring> Split(std::wstring const & text, wchar_t separator)
{
	std::vector<std::wstring> parts;
	std::wstring::size_type start = 0;
	while (start <= text.size()) {
		std::wstring::size_type end = text.find(separator, start);
		if (end == std::wstring::npos) {
			end = text.size();
		}
		std::wstring const part = Trim(text.substr(start, end - start));
		if (!part.empty()) {
			parts.push_back(part);
		}
		start = end + 1;
	}
	return parts;
}


bool Is_Hex_Digest(std::string const & text)
{
	return text.size() == 64 && text.find_first_not_of("0123456789abcdef") == std::string::npos;
}


bool Parse_Number(std::wstring const & text, std::uint64_t & value)
{
	if (text.empty() || text.size() > 19 || text.find_first_not_of(L"0123456789") != std::wstring::npos) {
		return false;
	}
	value = _wcstoui64(text.c_str(), nullptr, 10);
	return true;
}


bool Yes(std::wstring const & text)
{
	std::wstring const word = Lower(text);
	return word == L"yes" || word == L"1" || word == L"true" || word == L"on";
}


// The sections of the data file, each with its keys in file order. A key may repeat.
struct SectionType
{
	std::wstring Name;
	std::vector<std::pair<std::wstring, std::wstring>> Items;

	std::wstring Get(wchar_t const * key) const
	{
		for (auto const & item : Items) {
			if (Same_Text(item.first, key)) {
				return item.second;
			}
		}
		return std::wstring();
	}

	std::vector<std::wstring> All(wchar_t const * key) const
	{
		std::vector<std::wstring> values;
		for (auto const & item : Items) {
			if (Same_Text(item.first, key)) {
				values.push_back(item.second);
			}
		}
		return values;
	}
};


std::vector<SectionType> Read_Sections(std::string const & utf8)
{
	std::vector<SectionType> sections;
	// A byte order mark, which some editors write, is not part of the first line.
	std::wstring const text = Utf8_To_Wide(utf8.compare(0, 3, "\xEF\xBB\xBF") == 0 ? utf8.substr(3) : utf8);

	std::wstring::size_type start = 0;
	while (start < text.size()) {
		std::wstring::size_type end = text.find(L'\n', start);
		if (end == std::wstring::npos) {
			end = text.size();
		}
		std::wstring const line = Trim(text.substr(start, end - start));
		start = end + 1;

		if (line.empty() || line[0] == L';' || line[0] == L'#') {
			continue;
		}
		if (line[0] == L'[') {
			std::wstring::size_type const close = line.find(L']');
			SectionType section;
			section.Name = Trim(line.substr(1, close == std::wstring::npos ? std::wstring::npos : close - 1));
			sections.push_back(section);
			continue;
		}

		std::wstring::size_type const equals = line.find(L'=');
		if (equals == std::wstring::npos || sections.empty()) {
			continue;
		}
		sections.back().Items.emplace_back(Trim(line.substr(0, equals)), Trim(line.substr(equals + 1)));
	}
	return sections;
}


bool Starts_With(std::wstring const & text, wchar_t const * prefix)
{
	std::size_t const length = wcslen(prefix);
	return text.size() > length && _wcsnicmp(text.c_str(), prefix, length) == 0;
}


// "name,size,sha256" with the last two optional.
bool Parse_Id(std::wstring const & value, IdFileType & id, std::wstring & problem)
{
	std::vector<std::wstring> const parts = Split(value, L',');
	if (parts.empty() || parts.size() > 3) {
		problem = L"an identifying file needs name[,size[,sha256]]";
		return false;
	}

	id.Name = parts[0];
	if (parts.size() > 1 && !Parse_Number(parts[1], id.Size)) {
		problem = L"the size of " + id.Name + L" is not a number";
		return false;
	}
	if (parts.size() > 2) {
		id.Sha256 = Wide_To_Utf8(Lower(parts[2]));
		if (!Is_Hex_Digest(id.Sha256)) {
			problem = L"the digest of " + id.Name + L" is not 64 hex digits";
			return false;
		}
	}
	return true;
}


bool Https_Link(std::wstring const & url)
{
	return url.size() > 8 && _wcsnicmp(url.c_str(), L"https://", 8) == 0 && url.find_first_of(L" \t\"<>") == std::wstring::npos;
}


bool Single_Folder_Name(std::wstring const & name)
{
	return !name.empty() && name != L"." && name != L".." && name.find_first_of(L"\\/:*?\"<>|") == std::wstring::npos
		&& name.front() != L' ' && name.back() != L' ' && name.back() != L'.';
}


bool Read_Package(SectionType const & section, DataType & data, std::wstring & error)
{
	PackageType package;
	package.Id = section.Name.substr(8);
	package.Name = section.Get(L"Name");
	package.Description = section.Get(L"Description");
	package.Required = Yes(section.Get(L"Required"));

	for (std::wstring const & entry : Split(section.Get(L"Files"), L',')) {
		std::vector<std::wstring> alternatives = Split(entry, L'|');
		if (!alternatives.empty()) {
			package.Files.push_back(std::move(alternatives));
		}
	}
	package.Optional = Split(section.Get(L"Optional"), L',');

	for (std::wstring const & value : section.All(L"Known")) {
		IdFileType id;
		std::wstring problem;
		if (!Parse_Id(value, id, problem)) {
			error = L"[" + section.Name + L"] Known: " + problem + L".";
			return false;
		}
		package.Known.push_back(id);
	}

	if (package.Id.empty() || package.Name.empty() || package.Files.empty()) {
		error = L"[" + section.Name + L"] needs a name and a Files list.";
		return false;
	}
	if (data.Find_Package(package.Id) != nullptr) {
		error = L"[" + section.Name + L"] appears twice.";
		return false;
	}
	data.Packages.push_back(package);
	return true;
}


bool Read_Source(SectionType const & section, DataType & data, std::wstring & error)
{
	SourceDefType source;
	source.Id = section.Name.substr(7);
	source.Name = section.Get(L"Name");

	std::wstring const kind = Lower(section.Get(L"Kind"));
	if (kind == L"registry") {
		source.Kind = SourceKindType::Registry;
	} else if (kind == L"steam") {
		source.Kind = SourceKindType::Steam;
	} else if (kind == L"folder") {
		source.Kind = SourceKindType::Folder;
	} else if (kind == L"disc") {
		source.Kind = SourceKindType::Disc;
	} else if (kind == L"browse") {
		source.Kind = SourceKindType::Browse;
	} else {
		error = L"[" + section.Name + L"] Kind must be registry, steam, folder, disc or browse.";
		return false;
	}

	source.Keys = section.All(L"Key");
	if (!section.Get(L"Value").empty()) {
		source.Value = section.Get(L"Value");
	}
	source.Folders = section.All(L"Folder");
	source.SubFolders = section.All(L"SubFolder");
	source.Probe = section.Get(L"Probe");

	for (std::wstring const & value : section.All(L"Id")) {
		IdFileType id;
		std::wstring problem;
		if (!Parse_Id(value, id, problem)) {
			error = L"[" + section.Name + L"] Id: " + problem + L".";
			return false;
		}
		source.Ids.push_back(id);
	}

	if (source.Id.empty() || source.Name.empty()) {
		error = L"[" + section.Name + L"] needs a name.";
		return false;
	}
	data.Sources.push_back(source);
	return true;
}


// The mod.ini OpenYR writes for a mod whose archive has none. Each Ini.<Section>.<Key>=<value> line of the
// mod's data entry becomes <Key>=<value> under [<Section>], in order.
std::string Render_Manifest(SectionType const & section)
{
	std::vector<std::wstring> order;
	std::map<std::wstring, std::wstring> body;
	for (auto const & item : section.Items) {
		if (!Starts_With(item.first, L"Ini.")) {
			continue;
		}
		std::size_t const dot = item.first.find(L'.', 4);
		if (dot == std::wstring::npos || dot == 4 || dot + 1 == item.first.size()) {
			continue;
		}
		std::wstring const name = item.first.substr(4, dot - 4);
		if (body.find(name) == body.end()) {
			order.push_back(name);
		}
		body[name] += item.first.substr(dot + 1) + L"=" + item.second + L"\r\n";
	}
	std::wstring text;
	for (std::wstring const & name : order) {
		text += (text.empty() ? L"[" : L"\r\n[") + name + L"]\r\n" + body[name];
	}
	return Wide_To_Utf8(text);
}


bool Read_Mod(SectionType const & section, DataType & data, std::wstring & error)
{
	ModType mod;
	mod.Id = section.Name.substr(4);
	mod.Name = section.Get(L"Name");
	mod.Author = section.Get(L"Author");
	mod.Version = section.Get(L"Version");
	mod.Description = section.Get(L"Description");
	mod.Folder = section.Get(L"Folder");
	mod.Needs = Split(section.Get(L"Needs"), L',');
	mod.Needs.erase(std::remove_if(mod.Needs.begin(), mod.Needs.end(), [&mod](std::wstring const & need) { return Same_Text(need, mod.Id); }), mod.Needs.end());
	std::wstring const type = Lower(section.Get(L"Type"));
	mod.Type = (type == L"total" || type == L"submod" || type == L"missions") ? type : std::wstring();
	mod.Tested = Yes(section.Get(L"Tested"));
	Parse_Number(section.Get(L"ApproxSize"), mod.ListSize);

	if (mod.Id.empty() || mod.Name.empty() || !Single_Folder_Name(mod.Folder)) {
		error = L"[" + section.Name + L"] needs a name and a Folder that is a single folder name.";
		return false;
	}
	if (data.Find_Mod(mod.Id) != nullptr) {
		error = L"[" + section.Name + L"] appears twice.";
		return false;
	}

	struct { wchar_t const * Key; wchar_t const * Label; } const links[] = {
		{L"Website", L"Website"}, {L"ModDB", L"ModDB"}, {L"Community", L"Community"},
	};
	for (auto const & link : links) {
		std::wstring const url = section.Get(link.Key);
		if (url.empty()) {
			continue;
		}
		if (!Https_Link(url)) {
			data.Warnings.push_back(L"[" + section.Name + L"] " + link.Key + L" is not an https:// address and is ignored.");
			continue;
		}
		mod.Links.push_back({link.Label, url});
		if (Same_Text(link.Key, L"ModDB")) {
			mod.ModDbPage = url;
		}
	}

	mod.Url = section.Get(L"DownloadUrl");
	if (!mod.Url.empty()) {
		std::wstring const size = section.Get(L"DownloadSize");
		mod.Sha256 = Wide_To_Utf8(Lower(section.Get(L"DownloadSha256")));
		if (Source_Kind(mod.Url) == SourceType::Refused || !Parse_Number(size, mod.Size) || mod.Size == 0 || !Is_Hex_Digest(mod.Sha256)) {
			error = L"[" + section.Name + L"] DownloadUrl needs an https:// address or a local path, a DownloadSize and a 64-digit DownloadSha256.";
			return false;
		}
		Parse_Number(section.Get(L"UnpackedLimit"), mod.UnpackedLimit);
	}

	mod.Markers = Split(section.Get(L"Marker"), L',');
	mod.Require = section.All(L"Require");
	mod.Flatten = section.All(L"Flatten");
	mod.Manifest = Render_Manifest(section);

	data.Mods.push_back(mod);
	return true;
}


// Every file in the folders that matches the pattern, as full paths in a stable order.
std::vector<std::wstring> Find_Files(std::vector<std::wstring> const & folders, std::wstring const & pattern)
{
	std::vector<std::wstring> found;
	for (std::wstring const & folder : folders) {
		std::error_code ignored;
		std::vector<std::wstring> here;
		for (fs::directory_iterator it(fs::path(folder), ignored), end; !ignored && it != end; it.increment(ignored)) {
			std::wstring const name = it->path().filename().wstring();
			if (Name_Matches(pattern, name) && it->is_regular_file(ignored)) {
				here.push_back(it->path().wstring());
			}
		}
		std::sort(here.begin(), here.end());
		found.insert(found.end(), here.begin(), here.end());
	}
	return found;
}


std::uint64_t Size_Of(std::wstring const & path)
{
	std::error_code error;
	std::uintmax_t const size = fs::file_size(fs::path(path), error);
	return error ? 0 : static_cast<std::uint64_t>(size);
}


bool Exists_Folder(std::wstring const & path)
{
	return setup::Is_Directory(path);
}


void Add_Folder(std::vector<std::wstring> & folders, std::wstring const & folder)
{
	std::wstring const place = setup::Normalize_Path(folder);
	if (place.empty()) {
		return;
	}
	for (std::wstring const & seen : folders) {
		if (setup::Same_Path(seen, place)) {
			return;
		}
	}
	folders.push_back(place);
}


// A registry value that names the game's folder, or its executable.
std::wstring Folder_From_Value(std::wstring const & value)
{
	std::wstring folder = setup::Normalize_Path(value);
	if (folder.size() > 4 && _wcsicmp(folder.substr(folder.size() - 4).c_str(), L".exe") == 0) {
		std::wstring::size_type const slash = folder.find_last_of(L'\\');
		folder = slash == std::wstring::npos ? std::wstring() : folder.substr(0, slash);
	}
	return folder;
}


std::wstring Steam_Folder(std::wstring const & given)
{
	if (!given.empty()) {
		return given;
	}
	std::wstring steam;
	if (setup::Registry_String(HKEY_CURRENT_USER, 0, L"Software\\Valve\\Steam", L"SteamPath", steam) && !steam.empty()) {
		return steam;
	}
	if (setup::Registry_String(HKEY_LOCAL_MACHINE, KEY_WOW64_32KEY, L"SOFTWARE\\Valve\\Steam", L"InstallPath", steam) && !steam.empty()) {
		return steam;
	}
	return std::wstring();
}


std::vector<std::wstring> Candidate_Folders(SourceDefType const & def, DiscoverOptionsType const & options)
{
	std::vector<std::wstring> folders;

	switch (def.Kind) {
		case SourceKindType::Registry:
			if (options.UseRegistry) {
				for (HKEY root : {HKEY_LOCAL_MACHINE, HKEY_CURRENT_USER}) {
					for (std::wstring const & key : def.Keys) {
						for (REGSAM view : {KEY_WOW64_32KEY, KEY_WOW64_64KEY}) {
							std::wstring value;
							if (setup::Registry_String(root, view, key.c_str(), def.Value.c_str(), value)) {
								Add_Folder(folders, Folder_From_Value(value));
							}
						}
					}
				}
			}
			break;

		case SourceKindType::Steam: {
			std::wstring const steam = Steam_Folder(options.SteamFolder);
			if (!steam.empty()) {
				for (std::wstring const & library : setup::Steam_Library_Folders(steam)) {
					for (std::wstring const & name : def.Folders) {
						Add_Folder(folders, library + L"\\steamapps\\common\\" + name);
					}
				}
			}
			break;
		}

		case SourceKindType::Folder:
			for (std::wstring const & path : def.Folders) {
				wchar_t expanded[2048] = {};
				DWORD const length = ExpandEnvironmentStringsW(path.c_str(), expanded, 2048);
				// A name that still holds %NAME% is a variable this system lacks.
				if (length != 0 && length <= 2048 && wcschr(expanded, L'%') == nullptr) {
					Add_Folder(folders, expanded);
				}
			}
			break;

		case SourceKindType::Disc:
			if (options.UseDrives) {
				DWORD const drives = GetLogicalDrives();
				for (int letter = 0; letter < 26; letter++) {
					std::wstring const root = std::wstring(1, static_cast<wchar_t>(L'A' + letter)) + L":\\";
					if ((drives & (1u << letter)) != 0 && GetDriveTypeW(root.c_str()) == DRIVE_CDROM
						&& (def.Probe.empty() || setup::Is_File(root + def.Probe))) {
						Add_Folder(folders, root);
					}
				}
			}
			break;

		case SourceKindType::Browse:
			break;
	}

	return folders;
}


std::vector<std::wstring> Search_Folders(SourceDefType const & def, std::wstring const & folder)
{
	std::vector<std::wstring> dirs;
	if (Exists_Folder(folder)) {
		dirs.push_back(folder);
	}
	for (std::wstring const & sub : def.SubFolders) {
		std::wstring const path = folder + L"\\" + sub;
		if (Exists_Folder(path)) {
			dirs.push_back(setup::Normalize_Path(path));
		}
	}
	return dirs;
}


// Checks the identifying files. Found is false when one of them is not in the folder at all.
VerifyType Verify_Ids(std::vector<IdFileType> const & ids, std::vector<std::wstring> const & dirs, bool & found)
{
	found = true;
	VerifyType result = ids.empty() ? VerifyType::Unverified : VerifyType::Verified;

	for (IdFileType const & id : ids) {
		std::vector<std::wstring> const files = Find_Files(dirs, id.Name);
		if (files.empty()) {
			found = false;
			return VerifyType::Mismatch;
		}

		std::wstring const & path = files.front();
		bool matches = id.Size == 0 || Size_Of(path) == id.Size;
		if (matches && !id.Sha256.empty()) {
			std::string digest;
			std::wstring error;
			matches = Sha256_File(path, digest, error) && digest == id.Sha256;
		}
		if (!matches) {
			result = VerifyType::Mismatch;
		}
	}
	return result;
}


void Collect_Offers(DataType const & data, std::vector<std::wstring> const & dirs, std::vector<OfferType> & offers)
{
	for (PackageType const & package : data.Packages) {
		OfferType offer;
		offer.PackageId = package.Id;
		offer.Complete = true;

		for (std::vector<std::wstring> const & alternatives : package.Files) {
			bool have = false;
			for (std::wstring const & name : alternatives) {
				for (std::wstring const & path : Find_Files(dirs, name)) {
					offer.Files.emplace_back(path, fs::path(path).filename().wstring());
					have = true;
				}
				if (have) {
					break;
				}
			}
			offer.Complete = offer.Complete && have;
		}
		for (std::wstring const & pattern : package.Optional) {
			for (std::wstring const & path : Find_Files(dirs, pattern)) {
				offer.Files.emplace_back(path, fs::path(path).filename().wstring());
			}
		}

		if (!offer.Files.empty()) {
			offers.push_back(offer);
		}
	}
}


// A source folder judged by one definition. False when the folder is not that source or offers nothing.
bool Judge(DataType const & data, SourceDefType const & def, std::wstring const & folder, FoundSourceType & found)
{
	std::vector<std::wstring> const dirs = Search_Folders(def, folder);
	if (dirs.empty()) {
		return false;
	}

	bool have_ids = true;
	found = FoundSourceType();
	found.DefId = def.Id;
	found.Name = def.Name;
	found.Folder = folder;
	found.Verify = Verify_Ids(def.Ids, dirs, have_ids);
	if (!have_ids) {
		return false;
	}

	if (found.Verify != VerifyType::Mismatch) {
		Collect_Offers(data, dirs, found.Offers);
		return !found.Offers.empty();
	}
	return true;
}


void Describe_Offer(std::vector<std::wstring> & lines, FoundSourceType const & source)
{
	std::wstring line = L"  Source " + source.Name + L" in " + source.Folder + L": ";
	line += source.Verify == VerifyType::Verified ? L"verified" : source.Verify == VerifyType::Unverified ? L"not verified (no identifying files)" : L"not recognized (files differ from the known copy)";
	lines.push_back(line);
	for (OfferType const & offer : source.Offers) {
		lines.push_back(L"    offers " + offer.PackageId + L" (" + std::to_wstring(offer.Files.size()) + L" file(s), " + (offer.Complete ? L"complete" : L"partial") + L")");
	}
}


std::wstring Sanitize(std::wstring name)
{
	for (wchar_t & c : name) {
		if (!std::iswalnum(c) && c != L'-' && c != L'_') {
			c = L'_';
		}
	}
	return name;
}


bool Remove_All(std::wstring const & path)
{
	setup::FileFailureType failure;
	return setup::Remove_Folder(path, 2000, failure);
}


struct ExtractState
{
	FILE * Out = nullptr;
	ContinueType const * KeepGoing = nullptr;
	std::uint64_t Done = 0;
	std::uint64_t Total = 0;
	bool Stopped = false;
};


// Writes one block of a zip entry; a short write makes miniz fail the entry.
std::size_t Write_Block(void * opaque, mz_uint64, void const * data, std::size_t size)
{
	ExtractState & state = *static_cast<ExtractState *>(opaque);
	if (state.KeepGoing != nullptr && *state.KeepGoing && !(*state.KeepGoing)(state.Done, state.Total)) {
		state.Stopped = true;
		return 0;
	}
	state.Done += size;
	return fwrite(data, 1, size, state.Out);
}


// A zip entry's name. One that is not UTF-8 was written in the code page of the PC that packed it, which is taken to be this PC's.
std::wstring Entry_Name(std::string name)
{
	if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, name.data(), static_cast<int>(name.size()), nullptr, 0) > 0) {
		return Utf8_To_Wide(name);
	}

	constexpr UINT LatinPage = 437;
	UINT const own = GetOEMCP();
	UINT const page = own == CP_UTF8 ? LatinPage : own;
	CPINFO info{};
	if (GetCPInfo(page, &info) && info.MaxCharSize == 1) {
		// The second byte of a Chinese or Japanese letter can look like a \ or a |, which this PC's page would take for one.
		for (std::size_t at = 1; at < name.size(); at++) {
			if ((name[at] == '\\' || name[at] == '|') && static_cast<unsigned char>(name[at - 1]) >= 0x80) {
				name[at] = '_';
			}
		}
	}
	int const length = MultiByteToWideChar(page, 0, name.data(), static_cast<int>(name.size()), nullptr, 0);
	std::wstring wide(static_cast<std::size_t>(std::max(length, 0)), L'\0');
	MultiByteToWideChar(page, 0, name.data(), static_cast<int>(name.size()), wide.data(), length);
	return wide;
}


// A zip entry name as a relative path under the folder, or empty when the name could leave it.
fs::path Safe_Entry_Path(std::string const & name)
{
	std::wstring text = Entry_Name(name);
	std::replace(text.begin(), text.end(), L'\\', L'/');
	if (text.empty() || text.front() == L'/' || text.find(L':') != std::wstring::npos) {
		return fs::path();
	}

	fs::path result;
	for (std::wstring const & part : Split(text, L'/')) {
		if (part == L"." ) {
			continue;
		}
		if (part == L".." || part.find_first_of(L"*?\"<>|") != std::wstring::npos) {
			return fs::path();
		}
		result /= part;
	}
	return result;
}


}


PackageType const * DataType::Find_Package(std::wstring const & id) const
{
	for (PackageType const & package : Packages) {
		if (Same_Text(package.Id, id)) {
			return &package;
		}
	}
	return nullptr;
}


ModType const * DataType::Find_Mod(std::wstring const & id) const
{
	for (ModType const & mod : Mods) {
		if (Same_Text(mod.Id, id)) {
			return &mod;
		}
	}
	return nullptr;
}


bool Parse_Data(std::string const & text, DataType & data, std::wstring & error)
{
	data = DataType();
	error.clear();

	std::vector<SectionType> const sections = Read_Sections(text);
	for (SectionType const & section : sections) {
		bool ok = true;
		if (Starts_With(section.Name, L"Package.")) {
			ok = Read_Package(section, data, error);
		} else if (Starts_With(section.Name, L"Source.")) {
			ok = Read_Source(section, data, error);
		} else if (Starts_With(section.Name, L"Mod.")) {
			ok = Read_Mod(section, data, error);
		} else if (Same_Text(section.Name, L"List")) {
			std::wstring const url = section.Get(L"Url");
			if (Https_Link(url)) {
				data.ListUrl = url;
			} else if (!url.empty()) {
				data.Warnings.push_back(L"[List] Url is not an https:// address and is ignored.");
			}
		}
		if (!ok) {
			data = DataType();
			return false;
		}
	}

	// [Files.<Id>] lists the files of the mod <Id>, one File= line each.
	for (SectionType const & section : sections) {
		if (!Starts_With(section.Name, L"Files.")) {
			continue;
		}
		ModType * mod = nullptr;
		for (ModType & candidate : data.Mods) {
			if (Same_Text(candidate.Id, section.Name.substr(6))) {
				mod = &candidate;
			}
		}
		if (mod == nullptr) {
			data.Warnings.push_back(L"[" + section.Name + L"] is for a mod the data file does not list and is ignored.");
		} else {
			mod->Files = section.All(L"File");
		}
	}

	for (ModType const & mod : data.Mods) {
		for (std::wstring const & need : mod.Needs) {
			if (data.Find_Mod(need) == nullptr) {
				data.Warnings.push_back(L"Mod " + mod.Id + L" needs " + need + L", which the data file does not list.");
			}
		}
	}
	return true;
}


namespace {

// Control characters out, then cut to the cap.
std::wstring Cap_Text(std::wstring const & text, std::size_t cap)
{
	std::wstring result;
	for (wchar_t c : text) {
		if (c >= L' ' && c != 0x7f && result.size() < cap) {
			result += c;
		}
	}
	return result;
}


bool Safe_List_Id(std::wstring const & id)
{
	return !id.empty() && id.size() <= 40 && std::all_of(id.begin(), id.end(), [](wchar_t c) {
		return (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z') || (c >= L'0' && c <= L'9') || c == L'-' || c == L'_';
	});
}


// The ids a list entry says it needs: safe ones only, none naming the entry itself, each once, at most four.
std::vector<std::wstring> Safe_Needs(ModType const & mod)
{
	std::vector<std::wstring> needs;
	for (std::wstring const & need : mod.Needs) {
		bool const seen = std::any_of(needs.begin(), needs.end(), [&need](std::wstring const & other) { return Same_Text(other, need); });
		if (Safe_List_Id(need) && !Same_Text(need, mod.Id) && !seen && needs.size() < 4) {
			needs.push_back(need);
		}
	}
	return needs;
}

}


bool Parse_Mod_List(std::string const & text, ModListType & list, std::wstring & error)
{
	list = ModListType();
	error.clear();
	if (text.size() > ModListMaxBytes) {
		error = L"The mod list is larger than " + std::to_wstring(ModListMaxBytes / 1024) + L" KB.";
		return false;
	}
	if (text.find('\0') != std::string::npos) {
		error = L"The mod list is not text.";
		return false;
	}

	std::vector<SectionType> const sections = Read_Sections(text);
	bool versioned = false;
	for (SectionType const & section : sections) {
		if (Same_Text(section.Name, L"List") && Parse_Number(section.Get(L"Version"), list.Version) && list.Version > 0) {
			versioned = true;
		}
	}
	if (!versioned) {
		error = L"The mod list has no [List] Version line.";
		return false;
	}

	std::size_t entries = 0;
	for (SectionType section : sections) {
		if (!Starts_With(section.Name, L"Mod.")) {
			continue;
		}
		if (++entries > ModListMaxEntries) {
			list.Warnings.push_back(L"Entries past the first " + std::to_wstring(ModListMaxEntries) + L" are ignored.");
			break;
		}

		std::wstring const id = section.Name.substr(4);
		if (!Safe_List_Id(id)) {
			list.Warnings.push_back(L"[" + Cap_Text(section.Name, 60) + L"] has an id that is not 1 to 40 letters, digits, - or _ and is dropped.");
			continue;
		}

		// An unusable download is left out and the entry stays; Read_Mod would refuse the whole entry.
		std::wstring const url = section.Get(L"DownloadUrl");
		std::uint64_t size = 0;
		bool const download = Https_Link(url) && Parse_Number(section.Get(L"DownloadSize"), size) && size > 0 && Is_Hex_Digest(Wide_To_Utf8(Lower(section.Get(L"DownloadSha256"))));
		section.Items.erase(std::remove_if(section.Items.begin(), section.Items.end(), [download](auto const & item) {
			return Starts_With(item.first, L"Ini.") || Same_Text(item.first, L"Marker") || Same_Text(item.first, L"Require") || Same_Text(item.first, L"Flatten")
				|| (!download && (Same_Text(item.first, L"DownloadUrl") || Same_Text(item.first, L"DownloadSize") || Same_Text(item.first, L"DownloadSha256")));
		}), section.Items.end());
		if (!url.empty() && !download) {
			list.Warnings.push_back(L"[" + id + L"] has a download without an https:// address, a size and a SHA-256, so it has none.");
		}

		DataType one;
		std::wstring problem;
		if (!Read_Mod(section, one, problem)) {
			list.Warnings.push_back(problem + L" It is dropped.");
			continue;
		}
		ModType mod = one.Mods.front();
		if (Same_Text(mod.Folder, DownloadFolder) || mod.Folder.size() > 64 || std::any_of(mod.Folder.begin(), mod.Folder.end(), [](wchar_t c) { return c < L' '; })) {
			list.Warnings.push_back(L"[" + id + L"] has a Folder that is not allowed and is dropped.");
			continue;
		}
		bool duplicate = false;
		for (ModType const & seen : list.Mods) {
			duplicate = duplicate || Same_Text(seen.Id, mod.Id);
		}
		if (duplicate) {
			list.Warnings.push_back(L"[" + id + L"] appears twice; the second is dropped.");
			continue;
		}

		mod.Name = Cap_Text(mod.Name, 60);
		mod.Author = Cap_Text(mod.Author, 60);
		mod.Version = Cap_Text(mod.Version, 20);
		mod.Description = Cap_Text(mod.Description, 240);
		mod.Needs = Safe_Needs(mod);
		mod.Links.erase(std::remove_if(mod.Links.begin(), mod.Links.end(), [](LinkType const & link) { return link.Url.size() > 300; }), mod.Links.end());
		if (mod.ModDbPage.size() > 300) {
			mod.ModDbPage.clear();
		}
		if (mod.Name.empty()) {
			list.Warnings.push_back(L"[" + id + L"] has no usable name and is dropped.");
			continue;
		}
		list.Mods.push_back(mod);
	}
	return true;
}


bool Name_Matches(std::wstring const & pattern, std::wstring const & name)
{
	std::wstring const p = Lower(pattern);
	std::wstring const n = Lower(name);

	std::size_t pi = 0;
	std::size_t ni = 0;
	std::size_t star = std::wstring::npos;
	std::size_t mark = 0;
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


PlacesType Work_Out_Places(std::string const & opents_ini, std::wstring const & install, std::wstring const & data_override)
{
	PlacesType places;
	places.Install = setup::Normalize_Path(install);
	std::wstring configured = data_override;
	if (configured.empty()) {
		Ini_Value(Ansi_To_Wide(opents_ini), L"Paths", L"DataDirectory", configured);
	}
	// A relative folder is taken from the install folder, and an absolute one replaces it.
	fs::path const data = fs::path(install) / configured;
	places.Data = setup::Normalize_Path(data.wstring());
	places.Mods = places.Install + L"\\Mods";
	if (!Same_Text(places.Data, places.Install)) {
		places.DataMods = places.Data + L"\\Mods";
	}
	Add_Folder(places.Search, places.Install);
	Add_Folder(places.Search, places.Data);
	return places;
}


std::vector<PackageStatusType> Package_States(DataType const & data, PlacesType const & places)
{
	std::vector<PackageStatusType> states;

	for (PackageType const & package : data.Packages) {
		PackageStatusType status;
		status.Package = &package;
		status.State = StateType::Installed;
		bool differs = false;

		for (std::vector<std::wstring> const & alternatives : package.Files) {
			bool have = false;
			for (std::wstring const & name : alternatives) {
				for (std::wstring const & path : Find_Files(places.Search, name)) {
					have = true;
					for (IdFileType const & known : package.Known) {
						if (known.Size != 0 && Same_Text(known.Name, fs::path(path).filename().wstring()) && Size_Of(path) != known.Size) {
							differs = true;
						}
					}
				}
				if (have) {
					break;
				}
			}
			if (!have) {
				status.MissingFiles.push_back(alternatives.front());
			}
		}

		if (!status.MissingFiles.empty()) {
			status.State = StateType::Missing;
		} else if (differs) {
			status.State = StateType::UpdateAvailable;
		}
		states.push_back(status);
	}
	return states;
}


bool Required_Missing(std::vector<PackageStatusType> const & states)
{
	for (PackageStatusType const & status : states) {
		if (status.Package->Required && status.State == StateType::Missing) {
			return true;
		}
	}
	return false;
}


int Compare_Versions(std::wstring const & left, std::wstring const & right)
{
	std::vector<std::wstring> const a = Split(left, L'.');
	std::vector<std::wstring> const b = Split(right, L'.');
	for (std::size_t index = 0; index < std::max(a.size(), b.size()); index++) {
		std::wstring const x = index < a.size() ? a[index] : L"0";
		std::wstring const y = index < b.size() ? b[index] : L"0";
		std::uint64_t nx = 0;
		std::uint64_t ny = 0;
		int order = 0;
		if (Parse_Number(x, nx) && Parse_Number(y, ny)) {
			order = nx < ny ? -1 : nx > ny ? 1 : 0;
		} else {
			order = Lower(x).compare(Lower(y));
			order = order < 0 ? -1 : order > 0 ? 1 : 0;
		}
		if (order != 0) {
			return order;
		}
	}
	return 0;
}


std::wstring Mod_Page(ModType const & mod)
{
	if (!mod.ModDbPage.empty()) {
		return mod.ModDbPage;
	}
	return mod.Links.empty() ? std::wstring() : mod.Links.front().Url;
}


std::vector<ModActionType> Mod_Actions(ModStatusType const & status)
{
	ModType const & mod = *status.Mod;
	if (status.State == StateType::Installed) {
		return {ModActionType::Play};
	}

	std::vector<ModActionType> actions;
	if (!mod.Url.empty()) {
		actions.push_back(ModActionType::Download);
	} else {
		if (!Mod_Page(mod).empty()) {
			actions.push_back(ModActionType::OpenPage);
		}
		actions.push_back(ModActionType::FromFile);
	}
	if (status.State == StateType::UpdateAvailable) {
		actions.push_back(ModActionType::Play);
	}
	return actions;
}


std::wstring Mod_Install_Note(ModType const & mod)
{
	if (!mod.Url.empty()) {
		return std::wstring();
	}
	if (!mod.ModDbPage.empty()) {
		return L"Install opens its ModDB page; use From file for what you download.";
	}
	if (!Mod_Page(mod).empty()) {
		return L"Install opens its page; use From file for what you download.";
	}
	return L"No download link yet. Get the mod from its author, then use Install from file, or put it in the Mods\\" + mod.Folder + L" folder.";
}


std::vector<ModStatusType> Mod_States(DataType const & data, PlacesType const & places)
{
	std::vector<ModStatusType> states;

	// The folder the game reads the mod from: the install folder's copy first, then the data directory's.
	auto const where = [&places](ModType const & mod) {
		std::wstring const here = places.Mods + L"\\" + mod.Folder;
		if (Exists_Folder(here) || places.DataMods.empty()) {
			return here;
		}
		std::wstring const there = places.DataMods + L"\\" + mod.Folder;
		return Exists_Folder(there) ? there : here;
	};
	auto const installed = [&where](ModType const & mod) {
		return Exists_Folder(where(mod));
	};

	for (ModType const & mod : data.Mods) {
		ModStatusType status;
		status.Mod = &mod;

		if (installed(mod)) {
			status.State = StateType::Installed;

			std::ifstream file(fs::path(where(mod)) / "mod.ini", std::ios::binary);
			std::string manifest((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
			std::wstring version;
			if (Ini_Value(Ansi_To_Wide(manifest), L"Mod", L"Version", version) && !version.empty()) {
				status.InstalledVersion = version;
				if (!mod.Version.empty() && Compare_Versions(status.InstalledVersion, mod.Version) < 0) {
					status.State = StateType::UpdateAvailable;
				}
			}
		}

		for (std::wstring const & need : mod.Needs) {
			ModType const * const other = data.Find_Mod(need);
			if (other == nullptr) {
				status.MissingNeeds.push_back(need);
			} else if (!installed(*other)) {
				status.MissingNeeds.push_back(other->Name);
			}
		}
		states.push_back(status);
	}
	return states;
}


std::vector<FoundSourceType> Find_Sources(DataType const & data, DiscoverOptionsType const & options)
{
	std::vector<FoundSourceType> sources;

	auto const add = [&sources](FoundSourceType const & found) {
		for (FoundSourceType const & seen : sources) {
			if (setup::Same_Path(seen.Folder, found.Folder)) {
				return;
			}
		}
		sources.push_back(found);
	};

	for (SourceDefType const & def : data.Sources) {
		for (std::wstring const & folder : Candidate_Folders(def, options)) {
			FoundSourceType found;
			if (Judge(data, def, folder, found)) {
				add(found);
			}
		}
	}

	for (std::wstring const & folder : options.Browsed) {
		FoundSourceType found;
		if (Inspect_Folder(data, setup::Normalize_Path(folder), found)) {
			add(found);
		}
	}
	return sources;
}


bool Inspect_Folder(DataType const & data, std::wstring const & folder, FoundSourceType & found)
{
	SourceDefType generic;
	generic.Id = L"folder";
	generic.Name = L"Another folder";
	generic.Kind = SourceKindType::Browse;

	for (SourceDefType const & def : data.Sources) {
		if (def.Kind == SourceKindType::Browse) {
			generic.Id = def.Id;
			generic.Name = def.Name;
		}
		for (std::wstring const & sub : def.SubFolders) {
			if (std::find(generic.SubFolders.begin(), generic.SubFolders.end(), sub) == generic.SubFolders.end()) {
				generic.SubFolders.push_back(sub);
			}
		}
	}

	for (SourceDefType const & def : data.Sources) {
		if (def.Kind != SourceKindType::Browse && !def.Ids.empty()) {
			FoundSourceType candidate;
			if (Judge(data, def, folder, candidate) && candidate.Verify == VerifyType::Verified) {
				found = candidate;
				return true;
			}
		}
	}

	return Judge(data, generic, folder, found);
}


// True when the file at path agrees with every Known= size and hash the package lists for this name.
static bool Matches_Known(PackageType const * package, std::wstring const & name, std::wstring const & path, std::wstring & error)
{
	if (package == nullptr) {
		return true;
	}
	for (IdFileType const & known : package->Known) {
		if (!Same_Text(known.Name, name)) {
			continue;
		}
		std::string digest;
		std::wstring problem;
		bool const bad = (known.Size != 0 && Size_Of(path) != known.Size)
			|| (!known.Sha256.empty() && (!Sha256_File(path, digest, problem) || digest != known.Sha256));
		if (bad) {
			error = name + L" does not match the known copy, so it was not kept.";
			return false;
		}
	}
	return true;
}


ResultType Copy_Offer(DataType const & data, OfferType const & offer, std::wstring const & folder, bool replace, CopyOptionsType const & options, std::wstring & error)
{
	error.clear();
	std::error_code ignored;
	fs::create_directories(fs::path(folder), ignored);

	PackageType const * const package = data.Find_Package(offer.PackageId);
	std::uint64_t total = 0;
	for (auto const & file : offer.Files) {
		total += Size_Of(file.first);
	}
	std::uint64_t done = 0;

	for (auto const & file : offer.Files) {
		std::wstring const & source = file.first;
		std::wstring const destination = folder + L"\\" + file.second;
		std::wstring const part = destination + PartSuffix;
		std::uint64_t const size = Size_Of(source);

		if (setup::Same_Path(source, destination) || (!replace && setup::Is_File(destination))) {
			done += size;
			continue;
		}

		bool placed = false;
		if (options.Link && !setup::Is_File(destination) && CreateHardLinkW(destination.c_str(), source.c_str(), nullptr)) {
			placed = true;
			done += size;
		}

		if (!placed) {
			HANDLE const input = CreateFileW(source.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
			HANDLE const output = input == INVALID_HANDLE_VALUE ? INVALID_HANDLE_VALUE : CreateFileW(part.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
			bool ok = input != INVALID_HANDLE_VALUE && output != INVALID_HANDLE_VALUE;
			bool cancelled = false;
			if (!ok) {
				error = L"Could not copy " + source + L" to " + destination + L".";
			}

			std::vector<char> buffer(1 << 20);
			while (ok) {
				if (options.Cancelled && options.Cancelled()) {
					cancelled = true;
					break;
				}
				DWORD read = 0;
				if (!ReadFile(input, buffer.data(), static_cast<DWORD>(buffer.size()), &read, nullptr)) {
					ok = false;
					error = L"Could not read " + source + L".";
					break;
				}
				if (read == 0) {
					break;
				}
				DWORD wrote = 0;
				if (!WriteFile(output, buffer.data(), read, &wrote, nullptr) || wrote != read) {
					ok = false;
					error = L"Could not write " + part + L". Is the disk full?";
					break;
				}
				done += read;
				if (options.Progress) {
					options.Progress(file.second, done, total);
				}
			}

			if (input != INVALID_HANDLE_VALUE) {
				CloseHandle(input);
			}
			if (output != INVALID_HANDLE_VALUE) {
				CloseHandle(output);
			}
			if (ok && !cancelled && !Matches_Known(package, file.second, part, error)) {
				ok = false;
			}
			if (ok && !cancelled) {
				setup::FileFailureType failure;
				ok = setup::Move_File(part, destination, true, setup::FileRetryMs, failure);
				if (!ok) {
					error = L"Could not put " + destination + L" in place. " + setup::Failure_Text(failure);
				}
			}
			if (!ok || cancelled) {
				DeleteFileW(part.c_str());
				return cancelled ? ResultType::Cancelled : ResultType::Failed;
			}
		}

		if (placed && !Matches_Known(package, file.second, destination, error)) {
			DeleteFileW(destination.c_str());
			return ResultType::Failed;
		}
	}
	return ResultType::Done;
}


std::wstring Safe_Zip_Path(std::string const & name)
{
	return Safe_Entry_Path(name).generic_wstring();
}


// Whether an install copies or unpacks the file: never a program, and only what belongs to a mod whose files are known.
static bool Is_Wanted(ModType const & mod, std::wstring const & relative)
{
	if (Is_Program_File(relative)) {
		return false;
	}
	if (mod.Root.has_value()) {
		std::wstring const prefix = mod.Root->empty() ? std::wstring() : *mod.Root + L"/";
		if (!Same_Text(relative.substr(0, prefix.size()), prefix)) {
			return false;
		}
		return !mod.LeaveOut || !mod.LeaveOut(relative.substr(prefix.size()));
	}
	fs::path const path = fs::path(relative).make_preferred();
	return mod.Files.empty() || Same_Text(path.filename().wstring(), L"mod.ini") || setup::Path_Matches_Below(mod.Files, path.wstring());
}


bool Extract_Zip(std::wstring const & zip_path, std::wstring const & folder, std::uint64_t limit, std::wstring & error, ContinueType const & keep_going,
	std::function<bool(std::wstring const & relative)> const & wanted)
{
	error.clear();
	if (limit == 0) {
		limit = DefaultUnpackedLimit;
	}

	FILE * source = nullptr;
	if (_wfopen_s(&source, zip_path.c_str(), L"rb") != 0 || source == nullptr) {
		error = L"Could not open " + zip_path + L".";
		return false;
	}

	mz_zip_archive zip{};
	if (!mz_zip_reader_init_cfile(&zip, source, 0, 0)) {
		fclose(source);
		error = L"The download is not a zip file.";
		return false;
	}

	std::uint64_t total = 0;
	for (mz_uint index = 0; keep_going && index < mz_zip_reader_get_num_files(&zip); index++) {
		mz_zip_archive_file_stat stat{};
		if (mz_zip_reader_file_stat(&zip, index, &stat) && (!wanted || wanted(Safe_Zip_Path(stat.m_filename)))) {
			total += stat.m_uncomp_size;
		}
	}

	bool ok = true;
	std::uint64_t unpacked = 0;
	ExtractState state;
	state.KeepGoing = &keep_going;
	state.Total = total;
	for (mz_uint index = 0; ok && index < mz_zip_reader_get_num_files(&zip); index++) {
		if (keep_going && !keep_going(state.Done, total)) {
			ok = false;
			break;
		}
		mz_zip_archive_file_stat stat{};
		if (!mz_zip_reader_file_stat(&zip, index, &stat)) {
			ok = false;
			error = L"The zip file is damaged.";
			break;
		}

		fs::path const relative = Safe_Entry_Path(stat.m_filename);
		if (relative.empty()) {
			ok = false;
			error = L"The zip file holds a path that leaves the mod folder: " + Entry_Name(stat.m_filename) + L".";
			break;
		}

		bool const is_folder = mz_zip_reader_is_file_a_directory(&zip, index);
		if (!is_folder && wanted && !wanted(relative.generic_wstring())) {
			setup::Log_Line(L"  left out " + relative.wstring());
			continue;
		}

		unpacked += stat.m_uncomp_size;
		if (unpacked > limit) {
			ok = false;
			error = L"The zip file unpacks to more than " + Download_Size_Text(limit) + L".";
			break;
		}

		fs::path const target = fs::path(folder) / relative;
		std::error_code made;
		if (is_folder) {
			// A folder of a pack is made with its first file, so one whose files are all left out is not there.
			if (!wanted) {
				fs::create_directories(target, made);
			}
			continue;
		}

		fs::create_directories(target.parent_path(), made);
		if (setup::Is_File(target.wstring())) {
			setup::Log_Line(L"The zip file holds " + relative.wstring() + L" more than once; the last one is kept.");
		}
		if (_wfopen_s(&state.Out, target.c_str(), L"wb") != 0 || state.Out == nullptr) {
			ok = false;
			error = L"Could not write " + target.wstring() + L".";
			break;
		}
		bool const wrote = mz_zip_reader_extract_to_callback(&zip, index, Write_Block, &state, 0) != 0;
		ok = (fclose(state.Out) == 0) && wrote;
		if (!ok && !state.Stopped) {
			error = L"Could not unpack " + relative.wstring() + L".";
		}
	}

	mz_zip_reader_end(&zip);
	fclose(source);
	return ok;
}


// The shallowest folder within three levels of `unpack` that holds one of the mod's marker files, or empty.
// Needs a manifest in the data file as well as markers.
static std::wstring Find_Marker_Folder(ModType const & mod, std::wstring const & unpack)
{
	if (mod.Markers.empty() || mod.Manifest.empty()) {
		return std::wstring();
	}
	std::wstring best;
	int best_depth = 99;
	std::error_code failed;
	for (fs::recursive_directory_iterator it(fs::path(unpack), failed), end; !failed && it != end; it.increment(failed)) {
		int const depth = it.depth();
		if (depth > MarkerDepth) {
			it.disable_recursion_pending();
			continue;
		}
		std::error_code ignored;
		if (!it->is_regular_file(ignored) || depth >= best_depth) {
			continue;
		}
		for (std::wstring const & marker : mod.Markers) {
			if (Same_Text(it->path().filename().wstring(), marker)) {
				best = it->path().parent_path().wstring();
				best_depth = depth;
			}
		}
	}
	return best;
}


static std::wstring Join_Names(std::vector<std::wstring> const & names)
{
	std::wstring text;
	for (std::wstring const & name : names) {
		text += (text.empty() ? L"" : L", ") + name;
	}
	return text;
}


// What is said of a source that holds neither a mod.ini nor a file the mod is known by.
static std::wstring Not_The_Mod_Text(ModType const & mod)
{
	return L"It does not look like " + mod.Name + L": there is no mod.ini and none of " + Join_Names(mod.Markers) + L" near the top of the file.";
}


// Keeps only the mod's own files in the unpacked mod root (the Files list of its data entry; nothing is done for a
// mod without one), moves the Flatten files up and logs what was skipped. Fails, removing the unpack folder.
static bool Filter_Mod_Files(ModType const & mod, std::wstring const & root, std::wstring const & unpack, std::wstring & error)
{
	if (mod.Files.empty()) {
		return true;
	}
	setup::FilterResultType result;
	setup::FileFailureType failure;
	if (!setup::Keep_Matching_Files(root, mod.Files, {L"mod.ini"}, result, failure)) {
		Remove_All(unpack);
		error = L"Could not leave out the files that are not part of " + mod.Name + L". " + setup::Failure_Text(failure);
		return false;
	}
	setup::Log_Line(L"Kept " + std::to_wstring(result.Kept) + L" files of " + mod.Name + L", skipped " + std::to_wstring(result.Skipped.size()) + L" that are not part of it.");
	for (std::wstring const & name : result.Skipped) {
		setup::Log_Line(L"  skipped " + name);
	}

	if (!mod.Flatten.empty()) {
		std::vector<std::wstring> moved, kept;
		if (!setup::Flatten_Matching_Files(root, mod.Flatten, moved, kept, failure)) {
			Remove_All(unpack);
			error = L"Could not move the files of " + mod.Name + L" to its folder. " + setup::Failure_Text(failure);
			return false;
		}
		setup::Log_Line(L"Moved " + std::to_wstring(moved.size()) + L" files up to the top of the mod folder, left " + std::to_wstring(kept.size()) + L" where a file of that name already was.");
		for (std::wstring const & name : kept) {
			setup::Log_Line(L"  left " + name);
		}
	}
	return true;
}


// Fails, removing the unpack folder, when a file the mod requires is not below `root`.
static bool Check_Mod_Files(ModType const & mod, std::wstring const & root, std::wstring const & unpack, std::wstring & error)
{
	std::vector<std::wstring> missing;
	for (std::wstring const & need : mod.Require) {
		bool found = false;
		std::error_code ignored;
		for (fs::recursive_directory_iterator it(fs::path(root), ignored), end; !ignored && it != end && !found; it.increment(ignored)) {
			found = it->is_regular_file(ignored) && setup::Path_Matches({need}, fs::relative(it->path(), fs::path(root), ignored).wstring());
		}
		if (!found) {
			missing.push_back(need);
		}
	}
	if (!missing.empty()) {
		Remove_All(unpack);
		error = L"This does not have all of " + mod.Name + L". Missing: " + Join_Names(missing) + L". A patch or music pack goes on top of the full mod, so install that first.";
		return false;
	}
	return true;
}


// Whether `name` is a folder of the mod itself, installed or named by its file lists, such as INI or MapsMO.
static bool Is_Mod_Subfolder(ModType const & mod, std::wstring const & installed, std::wstring const & name)
{
	auto const names = [&name](std::wstring const & pattern) {
		return pattern.size() > name.size() && pattern[name.size()] == L'\\' && Same_Text(pattern.substr(0, name.size()), name);
	};
	return setup::Is_Directory(installed + L"\\" + name) || std::any_of(mod.Files.begin(), mod.Files.end(), names) || std::any_of(mod.Flatten.begin(), mod.Flatten.end(), names);
}


// Builds `merged`: the installed mod with the files below `root` over it. The installed files are linked (copied
// where the drive cannot link) and a new file takes the link's place, so the installed folder is not written to.
static bool Merge_Over_Installed(std::wstring const & installed, std::wstring const & root, std::wstring const & merged, std::wstring & error)
{
	std::error_code failed;
	fs::create_directories(fs::path(merged), failed);
	std::vector<fs::path> added;
	for (fs::recursive_directory_iterator it(fs::path(root), failed), end; !failed && it != end; it.increment(failed)) {
		std::error_code ignored;
		if (it->is_regular_file(ignored)) {
			added.push_back(it->path().lexically_relative(root));
		}
	}
	if (!failed && added.empty()) {
		error = L"There are no files to add.";
		return false;
	}

	for (fs::recursive_directory_iterator it(fs::path(installed), failed), end; !failed && it != end; it.increment(failed)) {
		std::error_code made;
		fs::path const target = fs::path(merged) / it->path().lexically_relative(installed);
		if (it->is_directory(made)) {
			fs::create_directories(target, made);
		} else if (it->is_regular_file(made)) {
			std::error_code linked;
			fs::create_hard_link(it->path(), target, linked);
			if (linked) {
				// Not fs::copy_file: it needs CopyFile2, which Wine 9.0 lacks and ends the game over.
				setup::FileFailureType failure;
				if (!setup::Copy_File(it->path().wstring(), target.wstring(), setup::FileRetryMs, failure)) {
					made.assign(static_cast<int>(failure.Error), std::system_category());
				}
			}
		}
		if (made) {
			error = L"Could not copy the installed files to " + merged + L".";
			return false;
		}
	}

	for (std::size_t index = 0; !failed && index < added.size(); index++) {
		fs::path const target = fs::path(merged) / added[index];
		fs::create_directories(target.parent_path(), failed);
		if (!failed) {
			fs::remove(target, failed);
		}
		if (!failed) {
			fs::rename(fs::path(root) / added[index], target, failed);
		}
	}
	if (failed) {
		error = L"Could not add the new files in " + merged + L".";
		return false;
	}
	setup::Log_Line(L"Added " + std::to_wstring(added.size()) + L" files to the installed mod.");
	return true;
}


// What the staging folder of an install holds beside the unpacked mod: the installed copy it set aside, the name of the
// mod's folder, and an empty file while the new copy is put in place.
constexpr wchar_t const OldFolder[] = L"\\old";
constexpr wchar_t const TargetNote[] = L"\\target.txt";
constexpr wchar_t const PlacingNote[] = L"\\placing.txt";

// The end of the name of a staging folder for a zip or folder the player chose; one of a download has none.
constexpr wchar_t const FileStageSuffix[] = L"_file";


// Writes a small file and waits until it is on the disk.
static bool Write_To_Disk(std::wstring const & path, std::string const & bytes)
{
	HANDLE const file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_WRITE_THROUGH, nullptr);
	if (file == INVALID_HANDLE_VALUE) {
		return false;
	}
	DWORD wrote = 0;
	bool const ok = WriteFile(file, bytes.data(), static_cast<DWORD>(bytes.size()), &wrote, nullptr) && wrote == bytes.size() && FlushFileBuffers(file);
	CloseHandle(file);
	return ok;
}


// Undoes what an install that did not finish left in the mod folder: a half-placed copy goes, and the old copy the
// install set aside comes back unless a whole mod stands there. False when the old copy is still in the staging folder.
static bool Restore_Old_Folder(std::wstring const & stage, std::wstring const & target)
{
	std::wstring const old = stage + OldFolder;
	if (setup::Is_File(stage + PlacingNote)) {
		if (!Remove_All(target)) {
			return !setup::Is_Directory(old);
		}
		DeleteFileW((stage + PlacingNote).c_str());
	}
	if (!setup::Is_Directory(old)) {
		return true;
	}
	if (!setup::Is_Directory(target)) {
		setup::FileFailureType failure;
		return setup::Move_Folder(old, target, setup::FileRetryMs, false, failure);
	}
	Remove_All(old);
	return true;
}


// Takes the mod.ini of a known mod's own data out of an unpacked folder when it has no [Mod] section, as an empty one:
// it says nothing about the mod, and would keep the mod.ini of OpenYR from being written.
static void Drop_Blank_Manifest(ModType const & mod, std::wstring const & root)
{
	if (mod.Markers.empty() || mod.Manifest.empty()) {
		return;
	}
	fs::path const path = fs::path(root) / L"mod.ini";
	std::error_code failed;
	std::uintmax_t const size = fs::file_size(path, failed);
	if (failed || size > ManifestLimit) {
		return;
	}
	std::ifstream file(path, std::ios::binary);
	std::string const text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
	bool const read = !file.bad() && text.size() == size;
	file.close();
	std::vector<SectionType> const sections = Read_Sections(text);
	bool const is_mod = std::any_of(sections.begin(), sections.end(), [](SectionType const & section) { return Same_Text(section.Name, L"Mod"); });
	if (read && !is_mod) {
		fs::remove(path, failed);
	}
}


// Moves the unpacked mod to Mods\<Folder>, keeping the old folder in the staging folder until the move works. The mod
// root is the unpack folder when it holds mod.ini, else its single top folder, else the folder that holds the
// mod's marker files (the mod.ini is then written). Without any of these a download still installs from a
// single top folder, but a manual install (require_ini) is refused. With `add` the unpacked files go on top of
// the installed mod in a folder of their own, which needs no mod.ini of its own.
static ResultType Swap_In_Unpacked(ModType const & mod, PlacesType const & places, std::wstring const & stage, bool require_ini, std::wstring & error, bool add = false)
{
	std::wstring const unpack = stage + L"\\unpack";
	std::wstring const merged = stage + L"\\merged";
	std::error_code made;
	std::wstring root = unpack;
	if (mod.Root.has_value()) {
		root = (fs::path(unpack) / fs::path(*mod.Root).make_preferred()).wstring();
		for (auto const & added : mod.Added) {
			fs::path const file = fs::path(root) / fs::path(added.first).make_preferred();
			fs::create_directories(file.parent_path(), made);
			if (!Write_To_Disk(file.wstring(), added.second)) {
				Remove_All(unpack);
				error = L"Could not write " + file.filename().wstring() + L" of " + mod.Name + L".";
				return ResultType::Failed;
			}
		}
	}
	std::vector<fs::path> entries;
	for (fs::directory_iterator it(fs::path(unpack), made), end; !made && it != end; it.increment(made)) {
		entries.push_back(it->path());
	}
	if (entries.empty()) {
		Remove_All(unpack);
		error = require_ini && !add && !mod.Markers.empty() ? Not_The_Mod_Text(mod) : std::wstring(L"There are no files to install.");
		return ResultType::Failed;
	}

	std::wstring const target = places.Mods + L"\\" + mod.Folder;
	// A patch may hold nothing but one of the mod's folders, which then does not wrap it.
	Drop_Blank_Manifest(mod, unpack);
	bool const top_folder = !mod.Root.has_value() && entries.size() == 1 && fs::is_directory(entries.front(), made) && !(add && Is_Mod_Subfolder(mod, target, entries.front().filename().wstring()));
	if (mod.Root.has_value() || fs::exists(fs::path(unpack) / L"mod.ini", made)) {
		// The root is known.
	} else if (top_folder) {
		root = entries.front().wstring();
		Drop_Blank_Manifest(mod, root);
	}
	if (!fs::exists(fs::path(root) / L"mod.ini", made)) {
		// An official archive has no mod.ini of ours: the mod is known by its own files and gets ours.
		std::wstring const found = Find_Marker_Folder(mod, unpack);
		if (!found.empty() && add) {
			root = found;
		} else if (!found.empty()) {
			std::ofstream manifest(fs::path(found) / L"mod.ini", std::ios::binary | std::ios::trunc);
			manifest << mod.Manifest;
			if (!manifest.flush()) {
				Remove_All(unpack);
				error = L"Could not write the mod.ini of " + mod.Name + L".";
				return ResultType::Failed;
			}
			root = found;
		} else if (require_ini && !add) {
			Remove_All(unpack);
			error = mod.Markers.empty()
				? L"There is no mod.ini at the top of the file or in its single top folder, so it does not look like a mod."
				: Not_The_Mod_Text(mod);
			return ResultType::Failed;
		}
	}

	if (!Filter_Mod_Files(mod, root, unpack, error)) {
		return ResultType::Failed;
	}
	if (add) {
		if (!Merge_Over_Installed(target, root, merged, error)) {
			Remove_All(unpack);
			return ResultType::Failed;
		}
		root = merged;
	}
	if (!Check_Mod_Files(mod, root, unpack, error)) {
		return ResultType::Failed;
	}

	fs::create_directories(fs::path(places.Mods), made);
	if (!Write_To_Disk(stage + TargetNote, Wide_To_Utf8(mod.Folder))) {
		Remove_All(unpack);
		error = L"Could not write in " + stage + L".";
		return ResultType::Failed;
	}
	setup::FileFailureType failure;
	if (setup::Is_Directory(target) && !setup::Move_Folder(target, stage + OldFolder, setup::FileRetryMs, false, failure)) {
		Remove_All(unpack);
		error = L"Could not move the installed " + mod.Name + L" aside. " + setup::Failure_Text(failure) + L" Is a file in it open?";
		return ResultType::Failed;
	}
	// A folder that cannot be renamed is copied, and a stop halfway leaves part of the mod in place. The note says so until it is whole.
	bool const noted = Write_To_Disk(stage + PlacingNote, "");
	if (!noted || !setup::Move_Folder(root, target, setup::FileRetryMs, true, failure)) {
		setup::FileFailureType const reported = failure;
		bool const restored = Restore_Old_Folder(stage, target);
		Remove_All(unpack);
		error = L"Could not put " + mod.Name + L" in " + places.Mods + L". " + (noted ? setup::Failure_Text(reported) : std::wstring());
		if (!restored) {
			error += L" The copy you had is in " + stage + OldFolder + L" and is put back at the next start.";
		}
		return ResultType::Failed;
	}
	DeleteFileW((stage + PlacingNote).c_str());
	Remove_All(stage + OldFolder);
	return ResultType::Done;
}


// Copies a mod folder the player chose into the empty folder `to`, failing past the size limit. Links and
// anything that is neither a file nor a folder are skipped. When keep_going returns false (checked per entry)
// the copy stops with an empty error.
static bool Copy_Mod_Folder(ModType const & mod, fs::path const & from, fs::path const & to, std::uint64_t limit, std::wstring & error, ContinueType const & keep_going)
{
	std::error_code failed;
	std::uint64_t total = 0;
	std::vector<std::wstring> left_out;
	for (fs::recursive_directory_iterator it(from, failed), end; !failed && it != end; it.increment(failed)) {
		fs::directory_entry const & entry = *it;
		if (keep_going && !keep_going(total, 0)) {
			return false;
		}
		fs::path const target = to / fs::relative(entry.path(), from);
		if (entry.is_symlink(failed)) {
			continue;
		}
		if (entry.is_directory(failed)) {
			if (!mod.Root.has_value()) {
				fs::create_directories(target, failed);
			}
		} else if (entry.is_regular_file(failed)) {
			// Files that are not the mod's are not even copied. The exact filter runs on the mod root afterwards.
			fs::path const below = fs::relative(entry.path(), from);
			if (!Is_Wanted(mod, below.generic_wstring())) {
				left_out.push_back(below.wstring());
				continue;
			}
			total += entry.file_size(failed);
			if (total > limit) {
				error = L"The folder holds more than " + Download_Size_Text(limit) + L".";
				return false;
			}
			fs::create_directories(target.parent_path(), failed);
			// Not fs::copy_file: it needs CopyFile2, which Wine 9.0 lacks and ends the game over.
			setup::FileFailureType failure;
			if (!setup::Copy_File(entry.path().wstring(), target.wstring(), setup::FileRetryMs, failure)) {
				failed.assign(static_cast<int>(failure.Error), std::system_category());
			}
		}
	}
	if (failed) {
		error = L"Could not copy " + from.wstring() + L".";
		return false;
	}
	if (!left_out.empty()) {
		setup::Log_Line(L"Did not copy " + std::to_wstring(left_out.size()) + L" files of " + from.wstring() + L" that are not part of " + mod.Name + L".");
		for (std::wstring const & name : left_out) {
			setup::Log_Line(L"  skipped " + name);
		}
	}
	return true;
}


// A keep-going test for a long step: reports the stage at most once per megabyte and stops when the install is cancelled.
static ContinueType Progress_Gate(InstallOptionsType const & options, wchar_t const * stage)
{
	return [&options, stage, reported = std::uint64_t(0)](std::uint64_t done, std::uint64_t total) mutable {
		if (options.Progress && (done < reported || done - reported >= (1u << 20))) {
			reported = done;
			options.Progress(stage, done, total);
		}
		return !(options.Cancelled && options.Cancelled());
	};
}


static std::wstring Old_Copy_Stuck_Text(ModType const & mod, std::wstring const & stage)
{
	return L"Could not put back the copy of " + mod.Name + L" that an earlier install left in " + stage + OldFolder + L". Is a file in it or in the mod's folder open?";
}


static ResultType Install_Mod_From_Path_Steps(ModType const & mod, PlacesType const & places, std::wstring const & path, InstallOptionsType const & options, std::wstring & error)
{
	error.clear();
	auto const progress = [&options](wchar_t const * stage) {
		if (options.Progress) {
			options.Progress(stage, 0, 0);
		}
	};
	if (!Single_Folder_Name(mod.Folder)) {
		error = mod.Name + L" has no folder name in the data file.";
		return ResultType::Failed;
	}

	bool const is_folder = setup::Is_Directory(path);
	if (!is_folder && !setup::Is_File(path)) {
		error = L"Could not find " + path + L".";
		return ResultType::Failed;
	}
	std::error_code made;
	if (is_folder && fs::equivalent(fs::path(path), fs::path(places.Mods) / mod.Folder, made)) {
		error = L"That folder is already the installed " + mod.Name + L".";
		return ResultType::Failed;
	}

	std::wstring const stage = places.Mods + L"\\" + DownloadFolder + L"\\" + Sanitize(mod.Id) + FileStageSuffix;
	std::wstring const unpack = stage + L"\\unpack";
	if (!Restore_Old_Folder(stage, places.Mods + L"\\" + mod.Folder)) {
		error = Old_Copy_Stuck_Text(mod, stage);
		return ResultType::Failed;
	}
	Remove_All(stage);
	fs::create_directories(fs::path(unpack), made);
	if (made) {
		error = L"Could not make " + stage + L".";
		return ResultType::Failed;
	}

	wchar_t const * const stage_name = is_folder ? L"Copying" : L"Unpacking";
	progress(stage_name);
	auto const keep_going = Progress_Gate(options, stage_name);
	bool const unpacked = is_folder
		? Copy_Mod_Folder(mod, fs::path(path), fs::path(unpack), mod.UnpackedLimit != 0 ? mod.UnpackedLimit : DefaultUnpackedLimit, error, keep_going)
		: Extract_Zip(path, unpack, mod.UnpackedLimit, error, keep_going, [&mod](std::wstring const & relative) { return Is_Wanted(mod, relative); });
	if (!unpacked) {
		Remove_All(stage);
		return error.empty() && options.Cancelled && options.Cancelled() ? ResultType::Cancelled : ResultType::Failed;
	}
	if (options.Cancelled && options.Cancelled()) {
		Remove_All(stage);
		return ResultType::Cancelled;
	}

	bool const add = options.Add && setup::Is_Directory(places.Mods + L"\\" + mod.Folder);
	ResultType const swapped = Swap_In_Unpacked(mod, places, stage, true, error, add);
	if (swapped != ResultType::Done && setup::Is_Directory(stage + OldFolder)) {
		return swapped;
	}
	Remove_All(stage);
	std::error_code ignored;
	fs::remove(fs::path(places.Mods) / DownloadFolder, ignored);
	return swapped;
}


static ResultType Install_Mod_Steps(ModType const & mod, PlacesType const & places, InstallOptionsType const & options, std::wstring & error)
{
	error.clear();
	auto const cancelled = [&options]() { return options.Cancelled && options.Cancelled(); };
	auto const stage_line = [&options](wchar_t const * stage, std::uint64_t done, std::uint64_t total) {
		if (options.Progress) {
			options.Progress(stage, done, total);
		}
	};

	if (mod.Url.empty() || mod.Size == 0 || mod.Sha256.empty() || !Single_Folder_Name(mod.Folder)) {
		error = mod.Name + L" has no download.";
		return ResultType::Failed;
	}

	// Staged inside the Mods folder, on the volume the mod is swapped into and where the install can write.
	std::wstring const stage = places.Mods + L"\\" + DownloadFolder + L"\\" + Sanitize(mod.Id);
	std::wstring const part = stage + L"\\package.part";
	std::wstring const archive = stage + L"\\package.zip";
	std::wstring const unpack = stage + L"\\unpack";
	std::wstring const target = places.Mods + L"\\" + mod.Folder;

	std::error_code made;
	fs::create_directories(fs::path(stage), made);
	if (made) {
		error = L"Could not make " + stage + L".";
		return ResultType::Failed;
	}
	Remove_All(unpack);

	// What an install that died left is undone before anything else.
	if (!Restore_Old_Folder(stage, target)) {
		error = Old_Copy_Stuck_Text(mod, stage);
		return ResultType::Failed;
	}

	// A part or archive kept from an earlier try only counts for the same download.
	std::wstring const key_file = stage + L"\\package.key";
	std::string const key = Wide_To_Utf8(mod.Url) + "\n" + std::to_string(mod.Size) + "\n" + mod.Sha256 + "\n";
	std::string kept;
	{
		std::ifstream file{fs::path(key_file), std::ios::binary};
		kept.assign((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
	}
	if (kept != key) {
		DeleteFileW(part.c_str());
		DeleteFileW(archive.c_str());
		std::ofstream file{fs::path(key_file), std::ios::binary | std::ios::trunc};
		file << key;
		if (!file) {
			error = L"Could not write in " + stage + L".";
			return ResultType::Failed;
		}
	}

	// A finished download from an earlier try is reused after its checks below.
	if (!setup::Is_File(archive)) {
		if (Size_Of(part) > mod.Size) {
			DeleteFileW(part.c_str());
		}

		bool got = Size_Of(part) == mod.Size;
		for (unsigned attempt = 1; !got && attempt <= std::max(1u, options.Tries); attempt++) {
			DownloadOptionsType download;
			download.Limit = mod.Size;
			download.Resume = true;
			download.TotalMs = 6 * 60 * 60 * 1000;
			download.Cancelled = options.Cancelled;

			got = Download_To_File(mod.Url, part, download, [&stage_line](std::uint64_t done, std::uint64_t total) {
				stage_line(L"Downloading", done, total);
			}, error);
			if (!got && cancelled()) {
				error.clear();
				return ResultType::Cancelled;
			}
		}
		if (!got) {
			return ResultType::Failed;
		}

		if (Size_Of(part) != mod.Size) {
			DeleteFileW(part.c_str());
			error = L"The download is not the size the data file gives.";
			return ResultType::Failed;
		}
		setup::FileFailureType keep_failure;
		if (!setup::Move_File(part, archive, true, setup::FileRetryMs, keep_failure)) {
			error = L"Could not keep the download in " + stage + L". " + setup::Failure_Text(keep_failure);
			return ResultType::Failed;
		}
	}

	stage_line(L"Checking", 0, 0);
	std::string digest;
	// Reports a stage at most once per megabyte, which also lets the window handle a click on Cancel.
	auto const keep_going = [&cancelled, &stage_line](wchar_t const * stage_name) {
		return [&cancelled, &stage_line, stage_name, reported = std::uint64_t(0)](std::uint64_t done, std::uint64_t total) mutable {
			if (done < reported || done - reported >= (1u << 20)) {
				reported = done;
				stage_line(stage_name, done, total);
			}
			return !cancelled();
		};
	};
	if (!Sha256_File(archive, digest, error, keep_going(L"Checking"))) {
		return cancelled() ? ResultType::Cancelled : ResultType::Failed;
	}
	if (digest != mod.Sha256) {
		DeleteFileW(archive.c_str());
		error = L"The download does not match its checksum, so it was discarded.";
		return ResultType::Failed;
	}
	if (cancelled()) {
		return ResultType::Cancelled;
	}

	stage_line(L"Unpacking", 0, 0);
	fs::create_directories(fs::path(unpack), made);
	if (!Extract_Zip(archive, unpack, mod.UnpackedLimit, error, keep_going(L"Unpacking"))) {
		Remove_All(unpack);
		return error.empty() && cancelled() ? ResultType::Cancelled : ResultType::Failed;
	}
	if (cancelled()) {
		Remove_All(unpack);
		return ResultType::Cancelled;
	}

	ResultType const swapped = Swap_In_Unpacked(mod, places, stage, false, error);
	if (swapped != ResultType::Done) {
		return swapped;
	}

	Remove_All(stage);
	std::error_code ignored;
	fs::remove(fs::path(places.Mods) / DownloadFolder, ignored);
	return ResultType::Done;
}


std::vector<std::wstring> Describe(DataType const & data, PlacesType const & places, std::vector<FoundSourceType> const & sources)
{
	std::vector<std::wstring> lines;
	lines.push_back(L"Content folder " + places.Install + L", data folder " + places.Data + L", mods " + places.Mods + L".");

	for (PackageStatusType const & status : Package_States(data, places)) {
		std::wstring line = L"  Package " + status.Package->Id + L": " + State_Text(status.State) + (status.Package->Required ? L" (required)" : L"");
		for (std::wstring const & name : status.MissingFiles) {
			line += L" missing " + name;
		}
		lines.push_back(line);
	}
	for (FoundSourceType const & source : sources) {
		Describe_Offer(lines, source);
	}
	for (ModStatusType const & status : Mod_States(data, places)) {
		std::wstring line = L"  Mod " + status.Mod->Id + L": " + (status.State == StateType::Missing ? L"Not installed" : State_Text(status.State));
		if (!status.InstalledVersion.empty()) {
			line += L" version " + status.InstalledVersion;
		}
		for (std::wstring const & need : status.MissingNeeds) {
			line += L"; needs " + need;
		}
		line += !status.Mod->Url.empty() ? L"; download available" : Mod_Page(*status.Mod).empty() ? L"; no download, no page (install from file)" : L"; no download (opens its page; install from file)";
		lines.push_back(line);
	}
	for (std::wstring const & warning : data.Warnings) {
		lines.push_back(L"  Warning: " + warning);
	}
	return lines;
}


std::vector<std::wstring> Identify_Lines(DataType const & data, std::wstring const & folder)
{
	std::vector<std::wstring> lines;
	SourceDefType generic;
	for (SourceDefType const & def : data.Sources) {
		for (std::wstring const & sub : def.SubFolders) {
			generic.SubFolders.push_back(sub);
		}
	}

	std::vector<OfferType> offers;
	Collect_Offers(data, Search_Folders(generic, setup::Normalize_Path(folder)), offers);
	for (OfferType const & offer : offers) {
		for (auto const & file : offer.Files) {
			std::string digest;
			std::wstring problem;
			if (Sha256_File(file.first, digest, problem)) {
				lines.push_back(L"Id=" + file.second + L"," + std::to_wstring(Size_Of(file.first)) + L"," + Utf8_To_Wide(digest));
			}
		}
	}
	return lines;
}


wchar_t const * State_Text(StateType state)
{
	switch (state) {
		case StateType::Installed:
			return L"Installed";
		case StateType::UpdateAvailable:
			return L"Update available";
		case StateType::Missing:
			break;
	}
	return L"Missing";
}


WorkerType::WorkerType(WorkType work)
{
	Thread = std::thread([this, work = std::move(work)]() {
		work([this]() { return CancelRequested.load(); },
			[this](std::wstring const & stage, std::uint64_t done, std::uint64_t total) {
				std::lock_guard<std::mutex> const guard(Lock);
				Stage = stage;
				Done = done;
				Total = total;
				HasProgress = true;
			});
		IsFinished = true;
	});
}


WorkerType::~WorkerType()
{
	Join();
}


void WorkerType::Cancel(void)
{
	CancelRequested = true;
}


bool WorkerType::Finished(void) const
{
	return IsFinished.load();
}


bool WorkerType::Take_Progress(std::wstring & stage, std::uint64_t & done, std::uint64_t & total)
{
	std::lock_guard<std::mutex> const guard(Lock);
	if (!HasProgress) {
		return false;
	}
	stage = Stage;
	done = Done;
	total = Total;
	HasProgress = false;
	return true;
}


void WorkerType::Join(void)
{
	if (Thread.joinable()) {
		Thread.join();
	}
}


// Runs one mod install with the pre-flight check and the install log around it: every failure is written to
// <install>\Logs\install-<date>.log and its message names that log.
static ResultType Logged_Install(ModType const & mod, PlacesType const & places, std::uint64_t needed, std::wstring const & source, std::wstring & error, std::function<ResultType()> const & run)
{
	setup::Log_Open(places.Install, L"mod install " + mod.Name);
	setup::Log_Line(L"Installing " + mod.Name + L" into " + places.Mods + (source.empty() ? std::wstring() : L" from " + source));

	setup::PreflightType check;
	check.Folder = places.Mods;
	check.NeededBytes = needed;
	check.LongestName = 100;
	check.CheckRunning = false;
	if (!source.empty() && setup::Is_File(source)) {
		check.Sources.push_back(source);
	}
	std::vector<std::wstring> const problems = setup::Preflight_Check(check);
	if (!problems.empty()) {
		error = setup::Preflight_Text(problems) + setup::Log_Pointer();
		return ResultType::Failed;
	}

	ResultType const result = run();
	std::error_code ignored;
	fs::remove(fs::path(places.Mods) / DownloadFolder, ignored);
	if (result == ResultType::Failed) {
		setup::Log_Line(L"Failed: " + error);
		error += setup::Log_Pointer();
	} else {
		setup::Log_Line(result == ResultType::Done ? L"Installed " + mod.Name : L"Canceled");
	}
	return result;
}


ResultType Install_Mod(ModType const & mod, PlacesType const & places, InstallOptionsType const & options, std::wstring & error)
{
	return Logged_Install(mod, places, mod.Size * 3, std::wstring(), error, [&]() { return Install_Mod_Steps(mod, places, options, error); });
}


ResultType Install_Mod_From_Path(ModType const & mod, PlacesType const & places, std::wstring const & path, InstallOptionsType const & options, std::wstring & error)
{
	return Logged_Install(mod, places, 0, path, error, [&]() { return Install_Mod_From_Path_Steps(mod, places, path, options, error); });
}


// The files near the top of a zip or folder, as relative paths with /, and the text of the first mod.ini that counts.
struct ListingType
{
	std::vector<std::wstring> Files;
	std::map<std::wstring, std::string> Manifests;
};


static bool Is_Manifest(fs::path const & relative)
{
	return Same_Text(relative.filename().wstring(), L"mod.ini") && std::distance(relative.begin(), relative.end()) <= 2;
}


static bool List_Zip(std::wstring const & path, ListingType & listing, std::wstring & error)
{
	FILE * source = nullptr;
	if (_wfopen_s(&source, path.c_str(), L"rb") != 0 || source == nullptr) {
		error = L"Could not open " + path + L".";
		return false;
	}
	mz_zip_archive zip{};
	if (!mz_zip_reader_init_cfile(&zip, source, 0, 0)) {
		fclose(source);
		error = L"That file is not a zip file. Unpack it first, then use the folder.";
		return false;
	}
	for (mz_uint index = 0; index < mz_zip_reader_get_num_files(&zip); index++) {
		mz_zip_archive_file_stat stat{};
		if (!mz_zip_reader_file_stat(&zip, index, &stat) || mz_zip_reader_is_file_a_directory(&zip, index)) {
			continue;
		}
		fs::path const relative = Safe_Entry_Path(stat.m_filename);
		if (relative.empty()) {
			continue;
		}
		listing.Files.push_back(relative.generic_wstring());
		if (Is_Manifest(relative) && stat.m_uncomp_size <= ManifestLimit) {
			std::string text(static_cast<std::size_t>(stat.m_uncomp_size), '\0');
			if (text.empty() || mz_zip_reader_extract_to_mem(&zip, index, text.data(), text.size(), 0)) {
				listing.Manifests[relative.generic_wstring()] = text;
			}
		}
	}
	mz_zip_reader_end(&zip);
	fclose(source);
	return true;
}


static void List_Folder(std::wstring const & path, ListingType & listing)
{
	std::error_code failed;
	for (fs::recursive_directory_iterator it(fs::path(path), failed), end; !failed && it != end; it.increment(failed)) {
		if (it.depth() >= MarkerDepth) {
			it.disable_recursion_pending();
		}
		std::error_code ignored;
		if (!it->is_regular_file(ignored)) {
			continue;
		}
		fs::path const relative = fs::relative(it->path(), fs::path(path), ignored);
		listing.Files.push_back(relative.generic_wstring());
		if (Is_Manifest(relative) && it->file_size(ignored) <= ManifestLimit) {
			std::ifstream file(it->path(), std::ios::binary);
			listing.Manifests[relative.generic_wstring()] = std::string((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
		}
	}
}


static bool Holds_Marker(ModType const & mod, ListingType const & listing)
{
	if (mod.Manifest.empty()) {
		return false;
	}
	for (std::wstring const & name : listing.Files) {
		if (std::count(name.begin(), name.end(), L'/') > MarkerDepth) {
			continue;
		}
		std::wstring const file = fs::path(name).filename().wstring();
		for (std::wstring const & marker : mod.Markers) {
			if (Same_Text(file, marker)) {
				return true;
			}
		}
	}
	return false;
}


/// <summary>
/// Works out which mod a chosen zip or folder holds. A mod of the data file is known by its marker files; any other
/// needs a mod.ini at the top or in the single top folder, and takes its Mods folder name from that folder or the zip.
/// </summary>
bool Identify_Mod(DataType const & data, std::wstring const & path, std::wstring const & preferred, ModType & mod, std::wstring & error)
{
	error.clear();
	bool const is_folder = setup::Is_Directory(path);
	ListingType listing;
	if (is_folder) {
		List_Folder(path, listing);
	} else if (!setup::Is_File(path)) {
		error = L"Could not find " + path + L".";
		return false;
	} else if (!List_Zip(path, listing, error)) {
		return false;
	}

	ModType const * known = nullptr;
	for (ModType const & candidate : data.Mods) {
		if (Holds_Marker(candidate, listing) && (known == nullptr || Same_Text(candidate.Id, preferred))) {
			known = &candidate;
		}
	}
	if (known != nullptr) {
		mod = *known;
		return true;
	}

	std::wstring top;
	bool single = !listing.Files.empty();
	for (std::wstring const & name : listing.Files) {
		std::size_t const slash = name.find(L'/');
		std::wstring const first = slash == std::wstring::npos ? std::wstring() : name.substr(0, slash);
		single = single && !first.empty() && (top.empty() || Same_Text(top, first));
		top = first;
	}

	std::string const * manifest = nullptr;
	for (auto const & entry : listing.Manifests) {
		bool const at_top = entry.first.find(L'/') == std::wstring::npos;
		if (at_top || (single && manifest == nullptr)) {
			manifest = &entry.second;
		}
	}
	if (manifest == nullptr) {
		error = L"That does not look like a mod: there is no mod.ini at its top, and it is not a mod OpenYR knows. For a patch or music pack, install the full mod first.";
		return false;
	}

	fs::path const chosen = setup::Normalize_Path(path);
	std::wstring folder = single ? top : is_folder ? chosen.filename().wstring() : chosen.stem().wstring();
	// Mods= separates its names with commas, and a semicolon starts a comment there.
	std::replace_if(folder.begin(), folder.end(), [](wchar_t c) { return c == L',' || c == L';'; }, L'_');
	folder = Trim(folder);
	if (!Single_Folder_Name(folder)) {
		error = L"The folder of the mod has no usable name.";
		return false;
	}

	mod = ModType();
	mod.Id = folder;
	mod.Folder = folder;
	std::wstring name;
	mod.Name = Ini_Value(Ansi_To_Wide(*manifest), L"Mod", L"Name", name) && !name.empty() ? name : folder;
	return true;
}


bool Identify_Addition(DataType const & data, PlacesType const & places, std::wstring const & path, std::wstring const & preferred, ModType & mod)
{
	ListingType listing;
	std::wstring error;
	if (setup::Is_Directory(path)) {
		List_Folder(path, listing);
	} else if (!setup::Is_File(path) || !List_Zip(path, listing, error)) {
		return false;
	}

	ModType const * best = nullptr;
	std::ptrdiff_t most = 0;
	for (ModType const & candidate : data.Mods) {
		if (candidate.Files.empty() || !setup::Is_Directory(places.Mods + L"\\" + candidate.Folder)) {
			continue;
		}
		std::ptrdiff_t const count = std::count_if(listing.Files.begin(), listing.Files.end(), [&candidate](std::wstring const & name) {
			return setup::Path_Matches_Below(candidate.Files, name);
		});
		if (count > most || (count != 0 && count == most && Same_Text(candidate.Id, preferred))) {
			best = &candidate;
			most = count;
		}
	}
	if (best == nullptr) {
		return false;
	}
	mod = *best;
	return true;
}


bool Recover_Mod_Installs(DataType const & data, PlacesType const & places)
{
	std::wstring const root = places.Mods + L"\\" + DownloadFolder;
	if (!setup::Is_Directory(root)) {
		return false;
	}

	std::vector<std::wstring> stages;
	std::error_code walk;
	for (fs::directory_iterator it(fs::path(root), walk), end; !walk && it != end; it.increment(walk)) {
		if (it->is_directory(walk)) {
			stages.push_back(it->path().filename().wstring());
		}
	}

	bool recovered = false;
	for (std::wstring const & name : stages) {
		recovered = true;
		std::wstring const stage = root + L"\\" + name;
		bool const of_file = name.ends_with(FileStageSuffix);
		std::wstring const id = of_file ? name.substr(0, name.size() - std::size(FileStageSuffix) + 1) : name;

		// The folder the install noted, or for one of an older build the folder of the mod with this ID.
		std::string noted;
		std::ifstream file{fs::path(stage + TargetNote), std::ios::binary};
		noted.assign((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
		file.close();
		std::wstring folder = Utf8_To_Wide(noted);
		if (folder.empty()) {
			auto const mod = std::find_if(data.Mods.begin(), data.Mods.end(), [&id](ModType const & each) { return Sanitize(each.Id) == id; });
			folder = mod != data.Mods.end() ? mod->Folder : id;
		}

		if (Single_Folder_Name(folder) && !Restore_Old_Folder(stage, places.Mods + L"\\" + folder)) {
			continue;
		}
		Remove_All(stage + L"\\unpack");
		if (of_file && !setup::Is_Directory(stage + OldFolder)) {
			Remove_All(stage);
		}
	}

	// Only an empty folder goes; a download kept for a retry stays.
	std::error_code ignored;
	fs::remove(fs::path(root), ignored);
	return recovered;
}


}
