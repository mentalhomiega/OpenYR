/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Drives the launcher's beta, feed, update decision, OPENTS.INI and quoting code. No network, window
// or game process is used.

#include <windows.h>
#include <aclapi.h>
#include <sddl.h>
#include <shellapi.h>

#include <cctype>
#include <cstdio>
#include <string>
#include <vector>

#include "dll_search.h"
#include "launcher_core.h"

namespace {

int Failures = 0;

void Check(bool condition, char const * what)
{
	std::printf("%-72s %s\n", what, condition ? "ok" : "FAILED");

	if (!condition) {
		Failures++;
	}
}


// A release as the GitHub API returns it, trimmed to the fields the launcher reads plus the usual
// neighbours it must skip. The second asset is the checksum.
char const * const Release_Json = R"({
  "url": "https://api.github.com/repos/mentalhomiega/OpenYR/releases/1",
  "tag_name": "beta23",
  "name": "OpenYR beta 23",
  "draft": false,
  "prerelease": false,
  "body": "Notes with a \"quote\" and a caf\u00e9.",
  "author": {"login": "someone", "name": null, "tags": [1, 2.5, -3e2, true, false]},
  "assets": [
    {
      "url": "https://api.github.com/repos/mentalhomiega/OpenYR/releases/assets/1",
      "name": "OpenYR-beta23-Setup.exe",
      "label": "",
      "uploader": {"login": "someone"},
      "size": 52428800,
      "browser_download_url": "https://github.com/mentalhomiega/OpenYR/releases/download/beta23/OpenYR-beta23-Setup.exe"
    },
    {
      "url": "https://api.github.com/repos/mentalhomiega/OpenYR/releases/assets/2",
      "name": "OpenYR-beta23-Setup.exe.sha256",
      "size": 90,
      "browser_download_url": "https:\/\/github.com\/mentalhomiega\/OpenYR\/releases\/download\/beta23\/OpenYR-beta23-Setup.exe.sha256"
    }
  ]
})";

char const * const Digest = "9f2c1a7b4e0d3c58a16b7f90e2d4c3b1a0f9e8d7c6b5a4938271605f4e3d2c1b";


void Test_Beta_Names(void)
{
	using launcher::BetaVersionType;
	BetaVersionType v;
	Check(launcher::Parse_Beta(L"beta23", v) && v.Major == 23 && v.Hotfix == 0, "beta23 is major 23, hotfix 0");
	Check(launcher::Parse_Beta(L"beta9", v) && v.Major == 9, "beta9 is major 9");
	Check(launcher::Parse_Beta(L"Beta100", v) && v.Major == 100, "the word is read without regard to case");
	Check(launcher::Parse_Beta(L"beta34.1", v) && v.Major == 34 && v.Hotfix == 1, "beta34.1 is major 34, hotfix 1");
	Check(launcher::Parse_Beta(L"beta34.12", v) && v.Major == 34 && v.Hotfix == 12, "a hotfix may have two digits");
	Check(!launcher::Parse_Beta(L"beta", v), "the word alone is not a beta name");
	Check(!launcher::Parse_Beta(L"beta2x", v), "a beta name with a letter in the number is refused");
	Check(!launcher::Parse_Beta(L"2026-10-14i", v), "a date build is not a beta name");
	Check(!launcher::Parse_Beta(L"beta99999999999", v), "a number too large to compare is refused");
	Check(!launcher::Parse_Beta(L"beta34.", v), "a dot with no hotfix is refused");
	Check(!launcher::Parse_Beta(L"beta34.1.2", v), "a second dot is refused");
	Check(!launcher::Parse_Beta(L"beta.1", v), "a hotfix with no major is refused");
	Check(!launcher::Parse_Beta(L"beta34.0", v), "an explicit hotfix 0 is refused");
	Check(!launcher::Parse_Beta(L"xbeta34.1", v), "leading text is refused");
	Check(!launcher::Parse_Beta(L"beta34.1a", v), "trailing text is refused");

	BetaVersionType nine, twenty_two, hundred, b34, b34_1, b34_2, b35;
	launcher::Parse_Beta(L"beta9", nine);
	launcher::Parse_Beta(L"beta22", twenty_two);
	launcher::Parse_Beta(L"beta100", hundred);
	launcher::Parse_Beta(L"beta34", b34);
	launcher::Parse_Beta(L"beta34.1", b34_1);
	launcher::Parse_Beta(L"beta34.2", b34_2);
	launcher::Parse_Beta(L"beta35", b35);
	Check(nine < twenty_two && twenty_two < hundred, "beta9 < beta22 < beta100 compares by number, not by text");
	Check(b34 < b34_1 && b34_1 < b34_2 && b34_2 < b35, "beta34 < beta34.1 < beta34.2 < beta35");
	Check(b34 == BetaVersionType{34, 0}, "beta34 is the same version as 34.0");

	Check(launcher::Beta_Label(BetaVersionType{23, 0}) == L"Beta 23", "the label reads Beta 23");
	Check(launcher::Beta_Label(b34_1) == L"Beta 34.1", "the label reads Beta 34.1");
}


void Test_Json(void)
{
	launcher::JsonValueType root;
	std::string error;
	Check(launcher::Json_Parse(Release_Json, root, error), "a GitHub release object parses");
	Check(root.Kind == launcher::JsonValueType::KindType::Object && root.Find("tag_name") != nullptr, "the object holds its members");

	launcher::JsonValueType const * body = root.Find("body");
	Check(body != nullptr && body->String == "Notes with a \"quote\" and a caf\xC3\xA9.", "escapes and \\u sequences decode to UTF-8");

	launcher::JsonValueType const * author = root.Find("author");
	launcher::JsonValueType const * tags = author != nullptr ? author->Find("tags") : nullptr;
	Check(tags != nullptr && tags->Items.size() == 5 && tags->Items[2].Number == -300.0, "numbers and literals inside nested arrays parse");

	Check(!launcher::Json_Parse("{\"a\": 1,}", root, error), "a trailing comma is refused");
	Check(!launcher::Json_Parse("{\"a\": \"unclosed}", root, error), "an unclosed string is refused");
	Check(!launcher::Json_Parse("[1, 2] extra", root, error), "text after the document is refused");
	Check(!launcher::Json_Parse("", root, error), "an empty document is refused");

	std::string deep(100, '[');
	deep += std::string(100, ']');
	Check(!launcher::Json_Parse(deep, root, error), "a document nested past the limit is refused");

	std::string const pair = "\"\\uD83D\\uDE00\"";
	launcher::JsonValueType emoji;
	Check(launcher::Json_Parse(pair, emoji, error) && emoji.String == "\xF0\x9F\x98\x80", "a surrogate pair decodes to one character");
}


// Feeds a hostile or damaged document can hold: odd escapes, lone surrogates, truncation and sheer size.
void Test_Json_Hostile(void)
{
	launcher::JsonValueType value;
	std::string error;

	Check(!launcher::Json_Parse("\"\\x\"", value, error), "an unknown escape is refused");
	Check(!launcher::Json_Parse("\"\\u12\"", value, error), "a \\u escape with too few digits is refused");
	Check(!launcher::Json_Parse("\"\\u12G4\"", value, error), "a \\u escape with a non-hex digit is refused");
	Check(!launcher::Json_Parse("\"abc\\", value, error), "a string cut off inside an escape is refused");
	Check(!launcher::Json_Parse("\"a\tb\"", value, error), "a raw tab inside a string is refused");
	Check(!launcher::Json_Parse("{\"a\"", value, error) && !launcher::Json_Parse("{\"a\":", value, error) && !launcher::Json_Parse("[1,", value, error), "documents cut off inside a member are refused");
	Check(!launcher::Json_Parse("-", value, error) && !launcher::Json_Parse("1.2.3", value, error) && !launcher::Json_Parse("--1", value, error), "malformed numbers are refused");
	Check(!launcher::Json_Parse("tru", value, error) && !launcher::Json_Parse("nul", value, error), "cut-off literals are refused");

	launcher::JsonValueType lone;
	Check(launcher::Json_Parse("\"\\uD800x\\uDC00\"", lone, error) && lone.String == "\xEF\xBF\xBDx\xEF\xBF\xBD", "lone high and low surrogates become U+FFFD, which is valid UTF-8");

	launcher::JsonValueType nul;
	Check(launcher::Json_Parse("\"a\\u0000b\"", nul, error) && nul.String == std::string("a\0b", 3), "an escaped NUL stays in the string and does not end it");

	std::string wide = "[";
	for (int index = 0; index < 1000; index++) {
		wide += index == 0 ? "0" : ",0";
	}
	wide += "]";
	Check(launcher::Json_Parse(wide, value, error) && value.Items.size() == 1000, "an array of a thousand values reads");

	std::string huge = "[";
	for (int index = 0; index < 150000; index++) {
		huge += index == 0 ? "0" : ",0";
	}
	huge += "]";
	Check(!launcher::Json_Parse(huge, value, error) && error.find("too many") != std::string::npos, "a document of a hundred and fifty thousand values is refused");

	std::string wide_object = "{";
	for (int index = 0; index < 150000; index++) {
		wide_object += index == 0 ? "\"k\":0" : ",\"k\":0";
	}
	wide_object += "}";
	Check(!launcher::Json_Parse(wide_object, value, error), "an object with a hundred and fifty thousand members is refused");

	std::string long_string = "\"" + std::string(900 * 1024, 'x') + "\"";
	launcher::JsonValueType text;
	Check(launcher::Json_Parse(long_string, text, error) && text.String.size() == 900 * 1024, "one long string within the feed size limit reads");

	launcher::ReleaseType release;
	std::wstring wide_error;
	Check(!launcher::Parse_Release("{\"tag_name\": 23}", release, wide_error), "a tag_name that is not a string is refused");
	Check(launcher::Parse_Release("{\"tag_name\": \"beta23\", \"assets\": {\"a\": 1}, \"draft\": \"yes\"}", release, wide_error) && release.Assets.empty() && !release.Draft, "assets that are not an array, and a draft flag that is not a boolean, are ignored");
	Check(launcher::Parse_Release("{\"tag_name\": \"beta23\", \"assets\": [1, null, {\"name\": \"x\"}, {\"name\": 5, \"browser_download_url\": \"u\"}]}", release, wide_error) && release.Assets.empty(), "assets with a missing or mistyped field are skipped");
}


void Test_Release_And_Assets(void)
{
	launcher::ReleaseType release;
	std::wstring error;
	Check(launcher::Parse_Release(Release_Json, release, error), "a release feed reads");
	Check(release.Tag == L"beta23" && !release.Draft && !release.Prerelease, "the tag and the draft and prerelease flags are read");
	Check(release.Assets.size() == 2, "both assets are read and the uploader object is skipped");
	Check(release.Assets.size() == 2 && release.Assets[1].Url == L"https://github.com/mentalhomiega/OpenYR/releases/download/beta23/OpenYR-beta23-Setup.exe.sha256", "an escaped slash in a download URL is read as a slash");

	launcher::ReleaseType none;
	Check(!launcher::Parse_Release("{\"name\": \"no tag\"}", none, error), "a feed with no tag_name is refused");
	Check(!launcher::Parse_Release("[]", none, error), "a feed that is not an object is refused");

	launcher::AssetType setup;
	launcher::AssetType checksum;
	Check(launcher::Choose_Release_Assets(release, setup, checksum, error), "the setup and its checksum are chosen by name");
	Check(setup.Name == L"OpenYR-beta23-Setup.exe" && checksum.Name == L"OpenYR-beta23-Setup.exe.sha256", "the chosen names match the release");

	launcher::ReleaseType upper = release;
	upper.Assets[0].Name = L"openyr-BETA23-setup.EXE";
	Check(launcher::Choose_Release_Assets(upper, setup, checksum, error), "asset names match without regard to case");

	launcher::ReleaseType no_sum = release;
	no_sum.Assets.pop_back();
	Check(!launcher::Choose_Release_Assets(no_sum, setup, checksum, error) && error.find(L".sha256") != std::wstring::npos, "a release with no checksum asset is refused, and the error names it");

	launcher::ReleaseType other = release;
	other.Assets[0].Name = L"OpenYR-beta22-Setup.exe";
	Check(!launcher::Choose_Release_Assets(other, setup, checksum, error), "an asset for another beta does not count");
}


void Test_Checksum(void)
{
	std::string digest;
	Check(launcher::Parse_Checksum(std::string(Digest) + "\r\n", digest) && digest == Digest, "a bare digest with a line end reads");
	Check(launcher::Parse_Checksum(std::string("\xEF\xBB\xBF") + std::string(Digest) + "  OpenYR-beta23-Setup.exe\n", digest) && digest == Digest, "a digest with a file name and a byte order mark reads");

	std::string upper = Digest;
	for (char & character : upper) {
		character = static_cast<char>(std::toupper(static_cast<unsigned char>(character)));
	}
	Check(launcher::Parse_Checksum(upper, digest) && digest == Digest, "an upper-case digest is returned in lower case");

	Check(!launcher::Parse_Checksum(std::string(Digest, 63) + "\n", digest), "a digest one character short is refused");
	Check(!launcher::Parse_Checksum("", digest), "an empty checksum file is refused");
	std::string not_hex = Digest;
	not_hex[10] = 'z';
	Check(!launcher::Parse_Checksum(not_hex, digest), "a digest with a non-hex character is refused");

	std::string const name_line = std::string(Digest) + " *dist\\OpenYR-beta23-Setup.exe\r\n\r\n  \n";
	Check(launcher::Parse_Checksum(name_line, digest) && digest == Digest, "a binary-mode file name and trailing blank lines are allowed");
	Check(launcher::Parse_Checksum(std::string(Digest) + "\tOpenYR-beta23-Setup.exe", digest) && digest == Digest, "a tab before the file name is allowed");

	std::string const second = std::string(Digest) + "  OpenYR-beta23-Setup.exe\n" + std::string(64, 'a') + "  Other.exe\n";
	Check(!launcher::Parse_Checksum(second, digest), "a second entry after the first is refused");
	Check(!launcher::Parse_Checksum(std::string(Digest) + "\ntrailing words", digest), "text on a later line is refused");
	Check(!launcher::Parse_Checksum(std::string(Digest) + std::string("\0  name", 7), digest), "a control character after the digest is refused");
	Check(!launcher::Parse_Checksum(std::string("\x01") + Digest, digest), "a control character before the digest is refused");
	Check(!launcher::Parse_Checksum(std::string(Digest) + "a", digest), "a digest with a character glued on is refused");
	Check(!launcher::Parse_Checksum(std::string(Digest) + std::string(Digest), digest), "two digests run together are refused");
}


void Test_Decision(void)
{
	launcher::ReleaseType release;
	std::wstring error;
	launcher::Parse_Release(Release_Json, release, error);

	launcher::UpdateType newer = launcher::Decide_Update(L"beta22", release);
	Check(newer.Offer && newer.Installed.Major == 22 && newer.Offered.Major == 23, "beta22 installed and beta23 released offers the update");
	Check(newer.Setup.Name == L"OpenYR-beta23-Setup.exe" && newer.Checksum.Url.size() > 0, "the offer carries both assets");

	Check(!launcher::Decide_Update(L"beta23", release).Offer, "the same beta is not offered again");
	Check(!launcher::Decide_Update(L"beta24", release).Offer, "an older release is not offered");

	launcher::ReleaseType hotfix = release;
	hotfix.Tag = L"beta34.1";
	hotfix.Assets[0].Name = L"OpenYR-beta34.1-Setup.exe";
	hotfix.Assets[1].Name = L"OpenYR-beta34.1-Setup.exe.sha256";
	launcher::UpdateType fix = launcher::Decide_Update(L"beta34", hotfix);
	Check(fix.Offer && fix.Offered.Hotfix == 1 && fix.Tag == L"beta34.1", "an installed beta34 is offered beta34.1");
	Check(!launcher::Decide_Update(L"beta34.1", hotfix).Offer, "beta34.1 is not offered again");
	Check(!launcher::Decide_Update(L"beta35", hotfix).Offer, "beta35 is not offered beta34.1");
	Check(launcher::Decide_Update(L"beta33", hotfix).Offer, "beta33 is offered beta34.1");
	hotfix.Tag = L"beta34";
	Check(!launcher::Decide_Update(L"beta34", hotfix).Offer, "an installed beta34 is not offered beta34");
	Check(!launcher::Decide_Update(L"beta34.1", hotfix).Offer, "beta34.1 is not offered beta34");

	launcher::ReleaseType nine = release;
	nine.Tag = L"beta100";
	nine.Assets[0].Name = L"OpenYR-beta100-Setup.exe";
	nine.Assets[1].Name = L"OpenYR-beta100-Setup.exe.sha256";
	Check(launcher::Decide_Update(L"beta9", nine).Offer, "beta9 is updated to beta100 by number");

	Check(!launcher::Decide_Update(L"2026-10-14i", release).Offer, "a date build is never offered over");
	Check(!launcher::Decide_Update(L"", release).Offer, "an install with no build is never offered over");

	launcher::ReleaseType draft = release;
	draft.Draft = true;
	Check(!launcher::Decide_Update(L"beta22", draft).Offer, "a draft release is not offered");

	launcher::ReleaseType pre = release;
	pre.Prerelease = true;
	launcher::UpdateType const experimental = launcher::Decide_Update(L"beta22", pre);
	Check(experimental.Offer && experimental.Experimental && experimental.Reason.find(L"experimental") != std::wstring::npos, "a newer prerelease is offered and marked experimental");
	Check(!launcher::Decide_Update(L"beta22", pre, launcher::DefaultPatchMaxPercent, false).Offer, "a prerelease is not offered when experimental builds are off");
	Check(!launcher::Decide_Update(L"beta23", pre).Offer, "an installed beta23 is not offered the beta23 prerelease");
	Check(!newer.Experimental, "a full release is not marked experimental");
	draft.Prerelease = true;
	Check(!launcher::Decide_Update(L"beta22", draft).Offer, "a draft prerelease is not offered");

	launcher::ReleaseType no_sum = release;
	no_sum.Assets.pop_back();
	launcher::UpdateType missing = launcher::Decide_Update(L"beta22", no_sum);
	Check(!missing.Offer && missing.Reason.find(L".sha256") != std::wstring::npos, "a release without its checksum is not offered, and the reason says why");
}


// A release feed read over https must not send the update copy to a file on the player's disk.
void Test_Asset_Sources(void)
{
	launcher::ReleaseType release;
	std::wstring error;
	launcher::Parse_Release(Release_Json, release, error);
	launcher::UpdateType offer = launcher::Decide_Update(L"beta22", release);
	Check(offer.Offer && launcher::Asset_Sources_Allowed(launcher::DefaultFeedUrl, offer, error), "https assets from an https feed are allowed");

	launcher::UpdateType local_setup = offer;
	local_setup.Setup.Url = L"C:\\Windows\\System32\\cmd.exe";
	Check(!launcher::Asset_Sources_Allowed(launcher::DefaultFeedUrl, local_setup, error) && error.find(L"setup address") != std::wstring::npos, "a local setup path from an https feed is refused, and the reason names the setup");

	launcher::UpdateType local_sum = offer;
	local_sum.Checksum.Url = L"C:\\feed\\sum.sha256";
	Check(!launcher::Asset_Sources_Allowed(L"https://example.test/feed.json", local_sum, error) && error.find(L"checksum address") != std::wstring::npos, "a local checksum path from an https feed is refused");

	launcher::UpdateType plain = offer;
	plain.Setup.Url = L"http://example.test/setup.exe";
	Check(!launcher::Asset_Sources_Allowed(launcher::DefaultFeedUrl, plain, error), "a plain http setup address is refused");

	Check(launcher::Asset_Sources_Allowed(L"C:\\feed\\latest.json", local_setup, error), "a local feed, as the tests use, may name local files");
}


// A release that offers a file list and patches. Sizes are in bytes.
launcher::ReleaseType Patch_Release(std::uint64_t setup_size, std::uint64_t patch_size, bool with_files, std::wstring const & from)
{
	launcher::ReleaseType release;
	release.Tag = L"beta35";
	release.Assets.push_back({L"OpenYR-beta35-Setup.exe", L"https://h/s.exe", setup_size});
	release.Assets.push_back({L"OpenYR-beta35-Setup.exe.sha256", L"https://h/s.sha256", 90});
	if (with_files) {
		release.Assets.push_back({L"OpenYR-beta35-files.json", L"https://h/files.json", 4000});
	}
	release.Assets.push_back({L"OpenYR-beta35-patch-from-" + from + L".zip", L"https://h/p.zip", patch_size});
	return release;
}


// The update uses a patch for the installed build when the release has one and it saves enough.
void Test_Patch_Choice(void)
{
	using launcher::Decide_Update;
	launcher::UpdateType update = Decide_Update(L"beta34.1", Patch_Release(20000000, 3000000, true, L"beta34.1"));
	Check(update.Offer && update.UsePatch && update.Patch.Url == L"https://h/p.zip" && update.Files.Url == L"https://h/files.json", "a patch for the installed build and the file list are chosen");
	Check(update.DownloadBytes == 3000000 && update.Setup.Url == L"https://h/s.exe", "the download size is the patch's, and the setup stays as the fallback");

	update = Decide_Update(L"beta34", Patch_Release(20000000, 3000000, true, L"beta34.1"));
	Check(update.Offer && !update.UsePatch && update.DownloadBytes == 20000000, "a patch from another build is not used: the full setup is");

	update = Decide_Update(L"beta34.1", Patch_Release(20000000, 3000000, false, L"beta34.1"));
	Check(update.Offer && !update.UsePatch && update.DownloadBytes == 20000000, "a patch without the file list is not used");

	update = Decide_Update(L"Beta34.1", Patch_Release(20000000, 3000000, true, L"beta34.1"));
	Check(update.UsePatch, "the installed build name is compared without regard to case");

	update = Decide_Update(L"beta34.1", Patch_Release(20000000, 17000000, true, L"beta34.1"));
	Check(update.Offer && !update.UsePatch && update.DownloadBytes == 20000000, "a patch over 80 percent of the setup is not worth it");
	update = Decide_Update(L"beta34.1", Patch_Release(20000000, 17000000, true, L"beta34.1"), 90);
	Check(update.UsePatch, "and the limit is a setting: at 90 percent it is used");
	update = Decide_Update(L"beta34.1", Patch_Release(20000000, 1000, true, L"beta34.1"), 0);
	Check(update.Offer && !update.UsePatch, "a limit of 0 turns patches off");

	update = Decide_Update(L"beta34.1", Patch_Release(0, 0, true, L"beta34.1"));
	Check(update.UsePatch && update.DownloadBytes == 0, "a feed that gives no sizes does not limit the patch");

	update = Decide_Update(L"2026-10-14i", Patch_Release(20000000, 3000000, true, L"2026-10-14i"));
	Check(!update.Offer && !update.UsePatch, "an installed build that is not a beta gets no offer, so no patch");

	launcher::ReleaseType release = Patch_Release(20000000, 3000000, true, L"beta34.1");
	update = launcher::Evaluate_Feed(L"beta34.1", L"https://api.github.com/x", "{\"tag_name\":\"beta35\",\"assets\":[{\"name\":\"OpenYR-beta35-Setup.exe\",\"size\":20000000,\"browser_download_url\":\"https://h/s.exe\"},{\"name\":\"OpenYR-beta35-Setup.exe.sha256\",\"size\":90,\"browser_download_url\":\"https://h/s.sha256\"},{\"name\":\"OpenYR-beta35-files.json\",\"size\":400,\"browser_download_url\":\"https://h/f.json\"},{\"name\":\"OpenYR-beta35-patch-from-beta34.1.zip\",\"size\":2000000,\"browser_download_url\":\"https://h/p.zip\"}]}");
	Check(update.Offer && update.UsePatch && update.DownloadBytes == 2000000, "a feed's asset sizes are read and the patch is chosen from them");

	launcher::UpdateType const paged = launcher::Evaluate_Feed(L"beta34.1", L"https://api.github.com/x", "{\"tag_name\":\"beta35\",\"html_url\":\"https://h/releases/beta35\",\"assets\":[{\"name\":\"OpenYR-beta35-Setup.exe\",\"browser_download_url\":\"https://h/s.exe\"},{\"name\":\"OpenYR-beta35-Setup.exe.sha256\",\"browser_download_url\":\"https://h/s.sha256\"}]}");
	Check(paged.Offer && paged.Page == L"https://h/releases/beta35", "the offered release keeps the address of its page");

	std::wstring error;
	launcher::UpdateType local_patch = update;
	local_patch.Patch.Url = L"C:\\evil\\p.zip";
	Check(!launcher::Asset_Sources_Allowed(launcher::DefaultFeedUrl, local_patch, error) && error.find(L"patch") != std::wstring::npos, "a local patch path from an https feed is refused");
	local_patch = update;
	local_patch.Files.Url = L"http://h/f.json";
	Check(!launcher::Asset_Sources_Allowed(launcher::DefaultFeedUrl, local_patch, error), "a plain http file list from an https feed is refused");
	Check(launcher::Asset_Sources_Allowed(L"C:\\feed\\latest.json", local_patch, error), "a local feed may name local patch files");

	Check(launcher::Read_Config(L"[Update]\r\nPatchMaxPercent=60\r\n").PatchMaxPercent == 60, "[Update] PatchMaxPercent= is read");
	Check(launcher::Read_Config(L"[Update]\r\nPatchMaxPercent=0\r\n").PatchMaxPercent == 0, "and 0 is allowed");
	Check(launcher::Read_Config(L"[Update]\r\nPatchMaxPercent=101\r\n").PatchMaxPercent == 80 && launcher::Read_Config(L"[Update]\r\nPatchMaxPercent=many\r\n").PatchMaxPercent == 80 && launcher::Read_Config(L"").PatchMaxPercent == 80, "a value over 100, text, or no key keeps 80");

	Check(launcher::Download_Size_Text(3250000) == L"3.1 MB" && launcher::Download_Size_Text(820 * 1024) == L"820 KB" && launcher::Download_Size_Text(12) == L"12 bytes", "download sizes read as MB, KB or bytes");
	Check(launcher::Files_Asset_Name(L"beta35") == L"OpenYR-beta35-files.json" && launcher::Patch_Asset_Name(L"beta35", L"beta34.1") == L"OpenYR-beta35-patch-from-beta34.1.zip", "the asset names follow the documented pattern");
}


// A download stops at the limit, and at the length the server declared.
void Test_Save_Revision(void)
{
	Check(launcher::File_List_Save_Revision("\xEF\xBB\xBF{\"format\":1,\"saves\":189,\"files\":[]}") == 189, "a file list gives its save revision");
	Check(launcher::File_List_Save_Revision("{\"format\":1,\"files\":[]}") == 0, "an older file list gives none");
	Check(launcher::File_List_Save_Revision("{\"saves\":\"189\"}") == 0 && launcher::File_List_Save_Revision("<html>") == 0, "a list that does not parse gives none");
}


void Test_Download_Size(void)
{
	std::uint64_t const limit = launcher::DownloadLimit;
	Check(launcher::Download_Size_Allowed(0, 0) && launcher::Download_Size_Allowed(0, limit), "a download of unknown length is allowed up to the limit");
	Check(!launcher::Download_Size_Allowed(0, limit + 1), "and stops one byte past it");
	Check(launcher::Download_Size_Allowed(52428800, 52428800) && launcher::Download_Size_Allowed(52428800, 1024), "a download within its declared length is allowed");
	Check(!launcher::Download_Size_Allowed(1000, 1001), "a download that passes its declared length is refused");
	Check(launcher::Download_Size_Allowed(limit, limit) && !launcher::Download_Size_Allowed(limit + 1, 0), "a declared length over the limit is refused before any byte arrives");
	Check(!launcher::Download_Size_Allowed(0xFFFFFFFFull + 1, 0), "a length above 4 GB is refused rather than truncated");
}


void Test_Sources_And_Config(void)
{
	Check(launcher::Source_Kind(L"https://api.github.com/x") == launcher::SourceType::Https, "an https URL is fetched over the network");
	Check(launcher::Source_Kind(L"C:\\feed\\latest.json") == launcher::SourceType::LocalFile, "an absolute path is a local file");
	Check(launcher::Source_Kind(L"c:/feed/latest.json") == launcher::SourceType::LocalFile, "a path with forward slashes is a local file");
	Check(launcher::Source_Kind(L"http://example.test/feed") == launcher::SourceType::Refused, "a plain http URL is refused");
	Check(launcher::Source_Kind(L"relative\\feed.json") == launcher::SourceType::Refused, "a relative path is refused");
	Check(launcher::Source_Kind(L"") == launcher::SourceType::Refused, "an empty source is refused");

	launcher::ConfigType defaults = launcher::Read_Config(L"[Paths]\r\nDataDirectory=C:\\Yuri\r\n");
	Check(defaults.DataDirectory == L"C:\\Yuri" && defaults.UserDirectory == L"user", "the data directory is read and the user directory defaults to user");
	Check(defaults.FeedUrl == launcher::DefaultFeedUrl && defaults.Check, "the feed defaults to the GitHub release feed and checking is on");

	launcher::ConfigType set = launcher::Read_Config(L"; comment\r\n[Update]\r\nFeedURL=C:\\local\\feed.json\r\nCheck = No\r\n");
	Check(set.FeedUrl == L"C:\\local\\feed.json" && !set.Check, "FeedURL and Check are read; Check=No turns checking off");
	Check(defaults.OfferExperimental && !launcher::Read_Config(L"[Update]\r\nOfferExperimental=no\r\n").OfferExperimental, "OfferExperimental is on by default and off with no");

	launcher::ConfigType zero = launcher::Read_Config(L"[Update]\r\nCheck=0\r\n");
	Check(!zero.Check, "Check=0 turns checking off");

	std::wstring value;
	std::wstring const ini = L"[Paths]\r\n; not a key=ignored\r\nDataDirectory=C:\\First\r\nDataDirectory=C:\\Second\r\n[paths]\r\nMods=Mods\\a=b\r\n";
	Check(launcher::Ini_Value(ini, L"Paths", L"DataDirectory", value) && value == L"C:\\First", "the first match wins, and a comment line is skipped");
	Check(launcher::Ini_Value(ini, L"PATHS", L"Mods", value) && value == L"Mods\\a=b", "section and key names ignore case, and a value may hold '='");
	Check(!launcher::Ini_Value(ini, L"Paths", L"Missing", value), "a missing key reports false");

	std::wstring const commented = L"[Paths] ; where the game lives\r\nDataDirectory=C:\\Games\\RA2 ; my copy\r\n[Update]\r\nCheck=no ; skip the update question\r\nFeedURL=C:\\feed.json;\r\n";
	launcher::ConfigType const trailing = launcher::Read_Config(commented);
	Check(trailing.DataDirectory == L"C:\\Games\\RA2", "a comment after a value is not part of the value, as the game reads it");
	Check(!trailing.Check, "Check=no with a comment after it turns checking off");
	Check(trailing.FeedUrl == L"C:\\feed.json", "a ';' that ends a value leaves the value");
	Check(launcher::Ini_Value(commented, L"paths", L"DataDirectory", value) && value == L"C:\\Games\\RA2", "a comment after a section heading leaves the section");
}


void Test_Game_Offer(void)
{
	launcher::UpdateType const offer = launcher::Evaluate_Feed(L"beta22", L"C:\\feed.json", Release_Json);
	Check(offer.Offer && offer.Tag == L"beta23", "a feed read for the game offers beta23 to beta22 and keeps the tag");
	Check(!launcher::Evaluate_Feed(L"beta23", L"C:\\feed.json", Release_Json).Offer, "a feed naming the installed beta offers nothing");

	// A release list: the newest qualifying beta wins, whether it is a prerelease or a full release.
	std::string const list_full = "[{\"tag_name\":\"beta24\",\"draft\":false,\"prerelease\":true,\"assets\":[{\"name\":\"OpenYR-beta24-Setup.exe\",\"browser_download_url\":\"C:/t/a.exe\"},{\"name\":\"OpenYR-beta24-Setup.exe.sha256\",\"browser_download_url\":\"C:/t/a.sha\"}]},"
		"{\"tag_name\":\"beta25\",\"draft\":true,\"prerelease\":false,\"assets\":[{\"name\":\"OpenYR-beta25-Setup.exe\",\"browser_download_url\":\"C:/t/b.exe\"},{\"name\":\"OpenYR-beta25-Setup.exe.sha256\",\"browser_download_url\":\"C:/t/b.sha\"}]},"
		"{\"tag_name\":\"beta23\",\"draft\":false,\"prerelease\":false,\"assets\":[{\"name\":\"OpenYR-beta23-Setup.exe\",\"browser_download_url\":\"C:/t/c.exe\"},{\"name\":\"OpenYR-beta23-Setup.exe.sha256\",\"browser_download_url\":\"C:/t/c.sha\"}]}]";
	launcher::UpdateType const newest = launcher::Evaluate_Feed(L"beta22", L"C:\\feed.json", list_full);
	Check(newest.Offer && newest.Tag == L"beta24" && newest.Experimental, "of a prerelease and an older full release, the newest is offered and marked experimental");
	launcher::UpdateType const stable_only = launcher::Evaluate_Feed(L"beta22", L"C:\\feed.json", list_full, launcher::DefaultPatchMaxPercent, false);
	Check(stable_only.Offer && stable_only.Tag == L"beta23" && !stable_only.Experimental, "with experimental builds off, the newest full release is offered");
	launcher::UpdateType const on_pre = launcher::Evaluate_Feed(L"beta24", L"C:\\feed.json", list_full);
	Check(!on_pre.Offer && on_pre.InstalledExperimental, "an installed beta that the feed lists as a prerelease is experimental, and nothing newer is offered");
	Check(!launcher::Evaluate_Feed(L"beta23", L"C:\\feed.json", list_full, launcher::DefaultPatchMaxPercent, false).InstalledExperimental, "an installed full release is not experimental");

	launcher::UpdateType const broken = launcher::Evaluate_Feed(L"beta22", L"C:\\feed.json", "not json");
	Check(!broken.Offer && broken.Reason.find(L"Update check skipped") == 0, "a feed that does not parse offers nothing and says the check was skipped");

	std::string const local_assets = Release_Json;
	Check(launcher::Evaluate_Feed(L"beta22", L"https://api.github.com/x", local_assets).Offer, "a web feed naming https assets is offered");

	std::string file_assets = local_assets;
	for (std::string::size_type at; (at = file_assets.find("https://github.com/")) != std::string::npos; ) {
		file_assets.replace(at, 19, "C:/stolen/");
	}
	launcher::UpdateType const refused = launcher::Evaluate_Feed(L"beta22", L"https://api.github.com/x", file_assets);
	Check(!refused.Offer && refused.Reason.find(L"web feed may not") != std::wstring::npos, "a web feed naming local assets is refused");
	Check(launcher::Evaluate_Feed(L"beta22", L"C:\\feed.json", file_assets).Offer, "a local feed may name local assets");

	std::uint32_t process = 0;
	Check(launcher::Parse_Process_Id(L"4242", process) && process == 4242, "a process id of digits reads");
	Check(!launcher::Parse_Process_Id(L"", process) && !launcher::Parse_Process_Id(L"0", process), "an empty or zero process id is refused");
	Check(!launcher::Parse_Process_Id(L"12a", process) && !launcher::Parse_Process_Id(L"-5", process) && !launcher::Parse_Process_Id(L" 7", process), "a process id with anything but digits is refused");
	Check(!launcher::Parse_Process_Id(L"4294967296", process) && launcher::Parse_Process_Id(L"4294967295", process) && process == 0xFFFFFFFFu, "a process id past 32 bits is refused");
	Check(launcher::Update_Now_Command(L"C:\\Games\\Open YR\\OpenYR.exe", 77) == L"\"C:\\Games\\Open YR\\OpenYR.exe\" /UPDATENOW=77", "the update-now command quotes the launcher path and gives the process id");

	Check(!launcher::Read_Config(L"").AskInLauncher, "the launcher does not ask about updates by default");
	Check(launcher::Read_Config(L"[Update]\r\nAskInLauncher=Yes ; old way\r\n").AskInLauncher, "AskInLauncher=yes makes the launcher ask");
	Check(!launcher::Read_Config(L"[Update]\r\nAskInLauncher=no\r\n").AskInLauncher, "AskInLauncher=no keeps the question in the game");
}


void Test_Quoting(void)
{
	std::vector<std::wstring> const args = {
		L"plain",
		L"with space",
		L"quote\"inside",
		L"back\\slash\\",
		L"trailing\\\\",
		L"tab\there",
		L"",
		L"/DIR=C:\\Games\\Open YR\\",
		L"\\\"edge\\\"",
	};

	std::wstring line = L"app.exe";
	for (std::wstring const & arg : args) {
		line += L" " + launcher::Quote_Argument(arg);
	}

	int count = 0;
	LPWSTR * parsed = CommandLineToArgvW(line.c_str(), &count);
	bool same = parsed != nullptr && count == static_cast<int>(args.size()) + 1;
	for (std::size_t index = 0; same && index < args.size(); index++) {
		same = args[index] == parsed[index + 1];
	}
	if (parsed != nullptr) {
		LocalFree(parsed);
	}
	Check(same, "quoted arguments come back from CommandLineToArgvW unchanged");

	Check(launcher::Quote_Argument(L"-SPAWN") == L"-SPAWN", "a plain argument is not wrapped");
}


// The update copy deletes its own folder when it ends. Started by hand from the install folder, it
// must not delete that.
void Test_Update_Folder(void)
{
	std::wstring const temp = L"C:\\Users\\Player\\AppData\\Local\\Temp\\";
	Check(launcher::Is_Update_Folder(temp + L"OpenYR-Update-1234-0123456789abcdef", temp), "an OpenYR-Update folder in the temporary folder may be removed");
	Check(launcher::Is_Update_Folder(L"c:/users/player/appdata/local/temp/openyr-update-1-ab/", L"C:\\Users\\Player\\AppData\\Local\\Temp"), "the comparison ignores case, slash direction and a trailing separator");
	Check(!launcher::Is_Update_Folder(L"C:\\Games\\OpenYR", temp), "the install folder may not");
	Check(!launcher::Is_Update_Folder(temp + L"OpenYR-Update-", temp), "a name that is only the prefix may not");
	Check(!launcher::Is_Update_Folder(temp + L"Other", temp) && !launcher::Is_Update_Folder(temp.substr(0, temp.size() - 1), temp), "another folder, or the temporary folder itself, may not");
	Check(!launcher::Is_Update_Folder(temp + L"Sub\\OpenYR-Update-1-ab", temp), "an update-named folder deeper than the temporary folder may not");
	Check(!launcher::Is_Update_Folder(L"C:\\OpenYR-Update-1-ab", temp), "an update-named folder elsewhere may not");
	Check(!launcher::Is_Update_Folder(L"", temp) && !launcher::Is_Update_Folder(temp + L"OpenYR-Update-1", L""), "an empty folder or an empty temporary folder never matches");

	Check(launcher::Is_Safe_For_Cmd(L"C:\\Users\\Player One\\AppData\\Local\\Temp\\OpenYR-Update-1-ab"), "a path with spaces can go inside a quoted cmd.exe argument");
	Check(!launcher::Is_Safe_For_Cmd(L"C:\\Users\\50%off\\Temp") && !launcher::Is_Safe_For_Cmd(L"C:\\a\"b") && !launcher::Is_Safe_For_Cmd(L"C:\\a\nb") && !launcher::Is_Safe_For_Cmd(L""), "a percent sign, a quote, a line end or nothing is refused");
}


// True when an access-allowed entry of the list names the well-known SID.
bool Acl_Grants(PACL acl, WELL_KNOWN_SID_TYPE type)
{
	BYTE sid[SECURITY_MAX_SID_SIZE] = {};
	DWORD size = sizeof(sid);
	if (!CreateWellKnownSid(type, nullptr, sid, &size)) {
		return false;
	}

	for (DWORD index = 0; index < acl->AceCount; index++) {
		void * entry = nullptr;
		if (GetAce(acl, index, &entry) && static_cast<ACE_HEADER *>(entry)->AceType == ACCESS_ALLOWED_ACE_TYPE
			&& EqualSid(&static_cast<ACCESS_ALLOWED_ACE *>(entry)->SidStart, sid)) {
			return true;
		}
	}
	return false;
}


// The folder an update runs from is closed to other users, so a user who shares the temporary folder
// cannot swap the downloaded setup or plant a DLL beside the update copy.
void Test_Private_Folder(void)
{
	std::wstring const first = launcher::Random_Hex(8);
	Check(first.size() == 16 && first.find_first_not_of(L"0123456789abcdef") == std::wstring::npos, "the random name is sixteen hex digits");
	Check(first != launcher::Random_Hex(8), "and two random names differ");
	Check(launcher::Random_Hex(0).empty(), "no bytes give no name");

	wchar_t temp[MAX_PATH] = {};
	GetTempPathW(MAX_PATH, temp);
	std::wstring const folder = std::wstring(temp) + L"openyr-private-test-" + std::to_wstring(GetCurrentProcessId()) + L"-" + first;

	std::wstring error;
	Check(launcher::Create_Private_Folder(folder, error), "a private folder is created");
	Check(!launcher::Create_Private_Folder(folder, error) && !error.empty(), "a folder that already exists is refused, not taken over");
	Check(!launcher::Create_Private_Folder(folder + L"\\missing\\child", error), "a folder whose parent is missing is refused");

	PACL acl = nullptr;
	PSECURITY_DESCRIPTOR descriptor = nullptr;
	DWORD const status = GetNamedSecurityInfoW(folder.c_str(), SE_FILE_OBJECT, DACL_SECURITY_INFORMATION, nullptr, nullptr, &acl, nullptr, &descriptor);
	Check(status == ERROR_SUCCESS && acl != nullptr, "the folder's access list can be read");
	if (status == ERROR_SUCCESS && acl != nullptr) {
		bool inherited = false;
		for (DWORD index = 0; index < acl->AceCount; index++) {
			void * entry = nullptr;
			if (GetAce(acl, index, &entry) && (static_cast<ACE_HEADER *>(entry)->AceFlags & INHERITED_ACE) != 0) {
				inherited = true;
			}
		}
		Check(!inherited, "no entry is inherited from the temporary folder");
		Check(acl->AceCount == 2 && Acl_Grants(acl, WinLocalSystemSid), "it holds two entries, one of them SYSTEM");
		Check(!Acl_Grants(acl, WinWorldSid) && !Acl_Grants(acl, WinBuiltinUsersSid) && !Acl_Grants(acl, WinAuthenticatedUserSid), "and none for Everyone, Users or Authenticated Users");
	}
	if (descriptor != nullptr) {
		LocalFree(descriptor);
	}

	RemoveDirectoryW(folder.c_str());
}


// After Restrict_Dll_Search a DLL beside the program or in the current folder is no longer found,
// while a System32 DLL still loads. This changes the process's DLL search for the rest of the run, so
// it is the last test.
void Test_Dll_Search(void)
{
	wchar_t system[MAX_PATH] = {};
	GetSystemDirectoryW(system, MAX_PATH);
	std::wstring const real = std::wstring(system) + L"\\version.dll";

	wchar_t temp[MAX_PATH] = {};
	GetTempPathW(MAX_PATH, temp);
	std::wstring const folder = std::wstring(temp) + L"openyr-dll-probe-" + std::to_wstring(GetCurrentProcessId());
	CreateDirectoryW(folder.c_str(), nullptr);
	std::wstring const in_cwd = folder + L"\\openyr-probe-cwd.dll";
	bool const cwd_ready = CopyFileW(real.c_str(), in_cwd.c_str(), FALSE) != 0;

	wchar_t module[MAX_PATH] = {};
	GetModuleFileNameW(nullptr, module, MAX_PATH);
	// Named for this process, as the program's folder is shared by every copy of this test that runs.
	std::wstring const app_name = L"openyr-probe-app-" + std::to_wstring(GetCurrentProcessId()) + L".dll";
	std::wstring app_dll = module;
	app_dll = app_dll.substr(0, app_dll.find_last_of(L'\\')) + L"\\" + app_name;
	bool const app_ready = CopyFileW(real.c_str(), app_dll.c_str(), FALSE) != 0;

	wchar_t old_directory[MAX_PATH] = {};
	GetCurrentDirectoryW(MAX_PATH, old_directory);
	SetCurrentDirectoryW(folder.c_str());

	// Before the call the planted copies load, which is what the call must stop.
	HMODULE const cwd_before = cwd_ready ? LoadLibraryW(L"openyr-probe-cwd.dll") : nullptr;
	HMODULE const app_before = app_ready ? LoadLibraryW(app_name.c_str()) : nullptr;
	if (cwd_before != nullptr) {
		FreeLibrary(cwd_before);
	}
	if (app_before != nullptr) {
		FreeLibrary(app_before);
	}
	Check(cwd_before != nullptr || app_before != nullptr || !(cwd_ready || app_ready), "before the call, a DLL in the current or program folder is found");

	Check(dll_search::Restrict_Dll_Search(), "the search is restricted to System32");

	if (cwd_ready) {
		HMODULE const after = LoadLibraryW(L"openyr-probe-cwd.dll");
		Check(after == nullptr && GetLastError() == ERROR_MOD_NOT_FOUND, "afterwards a DLL in the current folder is not loaded");
		if (after != nullptr) {
			FreeLibrary(after);
		}
	}
	if (app_ready) {
		HMODULE const after = LoadLibraryW(app_name.c_str());
		Check(after == nullptr && GetLastError() == ERROR_MOD_NOT_FOUND, "afterwards a DLL beside the program is not loaded");
		if (after != nullptr) {
			FreeLibrary(after);
		}
	}

	HMODULE const system_dll = LoadLibraryW(L"version.dll");
	Check(system_dll != nullptr, "and a System32 DLL still loads by name");
	if (system_dll != nullptr) {
		FreeLibrary(system_dll);
	}

	SetCurrentDirectoryW(old_directory);
	DeleteFileW(in_cwd.c_str());
	DeleteFileW(app_dll.c_str());
	RemoveDirectoryW(folder.c_str());
}


void Test_Net_Failures(void)
{
	using launcher::NetFailureType;
	using launcher::NetStepType;

	NetFailureType timeout;
	timeout.Host = L"release-assets.githubusercontent.com";
	timeout.Item = L"OpenYR-beta36.2-Setup.exe";
	timeout.Step = NetStepType::Answer;
	timeout.Code = 12002;
	std::wstring const text = launcher::Describe_Net_Failure(timeout);
	Check(text.find(L"release-assets.githubusercontent.com") != std::wstring::npos && text.find(L"timed out") != std::wstring::npos && text.find(L"OpenYR-beta36.2-Setup.exe") != std::wstring::npos,
		"a timeout names the host that failed, the file and the cause");
	Check(text.find(L"No answer") == std::wstring::npos, "the old catch-all wording is gone");
	std::wstring const detail = launcher::Net_Failure_Detail(timeout);
	Check(detail.find(L"waiting for the answer") != std::wstring::npos && detail.find(L"12002") != std::wstring::npos, "the log line has the step and the WinHTTP code");

	Check(launcher::Net_Error_Text(12007).find(L"DNS") != std::wstring::npos, "12007 reads as a name that was not found");
	Check(launcher::Net_Error_Text(12031) == L"the connection was dropped" || launcher::Net_Error_Text(12031).find(L"error 12031") != std::wstring::npos, "12031 has a reading");
	Check(launcher::Net_Error_Text(12157).find(L"TLS") != std::wstring::npos, "12157 reads as a TLS failure");
	Check(launcher::Net_Error_Text(12178).find(L"proxy") != std::wstring::npos, "12178 reads as a proxy problem");
	Check(launcher::Net_Error_Text(99999) == L"error 99999", "an unknown code is shown as its number");

	NetFailureType refused;
	refused.Host = L"api.github.com";
	refused.Status = 403;
	Check(launcher::Describe_Net_Failure(refused).find(L"rate limit") != std::wstring::npos && launcher::Describe_Net_Failure(refused).find(L"403") != std::wstring::npos, "403 mentions the rate limit and the status");
	NetFailureType cut;
	cut.Host = L"github.com";
	Check(launcher::Describe_Net_Failure(cut).find(L"stopped before it was complete") != std::wstring::npos, "a cut-off body says the download stopped");

	// Which failures another try can fix.
	auto const retry = [](std::uint32_t code, unsigned status) {
		NetFailureType failure;
		failure.Code = code;
		failure.Status = status;
		return launcher::Is_Retryable_Failure(failure);
	};
	Check(retry(12002, 0) && retry(12007, 0) && retry(12029, 0) && retry(12030, 0) && retry(12031, 0) && retry(12152, 0) && retry(0, 0), "timeouts, DNS, refused, dropped, reset and cut-off bodies are retried");
	Check(retry(0, 502) && retry(0, 503) && retry(0, 504) && retry(0, 429) && retry(0, 408) && retry(0, 500), "busy-server statuses are retried");
	Check(!retry(0, 403) && !retry(0, 404) && !retry(0, 401) && !retry(0, 410), "refusals and missing files are not retried");
	Check(!retry(12037, 0) && !retry(12044, 0) && !retry(12045, 0) && !retry(12169, 0) && !retry(12005, 0), "certificate and address errors are not retried");
	Check(launcher::MaxDownloadAttempts == 4, "a download gets four tries");
	Check(launcher::Retry_Delay_Ms(1) == 0 && launcher::Retry_Delay_Ms(2) == 2000 && launcher::Retry_Delay_Ms(3) == 6000 && launcher::Retry_Delay_Ms(4) == 15000, "the wait grows: 2 s, 6 s, 15 s");
}


void Test_Resume_And_Redirects(void)
{
	using launcher::ResumeActionType;
	auto const plan = [](std::uint64_t have, unsigned status, wchar_t const * range, std::uint64_t length) {
		return launcher::Plan_Resume(have, status, range, length);
	};

	launcher::ResumeDecisionType d = plan(0, 200, L"", 5000);
	Check(d.Action == ResumeActionType::Restart && d.Total == 5000, "a first download writes from the start and knows its size");
	d = plan(1000, 206, L"bytes 1000-4999/5000", 4000);
	Check(d.Action == ResumeActionType::Append && d.Total == 5000, "a range answer that starts where the part ends is appended");
	d = plan(1000, 200, L"", 5000);
	Check(d.Action == ResumeActionType::Restart && d.Total == 5000, "a server that ignores the range sends the whole file, which restarts it");
	d = plan(1000, 206, L"bytes 2000-4999/5000", 3000);
	Check(d.Action == ResumeActionType::Discard, "a range that starts elsewhere is refused");
	d = plan(1000, 206, L"", 4000);
	Check(d.Action == ResumeActionType::Discard, "a range answer without Content-Range is refused");
	d = plan(1000, 206, L"bytes 1000-4999/6000", 4000);
	Check(d.Action == ResumeActionType::Discard, "a body that does not reach the stated end is refused");
	d = plan(5000, 416, L"bytes */5000", 0);
	Check(d.Action == ResumeActionType::Complete && d.Total == 5000, "416 with the part equal to the whole file means it is complete");
	d = plan(5000, 416, L"bytes */7000", 0);
	Check(d.Action == ResumeActionType::Discard, "416 for another size discards the part");
	d = plan(1000, 206, L"bytes 1000-4999/*", 4000);
	Check(d.Action == ResumeActionType::Append && d.Total == 5000, "an unknown total is taken from the body length");
	d = plan(1000, 404, L"", 0);
	Check(d.Action == ResumeActionType::Discard, "any other status discards the part");

	Check(launcher::Url_File_Name(L"https://github.com/mentalhomiega/OpenYR/releases/download/beta36.2/OpenYR-beta36.2-Setup.exe") == L"OpenYR-beta36.2-Setup.exe", "the file name is the end of the path");
	Check(launcher::Url_File_Name(L"https://x.test/a/b.zip?token=1/2#top") == L"b.zip", "a query is not part of the file name");

	Check(launcher::Is_Redirect_Status(302) && launcher::Is_Redirect_Status(301) && launcher::Is_Redirect_Status(307) && launcher::Is_Redirect_Status(308) && launcher::Is_Redirect_Status(303), "the redirect statuses");
	Check(!launcher::Is_Redirect_Status(200) && !launcher::Is_Redirect_Status(304) && !launcher::Is_Redirect_Status(404), "other statuses are not redirects");

	std::wstring const from = L"https://github.com/mentalhomiega/OpenYR/releases/download/beta36.2/a.exe";
	Check(launcher::Resolve_Redirect(from, L"https://release-assets.githubusercontent.com/x/y?sig=1://2") == L"https://release-assets.githubusercontent.com/x/y?sig=1://2", "an absolute https redirect is kept");
	Check(launcher::Resolve_Redirect(from, L"/other/path?q=http://a") == L"https://github.com/other/path?q=http://a", "a path redirect stays on the host, even with :// in its query");
	Check(launcher::Resolve_Redirect(from, L"b.exe") == L"https://github.com/mentalhomiega/OpenYR/releases/download/beta36.2/b.exe", "a relative redirect joins the folder");
	Check(launcher::Resolve_Redirect(from, L"//cdn.test/c.exe") == L"https://cdn.test/c.exe", "a scheme-relative redirect takes https");
	Check(launcher::Resolve_Redirect(from, L"http://evil.test/a.exe").empty(), "a redirect to plain http is refused");
	Check(launcher::Resolve_Redirect(from, L"ftp://evil.test/a.exe").empty() && launcher::Resolve_Redirect(from, L"").empty(), "other schemes and an empty Location are refused");
	Check(launcher::Resolve_Redirect(from, L"C:\\Windows\\win.ini").compare(0, 19, L"https://github.com/") == 0, "a local-looking path stays a path on the sending host");
	Check(launcher::Source_Kind(L"http://127.0.0.1:8080/a") == launcher::SourceType::Refused, "loopback http is refused unless the test switch is set");
}


void Test_Patch_Versus_Full(void)
{
	// The release lists patches from the two previous builds only, so a 35.x player has none and gets the full setup.
	auto const asset = [](std::wstring const & name, std::uint64_t size) {
		launcher::AssetType a;
		a.Name = name;
		a.Url = L"https://github.com/mentalhomiega/OpenYR/releases/download/beta36.2/" + name;
		a.Size = size;
		return a;
	};
	launcher::ReleaseType release;
	release.Tag = L"beta36.2";
	release.Assets = {asset(L"OpenYR-beta36.2-Setup.exe", 100000000), asset(L"OpenYR-beta36.2-Setup.exe.sha256", 90), asset(L"OpenYR-beta36.2-files.json", 40000),
		asset(L"OpenYR-beta36.2-patch-from-beta36.1.zip", 5000000), asset(L"OpenYR-beta36.2-patch-from-beta36.zip", 9000000)};

	launcher::UpdateType update = launcher::Decide_Update(L"beta36.1", release);
	Check(update.Offer && update.UsePatch && update.DownloadBytes == 5000000, "a player one build back gets the small patch");
	update = launcher::Decide_Update(L"beta35.2", release);
	Check(update.Offer && !update.UsePatch && update.DownloadBytes == 100000000 && update.Setup.Name == L"OpenYR-beta36.2-Setup.exe", "a 35.x player has no patch and is offered the full setup");
	Check(update.Reason.find(L"available") != std::wstring::npos, "that is a normal offer, not an error");
	release.Assets[3].Size = 90000000;
	update = launcher::Decide_Update(L"beta36.1", release);
	Check(update.Offer && !update.UsePatch, "a patch that saves too little falls back to the full setup");
}

void Test_Text(void)
{
	Check(launcher::Utf8_To_Wide("caf\xC3\xA9") == L"caf\u00E9", "UTF-8 text converts to wide text");
	Check(launcher::Wide_To_Utf8(L"caf\u00E9") == "caf\xC3\xA9", "wide text converts back to UTF-8");
}

}

int main()
{
	Test_Beta_Names();
	Test_Json();
	Test_Json_Hostile();
	Test_Release_And_Assets();
	Test_Checksum();
	Test_Decision();
	Test_Asset_Sources();
	Test_Patch_Choice();
	Test_Download_Size();
	Test_Save_Revision();
	Test_Sources_And_Config();
	Test_Game_Offer();
	Test_Quoting();
	Test_Update_Folder();
	Test_Private_Folder();
	Test_Text();
	Test_Net_Failures();
	Test_Resume_And_Redirects();
	Test_Patch_Versus_Full();
	Test_Dll_Search();

	if (Failures != 0) {
		std::printf("%d check(s) failed.\n", Failures);
		return 1;
	}
	std::printf("All launcher checks passed.\n");
	return 0;
}
