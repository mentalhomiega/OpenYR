/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "launcher_core.h"

#include <bcrypt.h>
#include <sddl.h>
#include <winhttp.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <cwctype>
#include <new>
#include <utility>

namespace launcher {
namespace {

constexpr int MaxJsonDepth = 64;

// A release object with many assets holds a few thousand values; the feed limit alone would allow half a million.
constexpr std::size_t MaxJsonValues = 100000;


void Append_Utf8(std::string & out, unsigned long code)
{
	if (code < 0x80) {
		out += static_cast<char>(code);
	} else if (code < 0x800) {
		out += static_cast<char>(0xC0 | (code >> 6));
		out += static_cast<char>(0x80 | (code & 0x3F));
	} else if (code < 0x10000) {
		out += static_cast<char>(0xE0 | (code >> 12));
		out += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
		out += static_cast<char>(0x80 | (code & 0x3F));
	} else {
		out += static_cast<char>(0xF0 | (code >> 18));
		out += static_cast<char>(0x80 | ((code >> 12) & 0x3F));
		out += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
		out += static_cast<char>(0x80 | (code & 0x3F));
	}
}


bool Hex_Value(char character, unsigned & value)
{
	if (character >= '0' && character <= '9') {
		value = static_cast<unsigned>(character - '0');
	} else if (character >= 'a' && character <= 'f') {
		value = static_cast<unsigned>(character - 'a' + 10);
	} else if (character >= 'A' && character <= 'F') {
		value = static_cast<unsigned>(character - 'A' + 10);
	} else {
		return false;
	}
	return true;
}


bool Parse_Hex4(std::string const & text, std::size_t at, unsigned & code)
{
	if (at + 4 > text.size()) {
		return false;
	}

	code = 0;
	for (std::size_t index = 0; index < 4; index++) {
		unsigned digit = 0;
		if (!Hex_Value(text[at + index], digit)) {
			return false;
		}
		code = (code << 4) | digit;
	}
	return true;
}


void Skip_Space(std::string const & text, std::size_t & at)
{
	while (at < text.size() && (text[at] == ' ' || text[at] == '\t' || text[at] == '\r' || text[at] == '\n')) {
		at++;
	}
}


bool Parse_String(std::string const & text, std::size_t & at, std::string & out, std::string & error)
{
	at++;
	while (at < text.size()) {
		char const character = text[at];
		if (character == '"') {
			at++;
			return true;
		}
		if (static_cast<unsigned char>(character) < 0x20) {
			error = "a control character inside a string";
			return false;
		}
		if (character != '\\') {
			out += character;
			at++;
			continue;
		}

		if (at + 1 >= text.size()) {
			break;
		}
		char const escape = text[at + 1];
		at += 2;
		switch (escape) {
			case '"': out += '"'; break;
			case '\\': out += '\\'; break;
			case '/': out += '/'; break;
			case 'b': out += '\b'; break;
			case 'f': out += '\f'; break;
			case 'n': out += '\n'; break;
			case 'r': out += '\r'; break;
			case 't': out += '\t'; break;

			case 'u': {
				unsigned code = 0;
				if (!Parse_Hex4(text, at, code)) {
					error = "a bad \\u escape";
					return false;
				}
				at += 4;

				// A high surrogate joins the low surrogate that follows it; a lone one is replaced.
				if (code >= 0xDC00 && code <= 0xDFFF) {
					code = 0xFFFD;
				} else if (code >= 0xD800 && code <= 0xDBFF) {
					unsigned low = 0;
					if (at + 6 <= text.size() && text[at] == '\\' && text[at + 1] == 'u' && Parse_Hex4(text, at + 2, low) && low >= 0xDC00 && low <= 0xDFFF) {
						code = 0x10000 + ((code - 0xD800) << 10) + (low - 0xDC00);
						at += 6;
					} else {
						code = 0xFFFD;
					}
				}
				Append_Utf8(out, code);
				break;
			}

			default:
				error = "a bad escape";
				return false;
		}
	}

	error = "a string that is not closed";
	return false;
}


bool Parse_Value(std::string const & text, std::size_t & at, int depth, std::size_t & nodes, JsonValueType & value, std::string & error);


bool Parse_Array(std::string const & text, std::size_t & at, int depth, std::size_t & nodes, JsonValueType & value, std::string & error)
{
	value.Kind = JsonValueType::KindType::Array;
	at++;
	Skip_Space(text, at);
	if (at < text.size() && text[at] == ']') {
		at++;
		return true;
	}

	while (true) {
		JsonValueType item;
		if (!Parse_Value(text, at, depth + 1, nodes, item, error)) {
			return false;
		}
		value.Items.push_back(std::move(item));

		Skip_Space(text, at);
		if (at < text.size() && text[at] == ',') {
			at++;
			continue;
		}
		if (at < text.size() && text[at] == ']') {
			at++;
			return true;
		}
		error = "a missing comma or ] in an array";
		return false;
	}
}


bool Parse_Object(std::string const & text, std::size_t & at, int depth, std::size_t & nodes, JsonValueType & value, std::string & error)
{
	value.Kind = JsonValueType::KindType::Object;
	at++;
	Skip_Space(text, at);
	if (at < text.size() && text[at] == '}') {
		at++;
		return true;
	}

	while (true) {
		Skip_Space(text, at);
		if (at >= text.size() || text[at] != '"') {
			error = "an object key that is not a string";
			return false;
		}

		std::string key;
		if (!Parse_String(text, at, key, error)) {
			return false;
		}

		Skip_Space(text, at);
		if (at >= text.size() || text[at] != ':') {
			error = "a missing colon after a key";
			return false;
		}
		at++;

		JsonValueType member;
		if (!Parse_Value(text, at, depth + 1, nodes, member, error)) {
			return false;
		}
		value.Keys.push_back(key);
		value.Values.push_back(std::move(member));

		Skip_Space(text, at);
		if (at < text.size() && text[at] == ',') {
			at++;
			continue;
		}
		if (at < text.size() && text[at] == '}') {
			at++;
			return true;
		}
		error = "a missing comma or } in an object";
		return false;
	}
}


bool Parse_Literal(std::string const & text, std::size_t & at, char const * word)
{
	std::size_t const length = std::strlen(word);
	if (text.compare(at, length, word) != 0) {
		return false;
	}
	at += length;
	return true;
}


bool Parse_Value(std::string const & text, std::size_t & at, int depth, std::size_t & nodes, JsonValueType & value, std::string & error)
{
	if (depth > MaxJsonDepth) {
		error = "the document nests too deeply";
		return false;
	}

	if (++nodes > MaxJsonValues) {
		error = "the document holds too many values";
		return false;
	}

	Skip_Space(text, at);
	if (at >= text.size()) {
		error = "the document ends too early";
		return false;
	}

	char const first = text[at];
	if (first == '{') {
		return Parse_Object(text, at, depth, nodes, value, error);
	}
	if (first == '[') {
		return Parse_Array(text, at, depth, nodes, value, error);
	}
	if (first == '"') {
		value.Kind = JsonValueType::KindType::String;
		return Parse_String(text, at, value.String, error);
	}
	if (Parse_Literal(text, at, "true")) {
		value.Kind = JsonValueType::KindType::Bool;
		value.Bool = true;
		return true;
	}
	if (Parse_Literal(text, at, "false")) {
		value.Kind = JsonValueType::KindType::Bool;
		value.Bool = false;
		return true;
	}
	if (Parse_Literal(text, at, "null")) {
		value.Kind = JsonValueType::KindType::Null;
		return true;
	}

	if (first == '-' || (first >= '0' && first <= '9')) {
		std::size_t end = at;
		while (end < text.size() && std::strchr("+-.eE0123456789", text[end]) != nullptr) {
			end++;
		}
		std::string const number = text.substr(at, end - at);
		char * stop = nullptr;
		value.Number = std::strtod(number.c_str(), &stop);
		if (stop == nullptr || *stop != '\0') {
			error = "a bad number";
			return false;
		}
		value.Kind = JsonValueType::KindType::Number;
		at = end;
		return true;
	}

	error = "an unexpected character";
	return false;
}


bool String_Member(JsonValueType const & object, char const * key, std::wstring & value)
{
	JsonValueType const * found = object.Find(key);
	if (found == nullptr || found->Kind != JsonValueType::KindType::String) {
		return false;
	}
	value = Utf8_To_Wide(found->String);
	return true;
}


bool Bool_Member(JsonValueType const & object, char const * key)
{
	JsonValueType const * found = object.Find(key);
	return found != nullptr && found->Kind == JsonValueType::KindType::Bool && found->Bool;
}


// Windows folder names and URLs compare without regard to case.
bool Same_Text(std::wstring const & left, std::wstring const & right)
{
	return _wcsicmp(left.c_str(), right.c_str()) == 0;
}


// Lower-case copy of a wide string, for keys and section names.
std::wstring Lower_Wide(std::wstring text)
{
	for (wchar_t & character : text) {
		character = static_cast<wchar_t>(std::towlower(character));
	}
	return text;
}


std::wstring Trim_Wide(std::wstring const & text)
{
	std::wstring::size_type first = text.find_first_not_of(L" \t\r\n");
	if (first == std::wstring::npos) {
		return std::wstring();
	}
	std::wstring::size_type last = text.find_last_not_of(L" \t\r\n");
	return text.substr(first, last - first + 1);
}

}


namespace {

// Reads the digits from index to the end or to a dot, at most 1000000, and moves index past them.
bool Read_Number(std::wstring const & name, std::wstring::size_type & index, unsigned & value)
{
	std::wstring::size_type const start = index;
	unsigned long total = 0;
	while (index < name.size() && name[index] >= L'0' && name[index] <= L'9') {
		total = total * 10 + static_cast<unsigned long>(name[index] - L'0');
		if (total > 1000000ul) {
			return false;
		}
		index++;
	}
	value = static_cast<unsigned>(total);
	return index > start;
}

}


bool Parse_Beta(std::wstring const & name, BetaVersionType & version)
{
	if (name.size() < 5 || _wcsnicmp(name.c_str(), L"beta", 4) != 0) {
		return false;
	}

	BetaVersionType parsed;
	std::wstring::size_type index = 4;
	if (!Read_Number(name, index, parsed.Major)) {
		return false;
	}
	if (index < name.size()) {
		if (name[index] != L'.') {
			return false;
		}
		index++;
		if (!Read_Number(name, index, parsed.Hotfix) || index != name.size() || parsed.Hotfix == 0) {
			return false;
		}
	}

	version = parsed;
	return true;
}


std::wstring Beta_Label(BetaVersionType const & version)
{
	std::wstring label = L"Beta " + std::to_wstring(version.Major);
	if (version.Hotfix != 0) {
		label += L"." + std::to_wstring(version.Hotfix);
	}
	return label;
}


JsonValueType const * JsonValueType::Find(char const * key) const
{
	for (std::size_t index = 0; index < Keys.size(); index++) {
		if (Keys[index] == key) {
			return &Values[index];
		}
	}
	return nullptr;
}


bool Json_Parse(std::string const & text, JsonValueType & value, std::string & error)
{
	std::size_t at = 0;
	if (text.compare(0, 3, "\xEF\xBB\xBF") == 0) {
		at = 3;
	}

	value = JsonValueType();
	std::size_t nodes = 0;
	try {
		if (!Parse_Value(text, at, 0, nodes, value, error)) {
			return false;
		}
	} catch (std::bad_alloc const &) {
		error = "there is not enough memory to read the document";
		return false;
	}

	Skip_Space(text, at);
	if (at != text.size()) {
		error = "text after the document";
		return false;
	}
	return true;
}


namespace {

bool Release_From_Json(JsonValueType const & root, ReleaseType & release, std::wstring & error)
{
	if (root.Kind != JsonValueType::KindType::Object || !String_Member(root, "tag_name", release.Tag)) {
		error = L"The release feed has no tag_name.";
		return false;
	}

	release.Draft = Bool_Member(root, "draft");
	release.Prerelease = Bool_Member(root, "prerelease");
	release.Page.clear();
	String_Member(root, "html_url", release.Page);
	release.Assets.clear();

	JsonValueType const * assets = root.Find("assets");
	if (assets != nullptr && assets->Kind == JsonValueType::KindType::Array) {
		for (JsonValueType const & item : assets->Items) {
			AssetType asset;
			if (item.Kind == JsonValueType::KindType::Object && String_Member(item, "name", asset.Name) && String_Member(item, "browser_download_url", asset.Url)) {
				JsonValueType const * size = item.Find("size");
				if (size != nullptr && size->Kind == JsonValueType::KindType::Number && size->Number >= 0 && size->Number < 1e15) {
					asset.Size = static_cast<std::uint64_t>(size->Number);
				}
				release.Assets.push_back(asset);
			}
		}
	}

	return true;
}

}


bool Parse_Release(std::string const & json, ReleaseType & release, std::wstring & error)
{
	JsonValueType root;
	std::string why;
	if (!Json_Parse(json, root, why)) {
		error = L"The release feed is not JSON: " + Utf8_To_Wide(why) + L".";
		return false;
	}
	return Release_From_Json(root, release, error);
}


bool Parse_Releases(std::string const & json, std::vector<ReleaseType> & releases, std::wstring & error)
{
	JsonValueType root;
	std::string why;
	if (!Json_Parse(json, root, why)) {
		error = L"The release feed is not JSON: " + Utf8_To_Wide(why) + L".";
		return false;
	}

	releases.clear();
	if (root.Kind != JsonValueType::KindType::Array) {
		releases.resize(1);
		return Release_From_Json(root, releases[0], error);
	}

	for (JsonValueType const & item : root.Items) {
		ReleaseType release;
		std::wstring ignored;
		if (Release_From_Json(item, release, ignored)) {
			releases.push_back(release);
		}
	}
	if (releases.empty()) {
		error = L"The release feed lists no release.";
		return false;
	}
	return true;
}


bool Choose_Release_Assets(ReleaseType const & release, AssetType & setup, AssetType & checksum, std::wstring & error)
{
	std::wstring const setup_name = L"OpenYR-" + release.Tag + L"-Setup.exe";
	std::wstring const checksum_name = setup_name + L".sha256";

	bool found_setup = false;
	bool found_checksum = false;
	for (AssetType const & asset : release.Assets) {
		if (Same_Text(asset.Name, setup_name)) {
			setup = asset;
			found_setup = true;
		} else if (Same_Text(asset.Name, checksum_name)) {
			checksum = asset;
			found_checksum = true;
		}
	}

	if (!found_setup) {
		error = L"The release has no " + setup_name + L".";
	} else if (!found_checksum) {
		error = L"The release has no " + checksum_name + L", so the download cannot be checked.";
	}
	return found_setup && found_checksum;
}


std::wstring Files_Asset_Name(std::wstring const & tag)
{
	return L"OpenYR-" + tag + L"-files.json";
}


std::wstring Patch_Asset_Name(std::wstring const & tag, std::wstring const & installed)
{
	return L"OpenYR-" + tag + L"-patch-from-" + installed + L".zip";
}


unsigned File_List_Save_Revision(std::string const & json)
{
	JsonValueType root;
	std::string error;
	if (!Json_Parse(json, root, error) || root.Kind != JsonValueType::KindType::Object) {
		return 0;
	}
	JsonValueType const * saves = root.Find("saves");
	if (saves == nullptr || saves->Kind != JsonValueType::KindType::Number || saves->Number < 1 || saves->Number > 1000000) {
		return 0;
	}
	return static_cast<unsigned>(saves->Number);
}


std::wstring Download_Size_Text(std::uint64_t bytes)
{
	wchar_t text[32] = {};
	if (bytes >= 1024 * 1024) {
		// Whole numbers, because the game runs the x87 unit in chop mode and would print 3.0 for 3.1.
		std::uint64_t const tenths = (bytes * 10 + 512 * 1024) / (1024 * 1024);
		swprintf(text, 32, L"%u.%u MB", static_cast<unsigned>(tenths / 10), static_cast<unsigned>(tenths % 10));
	} else if (bytes >= 1024) {
		swprintf(text, 32, L"%u KB", static_cast<unsigned>((bytes + 1023) / 1024));
	} else {
		swprintf(text, 32, L"%u bytes", static_cast<unsigned>(bytes));
	}
	return text;
}


bool Parse_Checksum(std::string const & text, std::string & digest)
{
	std::size_t at = 0;
	if (text.compare(0, 3, "\xEF\xBB\xBF") == 0) {
		at = 3;
	}

	// Only tab, carriage return and line feed may be control characters.
	for (std::size_t index = at; index < text.size(); index++) {
		unsigned char const character = static_cast<unsigned char>(text[index]);
		if (character < 0x20 && character != '\t' && character != '\r' && character != '\n') {
			return false;
		}
	}

	while (at < text.size() && (text[at] == ' ' || text[at] == '\t' || text[at] == '\r' || text[at] == '\n')) {
		at++;
	}

	std::string token;
	while (at < text.size() && text[at] != ' ' && text[at] != '\t' && text[at] != '\r' && text[at] != '\n') {
		token += text[at];
		at++;
	}

	if (token.size() != 64) {
		return false;
	}

	// The rest of the digest's line may name the file, as sha256sum writes. Nothing but blank lines may follow it.
	std::size_t const line_end = text.find('\n', at);
	if (line_end != std::string::npos && text.find_first_not_of(" \t\r\n", line_end) != std::string::npos) {
		return false;
	}

	digest.clear();
	for (char character : token) {
		unsigned value = 0;
		if (!Hex_Value(character, value)) {
			return false;
		}
		digest += "0123456789abcdef"[value];
	}
	return true;
}


namespace {

// Finds the release's file list and its patch from the installed build. The patch is used when the
// feed's sizes show it saves enough; a feed without sizes does not limit it.
void Choose_Patch(ReleaseType const & release, std::wstring const & installed, unsigned patch_max_percent, UpdateType & update)
{
	std::wstring const files_name = Files_Asset_Name(release.Tag);
	std::wstring const patch_name = Patch_Asset_Name(release.Tag, installed);

	bool found_files = false;
	bool found_patch = false;
	for (AssetType const & asset : release.Assets) {
		if (Same_Text(asset.Name, files_name)) {
			update.Files = asset;
			found_files = true;
		} else if (Same_Text(asset.Name, patch_name)) {
			update.Patch = asset;
			found_patch = true;
		}
	}

	bool const small_enough = update.Setup.Size == 0 || update.Patch.Size == 0
		|| update.Patch.Size * 100 <= update.Setup.Size * patch_max_percent;
	update.UsePatch = found_files && found_patch && patch_max_percent > 0 && small_enough;
	update.DownloadBytes = update.UsePatch ? update.Patch.Size : update.Setup.Size;
}

}


UpdateType Decide_Update(std::wstring const & installed, ReleaseType const & release, unsigned patch_max_percent, bool offer_experimental)
{
	UpdateType update;

	if (!Parse_Beta(installed, update.Installed)) {
		update.Reason = L"The installed build \"" + installed + L"\" is not a beta, so no update is offered.";
		return update;
	}

	if (release.Draft) {
		update.Reason = L"The feed names a draft, which is not offered.";
		return update;
	}

	if (release.Prerelease && !offer_experimental) {
		update.Reason = L"The feed names a pre-release, and [Update] OfferExperimental is off.";
		return update;
	}

	if (!Parse_Beta(release.Tag, update.Offered)) {
		update.Reason = L"The feed's tag \"" + release.Tag + L"\" is not a beta name.";
		return update;
	}

	if (update.Offered <= update.Installed) {
		update.Reason = L"The feed names " + Beta_Label(update.Offered) + L", which is not newer than the " + Beta_Label(update.Installed) + L" installed.";
		return update;
	}

	std::wstring error;
	if (!Choose_Release_Assets(release, update.Setup, update.Checksum, error)) {
		update.Reason = error;
		return update;
	}

	Choose_Patch(release, installed, patch_max_percent, update);
	update.Offer = true;
	update.Tag = release.Tag;
	update.Page = release.Page;
	update.Experimental = release.Prerelease;
	update.Reason = Beta_Label(update.Offered) + (update.Experimental ? L" (experimental)" : L"") + L" is available; this install has " + Beta_Label(update.Installed) + L".";
	return update;
}


UpdateType Evaluate_Feed(std::wstring const & installed, std::wstring const & feed, std::string const & body, unsigned patch_max_percent, bool offer_experimental)
{
	UpdateType update;
	std::vector<ReleaseType> releases;
	std::wstring error;
	if (!Parse_Releases(body, releases, error)) {
		update.Reason = L"Update check skipped: " + error;
		return update;
	}

	// The newest offer wins; when none is offered, the first reason (the newest release's) is kept.
	bool installed_experimental = false;
	BetaVersionType installed_version;
	bool const installed_is_beta = Parse_Beta(installed, installed_version);
	bool first = true;
	for (ReleaseType const & release : releases) {
		BetaVersionType version;
		if (installed_is_beta && !release.Draft && release.Prerelease && Parse_Beta(release.Tag, version) && version == installed_version) {
			installed_experimental = true;
		}

		UpdateType const candidate = Decide_Update(installed, release, patch_max_percent, offer_experimental);
		bool const take = first || (candidate.Offer && (!update.Offer || candidate.Offered > update.Offered));
		if (take) {
			update = candidate;
		}
		first = false;
	}
	update.InstalledExperimental = installed_experimental;
	if (update.Offer && !Asset_Sources_Allowed(feed, update, error)) {
		update.Offer = false;
		update.Reason = L"Update check skipped: " + error;
	}
	return update;
}


namespace {

// The tests serve fake releases over plain http on this machine. That is accepted only for a loopback
// address and only when the test sets OPENYR_TEST_LOOPBACK_HTTP=1.
bool Is_Test_Loopback_Http(std::wstring const & url)
{
	if (_wcsnicmp(url.c_str(), L"http://127.0.0.1:", 17) != 0 && _wcsnicmp(url.c_str(), L"http://localhost:", 17) != 0) {
		return false;
	}
	wchar_t value[4] = {};
	return GetEnvironmentVariableW(L"OPENYR_TEST_LOOPBACK_HTTP", value, 4) != 0 && value[0] == L'1';
}

}


SourceType Source_Kind(std::wstring const & url)
{
	if ((_wcsnicmp(url.c_str(), L"https://", 8) == 0 && url.size() > 8) || Is_Test_Loopback_Http(url)) {
		return SourceType::Https;
	}

	bool const drive = url.size() >= 3 && std::iswalpha(url[0]) && url[1] == L':' && (url[2] == L'\\' || url[2] == L'/');
	return drive ? SourceType::LocalFile : SourceType::Refused;
}


bool Asset_Sources_Allowed(std::wstring const & feed, UpdateType const & update, std::wstring & reason)
{
	if (Source_Kind(feed) != SourceType::Https) {
		return true;
	}

	if (Source_Kind(update.Setup.Url) != SourceType::Https) {
		reason = L"The feed names a setup address that is not https://, which a web feed may not do.";
		return false;
	}
	if (Source_Kind(update.Checksum.Url) != SourceType::Https) {
		reason = L"The feed names a checksum address that is not https://, which a web feed may not do.";
		return false;
	}
	if (update.UsePatch && (Source_Kind(update.Patch.Url) != SourceType::Https || Source_Kind(update.Files.Url) != SourceType::Https)) {
		reason = L"The feed names a patch or file list address that is not https://, which a web feed may not do.";
		return false;
	}
	return true;
}


bool Download_Size_Allowed(std::uint64_t declared, std::uint64_t received)
{
	if (declared > DownloadLimit || received > DownloadLimit) {
		return false;
	}
	return declared == 0 || received <= declared;
}


std::wstring Net_Error_Text(std::uint32_t code)
{
	switch (code) {
		case ERROR_WINHTTP_TIMEOUT:
			return L"timed out";
		case ERROR_WINHTTP_NAME_NOT_RESOLVED:
			return L"the name was not found (DNS)";
		case ERROR_WINHTTP_CANNOT_CONNECT:
			return L"the connection was refused or blocked";
		case ERROR_WINHTTP_CONNECTION_ERROR:
			return L"the connection was dropped";
		case ERROR_WINHTTP_SECURE_FAILURE:
		case ERROR_WINHTTP_SECURE_CHANNEL_ERROR:
			return L"the secure connection failed (TLS)";
		case ERROR_WINHTTP_SECURE_CERT_DATE_INVALID:
		case ERROR_WINHTTP_SECURE_CERT_CN_INVALID:
		case ERROR_WINHTTP_SECURE_INVALID_CA:
		case ERROR_WINHTTP_SECURE_CERT_REV_FAILED:
		case ERROR_WINHTTP_SECURE_INVALID_CERT:
		case ERROR_WINHTTP_SECURE_CERT_REVOKED:
		case ERROR_WINHTTP_SECURE_CERT_WRONG_USAGE:
			return L"the certificate was not accepted";
		case ERROR_WINHTTP_INVALID_SERVER_RESPONSE:
			return L"the answer was not valid";
		case ERROR_WINHTTP_AUTODETECTION_FAILED:
		case ERROR_WINHTTP_UNABLE_TO_DOWNLOAD_SCRIPT:
		case ERROR_WINHTTP_AUTO_PROXY_SERVICE_ERROR:
			return L"the proxy settings could not be used";
		case ERROR_WINHTTP_REDIRECT_FAILED:
			return L"the redirect was refused";
		case ERROR_WINHTTP_INVALID_URL:
		case ERROR_WINHTTP_UNRECOGNIZED_SCHEME:
			return L"the address is not valid";
		case ERROR_WINHTTP_OPERATION_CANCELLED:
			return L"the request was cancelled";
		case ERROR_WINHTTP_LOGIN_FAILURE:
		case ERROR_WINHTTP_CLIENT_AUTH_CERT_NEEDED:
			return L"the network asked for a sign-in";
		default:
			return L"error " + std::to_wstring(code);
	}
}


namespace {

wchar_t const * Step_Text(NetStepType step)
{
	switch (step) {
		case NetStepType::Connect:
			return L"connecting";
		case NetStepType::Answer:
			return L"waiting for the answer";
		case NetStepType::Read:
			return L"downloading";
		case NetStepType::Redirect:
			return L"following a redirect";
	}
	return L"";
}

std::wstring Status_Text(unsigned status)
{
	switch (status) {
		case 403:
			return L"refused the request (status 403, often a rate limit; try again in an hour)";
		case 404:
			return L"does not have the file (status 404)";
		case 429:
			return L"asked us to slow down (status 429)";
		case 500:
		case 502:
		case 503:
		case 504:
			return L"is having trouble (status " + std::to_wstring(status) + L")";
		default:
			return L"answered with status " + std::to_wstring(status);
	}
}

}


std::wstring Describe_Net_Failure(NetFailureType const & failure)
{
	std::wstring const host = failure.Host.empty() ? std::wstring(L"the server") : failure.Host;
	std::wstring const item = failure.Item.empty() ? std::wstring() : failure.Item + L" from ";
	if (failure.Status != 0) {
		return host + L" " + Status_Text(failure.Status) + L" for " + (failure.Item.empty() ? std::wstring(L"the request") : failure.Item) + L".";
	}
	if (failure.Code == 0) {
		return L"The download from " + host + L" stopped before it was complete.";
	}
	return L"Could not get " + item + host + L": " + Net_Error_Text(failure.Code) + L".";
}


std::wstring Net_Failure_Detail(NetFailureType const & failure)
{
	std::wstring text = L"host " + failure.Host + L", while " + Step_Text(failure.Step);
	if (!failure.Item.empty()) {
		text += L", file " + failure.Item;
	}
	if (failure.Code != 0) {
		text += L", WinHTTP error " + std::to_wstring(failure.Code) + L" (" + Net_Error_Text(failure.Code) + L")";
	}
	if (failure.Status != 0) {
		text += L", HTTP status " + std::to_wstring(failure.Status);
	}
	return text;
}


bool Is_Retryable_Failure(NetFailureType const & failure)
{
	if (failure.Status != 0) {
		return failure.Status == 408 || failure.Status == 429 || failure.Status == 500 || failure.Status == 502 || failure.Status == 503 || failure.Status == 504;
	}

	switch (failure.Code) {
		case ERROR_WINHTTP_SECURE_CERT_DATE_INVALID:
		case ERROR_WINHTTP_SECURE_CERT_CN_INVALID:
		case ERROR_WINHTTP_SECURE_INVALID_CA:
		case ERROR_WINHTTP_SECURE_CERT_REV_FAILED:
		case ERROR_WINHTTP_SECURE_INVALID_CERT:
		case ERROR_WINHTTP_SECURE_CERT_REVOKED:
		case ERROR_WINHTTP_SECURE_CERT_WRONG_USAGE:
		case ERROR_WINHTTP_INVALID_URL:
		case ERROR_WINHTTP_UNRECOGNIZED_SCHEME:
		case ERROR_WINHTTP_REDIRECT_FAILED:
		case ERROR_WINHTTP_OPERATION_CANCELLED:
		case ERROR_WINHTTP_LOGIN_FAILURE:
		case ERROR_WINHTTP_CLIENT_AUTH_CERT_NEEDED:
			return false;
		default:
			return true;
	}
}


unsigned Retry_Delay_Ms(unsigned next_attempt)
{
	switch (next_attempt) {
		case 0:
		case 1:
			return 0;
		case 2:
			return 2000;
		case 3:
			return 6000;
		default:
			return 15000;
	}
}


namespace {

// Reads "bytes first-last/total" or "bytes */total". total stays 0 for "*".
bool Parse_Content_Range(std::wstring const & text, std::uint64_t & first, std::uint64_t & total, bool & has_first)
{
	first = total = 0;
	has_first = false;
	wchar_t const * at = text.c_str();
	if (_wcsnicmp(at, L"bytes", 5) != 0) {
		return false;
	}
	at += 5;
	while (*at == L' ') {
		at++;
	}

	wchar_t * end = nullptr;
	if (*at == L'*') {
		at++;
	} else {
		first = _wcstoui64(at, &end, 10);
		if (end == at || *end != L'-') {
			return false;
		}
		has_first = true;
		at = end + 1;
		_wcstoui64(at, &end, 10);
		if (end == at) {
			return false;
		}
		at = end;
	}

	if (*at != L'/') {
		return false;
	}
	at++;
	if (*at != L'*') {
		total = _wcstoui64(at, &end, 10);
		if (end == at) {
			return false;
		}
	}
	return true;
}

}


ResumeDecisionType Plan_Resume(std::uint64_t have, unsigned status, std::wstring const & content_range, std::uint64_t body_length)
{
	ResumeDecisionType decision;
	if (status == 200) {
		decision.Action = ResumeActionType::Restart;
		decision.Total = body_length;
		return decision;
	}

	std::uint64_t first = 0;
	std::uint64_t total = 0;
	bool has_first = false;
	bool const parsed = Parse_Content_Range(content_range, first, total, has_first);

	if (status == 416) {
		decision.Action = parsed && !has_first && have != 0 && total == have ? ResumeActionType::Complete : ResumeActionType::Discard;
		decision.Total = total;
		return decision;
	}

	if (status == 206 && parsed && has_first && first == have) {
		decision.Action = have == 0 ? ResumeActionType::Restart : ResumeActionType::Append;
		decision.Total = total != 0 ? total : (body_length != 0 ? have + body_length : 0);
		if (total != 0 && body_length != 0 && have + body_length != total) {
			decision.Action = ResumeActionType::Discard;
		}
		return decision;
	}

	decision.Action = ResumeActionType::Discard;
	return decision;
}


std::wstring Url_File_Name(std::wstring const & url)
{
	std::wstring path = url.substr(0, url.find_first_of(L"?#"));
	std::wstring::size_type const slash = path.find_last_of(L'/');
	if (slash == std::wstring::npos || slash + 1 >= path.size()) {
		return std::wstring();
	}
	return path.substr(slash + 1);
}


bool Is_Redirect_Status(unsigned status)
{
	return status == 301 || status == 302 || status == 303 || status == 307 || status == 308;
}


std::wstring Resolve_Redirect(std::wstring const & from_url, std::wstring const & location)
{
	std::wstring result;
	std::wstring::size_type const scheme_end = from_url.find(L"://");
	std::wstring::size_type const path_start = scheme_end == std::wstring::npos ? std::wstring::npos : from_url.find(L'/', scheme_end + 3);
	std::wstring const origin = scheme_end == std::wstring::npos ? std::wstring() : from_url.substr(0, path_start);

	std::wstring::size_type const colon = location.find(L"://");
	if (colon != std::wstring::npos && colon > 0 && location.find(L'/') == colon + 1) {
		result = location;
	} else if (location.compare(0, 2, L"//") == 0 && scheme_end != std::wstring::npos) {
		result = from_url.substr(0, scheme_end + 1) + location;
	} else if (!location.empty() && location[0] == L'/') {
		result = origin + location;
	} else if (!location.empty() && path_start != std::wstring::npos) {
		std::wstring const base = from_url.substr(0, from_url.find_first_of(L"?#"));
		result = base.substr(0, base.find_last_of(L'/') + 1) + location;
	}

	return Source_Kind(result) == SourceType::Https ? result : std::wstring();
}


std::wstring Update_Now_Command(std::wstring const & launcher_path, std::uint32_t game_process)
{
	return Quote_Argument(launcher_path) + L" " + Quote_Argument(UpdateNowSwitch + std::to_wstring(game_process));
}


bool Parse_Process_Id(std::wstring const & text, std::uint32_t & process)
{
	if (text.empty() || text.size() > 10) {
		return false;
	}

	std::uint64_t value = 0;
	for (wchar_t digit : text) {
		if (digit < L'0' || digit > L'9') {
			return false;
		}
		value = value * 10 + static_cast<std::uint64_t>(digit - L'0');
	}

	if (value == 0 || value > 0xFFFFFFFFull) {
		return false;
	}
	process = static_cast<std::uint32_t>(value);
	return true;
}


ConfigType Read_Config(std::wstring const & ini_text)
{
	ConfigType config;
	config.UserDirectory = L"user";

	std::wstring value;
	if (Ini_Value(ini_text, L"Paths", L"DataDirectory", value)) {
		config.DataDirectory = value;
	}
	if (Ini_Value(ini_text, L"Paths", L"UserDirectory", value) && !value.empty()) {
		config.UserDirectory = value;
	}

	config.FeedUrl = DefaultFeedUrl;
	if (Ini_Value(ini_text, L"Update", L"FeedURL", value) && !value.empty()) {
		config.FeedUrl = value;
	}

	if (Ini_Value(ini_text, L"Update", L"Check", value)) {
		std::wstring const word = Lower_Wide(value);
		config.Check = !(word == L"no" || word == L"0" || word == L"off" || word == L"false");
	}

	if (Ini_Value(ini_text, L"Update", L"AskInLauncher", value)) {
		std::wstring const word = Lower_Wide(value);
		config.AskInLauncher = (word == L"yes" || word == L"1" || word == L"on" || word == L"true");
	}

	if (Ini_Value(ini_text, L"Update", L"OfferExperimental", value)) {
		std::wstring const word = Lower_Wide(value);
		config.OfferExperimental = !(word == L"no" || word == L"0" || word == L"off" || word == L"false");
	}

	// A number from 0 to 100; anything else keeps the default.
	if (Ini_Value(ini_text, L"Update", L"PatchMaxPercent", value) && !value.empty() && value.size() <= 3
		&& value.find_first_not_of(L"0123456789") == std::wstring::npos && std::wcstoul(value.c_str(), nullptr, 10) <= 100) {
		config.PatchMaxPercent = static_cast<unsigned>(std::wcstoul(value.c_str(), nullptr, 10));
	}

	return config;
}


bool Ini_Value(std::wstring const & text, wchar_t const * section, wchar_t const * key, std::wstring & value)
{
	std::wstring current;
	std::wstring::size_type start = 0;
	while (start < text.size()) {
		std::wstring::size_type end = text.find(L'\n', start);
		if (end == std::wstring::npos) {
			end = text.size();
		}

		// The game drops everything from the first ';' on a line, so a trailing comment is not part of a value.
		std::wstring raw = text.substr(start, end - start);
		raw.erase(std::min(raw.find(L';'), raw.size()));
		std::wstring const line = Trim_Wide(raw);
		start = end + 1;

		if (line.empty()) {
			continue;
		}

		if (line[0] == L'[') {
			std::wstring::size_type close = line.find(L']');
			current = Trim_Wide(line.substr(1, close == std::wstring::npos ? std::wstring::npos : close - 1));
			continue;
		}

		std::wstring::size_type equals = line.find(L'=');
		if (equals == std::wstring::npos || !Same_Text(current, section)) {
			continue;
		}

		if (Same_Text(Trim_Wide(line.substr(0, equals)), key)) {
			value = Trim_Wide(line.substr(equals + 1));
			return true;
		}
	}

	return false;
}


std::wstring Ansi_To_Wide(std::string const & text)
{
	if (text.empty()) {
		return std::wstring();
	}

	int const length = MultiByteToWideChar(CP_ACP, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
	std::wstring wide(static_cast<std::size_t>(length > 0 ? length : 0), L'\0');
	if (length > 0) {
		MultiByteToWideChar(CP_ACP, 0, text.data(), static_cast<int>(text.size()), wide.data(), length);
	}
	return wide;
}


std::wstring Utf8_To_Wide(std::string const & text)
{
	if (text.empty()) {
		return std::wstring();
	}

	int const length = MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
	std::wstring wide(static_cast<std::size_t>(length > 0 ? length : 0), L'\0');
	if (length > 0) {
		MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), wide.data(), length);
	}
	return wide;
}


std::string Wide_To_Utf8(std::wstring const & text)
{
	if (text.empty()) {
		return std::string();
	}

	int const length = WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
	std::string bytes(static_cast<std::size_t>(length > 0 ? length : 0), '\0');
	if (length > 0) {
		WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), bytes.data(), length, nullptr, nullptr);
	}
	return bytes;
}


std::string Wide_To_Ansi(std::wstring const & text)
{
	if (text.empty()) {
		return std::string();
	}

	int const length = WideCharToMultiByte(CP_ACP, 0, text.data(), static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
	std::string ansi(static_cast<std::size_t>(length > 0 ? length : 0), '\0');
	if (length > 0) {
		WideCharToMultiByte(CP_ACP, 0, text.data(), static_cast<int>(text.size()), ansi.data(), length, nullptr, nullptr);
	}
	return ansi;
}


std::wstring Quote_Argument(std::wstring const & arg)
{
	if (!arg.empty() && arg.find_first_of(L" \t\"") == std::wstring::npos) {
		return arg;
	}

	std::wstring out = L"\"";
	std::size_t backslashes = 0;
	for (wchar_t character : arg) {
		if (character == L'\\') {
			backslashes++;
			continue;
		}

		if (character == L'"') {
			out.append(backslashes * 2 + 1, L'\\');
		} else {
			out.append(backslashes, L'\\');
		}
		out += character;
		backslashes = 0;
	}

	// Backslashes before the closing quote are doubled, so the quote is not escaped.
	out.append(backslashes * 2, L'\\');
	out += L'"';
	return out;
}


bool Is_Update_Folder(std::wstring const & folder, std::wstring const & temp_root)
{
	auto trimmed = [](std::wstring text) {
		for (wchar_t & character : text) {
			if (character == L'/') {
				character = L'\\';
			}
		}
		while (text.size() > 3 && text.back() == L'\\') {
			text.pop_back();
		}
		return text;
	};

	std::wstring const place = trimmed(folder);
	std::wstring const root = trimmed(temp_root);
	std::wstring::size_type const slash = place.find_last_of(L'\\');
	if (slash == std::wstring::npos || root.empty()) {
		return false;
	}

	std::wstring const leaf = place.substr(slash + 1);
	std::wstring const prefix = L"OpenYR-Update-";
	return Same_Text(place.substr(0, slash), root) && leaf.size() > prefix.size() && _wcsnicmp(leaf.c_str(), prefix.c_str(), prefix.size()) == 0;
}


bool Is_Safe_For_Cmd(std::wstring const & path)
{
	for (wchar_t character : path) {
		if (character < 0x20 || character == L'%' || character == L'"') {
			return false;
		}
	}
	return !path.empty();
}


std::wstring Random_Hex(unsigned bytes)
{
	std::vector<UCHAR> random(bytes);
	if (bytes == 0 || !BCRYPT_SUCCESS(BCryptGenRandom(nullptr, random.data(), bytes, BCRYPT_USE_SYSTEM_PREFERRED_RNG))) {
		return std::wstring();
	}

	std::wstring text;
	for (UCHAR byte : random) {
		text += L"0123456789abcdef"[byte >> 4];
		text += L"0123456789abcdef"[byte & 15];
	}
	return text;
}


bool Create_Private_Folder(std::wstring const & path, std::wstring & error)
{
	HANDLE token = nullptr;
	DWORD size = 0;
	std::vector<BYTE> user;
	bool ok = OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token) != 0;
	if (ok) {
		GetTokenInformation(token, TokenUser, nullptr, 0, &size);
		user.assign(size, 0);
		ok = size > 0 && GetTokenInformation(token, TokenUser, user.data(), size, &size) != 0;
		CloseHandle(token);
	}

	LPWSTR sid = nullptr;
	ok = ok && ConvertSidToStringSidW(reinterpret_cast<TOKEN_USER *>(user.data())->User.Sid, &sid) != 0;

	// Protected, so nothing is inherited from the temporary folder; full control for this user and SYSTEM only.
	PSECURITY_DESCRIPTOR descriptor = nullptr;
	if (ok) {
		std::wstring const sddl = L"D:P(A;OICI;FA;;;" + std::wstring(sid) + L")(A;OICI;FA;;;SY)";
		ok = ConvertStringSecurityDescriptorToSecurityDescriptorW(sddl.c_str(), SDDL_REVISION_1, &descriptor, nullptr) != 0;
	}
	if (sid != nullptr) {
		LocalFree(sid);
	}

	if (ok) {
		SECURITY_ATTRIBUTES attributes{};
		attributes.nLength = sizeof(attributes);
		attributes.lpSecurityDescriptor = descriptor;
		ok = CreateDirectoryW(path.c_str(), &attributes) != 0;
	}
	if (descriptor != nullptr) {
		LocalFree(descriptor);
	}

	if (!ok) {
		error = L"Could not create " + path + L" for this user alone.";
	}
	return ok;
}


void Append_Log(std::wstring const & path, std::wstring const & line)
{
	if (path.empty()) {
		return;
	}

	HANDLE const file = CreateFileW(path.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (file == INVALID_HANDLE_VALUE) {
		return;
	}

	SYSTEMTIME now{};
	GetLocalTime(&now);
	wchar_t stamp[32] = {};
	swprintf(stamp, 32, L"%04u-%02u-%02u %02u:%02u:%02u ", static_cast<unsigned>(now.wYear), static_cast<unsigned>(now.wMonth), static_cast<unsigned>(now.wDay),
		static_cast<unsigned>(now.wHour), static_cast<unsigned>(now.wMinute), static_cast<unsigned>(now.wSecond));

	std::string const bytes = Wide_To_Utf8(std::wstring(stamp) + line + L"\r\n");
	DWORD written = 0;
	WriteFile(file, bytes.data(), static_cast<DWORD>(bytes.size()), &written, nullptr);
	CloseHandle(file);
}

}
