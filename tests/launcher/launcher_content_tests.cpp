/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Drives the content logic of the launcher's content window: the data file, the state of packages and
// mods, source identification, copying and the mod download. Fake files in temporary folders stand in
// for the game; no game asset, network or window is used.

#include <windows.h>

#include <miniz/miniz.h>

#include "launcher_content.h"
#include "launcher_pack.h"
#include "setup_files.h"
#include "launcher_core.h"
#include "launcher_modlist.h"
#include "launcher_report.h"
#include "launcher_patch.h"
#include "launcher_system.h"
#include "../../code/modchoice.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace {

namespace fs = std::filesystem;
namespace content = launcher::content;

int Failures = 0;

void Check(bool condition, char const * what)
{
	std::printf("%-76s %s\n", what, condition ? "ok" : "FAILED");

	if (!condition) {
		Failures++;
	}
}


void Write(fs::path const & path, std::string const & data)
{
	fs::create_directories(path.parent_path());
	std::ofstream(path, std::ios::binary) << data;
}


std::string Read(fs::path const & path)
{
	std::ifstream file(path, std::ios::binary);
	return std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}


fs::path Fresh(char const * name)
{
	fs::path const folder = fs::temp_directory_path() / (std::string("openyr-content-test-") + name + "-" + std::to_string(GetCurrentProcessId()));
	fs::remove_all(folder);
	fs::create_directories(folder);
	return folder;
}


// Bytes that do not compress, so a zip of them is as large as they are.
std::string Noise(std::size_t size)
{
	std::string bytes(size, 'a');
	std::uint32_t seed = 12345;
	for (char & c : bytes) {
		seed = seed * 1664525u + 1013904223u;
		c = static_cast<char>(seed >> 24);
	}
	return bytes;
}


std::string Make_Zip(std::vector<std::pair<std::string, std::string>> const & entries)
{
	mz_zip_archive zip{};
	mz_zip_writer_init_heap(&zip, 0, 0);
	for (auto const & [name, data] : entries) {
		mz_zip_writer_add_mem(&zip, name.c_str(), data.data(), data.size(), MZ_DEFAULT_COMPRESSION);
	}
	void * buffer = nullptr;
	std::size_t size = 0;
	mz_zip_writer_finalize_heap_archive(&zip, &buffer, &size);
	std::string bytes(static_cast<char const *>(buffer), size);
	mz_zip_writer_end(&zip);
	free(buffer);
	return bytes;
}


char const * const SampleData =
	"; test data\n"
	"[Package.RA2]\nName=Base\nDescription=Base files\nRequired=yes\nFiles=ra2.mix, language.mix\n"
	"[Package.YR]\nName=Yuri\nRequired=yes\nFiles=ra2md.mix, audiomd.mix|audio.mix\nOptional=expandmd01.mix\n"
	"[Package.Movies]\nName=Movies\nFiles=movmd*.mix|movies*.mix\n"
	"[Source.Fixed]\nName=Fixed source\nKind=folder\nFolder=%OPENYR_TEST_SOURCE%\nSubFolder=INSTALL\n"
	"[Source.Other]\nName=Another folder\nKind=browse\nSubFolder=INSTALL\n"
	"[Mod.Base]\nName=Base mod\nVersion=1.2\nFolder=BaseMod\nWebsite=https://example.org/base\nModDB=https://www.moddb.com/mods/base\nCommunity=http://insecure.example\n"
	"[Mod.Addon]\nName=Addon\nVersion=2.0\nFolder=Addon\nNeeds=Base\n";


void Test_Parse(void)
{
	content::DataType data;
	std::wstring error;
	Check(content::Parse_Data(SampleData, data, error), "the sample data file parses");
	Check(data.Packages.size() == 3 && data.Sources.size() == 2 && data.Mods.size() == 2, "it holds 3 packages, 2 sources and 2 mods");
	Check(data.Packages[0].Required && !data.Packages[2].Required, "Required= is read");
	Check(data.Packages[1].Files.size() == 2 && data.Packages[1].Files[1].size() == 2, "alternatives are split at |");
	Check(data.Mods[0].Links.size() == 2 && data.Mods[0].Links[0].Label == L"Website" && data.Mods[0].Links[1].Label == L"ModDB", "links are in order: website, then ModDB");
	Check(!data.Warnings.empty(), "an http:// community link is dropped with a warning");
	Check(data.Mods[1].Links.empty(), "a mod with no links has none");

	Check(content::Parse_Data(std::string("\xEF\xBB\xBF") + "[Package.B]\nName=b\nFiles=b.mix\n", data, error) && data.Packages.size() == 1, "a byte order mark before the first section is ignored");
	Check(!content::Parse_Data("[Source.X]\nName=x\nKind=floppy\n", data, error), "an unknown source kind is refused");
	Check(!content::Parse_Data("[Package.X]\nName=x\n", data, error), "a package with no Files is refused");
	Check(!content::Parse_Data("[Package.X]\nName=x\nFiles=|, ,\n", data, error), "a Files list of only separators is refused");
	Check(content::Parse_Data("[Package.X]\nName=x\nFiles=a.mix, |\n", data, error) && data.Packages.size() == 1 && data.Packages[0].Files.size() == 1, "an entry of only separators is skipped");
	Check(content::Package_States(data, content::PlacesType()).size() == 1, "its package can be checked without a crash");
	Check(!content::Parse_Data("[Package.X]\nName=x\nFiles=a.mix\nKnown=a.mix,12,notahash\n", data, error), "a bad digest is refused");
	Check(!content::Parse_Data("[Mod.X]\nName=x\nFolder=..\\evil\n", data, error), "a mod folder with a separator is refused");
	Check(!content::Parse_Data("[Mod.X]\nName=x\nFolder=X\nDownloadUrl=https://example.org/x.zip\n", data, error), "a download without size and digest is refused");
	Check(!content::Parse_Data("[Mod.X]\nName=x\nFolder=X\n[Mod.X]\nName=y\nFolder=Y\n", data, error), "a repeated mod id is refused");

	std::string const digest(64, 'a');
	Check(content::Parse_Data("[Mod.X]\nName=x\nFolder=X\nDownloadUrl=https://example.org/x.zip\nDownloadSize=10\nDownloadSha256=" + digest + "\n", data, error) && data.Mods[0].Size == 10, "a complete download entry parses");

	Check(content::Name_Matches(L"mov*.mix", L"MOVMD03.MIX") && !content::Name_Matches(L"mov*.mix", L"ra2.mix") && content::Name_Matches(L"a?c", L"ABC"), "wildcards match without regard to case");
	Check(content::Compare_Versions(L"3.3.6", L"3.10") < 0 && content::Compare_Versions(L"1.0", L"1") == 0 && content::Compare_Versions(L"2", L"1.9.9") > 0, "versions compare number by number");
}


content::PlacesType Places_For(fs::path const & install)
{
	return content::Work_Out_Places(std::string(), install.wstring(), std::wstring());
}


void Test_States(void)
{
	content::DataType data;
	std::wstring error;
	content::Parse_Data(SampleData, data, error);

	fs::path const install = Fresh("states");
	content::PlacesType const places = Places_For(install);

	auto states = content::Package_States(data, places);
	Check(states.size() == 3 && states[0].State == content::StateType::Missing && states[0].MissingFiles.size() == 2, "an empty folder: every package is missing");
	Check(content::Required_Missing(states), "a required package is missing");

	Write(install / "RA2.MIX", "a");
	Write(install / "language.mix", "b");
	Write(install / "ra2md.mix", "c");
	states = content::Package_States(data, places);
	Check(states[0].State == content::StateType::Installed, "file names match without regard to case");
	Check(states[1].State == content::StateType::Missing && states[1].MissingFiles.size() == 1 && states[1].MissingFiles[0] == L"audiomd.mix", "the first alternative is named when none is found");

	Write(install / "audio.mix", "d");
	states = content::Package_States(data, places);
	Check(states[1].State == content::StateType::Installed && !content::Required_Missing(states), "either alternative satisfies an entry");

	Check(states[2].State == content::StateType::Missing, "the optional movies are missing and do not block");
	Write(install / "MOVMD03.MIX", "e");
	Check(content::Package_States(data, places)[2].State == content::StateType::Installed, "a wildcard entry finds a numbered archive");

	// A known size that differs is an update.
	content::DataType known;
	content::Parse_Data("[Package.K]\nName=K\nFiles=ra2.mix\nKnown=ra2.mix,99\n", known, error);
	Check(content::Package_States(known, places)[0].State == content::StateType::UpdateAvailable, "an installed file of another size than known is an update");

	// A second search folder: the data directory named by OPENTS.INI.
	fs::path const data_folder = Fresh("states-data");
	Write(data_folder / "language.mix", "x");
	fs::remove(install / "language.mix");
	std::string const ini = "[Paths]\r\nDataDirectory=" + data_folder.string() + "\r\n";
	content::PlacesType const with_data = content::Work_Out_Places(ini, install.wstring(), std::wstring());
	Check(content::Package_States(data, with_data)[0].State == content::StateType::Installed, "a file in the data directory counts");
	Check(with_data.Mods == install.wstring() + L"\\Mods" && with_data.DataMods == data_folder.wstring() + L"\\Mods", "mods go in the Mods folder of the install folder, and the data directory's Mods folder is kept apart");
	Check(content::Work_Out_Places("", install.wstring(), std::wstring()).DataMods.empty(), "with no separate data directory there is one Mods folder");

	fs::remove_all(install);
	fs::remove_all(data_folder);
}


void Test_Mods(void)
{
	content::DataType data;
	std::wstring error;
	content::Parse_Data(SampleData, data, error);

	fs::path const install = Fresh("mods");
	content::PlacesType const places = Places_For(install);

	auto mods = content::Mod_States(data, places);
	Check(mods[0].State == content::StateType::Missing && mods[1].MissingNeeds.size() == 1 && mods[1].MissingNeeds[0] == L"Base mod", "a missing mod and a mod that needs it");

	Write(install / "Mods" / "BaseMod" / "mod.ini", "[Mod]\nName=Base\nVersion=1.0\n");
	mods = content::Mod_States(data, places);
	Check(mods[0].State == content::StateType::UpdateAvailable && mods[0].InstalledVersion == L"1.0", "an older installed version is an update");
	Check(mods[1].MissingNeeds.empty(), "the dependency is met once its folder exists");

	Write(install / "Mods" / "BaseMod" / "mod.ini", "[Mod]\nName=Base\n");
	Check(content::Mod_States(data, places)[0].State == content::StateType::Installed, "a mod unpacked by hand without a version counts as installed");

	// A mod left in the Mods folder of a separate data directory counts, and the install folder's copy wins.
	fs::path const old_data = Fresh("mods-data");
	std::string const ini = "[Paths]\r\nDataDirectory=" + old_data.string() + "\r\n";
	content::PlacesType const split = content::Work_Out_Places(ini, install.wstring(), std::wstring());
	fs::remove_all(install / "Mods");
	Check(content::Mod_States(data, split)[0].State == content::StateType::Missing, "with no copy in either place a mod is missing");
	Write(old_data / "Mods" / "BaseMod" / "mod.ini", "[Mod]\nName=Base\nVersion=1.0\n");
	Check(content::Mod_States(data, split)[0].State == content::StateType::UpdateAvailable && content::Mod_States(data, split)[0].InstalledVersion == L"1.0", "a mod only in the data directory's Mods folder is installed, and its version is read there");
	Write(install / "Mods" / "BaseMod" / "mod.ini", "[Mod]\nName=Base\nVersion=9.0\n");
	Check(content::Mod_States(data, split)[0].State == content::StateType::Installed && content::Mod_States(data, split)[0].InstalledVersion == L"9.0", "a copy in the install folder is the one that counts");

	fs::remove_all(old_data);
	fs::remove_all(install);
}


std::string const GoodMix(1000, 'g');
std::string const OtherMix(1000, 'o');


void Test_Sources(void)
{
	std::wstring error;
	content::DataType data;

	std::string text = SampleData;
	text += "[Source.Strict]\nName=Strict source\nKind=folder\nFolder=%OPENYR_TEST_STRICT%\nId=ra2md.mix,1000," + launcher::Sha256_Hex(GoodMix) + "\n";
	content::Parse_Data(text, data, error);

	fs::path const root = Fresh("sources");
	SetEnvironmentVariableW(L"OPENYR_TEST_SOURCE", (root / "plain").c_str());
	SetEnvironmentVariableW(L"OPENYR_TEST_STRICT", (root / "strict").c_str());

	Write(root / "plain" / "INSTALL" / "RA2.MIX", "a");
	Write(root / "plain" / "INSTALL" / "language.mix", "b");
	Write(root / "plain" / "INSTALL" / "readme.txt", "not offered");

	content::DiscoverOptionsType options;
	options.UseRegistry = false;
	options.UseDrives = false;
	options.SteamFolder = (root / "nosteam").wstring();

	auto sources = content::Find_Sources(data, options);
	Check(sources.size() == 1 && sources[0].Name == L"Fixed source" && sources[0].Verify == content::VerifyType::Unverified, "a folder with files but no identifying data is found, not verified");
	Check(sources[0].Offers.size() == 1 && sources[0].Offers[0].PackageId == L"RA2" && sources[0].Offers[0].Complete && sources[0].Offers[0].Files.size() == 2, "it offers the base package, complete, found in INSTALL");
	Check(sources[0].Offers[0].Files[0].second == L"RA2.MIX", "a file keeps the name it has in the source");

	Write(root / "strict" / "ra2md.mix", GoodMix);
	sources = content::Find_Sources(data, options);
	Check(sources.size() == 2 && sources[1].Verify == content::VerifyType::Verified, "identifying files that match by size and SHA-256 verify a source");

	Write(root / "strict" / "ra2md.mix", OtherMix);
	sources = content::Find_Sources(data, options);
	Check(sources.size() == 2 && sources[1].Verify == content::VerifyType::Mismatch && sources[1].Offers.empty(), "the same name and size with other content is not offered");

	fs::remove(root / "strict" / "ra2md.mix");
	Write(root / "strict" / "other.txt", "x");
	Check(content::Find_Sources(data, options).size() == 1, "a folder without the identifying file is not that source");

	// Another folder: named by its content when a definition matches, generic otherwise.
	Write(root / "elsewhere" / "ra2md.mix", GoodMix);
	content::FoundSourceType found;
	Check(content::Inspect_Folder(data, (root / "elsewhere").wstring(), found) && found.Name == L"Strict source" && found.Verify == content::VerifyType::Verified, "a browsed folder is named after the source its files identify");
	Write(root / "elsewhere2" / "audio.mix", "q");
	Check(content::Inspect_Folder(data, (root / "elsewhere2").wstring(), found) && found.Name == L"Another folder", "a browsed folder no source claims is Another folder");
	fs::create_directories(root / "empty");
	Check(!content::Inspect_Folder(data, (root / "empty").wstring(), found), "a folder with none of the files offers nothing");

	options.Browsed.push_back((root / "elsewhere2").wstring());
	Check(content::Find_Sources(data, options).size() == 2, "Browsed folders are added to the sources");

	auto const lines = content::Identify_Lines(data, (root / "elsewhere").wstring());
	Check(lines.size() == 1 && lines[0] == L"Id=ra2md.mix,1000," + launcher::Utf8_To_Wide(launcher::Sha256_Hex(GoodMix)), "Identify_Lines writes name, size and digest");

	SetEnvironmentVariableW(L"OPENYR_TEST_SOURCE", nullptr);
	SetEnvironmentVariableW(L"OPENYR_TEST_STRICT", nullptr);
	Check(content::Find_Sources(data, options).size() == 1, "a source whose variable is not set is skipped");
	fs::remove_all(root);
}


void Test_Copy(void)
{
	std::wstring error;
	content::DataType data;
	content::Parse_Data("[Package.P]\nName=P\nFiles=a.mix, b.mix\n[Package.K]\nName=K\nFiles=k.mix\nKnown=k.mix,3," + launcher::Sha256_Hex("abc") + "\n", data, error);

	fs::path const root = Fresh("copy");
	std::string const big(3 * 1024 * 1024, 'z');
	Write(root / "src" / "a.mix", big);
	Write(root / "src" / "b.mix", "bee");

	content::OfferType offer;
	offer.PackageId = L"P";
	offer.Complete = true;
	offer.Files = {{(root / "src" / "a.mix").wstring(), L"a.mix"}, {(root / "src" / "b.mix").wstring(), L"b.mix"}};

	content::CopyOptionsType copy;
	copy.Link = false;
	std::uint64_t last_done = 0;
	copy.Progress = [&last_done](std::wstring const &, std::uint64_t done, std::uint64_t) { last_done = done; };
	Check(content::Copy_Offer(data, offer, (root / "dest").wstring(), false, copy, error) == content::ResultType::Done, "a copy finishes");
	Check(Read(root / "dest" / "a.mix") == big && Read(root / "dest" / "b.mix") == "bee" && last_done == big.size() + 3, "both files arrive whole and progress reaches the total");
	Check(!fs::exists(root / "dest" / "a.mix.openyr-part"), "no temporary file is left");

	// An existing file is kept unless replace is set.
	Write(root / "dest" / "b.mix", "old");
	content::Copy_Offer(data, offer, (root / "dest").wstring(), false, copy, error);
	Check(Read(root / "dest" / "b.mix") == "old", "an existing file is kept");
	content::Copy_Offer(data, offer, (root / "dest").wstring(), true, copy, error);
	Check(Read(root / "dest" / "b.mix") == "bee", "replace overwrites it");

	// A link where the volume allows it: the content is the same and no copy was made.
	fs::remove_all(root / "linked");
	content::CopyOptionsType link;
	link.Link = true;
	Check(content::Copy_Offer(data, offer, (root / "linked").wstring(), false, link, error) == content::ResultType::Done && Read(root / "linked" / "a.mix") == big, "a link-or-copy gives the same file");

	// Cancel part way: nothing half written stays.
	fs::remove_all(root / "cancel");
	content::CopyOptionsType cancel;
	cancel.Link = false;
	cancel.Cancelled = []() { return true; };
	Check(content::Copy_Offer(data, offer, (root / "cancel").wstring(), false, cancel, error) == content::ResultType::Cancelled, "a cancel is reported");
	bool leftover = false;
	for (auto const & entry : fs::directory_iterator(root / "cancel")) {
		leftover = leftover || entry.is_regular_file();
	}
	Check(!leftover, "a cancelled copy leaves no file");

	// A known digest that does not match removes the copy.
	Write(root / "src" / "k.mix", "xyz");
	content::OfferType bad;
	bad.PackageId = L"K";
	bad.Files = {{(root / "src" / "k.mix").wstring(), L"k.mix"}};
	Check(content::Copy_Offer(data, bad, (root / "known").wstring(), false, copy, error) == content::ResultType::Failed && !fs::exists(root / "known" / "k.mix"), "a copy that does not match the known digest is removed");
	Write(root / "src" / "k.mix", "abc");
	Check(content::Copy_Offer(data, bad, (root / "known").wstring(), false, copy, error) == content::ResultType::Done && Read(root / "known" / "k.mix") == "abc", "one that matches is kept");

	// A mismatching replacement leaves the installed file alone.
	Write(root / "src" / "k.mix", "xyz");
	Check(content::Copy_Offer(data, bad, (root / "known").wstring(), true, copy, error) == content::ResultType::Failed && Read(root / "known" / "k.mix") == "abc", "a mismatching replacement keeps the installed file");
	Check(!fs::exists(root / "known" / "k.mix.openyr-part"), "and leaves no temporary file");

	fs::remove_all(root);
}


void Test_Zip(void)
{
	fs::path const root = Fresh("zip");
	std::wstring error;

	Write(root / "ok.zip", Make_Zip({{"mod.ini", "[Mod]\nName=x\n"}, {"sub/data.txt", "data"}}));
	Check(!content::Extract_Zip((root / "ok.zip").wstring(), (root / "stopped").wstring(), 0, error, [](std::uint64_t, std::uint64_t) { return false; }) && error.empty(), "an unpack that is told to stop fails with no error");
	Check(content::Extract_Zip((root / "ok.zip").wstring(), (root / "out").wstring(), 0, error) && Read(root / "out" / "sub" / "data.txt") == "data", "a zip unpacks with its folders");

	Write(root / "slip.zip", Make_Zip({{"fine.txt", "x"}, {"../evil.txt", "bad"}}));
	fs::create_directories(root / "slipout");
	Check(!content::Extract_Zip((root / "slip.zip").wstring(), (root / "slipout").wstring(), 0, error) && !fs::exists(root / "evil.txt"), "an entry that leaves the folder fails the unpack");

	// Chinese names in GBK: two of one length, and one whose letter ends in the byte of a |.
	Write(root / "gbk.zip", Make_Zip({{"mod.ini", "[Mod]\nName=x\n"}, {"\xCB\xB5\xC3\xF7.txt", "one"}, {"\xB6\xC1\xCE\xD2.txt", "two"}, {"\x81\x7C.txt", "three"}}));
	Check(content::Extract_Zip((root / "gbk.zip").wstring(), (root / "gbkout").wstring(), 0, error), "a zip with names in an old code page unpacks");
	Check(std::distance(fs::recursive_directory_iterator(root / "gbkout"), fs::recursive_directory_iterator()) == 4, "and each of its files stays a file of its own");

	Write(root / "abs.zip", Make_Zip({{"C:/evil.txt", "bad"}}));
	Check(!content::Extract_Zip((root / "abs.zip").wstring(), (root / "absout").wstring(), 0, error), "a drive path fails the unpack");

	Write(root / "big.zip", Make_Zip({{"big.bin", std::string(100000, 'q')}}));
	Check(!content::Extract_Zip((root / "big.zip").wstring(), (root / "bigout").wstring(), 1000, error), "an archive over the unpack limit fails");

	Write(root / "not.zip", "plain text");
	Check(!content::Extract_Zip((root / "not.zip").wstring(), (root / "notout").wstring(), 0, error), "a file that is not a zip fails");

	fs::remove_all(root);
}


content::ModType Mod_From(std::string const & zip, fs::path const & file, std::wstring const & folder)
{
	Write(file, zip);
	content::ModType mod;
	mod.Id = L"Test";
	mod.Name = L"Test mod";
	mod.Folder = folder;
	mod.Url = file.wstring();
	mod.Size = zip.size();
	mod.Sha256 = launcher::Sha256_Hex(zip);
	return mod;
}


void Test_Install(void)
{
	fs::path const root = Fresh("install");
	content::PlacesType const places = Places_For(root / "game");
	std::wstring error;

	// A zip with one top folder is taken from inside it.
	std::string const zip = Make_Zip({{"Top/mod.ini", "[Mod]\nName=T\nVersion=2.0\n"}, {"Top/Art/a.txt", std::string(200000, 'a')}});
	content::ModType mod = Mod_From(zip, root / "feed" / "test.zip", L"TestMod");

	std::vector<std::wstring> stages;
	content::InstallOptionsType options;
	options.Progress = [&stages](std::wstring const & stage, std::uint64_t, std::uint64_t) {
		if (stages.empty() || stages.back() != stage) {
			stages.push_back(stage);
		}
	};
	Check(content::Install_Mod(mod, places, options, error) == content::ResultType::Done, "a mod installs from a local file");
	Check(fs::exists(root / "game" / "Mods" / "TestMod" / "mod.ini") && fs::exists(root / "game" / "Mods" / "TestMod" / "Art" / "a.txt"), "it unpacks into Mods\\<Folder>, without its top folder");
	Check(stages.size() >= 3 && stages[0] == L"Downloading" && stages.back() == L"Unpacking", "the stages are download, check and unpack");
	Check(!fs::exists(root / "game" / "Mods" / content::DownloadFolder), "the download folder is removed on success");

	// An update replaces the old folder whole: a file only the old version had is gone.
	Write(root / "game" / "Mods" / "TestMod" / "oldonly.txt", "old");
	Check(content::Install_Mod(mod, places, options, error) == content::ResultType::Done && !fs::exists(root / "game" / "Mods" / "TestMod" / "oldonly.txt"), "an update replaces the old folder");

	// A checksum that does not match changes nothing and keeps nothing.
	Write(root / "game" / "Mods" / "TestMod" / "keep.txt", "keep");
	content::ModType wrong = mod;
	wrong.Sha256 = std::string(64, 'b');
	Check(content::Install_Mod(wrong, places, options, error) == content::ResultType::Failed && error.find(L"checksum") != std::wstring::npos, "a wrong checksum fails");
	Check(Read(root / "game" / "Mods" / "TestMod" / "keep.txt") == "keep" && !fs::exists(root / "game" / "Mods" / content::DownloadFolder / "Test" / "package.zip"), "the installed mod is untouched and the bad download is discarded");

	// A wrong declared size fails before anything is unpacked.
	content::ModType short_size = mod;
	short_size.Size = zip.size() + 5;
	Check(content::Install_Mod(short_size, places, options, error) == content::ResultType::Failed, "a size that differs from the data file fails");

	// A zip that would write outside the mod folder fails and leaves the old mod.
	content::ModType slip = Mod_From(Make_Zip({{"../escape.txt", "bad"}}), root / "feed" / "slip.zip", L"TestMod");
	Check(content::Install_Mod(slip, places, options, error) == content::ResultType::Failed && Read(root / "game" / "Mods" / "TestMod" / "keep.txt") == "keep" && !fs::exists(root / "game" / "Mods" / "escape.txt"), "a bad zip fails and the old mod stays");
	Check(!fs::exists(root / "game" / "Mods" / content::DownloadFolder / "Test" / "unpack"), "nothing half unpacked is left");

	// Cancel keeps the partial download; the next try resumes it.
	fs::remove_all(root / "game");
	std::string const big = Make_Zip({{"mod.ini", "[Mod]\nName=B\n"}, {"data.bin", Noise(2 * 1024 * 1024)}});
	content::ModType resume = Mod_From(big, root / "feed" / "resume.zip", L"Resumed");
	content::InstallOptionsType cancelling;
	bool first = true;
	cancelling.Cancelled = [&first]() { bool const now = !first; first = false; return now; };
	Check(content::Install_Mod(resume, places, cancelling, error) == content::ResultType::Cancelled, "a cancel is reported");
	fs::path const part = root / "game" / "Mods" / content::DownloadFolder / "Test" / "package.part";
	Check(fs::exists(part) && fs::file_size(part) > 0 && fs::file_size(part) < big.size(), "the cancelled download leaves a partial file for the next try");
	Check(!fs::exists(root / "game" / "Mods" / "Resumed"), "nothing is installed by a cancelled run");
	std::uint64_t first_progress = ~0ull;
	content::InstallOptionsType resuming;
	resuming.Progress = [&first_progress](std::wstring const & stage, std::uint64_t done, std::uint64_t) {
		if (stage == L"Downloading" && first_progress == ~0ull) {
			first_progress = done;
		}
	};
	Check(content::Install_Mod(resume, places, resuming, error) == content::ResultType::Done && fs::exists(root / "game" / "Mods" / "Resumed" / "data.bin"), "the next try finishes the mod");
	Check(first_progress != ~0ull && first_progress > 64 * 1024, "it continued the partial file rather than starting again");

	// The download stages inside the Mods folder, never in the data directory (the original game's folder).
	fs::remove_all(root / "game");
	content::PlacesType const split = content::Work_Out_Places(std::string(), (root / "game").wstring(), (root / "yr").wstring());
	first = true;
	Check(content::Install_Mod(resume, split, cancelling, error) == content::ResultType::Cancelled, "a cancelled install with a separate data directory");
	fs::path const staged = root / "game" / "Mods" / content::DownloadFolder / "Test";
	Check(fs::exists(staged / "package.part") && !fs::exists(root / "yr"), "the partial download is in the install's Mods folder and nothing is written to the data directory");
	Check(fs::path(split.Mods).root_name() == staged.root_name() && staged.wstring().rfind(split.Mods, 0) == 0, "the staging folder is on the same volume as Mods");
	Check(std::string(ModStagingFolder) == fs::path(content::DownloadFolder).string(), "the launcher and the game skip the same folder name");

	// A part kept for a different download is discarded: resumed, it would corrupt the new file.
	std::string const other = Make_Zip({{"mod.ini", "[Mod]\nName=B\n"}, {"data.bin", Noise(3 * 1024 * 1024)}});
	content::ModType changed = Mod_From(other, root / "feed" / "resume2.zip", L"Resumed");
	Check(content::Install_Mod(changed, split, options, error) == content::ResultType::Done, "a part from another download is not resumed");

	// An old copy left by an interrupted swap is put back when the mod is missing.
	fs::remove_all(root / "game" / "Mods" / "Resumed");
	Write(root / "game" / "Mods" / content::DownloadFolder / "Test" / "old" / "mod.ini", "[Mod]\nName=Old\n");
	content::ModType broken = resume;
	broken.Sha256 = std::string(64, 'c');
	Check(content::Install_Mod(broken, split, options, error) == content::ResultType::Failed && fs::exists(root / "game" / "Mods" / "Resumed" / "mod.ini"), "an old copy left by an interrupted install is restored");

	// A cancel while the download is checked, or unpacked, stops there and installs nothing.
	fs::remove_all(root / "game" / "Mods");
	for (wchar_t const * stage_name : {L"Checking", L"Unpacking"}) {
		bool cancel_now = false;
		content::InstallOptionsType stopping;
		stopping.Cancelled = [&cancel_now]() { return cancel_now; };
		stopping.Progress = [&cancel_now, stage_name](std::wstring const & stage, std::uint64_t, std::uint64_t) { cancel_now = cancel_now || stage == stage_name; };
		Check(content::Install_Mod(resume, places, stopping, error) == content::ResultType::Cancelled, "a cancel during a later stage is reported");
		Check(!fs::exists(root / "game" / "Mods" / "Resumed") && !fs::exists(root / "game" / "Mods" / content::DownloadFolder / "Test" / "unpack"), "it installs nothing and leaves nothing unpacked");
		fs::remove_all(root / "game" / "Mods");
	}

	// A mod with no download is refused.
	content::ModType none;
	none.Name = L"None";
	none.Folder = L"None";
	Check(content::Install_Mod(none, places, options, error) == content::ResultType::Failed, "a mod with no download fails");

	fs::remove_all(root);
}


// A file another program holds open (as an antivirus scan does) stops a folder rename: the move falls back to
// copying, and when that fails too the error names the file.
void Test_Move_Folder_Locked(void)
{
	fs::path const root = Fresh("movelock");
	Write(root / "a" / "mod.ini", "[Mod]\n");
	Write(root / "a" / "Syringe.exe", "exe");
	HANDLE const held = CreateFileW((root / "a" / "Syringe.exe").c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
	Check(held != INVALID_HANDLE_VALUE, "the test holds a file open");

	setup::FileFailureType failure;
	Check(!setup::Move_Folder((root / "a").wstring(), (root / "b").wstring(), 300, false, failure) && failure.Error != 0 && failure.File == L"Syringe.exe", "a locked file stops the move and is named");
	Check(fs::exists(root / "a" / "mod.ini") && !fs::exists(root / "b"), "a refused move leaves the folder where it was");

	Check(setup::Move_Folder((root / "a").wstring(), (root / "b").wstring(), 300, true, failure), "the copy fallback puts a readable locked folder in place");
	Check(Read(root / "b" / "Syringe.exe") == "exe" && fs::exists(root / "b" / "mod.ini"), "the copy holds every file");
	CloseHandle(held);

	Write(root / "c" / "x.txt", "x");
	Check(setup::Move_Folder((root / "c").wstring(), (root / "d").wstring(), 300, true, failure) && !fs::exists(root / "c") && fs::exists(root / "d" / "x.txt"), "an unlocked folder just moves");

	// A file nobody may read fails the copy too: nothing partial is left and the file is named.
	Write(root / "e" / "ok.txt", "ok");
	Write(root / "e" / "Bad.dll", "bad");
	HANDLE const closed = CreateFileW((root / "e" / "Bad.dll").c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
	Check(!setup::Move_Folder((root / "e").wstring(), (root / "f").wstring(), 300, true, failure) && failure.File == L"Bad.dll" && failure.Error != 0 && !fs::exists(root / "f"), "an unreadable locked file fails the copy, is named and leaves nothing behind");
	CloseHandle(closed);

	fs::remove_all(root);
}


// A cancel during the unpack of a chosen zip or folder stops it, keeps the installed mod and removes the staging.
void Test_Install_From_File_Cancel(void)
{
	fs::path const root = Fresh("fromfilecancel");
	content::PlacesType const places = Places_For(root / "game");
	content::ModType mod;
	mod.Id = L"Gedo";
	mod.Name = L"Gedo";
	mod.Folder = L"GedoMod";
	fs::path const target = root / "game" / "Mods" / "GedoMod";
	Write(target / "keep.txt", "keep");

	Write(root / "z.zip", Make_Zip({{"mod.ini", "[Mod]\nName=G\n"}, {"a.txt", "a"}, {"b.txt", "b"}}));
	std::atomic<int> polls{0};
	content::InstallOptionsType options;
	options.Cancelled = [&polls]() { return ++polls > 2; };
	std::wstring error;
	Check(content::Install_Mod_From_Path(mod, places, (root / "z.zip").wstring(), options, error) == content::ResultType::Cancelled, "a cancel while unpacking a zip ends the install as cancelled");
	Check(fs::exists(target / "keep.txt") && !fs::exists(target / "a.txt"), "a cancelled install keeps the installed mod");
	Check(!fs::exists(root / "game" / "Mods" / content::DownloadFolder), "a cancelled install leaves no staging");

	Write(root / "src" / "mod.ini", "[Mod]\nName=F\n");
	Write(root / "src" / "d.txt", "data");
	polls = 0;
	Check(content::Install_Mod_From_Path(mod, places, (root / "src").wstring(), options, error) == content::ResultType::Cancelled, "a cancel while copying a folder ends the install as cancelled");
	Check(fs::exists(target / "keep.txt") && !fs::exists(root / "game" / "Mods" / content::DownloadFolder), "a cancelled folder install keeps the mod and leaves no staging");

	fs::remove_all(root);
}


// A mod that comes in parts: the full download installs, and a patch and a music pack are added on top of it.
void Test_Add_To_Installed(void)
{
	fs::path const root = Fresh("addfiles");
	content::PlacesType const places = Places_For(root / "game");
	content::ModType mod;
	mod.Id = L"Parts";
	mod.Name = L"Parts Mod";
	mod.Folder = L"PartsMod";
	mod.Manifest = "[Mod]\nName=Parts Mod\n";
	mod.Markers = {L"base.mix"};
	mod.Files = {L"*.mix", L"*.map", L"INI\\*"};
	mod.Require = {L"base.mix", L"INI\\maps.ini"};
	mod.Flatten = {L"MapsMO\\*.map"};
	content::DataType data;
	data.Mods.push_back(mod);
	fs::path const target = root / "game" / "Mods" / "PartsMod";
	std::error_code failed;

	Write(root / "base.zip", Make_Zip({{"Game/base.mix", "base"}, {"Game/INI/maps.ini", "old"}, {"Game/MapsMO/a.map", "old map"}, {"Game/client.exe", "x"}}));
	Write(root / "patch.zip", Make_Zip({{"patch.mix", "patch"}, {"INI/maps.ini", "new"}, {"MapsMO/a.map", "new map"}, {"readme.txt", "r"}}));
	Write(root / "music.zip", Make_Zip({{"Music pack/thememo.mix", "music"}}));
	Write(root / "ini.zip", Make_Zip({{"INI/extra.ini", "extra"}}));
	Write(root / "other.zip", Make_Zip({{"notes.txt", "hi"}}));

	content::InstallOptionsType options;
	std::wstring error;
	content::ModType found;
	Check(!content::Identify_Addition(data, places, (root / "patch.zip").wstring(), std::wstring(), found), "nothing is added to a mod that is not installed");
	options.Add = true;
	Check(content::Install_Mod_From_Path(mod, places, (root / "patch.zip").wstring(), options, error) == content::ResultType::Failed && !fs::exists(target), "a patch with no mod under it is not installed");
	Check(!content::Identify_Mod(data, (root / "patch.zip").wstring(), std::wstring(), found, error) && error.find(L"install the full mod first") != std::wstring::npos, "a patch chosen first says what to install before it");

	options.Add = false;
	Check(content::Install_Mod_From_Path(mod, places, (root / "base.zip").wstring(), options, error) == content::ResultType::Done && Read(target / "a.map") == "old map", "the full download installs");
	Check(!content::Identify_Mod(data, (root / "patch.zip").wstring(), std::wstring(), found, error), "a patch is not a mod by itself");
	Check(content::Identify_Addition(data, places, (root / "patch.zip").wstring(), std::wstring(), found) && found.Id == L"Parts", "it is taken as an addition to the installed mod");
	Check(!content::Identify_Addition(data, places, (root / "other.zip").wstring(), std::wstring(), found), "a zip with none of the mod's files is not");
	Check(content::Install_Mod_From_Path(mod, places, (root / "patch.zip").wstring(), options, error) == content::ResultType::Failed && Read(target / "base.mix") == "base", "replacing the mod with a patch is refused and keeps it");

	options.Add = true;
	Check(content::Install_Mod_From_Path(mod, places, (root / "patch.zip").wstring(), options, error) == content::ResultType::Done, "the patch is added");
	Check(Read(target / "base.mix") == "base" && Read(target / "patch.mix") == "patch" && Read(target / "mod.ini") == "[Mod]\nName=Parts Mod\n", "the installed files stay beside the new ones");
	Check(Read(target / "INI" / "maps.ini") == "new" && Read(target / "a.map") == "new map", "a newer file takes the place of the installed one");
	Check(!fs::exists(target / "readme.txt") && !fs::exists(target / "client.exe"), "files that are not the mod's stay out");
	Check(content::Install_Mod_From_Path(mod, places, (root / "music.zip").wstring(), options, error) == content::ResultType::Done && Read(target / "thememo.mix") == "music" && Read(target / "patch.mix") == "patch", "a music pack in its own folder is added");
	Check(content::Install_Mod_From_Path(mod, places, (root / "ini.zip").wstring(), options, error) == content::ResultType::Done && Read(target / "INI" / "extra.ini") == "extra" && !fs::exists(target / "extra.ini"), "a folder the mod has is not taken for a wrapper");
	Write(root / "maps.zip", Make_Zip({{"MapsMO/b.map", "more"}}));
	Check(content::Install_Mod_From_Path(mod, places, (root / "maps.zip").wstring(), options, error) == content::ResultType::Done && Read(target / "b.map") == "more", "a part that holds only a folder of the mod's lists keeps that folder");
	Check(content::Install_Mod_From_Path(mod, places, (root / "other.zip").wstring(), options, error) == content::ResultType::Failed && fs::exists(target / "thememo.mix"), "an addition with none of the mod's files changes nothing");

	// A file held open stops the swap: the installed mod must be as it was, not partly patched.
	Write(root / "later.zip", Make_Zip({{"patch.mix", "later"}}));
	HANDLE const held = CreateFileW((target / "base.mix").c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
	content::ResultType const blocked = content::Install_Mod_From_Path(mod, places, (root / "later.zip").wstring(), options, error);
	CloseHandle(held);
	Check(blocked == content::ResultType::Failed && Read(target / "patch.mix") == "patch" && Read(target / "base.mix") == "base", "an addition that cannot be put in place leaves the mod as it was");
	Check(!fs::exists(root / "game" / "Mods" / content::DownloadFolder), "nothing is left in the download folder");

	fs::remove_all(root, failed);
}


// Staging left by a killed install is cleaned up and an old mod folder set aside by it is put back.
void Test_Recover_Mod_Installs(void)
{
	fs::path const root = Fresh("recovermods");
	content::PlacesType const places = Places_For(root / "game");
	content::DataType data;
	content::ModType mod;
	mod.Id = L"Gedo";
	mod.Name = L"Gedo";
	mod.Folder = L"GedoMod";
	data.Mods.push_back(mod);

	fs::path const stage = root / "game" / "Mods" / content::DownloadFolder;
	Check(!content::Recover_Mod_Installs(data, places), "nothing to recover without a staging folder");

	Write(stage / "Gedo_file" / "old" / "mod.ini", "[Mod]\nName=Old\n");
	Write(stage / "Gedo_file" / "unpack" / "half.bin", "half");
	Check(content::Recover_Mod_Installs(data, places), "a killed install is found");
	Check(Read(root / "game" / "Mods" / "GedoMod" / "mod.ini") == "[Mod]\nName=Old\n", "the old mod folder is put back when the mod folder is gone");
	Check(!fs::exists(stage), "the staging of a file install is removed");

	Write(stage / "Gedo" / "package.part", "partial");
	Write(stage / "Gedo" / "unpack" / "half.bin", "half");
	Write(stage / "Gedo" / "old" / "mod.ini", "[Mod]\nName=Older\n");
	Check(content::Recover_Mod_Installs(data, places), "a killed download install is found");
	Check(Read(root / "game" / "Mods" / "GedoMod" / "mod.ini") == "[Mod]\nName=Old\n", "an old folder does not replace a mod folder that is there");
	Check(fs::exists(stage / "Gedo" / "package.part") && !fs::exists(stage / "Gedo" / "unpack") && !fs::exists(stage / "Gedo" / "old"), "the partial download is kept and the half unpack is removed");

	// A copy that was cut off leaves part of the new mod in place, which its note tells apart from a whole one.
	fs::path const target = root / "game" / "Mods" / "GedoMod";
	fs::remove_all(target);
	Write(target / "half.bin", "half");
	Write(stage / "Gedo_file" / "placing.txt", "");
	for (int file = 0; file < 10; file++) {
		Write(stage / "Gedo_file" / "old" / ("part" + std::to_string(file) + ".mix"), "old");
	}
	Check(content::Recover_Mod_Installs(data, places), "an install stopped while it copied is found");
	Check(!fs::exists(target / "half.bin") && Read(target / "part0.mix") == "old" && Read(target / "part9.mix") == "old", "the whole old copy replaces the half new one");

	Write(root / "game" / "Mods" / "First" / "half.bin", "half");
	Write(stage / "First_file" / "placing.txt", "");
	Write(stage / "First_file" / "target.txt", "First");
	Check(content::Recover_Mod_Installs(data, places) && !fs::exists(root / "game" / "Mods" / "First"), "half of a mod that was not installed before is removed");

	Write(stage / "Own mod_file" / "old" / "mod.ini", "[Mod]\nName=Own\n");
	Write(stage / "Odd_file" / "old" / "mod.ini", "[Mod]\nName=Odd\n");
	Write(stage / "Odd_file" / "target.txt", "Odd+mod");
	Check(content::Recover_Mod_Installs(data, places), "installs of mods the data file does not list are found");
	Check(Read(root / "game" / "Mods" / "Own mod" / "mod.ini") == "[Mod]\nName=Own\n", "a mod that is not listed is put back under its own name");
	Check(Read(root / "game" / "Mods" / "Odd+mod" / "mod.ini") == "[Mod]\nName=Odd\n", "the folder the install noted wins over the name of the staging folder");

	{
		// Another program holds a file of the half-placed mod, so nothing can be put back yet.
		Write(target / "held.bin", "half");
		Write(stage / "Gedo_file" / "placing.txt", "");
		Write(stage / "Gedo_file" / "old" / "mod.ini", "[Mod]\nName=Kept\n");
		HANDLE const held = CreateFileW((target / "held.bin").c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
		content::Recover_Mod_Installs(data, places);
		Check(fs::exists(stage / "Gedo_file" / "old" / "mod.ini"), "an old copy that cannot be put back is kept");
		CloseHandle(held);
		content::Recover_Mod_Installs(data, places);
		Check(Read(target / "mod.ini") == "[Mod]\nName=Kept\n" && !fs::exists(target / "held.bin"), "it is put back at the next start");
	}

	fs::remove_all(root);
}


// The install log report: packed in the game's report format, with the end of the log shown before anything is sent.
void Test_Install_Report(void)
{
	fs::path const root = Fresh("report");
	launcher::InstallReportType report;
	std::wstring error;
	Check(!launcher::Build_Install_Report(root.wstring(), L"beta36", report, error) && !error.empty(), "no install log gives no report");

	std::string log;
	for (int line = 1; line <= 40; line++) {
		log += "line " + std::to_string(line) + "\r\n";
	}
	Write(root / "Logs" / "install-20261213.log", "older");
	Write(root / "Logs" / "install-20261214.log", log);
	Write(root / "Logs" / "other.txt", "not a log");
	Check(launcher::Build_Install_Report(root.wstring(), L"beta36", report, error), "a report is built from the install logs");
	Check(report.Zip.size() > 30 && report.Zip.compare(0, 2, "PK") == 0, "it is a zip");
	Check(report.Meta.find("\"kind\":\"install\"") != std::string::npos && report.Meta.find("\"commit\":\"beta36\"") != std::string::npos && report.Meta.find("-install-") != std::string::npos, "its note names the kind, the build and an id the server accepts");
	Check(report.Summary.find(L"install-20261214.log") != std::wstring::npos && report.Summary.find(L"install-20261213.log") != std::wstring::npos && report.Summary.find(L"other.txt") == std::wstring::npos, "the summary lists the logs and only the logs");
	Check(report.Preview.find(L"line 40") != std::wstring::npos && report.Preview.find(L"line 20") == std::wstring::npos, "the preview is the end of the newest log");
	fs::remove_all(root);
}


void Test_Install_From_File(void)
{
	fs::path const root = Fresh("fromfile");
	content::PlacesType const places = Places_For(root / "game");
	content::InstallOptionsType options;
	std::wstring error;

	content::ModType mod;
	mod.Id = L"Gedo";
	mod.Name = L"Gedo";
	mod.Folder = L"GedoMod";
	fs::path const target = root / "game" / "Mods" / "GedoMod";

	Write(root / "top.zip", Make_Zip({{"Pack/mod.ini", "[Mod]\nName=G\n"}, {"Pack/Art/a.txt", "art"}}));
	Check(content::Install_Mod_From_Path(mod, places, (root / "top.zip").wstring(), options, error) == content::ResultType::Done, "a zip with one top folder installs");
	Check(fs::exists(target / "mod.ini") && fs::exists(target / "Art" / "a.txt") && !fs::exists(target / "Pack"), "the top folder is taken from inside");

	fs::remove_all(root / "game" / "Mods");
	Write(root / "flat.zip", Make_Zip({{"mod.ini", "[Mod]\nName=G\n"}, {"Art/a.txt", "art"}}));
	Check(content::Install_Mod_From_Path(mod, places, (root / "flat.zip").wstring(), options, error) == content::ResultType::Done && fs::exists(target / "mod.ini") && fs::exists(target / "Art" / "a.txt"), "a zip with its files at the root installs");

	Write(target / "keep.txt", "keep");
	Write(root / "slip.zip", Make_Zip({{"mod.ini", "x"}, {"../escape.txt", "bad"}}));
	Check(content::Install_Mod_From_Path(mod, places, (root / "slip.zip").wstring(), options, error) == content::ResultType::Failed && fs::exists(target / "keep.txt") && !fs::exists(root / "game" / "Mods" / "escape.txt"), "a zip that leaves the folder is refused and the installed mod stays");

	Write(root / "plain.zip", Make_Zip({{"readme.txt", "hi"}}));
	Check(content::Install_Mod_From_Path(mod, places, (root / "plain.zip").wstring(), options, error) == content::ResultType::Failed && error.find(L"mod.ini") != std::wstring::npos && fs::exists(target / "keep.txt"), "a zip with no mod.ini is refused");

	content::ModType limited = mod;
	limited.UnpackedLimit = 10;
	Check(content::Install_Mod_From_Path(limited, places, (root / "flat.zip").wstring(), options, error) == content::ResultType::Failed && fs::exists(target / "keep.txt"), "the unpacked limit applies");

	Write(root / "src" / "Inner" / "mod.ini", "[Mod]\nName=F\n");
	Write(root / "src" / "Inner" / "d.txt", "data");
	Check(content::Install_Mod_From_Path(mod, places, (root / "src").wstring(), options, error) == content::ResultType::Done && fs::exists(target / "d.txt") && !fs::exists(target / "keep.txt"), "an unpacked folder installs and replaces the old one");
	Check(content::Install_Mod_From_Path(mod, places, target.wstring(), options, error) == content::ResultType::Failed, "the installed folder itself is refused");
	Check(content::Install_Mod_From_Path(mod, places, (root / "missing.zip").wstring(), options, error) == content::ResultType::Failed, "a missing file fails");
	Check(!fs::exists(root / "game" / content::DownloadFolder), "nothing is left in the download folder");

	fs::remove_all(root);
}


void Test_Identify_Mod(void)
{
	fs::path const root = Fresh("identify");
	content::DataType data;
	std::wstring error;
	Check(content::Parse_Data(std::string(SampleData) + "[Mod.Big]\nName=Big\nFolder=Big\nMarker=big.mix\nIni.Mod.Name=Big\n[Mod.Over]\nName=Over\nFolder=Over\nMarker=over.ini\nIni.Mod.Name=Over\n", data, error), "the data file with marked mods parses");

	content::ModType mod;
	Write(root / "any.zip", Make_Zip({{"Client/Sub/BIG.MIX", "x"}, {"readme.txt", "x"}}));
	Check(content::Identify_Mod(data, (root / "any.zip").wstring(), L"", mod, error) && mod.Id == L"Big" && !mod.Manifest.empty(), "a known mod is found by its marker file, without regard to case");

	Write(root / "both" / "big.mix", "x");
	Write(root / "both" / "over.ini", "x");
	Check(content::Identify_Mod(data, (root / "both").wstring(), L"", mod, error) && mod.Id == L"Big", "of two known mods the first is taken");
	Check(content::Identify_Mod(data, (root / "both").wstring(), L"Over", mod, error) && mod.Id == L"Over", "or the preferred one");
	Check(content::Identify_Mod(data, (root / "any.zip").wstring(), L"Over", mod, error) && mod.Id == L"Big", "a preferred mod that is not in it does not count");

	Write(root / "download-1.zip", Make_Zip({{"High Tech/mod.ini", "[Mod]\nName=High Tech Deluxe\n"}, {"High Tech/rules.ini", "x"}}));
	Check(content::Identify_Mod(data, (root / "download-1.zip").wstring(), L"", mod, error) && mod.Folder == L"High Tech" && mod.Name == L"High Tech Deluxe", "another mod is named by its mod.ini and its top folder");
	Write(root / "Flat, Mod.zip", Make_Zip({{"mod.ini", "[Mod]\n"}, {"maps/a.map", "x"}}));
	Check(content::Identify_Mod(data, (root / "Flat, Mod.zip").wstring(), L"", mod, error) && mod.Folder == L"Flat_ Mod" && mod.Name == L"Flat_ Mod", "with its files at the top it takes the zip's name, without the comma Mods= cannot hold");
	Write(root / "MyMod" / "mod.ini", "[Mod]\nName=Mine\n");
	Check(content::Identify_Mod(data, (root / "MyMod").wstring() + L"\\", L"", mod, error) && mod.Folder == L"MyMod" && mod.Name == L"Mine", "a folder gives its own name");

	content::PlacesType const places = Places_For(root / "game");
	content::InstallOptionsType options;
	Check(content::Install_Mod_From_Path(mod, places, (root / "MyMod").wstring(), options, error) == content::ResultType::Done && fs::exists(root / "game" / "Mods" / "MyMod" / "mod.ini"), "what it finds installs");

	content::ModType big;
	Write(root / "blank" / "big.mix", "x");
	Write(root / "blank" / "mod.ini", "");
	Check(content::Identify_Mod(data, (root / "blank").wstring(), L"", big, error) && big.Id == L"Big", "a known mod with an empty mod.ini is still known");
	Check(content::Install_Mod_From_Path(big, places, (root / "blank").wstring(), options, error) == content::ResultType::Done && Read(root / "game" / "Mods" / "Big" / "mod.ini") == big.Manifest, "and gets the mod.ini of OpenYR");
	Check(Read(root / "blank" / "mod.ini").empty(), "the chosen folder keeps its own file");
	Write(root / "wrapped.zip", Make_Zip({{"Top/big.mix", "x"}, {"Top/mod.ini", " \n"}}));
	Check(content::Install_Mod_From_Path(big, places, (root / "wrapped.zip").wstring(), options, error) == content::ResultType::Done && Read(root / "game" / "Mods" / "Big" / "mod.ini") == big.Manifest, "so does one in a top folder");
	Write(root / "own" / "big.mix", "x");
	Write(root / "own" / "mod.ini", "[Mod]\nName=Own\n");
	Check(content::Install_Mod_From_Path(big, places, (root / "own").wstring(), options, error) == content::ResultType::Done && Read(root / "game" / "Mods" / "Big" / "mod.ini") == "[Mod]\nName=Own\n", "a mod.ini that describes the mod stays");

	Write(root / "plain.zip", Make_Zip({{"readme.txt", "x"}, {"deep/er/mod.ini", "[Mod]\n"}}));
	Check(!content::Identify_Mod(data, (root / "plain.zip").wstring(), L"", mod, error) && error.find(L"mod.ini") != std::wstring::npos, "a zip with no mod.ini near its top is refused");
	Write(root / "mod.rar", "Rar!");
	Check(!content::Identify_Mod(data, (root / "mod.rar").wstring(), L"", mod, error) && error.find(L"not a zip") != std::wstring::npos, "an archive that is not a zip says to unpack it");
	Check(!content::Identify_Mod(data, (root / "none.zip").wstring(), L"", mod, error) && !error.empty(), "a missing file is refused");

	fs::remove_all(root);
}


std::string const MissionMap = "[Basic]\nName=First Light\nPlayer=Americans\n[Units]\n0=Americans,MTNK,256,1,1\n1=Russians,OWNTANK,256,2,2\n[Structures]\n0=Russians,NAPOWR,256,3,3\n[OWNTANK]\nStrength=5\n";
std::string const SkirmishMap = "[Basic]\nName=Flat Land\nMultiplayerOnly=yes\n[Waypoints]\n0=1\n";

std::vector<content::PackGameType> Pack_Games(void)
{
	std::string const conversion = "[Mod]\nName=Big Mod\nType=total\n[Files]\nRules=RULESBG.INI\nBattle=BATTLEBG.INI\nTheaterSuffix=BG\n[Archives]\nExpandPrefix=EXPANDBG,EXPANDMD\n";
	return {{L"", L"Yuri's Revenge", content::Pack_Game_Names(std::string()), true}, {L"BigMod", L"Big Mod", content::Pack_Game_Names(conversion), true}};
}


// A source of a mission pack with the files given, as a zip, and what it is recognised as.
bool Look(fs::path const & zip, std::vector<std::pair<std::string, std::string>> const & files, content::PackPlanType & plan, std::wstring & error, bool * is_mod = nullptr)
{
	Write(zip, Make_Zip(files));
	content::DataType data;
	content::Parse_Data("[Mod.Known]\nName=Known\nFolder=Known\nType=total\nMarker=KNOWN.MIX\nIni.Mod.Name=Known\n[Files.Known]\nFile=KNOWN.MIX\n", data, error);
	bool other = false;
	bool const found = content::Identify_Pack(data, Pack_Games(), zip.wstring(), plan, other, error);
	if (is_mod != nullptr) {
		*is_mod = other;
	}
	return found;
}


void Test_Packs(void)
{
	fs::path const root = Fresh("packs");
	content::PackPlanType plan;
	std::wstring error;
	content::PlacesType const places = content::Work_Out_Places("", (root / "game").wstring(), std::wstring());
	content::InstallOptionsType const options;
	fs::path const mods = places.Mods;
	std::string const battle = "[Battles]\n1=ONE\n[ONE]\nScenario=one.map\nDescription=One\n";

	// A pack for a total conversion with the original launcher beside it, all below one folder.
	bool found = Look(root / "Night Shift-20261229T182835Z-1-001.zip", {{"Mission Pack/expandbg61.mix", "mix"}, {"Mission Pack/INI/BattleClient.ini", battle}, {"Mission Pack/MapsBG/one.map", MissionMap},
		{"Mission Pack/rulesbg.ini", "[General]\n"}, {"Mission Pack/Launcher.exe", "MZ"}, {"Mission Pack/Resources/clientdx.dll", "MZ"}, {"Mission Pack/Resources/logo.png", "png"}, {"Mission Pack/readme.txt", "hi"}}, plan, error);
	Check(found && plan.Mod.Name == L"Night Shift" && plan.Mod.Folder == L"Night Shift", "a pack below a folder of a general name takes the zip's name, without the date of the cloud folder");
	Check(plan.Games.size() == 1 && plan.Games[0] == L"BigMod" && plan.HasList && plan.Maps.size() == 1, "its file names say which game it is for, and it has its list");
	Check(plan.LeftOut.size() == 3 && plan.Mod.Root == std::optional<std::wstring>(L"Mission Pack"), "the launcher's files are left out");
	Check(plan.Types == std::vector<std::wstring>({L"MTNK", L"NAPOWR"}), "the objects of its maps are known, without those the map declares");
	Check(content::Install_Mod_From_Path(plan.Mod, places, (root / "Night Shift-20261229T182835Z-1-001.zip").wstring(), options, error) == content::ResultType::Done, "it installs");
	Check(fs::exists(mods / "Night Shift" / "expandbg61.mix") && fs::exists(mods / "Night Shift" / "MapsBG" / "one.map") && fs::exists(mods / "Night Shift" / "readme.txt"), "with the pack's files at the top of its folder");
	Check(!fs::exists(mods / "Night Shift" / "Launcher.exe") && !fs::exists(mods / "Night Shift" / "Resources"), "and without a program or the launcher's folder");
	std::string const manifest = Read(mods / "Night Shift" / "mod.ini");
	Check(manifest.find("Name=Night Shift") != std::string::npos && manifest.find("Type=missions") != std::string::npos && manifest.find("For=BigMod") != std::string::npos, "the mod.ini it lacked is written");
	Check(!fs::exists(mods / content::DownloadFolder), "and nothing else is left in the Mods folder");

	// The same pack again, after the player gave it another name.
	Write(mods / "Night Shift" / "mod.ini", content::Set_Ini_Value(manifest, "Mod", "Name", "Late Shift"));
	content::PackPlanType again = plan;
	Check(content::Installed_Pack_Name(again, places) == L"Late Shift", "the name given to an installed pack is known");
	content::Rename_Pack_Copy(again, places);
	content::Keep_Installed_Name(again, places);
	Check(again.Mod.Name == L"Night Shift 2" && again.Mod.Folder == L"Night Shift 2", "a second copy has its own name");
	content::Keep_Installed_Name(plan, places);
	Check(content::Install_Mod_From_Path(plan.Mod, places, (root / "Night Shift-20261229T182835Z-1-001.zip").wstring(), options, error) == content::ResultType::Done
		&& Read(mods / "Night Shift" / "mod.ini").find("Name=Late Shift") != std::string::npos, "an update keeps the name");

	// Loose maps, one of them no mission, out of order.
	found = Look(root / "My_Maps (1).zip", {{"b10.map", MissionMap}, {"b2.map", "[Basic]\nPlayer=Russians\n"}, {"flat.map", SkirmishMap}}, plan, error);
	Check(found && plan.Mod.Name == L"My Maps" && plan.Games.empty() && plan.Maps == std::vector<std::wstring>({L"b2.map", L"b10.map"}), "loose maps are a pack whose game the files do not say");
	content::Set_Pack_Game(plan, L"");
	Check(content::Install_Mod_From_Path(plan.Mod, places, (root / "My_Maps (1).zip").wstring(), options, error) == content::ResultType::Done, "it installs for the game chosen");
	std::string const list = Read(mods / "My Maps" / "INI" / "Battle.ini");
	Check(list.find("1=B2") != std::string::npos && list.find("2=B10") != std::string::npos && list.find("Description=First Light") != std::string::npos && list.find("Description=b2") != std::string::npos && list.find("flat") == std::string::npos,
		"with a list of its missions in order of number, each by its own name or else the file's");

	// Maps in folders of their own.
	found = Look(root / "acts.zip", {{"Act 1/a.map", MissionMap}, {"Act 2/b.map", MissionMap}}, plan, error);
	Check(found && plan.Mod.Root == std::optional<std::wstring>(L"") && plan.Maps.size() == 2, "maps in several folders are one pack");
	found = Look(root / "one.zip", {{"deep/inner/only.map", MissionMap}, {"deep/notes.txt", "hi"}}, plan, error);
	Check(found && plan.Mod.Root == std::optional<std::wstring>(L"deep/inner") && plan.Maps.size() == 1, "a single map below folders is a pack");

	// Yuri's Revenge, by its names; and a list of another name.
	found = Look(root / "Yr.zip", {{"expandmd77.mix", "mix"}, {"INI/Battle_Extra.ini", battle}, {"one.map", MissionMap}}, plan, error);
	Check(found && plan.Games.size() == 1 && plan.Games[0].empty() && plan.Mod.Manifest.find("List=INI\\Battle_Extra.ini") != std::string::npos, "a pack with names of Yuri's Revenge is for it, and its mod.ini names its list");
	found = Look(root / "Both.zip", {{"expandmd77.mix", "mix"}, {"expandbg77.mix", "mix"}}, plan, error);
	Check(found && plan.Games.size() == 2 && !plan.GameIsNamed && !plan.HasList, "names of two games leave the choice, and archives alone have no list");

	// A mod.ini of its own.
	found = Look(root / "Own.zip", {{"Own/mod.ini", "[Mod]\nName=The Pack\nType=missions\nFor=Elsewhere\n"}, {"Own/one.map", MissionMap}}, plan, error);
	Check(found && plan.Mod.Name == L"The Pack" && plan.Mod.Folder == L"Own" && plan.GameIsNamed && plan.Games == std::vector<std::wstring>({L"Elsewhere"}), "a pack's own mod.ini names it and its game");
	found = Look(root / "Typeless.zip", {{"mod.ini", "[Mod]\nName=Typeless\nDescription=Kept.\n"}, {"INI/Battle.ini", battle}, {"one.map", MissionMap}}, plan, error);
	Check(found && plan.Mod.Manifest.find("Type=missions") != std::string::npos && plan.Mod.Manifest.find("Description=Kept.") != std::string::npos, "a mod.ini without a Type gets it and keeps the rest");

	// What is no pack.
	bool is_mod = false;
	Check(!Look(root / "Sub.zip", {{"mod.ini", "[Mod]\nName=Sub\nType=submod\nFor=BigMod\n"}, {"one.map", MissionMap}}, plan, error, &is_mod) && is_mod, "a submod is not a pack");
	Check(!Look(root / "Known.zip", {{"KNOWN.MIX", "mix"}, {"one.map", MissionMap}}, plan, error, &is_mod) && is_mod && error.find(L"Known is a mod") == 0, "nor is a mod the data file knows");
	Check(!Look(root / "Photos.zip", {{"a.png", "png"}, {"b.txt", "hi"}}, plan, error, &is_mod) && !is_mod && error.find(L"No missions") == 0, "a zip without missions says so");
	Check(!Look(root / "Flat.zip", {{"flat.map", SkirmishMap}}, plan, error, &is_mod), "a map for several players is no mission");
	Check(!Look(root / "Leave.zip", {{"../evil.map", MissionMap}}, plan, error), "a path that leaves the zip is refused");

	// Zips that cannot be read.
	std::string locked = Make_Zip({{"one.map", MissionMap}});
	for (std::string const & mark : {std::string("PK\3\4"), std::string("PK\1\2")}) {
		locked[locked.find(mark) + (mark[2] == 3 ? 6 : 8)] |= 1;
	}
	Write(root / "Locked.zip", locked);
	Check(!content::Identify_Pack(content::DataType(), Pack_Games(), (root / "Locked.zip").wstring(), plan, is_mod, error) && error.find(L"password") != std::wstring::npos, "a zip with a password says so");
	Write(root / "Pack.7z", std::string("7z\xBC\xAF\x27\x1C") + std::string(100, 'x'));
	Check(!content::Identify_Pack(content::DataType(), Pack_Games(), (root / "Pack.7z").wstring(), plan, is_mod, error) && error.find(L"not a zip file") != std::wstring::npos, "a .7z file says to unpack it first");
	std::string const whole = Make_Zip({{"one.map", MissionMap}});
	Write(root / "Half.zip", whole.substr(0, whole.size() / 2));
	Check(!content::Identify_Pack(content::DataType(), Pack_Games(), (root / "Half.zip").wstring(), plan, is_mod, error) && error.find(L"Download it again") != std::wstring::npos, "half a zip says to download it again");

	// A second copy, and a folder as the source.
	Write(root / "Loose Pack" / "one.map", MissionMap);
	Write(root / "Loose Pack" / "tool.bat", "echo");
	Check(content::Identify_Pack(content::DataType(), Pack_Games(), (root / "Loose Pack").wstring(), plan, is_mod, error) && plan.LeftOut.size() == 1, "an unpacked folder is a pack as well");
	content::Set_Pack_Game(plan, L"BigMod");
	Check(content::Install_Mod_From_Path(plan.Mod, places, (root / "Loose Pack").wstring(), options, error) == content::ResultType::Done && !fs::exists(mods / "Loose Pack" / "tool.bat") && fs::exists(mods / "Loose Pack" / "INI" / "Battle.ini"),
		"it installs without its programs");
	content::Rename_Pack_Copy(plan, places);
	Check(plan.Mod.Folder == L"Loose Pack 2" && plan.Mod.Name == L"Loose Pack 2" && content::Install_Mod_From_Path(plan.Mod, places, (root / "Loose Pack").wstring(), options, error) == content::ResultType::Done
		&& Read(mods / "Loose Pack 2" / "mod.ini").find("Name=Loose Pack 2") != std::string::npos && Read(mods / "Loose Pack 2" / "mod.ini").find("For=BigMod") != std::string::npos, "and a second copy beside it gets a name of its own");

	// Stopped halfway.
	content::InstallOptionsType stopped;
	stopped.Cancelled = [] { return true; };
	plan.Mod.Folder = L"Stopped";
	Check(content::Install_Mod_From_Path(plan.Mod, places, (root / "Loose Pack").wstring(), stopped, error) == content::ResultType::Cancelled && !fs::exists(mods / "Stopped") && !fs::exists(mods / content::DownloadFolder), "a stopped install leaves nothing");

	Check(content::Set_Ini_Value("[A]\nX=1\nY=2\n[B]\nX=3\n", "a", "x", "9") == "[A]\nx=9\r\nY=2\n[B]\nX=3\n", "a key is set in its own section only");
	Check(content::Is_Program_File(L"a/b.EXE") && content::Is_Program_File(L"b.exe. ") && content::Is_Program_File(L"x.dll") && !content::Is_Program_File(L"exe.map"), "programs are known by their extension");
}


void Test_Install_Official_Archive(void)
{
	fs::path const root = Fresh("official");
	content::PlacesType const places = Places_For(root / "game");
	content::InstallOptionsType options;
	content::DataType data;
	std::wstring error;
	Check(content::Parse_Data(Read(SHIPPED_CONTENT_INI), data, error), "the shipped content.ini parses for the official archives");
	content::ModType const * const mo = data.Find_Mod(L"MentalOmega");
	content::ModType const * const gedo = data.Find_Mod(L"GedoEdition");
	Check(mo != nullptr && gedo != nullptr && !mo->Manifest.empty() && !gedo->Manifest.empty(), "Mental Omega and Gedo carry a manifest and marker files");
	if (mo == nullptr || gedo == nullptr) {
		return;
	}
	fs::path const mo_target = root / "game" / "Mods" / "MentalOmega";
	fs::path const gedo_target = root / "game" / "Mods" / "GedoEdition";

	Write(root / "mo.zip", Make_Zip({{"THEMEMO.MIX", "t"}, {"expandmo95.mix", "e"}, {"INI/MentalOmegaMaps.ini", "m"}, {"Resources/GameOptions.ini", "o"}}));
	Check(content::Install_Mod_From_Path(*mo, places, (root / "mo.zip").wstring(), options, error) == content::ResultType::Done, "a Mental Omega zip with no mod.ini installs");
	std::string const written = Read(mo_target / "mod.ini");
	Check(written.find("[Mod]\r\nName=Mental Omega\r\n") == 0 && written.find("Rules=RULESMO.INI") != std::string::npos && written.find("Theme=THEMEMO.MIX") != std::string::npos && fs::exists(mo_target / "INI" / "MentalOmegaMaps.ini"), "its mod.ini is written from the data file beside the files");

	fs::remove_all(root / "game" / "Mods");
	Write(root / "nested.zip", Make_Zip({{"Mental Omega 3.3.6/Mod/ThemeMO.mix", "t"}, {"Mental Omega 3.3.6/Mod/EXPANDMO94.MIX", "e"}, {"Mental Omega 3.3.6/Mod/INI/MentalOmegaMaps.ini", "m"}, {"Mental Omega 3.3.6/Mod/Resources/GameOptions.ini", "r"}, {"Mental Omega 3.3.6/Client/client.dll", "c"}}));
	Check(content::Install_Mod_From_Path(*mo, places, (root / "nested.zip").wstring(), options, error) == content::ResultType::Done && fs::exists(mo_target / "mod.ini") && fs::exists(mo_target / "Resources" / "GameOptions.ini") && !fs::exists(mo_target / "client.dll"), "a nested archive installs from the folder that holds the marker file");

	Write(root / "gedo.zip", Make_Zip({{"Gedo/GedoRules.ini", "r"}, {"Gedo/GedoArt.ini", "r"}, {"Gedo/GedoSound.ini", "r"}, {"Gedo/rulesmo.ini", "r"}, {"Gedo/2PHardSurvival.map", "m"}}));
	Check(content::Install_Mod_From_Path(*gedo, places, (root / "gedo.zip").wstring(), options, error) == content::ResultType::Done, "a Gedo zip with no mod.ini installs");
	Check(Read(gedo_target / "mod.ini").find("Name=Mental Omega Gedo Edition") != std::string::npos && fs::exists(gedo_target / "2PHardSurvival.map") && Read(gedo_target / "mod.ini").find("Theme=THEMEMO.MIX") == std::string::npos, "the Gedo mod.ini is its own");

	Write(gedo_target / "keep.txt", "keep");
	Write(root / "other.zip", Make_Zip({{"readme.txt", "hi"}}));
	Check(content::Install_Mod_From_Path(*gedo, places, (root / "other.zip").wstring(), options, error) == content::ResultType::Failed && error.find(L"GedoRules.ini") != std::wstring::npos && fs::exists(gedo_target / "keep.txt"), "an archive that is not recognised is refused naming the expected files");

	Write(root / "own.zip", Make_Zip({{"THEMEMO.MIX", "t"}, {"expandmo95.mix", "e"}, {"INI/MentalOmegaMaps.ini", "m"}, {"Resources/GameOptions.ini", "o"}, {"mod.ini", "[Mod]\r\nName=Own\r\n"}}));
	Check(content::Install_Mod_From_Path(*mo, places, (root / "own.zip").wstring(), options, error) == content::ResultType::Done && Read(mo_target / "mod.ini") == "[Mod]\r\nName=Own\r\n", "an archive that has its own mod.ini keeps it");

	// A player's own Mental Omega folder: the mod's files sit among a mission pack, client files, saves and screenshots.
	fs::remove_all(root / "game" / "Mods");
	fs::path const mine = root / "mine";
	for (char const * name : {"THEMEMO.MIX", "EXPANDMO94.MIX", "expandmo95.mix", "INI/MentalOmegaMaps.ini", "Resources/GameOptions.ini", "actionreaction.map", "RULESMO.INI",
		"Rynderack/rynderack1.map", "rynderack2.map", "expandmd01.mix", "Rynderack.mix", "Client/client.dll", "Saves/save1.sav", "Screenshots/shot.png", "gamemd.exe", "notes.txt", "INI/Rynderack.ini", "MapsMO/Standard/zzz.map", "MapsMO/Standard/zzz.png", "Resources/110pxbtn.png", "Resources/Binaries/ClientCore.dll", "mapsmo03.mix", "MOVIES01.MIX", "Mods/true/x.txt"}) {
		Write(mine / name, "x");
	}
	Check(content::Install_Mod_From_Path(*mo, places, mine.wstring(), options, error) == content::ResultType::Done, "a player's Mental Omega folder installs");
	bool const wanted = fs::exists(mo_target / "THEMEMO.MIX") && fs::exists(mo_target / "expandmo95.mix") && fs::exists(mo_target / "expandmo95.mix") && fs::exists(mo_target / "INI" / "MentalOmegaMaps.ini")
		&& fs::exists(mo_target / "Resources" / "GameOptions.ini") && fs::exists(mo_target / "actionreaction.map") && fs::exists(mo_target / "RULESMO.INI") && fs::exists(mo_target / "mod.ini") && fs::exists(mo_target / "zzz.map") && !fs::exists(mo_target / "MapsMO") && !fs::exists(mo_target / "zzz.png") && fs::exists(mo_target / "Resources" / "110pxbtn.png") && fs::exists(mo_target / "mapsmo03.mix");
	bool const unwanted = fs::exists(mo_target / "Rynderack") || fs::exists(mo_target / "rynderack2.map") || fs::exists(mo_target / "expandmd01.mix") || fs::exists(mo_target / "Rynderack.mix")
		|| fs::exists(mo_target / "Client") || fs::exists(mo_target / "Saves") || fs::exists(mo_target / "Screenshots") || fs::exists(mo_target / "gamemd.exe") || fs::exists(mo_target / "notes.txt")
		|| fs::exists(mo_target / "Client") || fs::exists(mo_target / "Resources" / "Binaries") || fs::exists(mo_target / "MOVIES01.MIX") || fs::exists(mo_target / "Mods");
	Check(wanted && !unwanted, "only the Mental Omega files of a player's folder are installed, not the mission pack or other files");

	// The same filter applies to an archive of that folder.
	Write(root / "mine.zip", Make_Zip({{"THEMEMO.MIX", "t"}, {"expandmo95.mix", "e"}, {"INI/MentalOmegaMaps.ini", "m"}, {"Resources/GameOptions.ini", "o"}, {"rynderack2.map", "x"}, {"Client/client.dll", "c"}}));
	Check(content::Install_Mod_From_Path(*mo, places, (root / "mine.zip").wstring(), options, error) == content::ResultType::Done && fs::exists(mo_target / "THEMEMO.MIX") && !fs::exists(mo_target / "rynderack2.map") && !fs::exists(mo_target / "Client"), "an archive is filtered the same way");

	// Missing required files are named and the installed copy stays.
	Write(mo_target / "keep.txt", "keep");
	Write(root / "thin.zip", Make_Zip({{"THEMEMO.MIX", "t"}, {"expandmo95.mix", "e"}, {"rynderack2.map", "x"}}));
	Check(content::Install_Mod_From_Path(*mo, places, (root / "thin.zip").wstring(), options, error) == content::ResultType::Failed && error.find(L"GameOptions.ini") != std::wstring::npos && error.find(L"MentalOmegaMaps.ini") != std::wstring::npos && fs::exists(mo_target / "keep.txt"), "an install missing required files names them and keeps the installed mod");

	fs::remove_all(root);
}


void Test_Mod_Actions(void)
{
	content::ModType mod;
	mod.Id = L"Quiet";
	mod.Name = L"Quiet";
	mod.Folder = L"Quiet";

	content::ModStatusType status;
	status.Mod = &mod;
	auto const has = [](std::vector<content::ModActionType> const & list, content::ModActionType action) {
		return std::find(list.begin(), list.end(), action) != list.end();
	};

	auto actions = content::Mod_Actions(status);
	Check(actions.size() == 1 && actions[0] == content::ModActionType::FromFile, "a mod with no download and no link offers an install from file");
	std::wstring const note = content::Mod_Install_Note(mod);
	Check(note.find(L"No download link yet") != std::wstring::npos && note.find(L"Mods\\Quiet") != std::wstring::npos && note.find(L"ModDB") == std::wstring::npos, "its note does not claim a page");

	mod.Links.push_back({L"Website", L"https://example.org/"});
	actions = content::Mod_Actions(status);
	Check(has(actions, content::ModActionType::OpenPage) && has(actions, content::ModActionType::FromFile) && content::Mod_Page(mod) == L"https://example.org/", "a mod with a page opens it and also installs from file");

	mod.ModDbPage = L"https://moddb.example/x";
	Check(content::Mod_Page(mod) == mod.ModDbPage && content::Mod_Install_Note(mod).find(L"ModDB") != std::wstring::npos, "the ModDB page comes first");

	mod.Url = L"https://example.org/x.zip";
	actions = content::Mod_Actions(status);
	Check(actions.size() == 1 && actions[0] == content::ModActionType::Download && content::Mod_Install_Note(mod).empty(), "a mod with a download installs it");

	status.State = content::StateType::Installed;
	actions = content::Mod_Actions(status);
	Check(actions.size() == 1 && actions[0] == content::ModActionType::Play, "an installed mod plays");

	// Every state of a mod with neither a download nor a link has an action that does something.
	mod.Url.clear();
	mod.ModDbPage.clear();
	mod.Links.clear();
	status.State = content::StateType::UpdateAvailable;
	actions = content::Mod_Actions(status);
	Check(has(actions, content::ModActionType::FromFile) && has(actions, content::ModActionType::Play), "an update with no link installs from file");
}


void Test_Describe(void)
{
	content::DataType data;
	std::wstring error;
	content::Parse_Data(SampleData, data, error);

	fs::path const install = Fresh("describe");
	Write(install / "ra2.mix", "a");
	auto const lines = content::Describe(data, Places_For(install), {});
	std::wstring all;
	for (std::wstring const & line : lines) {
		all += line + L"\n";
	}
	Check(all.find(L"Package RA2: Missing (required) missing language.mix") != std::wstring::npos, "the state report names what is missing");
	Check(all.find(L"Mod Base: Not installed") != std::wstring::npos && all.find(L"no download (opens its page; install from file)") != std::wstring::npos, "the report says a mod without a download opens its page");
	fs::remove_all(install);
}

// The shipped data file against a retail copy's archives. The Steam, EA app and First Decade copies keep
// AUDIOMD.MIX inside another archive, so the four loose archives must be enough for the required packages.
void Test_Shipped_Data(void)
{
	content::DataType data;
	std::wstring error;
	Check(content::Parse_Data(Read(SHIPPED_CONTENT_INI), data, error), "the shipped content.ini parses");

	fs::path const install = Fresh("retail");
	for (char const * name : {"ra2.mix", "language.mix", "ra2md.mix", "langmd.mix", "expandmd01.mix", "THEME.MIX"}) {
		Write(install / name, "r");
	}
	auto const states = content::Package_States(data, Places_For(install));
	Check(!content::Required_Missing(states), "a retail copy without a loose AUDIOMD.MIX has every required package");
}


std::string List_Text(std::string const & body, int version = 3)
{
	return "[List]\nVersion=" + std::to_string(version) + "\n" + body;
}


// The mod list is read as untrusted text: what is unsafe is dropped, and the rest is kept.
void Test_Mod_List(void)
{
	content::ModListType list;
	std::wstring error;
	std::string const good =
		"[Mod.Alpha]\nName=Alpha Mod\nAuthor=A. Author\nVersion=1.2\nFolder=Alpha\nDescription=Does things.\nWebsite=https://example.org/alpha\nModDB=https://www.moddb.com/mods/alpha\nTested=yes\nApproxSize=3145728\n"
		"[Mod.Beta]\nName=Beta Mod\nFolder=Beta\n";
	Check(content::Parse_Mod_List(List_Text(good, 7), list, error) && list.Version == 7 && list.Mods.size() == 2, "a good list is read with its version and entries");
	Check(list.Mods.size() == 2 && list.Mods[0].Tested && !list.Mods[1].Tested && list.Mods[0].ListSize == 3145728 && list.Mods[0].Author == L"A. Author" && list.Mods[0].Links.size() == 2, "tested, size, author and links are read");
	Check(content::Mod_Page(list.Mods[0]) == L"https://www.moddb.com/mods/alpha" && content::Mod_Page(list.Mods[1]).empty(), "the page is the ModDB link, and an entry may have none");

	Check(!content::Parse_Mod_List(good, list, error) && !error.empty(), "a list with no version line is refused");
	Check(!content::Parse_Mod_List("[List]\nVersion=0\n" + good, list, error), "version 0 is refused");
	Check(!content::Parse_Mod_List("[List]\nVersion=abc\n" + good, list, error), "a version that is not a number is refused");
	Check(!content::Parse_Mod_List("<html>Not found</html>", list, error), "a web page instead of the list is refused");
	Check(!content::Parse_Mod_List(List_Text(good + std::string(content::ModListMaxBytes, ';')), list, error), "a list over the size cap is refused");
	Check(!content::Parse_Mod_List(std::string("[List]\nVersion=1\n\0[Mod.A]", 25), list, error), "a list holding a NUL byte is refused");
	Check(content::Parse_Mod_List(List_Text(""), list, error) && list.Mods.empty(), "a list with no mods is read as empty");

	// Odd ids and folders drop the entry and nothing else.
	std::string const odd =
		"[Mod.a b]\nName=Space\nFolder=A\n"
		"[Mod.a/b]\nName=Slash\nFolder=A\n"
		"[Mod.." "\\x]\nName=Dots\nFolder=A\n"
		"[Mod.0123456789012345678901234567890123456789X]\nName=Long\nFolder=A\n"
		"[Mod.Up]\nName=Up\nFolder=..\\..\\Windows\n"
		"[Mod.Deep]\nName=Deep\nFolder=a/b\n"
		"[Mod.Drive]\nName=Drive\nFolder=C:\n"
		"[Mod.Temp]\nName=Temp\nFolder=openyr-download.tmp\n"
		"[Mod.NoName]\nFolder=NoName\n"
		"[Mod.Fine_1-x]\nName=Fine\nFolder=Fine\n";
	Check(content::Parse_Mod_List(List_Text(odd), list, error) && list.Mods.size() == 1 && list.Mods[0].Id == L"Fine_1-x" && list.Warnings.size() == 9, "entries with unsafe ids or folders are dropped and named in the warnings");
	Check(content::Parse_Mod_List(List_Text("[Mod.Same]\nName=One\nFolder=A\n[Mod.same]\nName=Two\nFolder=B\n"), list, error) && list.Mods.size() == 1 && list.Mods[0].Name == L"One", "a repeated id is dropped");

	// Links need https; a download needs https, a size and a digest.
	std::string const digest(64, 'a');
	std::string const links =
		"[Mod.Web]\nName=Web\nFolder=Web\nWebsite=http://example.org/\nModDB=javascript:alert(1)\nCommunity=https://example.org/c\n"
		"[Mod.Plain]\nName=Plain\nFolder=Plain\nDownloadUrl=http://example.org/p.zip\nDownloadSize=10\nDownloadSha256=" + digest + "\n"
		"[Mod.Local]\nName=Local\nFolder=Local\nDownloadUrl=C:\\Windows\\win.ini\nDownloadSize=10\nDownloadSha256=" + digest + "\n"
		"[Mod.NoHash]\nName=NoHash\nFolder=NoHash\nDownloadUrl=https://example.org/n.zip\nDownloadSize=10\n"
		"[Mod.NoSize]\nName=NoSize\nFolder=NoSize\nDownloadUrl=https://example.org/n.zip\nDownloadSha256=" + digest + "\n"
		"[Mod.Direct]\nName=Direct\nFolder=Direct\nDownloadUrl=https://example.org/d.zip\nDownloadSize=10\nDownloadSha256=" + digest + "\n";
	Check(content::Parse_Mod_List(List_Text(links), list, error) && list.Mods.size() == 6, "an unusable link or download keeps the entry");
	Check(list.Mods.size() == 6 && list.Mods[0].Links.size() == 1 && list.Mods[0].Links[0].Label == L"Community" && content::Mod_Page(list.Mods[0]) == L"https://example.org/c", "only https links stay");
	Check(list.Mods.size() == 6 && list.Mods[1].Url.empty() && list.Mods[2].Url.empty() && list.Mods[3].Url.empty() && list.Mods[4].Url.empty(), "an http, local, unhashed or unsized download is dropped");
	Check(list.Mods.size() == 6 && list.Mods[5].Url == L"https://example.org/d.zip" && list.Mods[5].Size == 10 && list.Mods[5].Sha256 == digest, "an https download with a size and digest stays");

	// Text length caps and control characters.
	std::string const long_text = "[Mod.Long]\nName=" + std::string(200, 'n') + "\nAuthor=" + std::string(200, 'a') + "\nDescription=" + std::string(1000, 'd') + "\nFolder=Long\n";
	Check(content::Parse_Mod_List(List_Text(long_text), list, error) && list.Mods.size() == 1 && list.Mods[0].Name.size() == 60 && list.Mods[0].Author.size() == 60 && list.Mods[0].Description.size() == 240, "names, authors and descriptions are cut to their caps");
	Check(content::Parse_Mod_List(List_Text("[Mod.Ctl]\nName=Bell\x07Name\nFolder=Ctl\n"), list, error) && list.Mods.size() == 1 && list.Mods[0].Name == L"BellName", "control characters are removed from text");

	std::string many;
	for (int index = 0; index < 250; index++) {
		many += "[Mod.M" + std::to_string(index) + "]\nName=M\nFolder=M" + std::to_string(index) + "\n";
	}
	Check(content::Parse_Mod_List(List_Text(many), list, error) && list.Mods.size() == content::ModListMaxEntries, "only the first 200 entries are read");

	// A newer version line wins; the first copy wins a tie.
	Check(content::Newest_List({3, 5, 5}) == 1 && content::Newest_List({4, 2, 4}) == 0 && content::Newest_List({0, 0, 1}) == 2 && content::Newest_List({}) == -1, "the copy with the highest version is chosen, the first on a tie");
}


void Test_Mod_List_Search(void)
{
	content::ModType mod;
	mod.Id = L"Alpha";
	mod.Name = L"Alpha Mod";
	mod.Author = L"Jane Doe";
	mod.Description = L"A big rebalance of the Soviets.";
	Check(content::Mod_Matches_Search(mod, L"") && content::Mod_Matches_Search(mod, L"   "), "an empty search matches every mod");
	Check(content::Mod_Matches_Search(mod, L"alpha") && content::Mod_Matches_Search(mod, L"JANE") && content::Mod_Matches_Search(mod, L"soviets"), "a search matches the name, author and description in any case");
	Check(content::Mod_Matches_Search(mod, L"big soviets") && !content::Mod_Matches_Search(mod, L"big allies"), "every word must match");
	Check(!content::Mod_Matches_Search(mod, L"zeta"), "a word that is nowhere does not match");
}


void Test_Download_Watch(void)
{
	using content::DownloadKindType;
	Check(content::Classify_Download(L"mod.ZIP") == DownloadKindType::Zip && content::Classify_Download(L"mod.7z") == DownloadKindType::Packed && content::Classify_Download(L"mod.rar") == DownloadKindType::Packed, "zip, 7z and rar files are told apart");
	Check(content::Classify_Download(L"setup.exe") == DownloadKindType::Installer && content::Classify_Download(L"setup.msi") == DownloadKindType::Installer && content::Classify_Download(L"notes.txt") == DownloadKindType::Ignored, "installers are named and other files ignored");
	Check(content::Classify_Download(L"mod.zip.crdownload") == DownloadKindType::Partial && content::Classify_Download(L"mod.zip.part") == DownloadKindType::Partial && content::Classify_Download(L"a.tmp") == DownloadKindType::Partial, "a browser's unfinished files are partial");

	fs::path const folder = Fresh("downloads");
	FILETIME now;
	GetSystemTimeAsFileTime(&now);
	std::uint64_t const start = (static_cast<std::uint64_t>(now.dwHighDateTime) << 32) | now.dwLowDateTime;
	std::uint64_t const minute = 60ull * 10000000;

	// Files from before the watch began do not count.
	Write(folder / "old.zip", "old");
	content::DownloadWatchType watch;
	watch.Begin(folder.wstring(), start + minute);
	content::FoundDownloadType found;
	bool active = false;
	Check(!watch.Poll(10000, found, active) && !watch.Poll(20000, found, active), "a file made before Get was pressed is never offered");

	fs::remove(folder / "old.zip");
	watch.Begin(folder.wstring(), start - minute);
	Write(folder / "mod.zip.crdownload", "partial");
	Check(!watch.Poll(100000, found, active) && active, "an unfinished download is noticed and not offered");
	fs::remove(folder / "mod.zip.crdownload");
	Write(folder / "mod.zip", "12345");
	Write(folder / "empty.zip", "");
	fs::create_directories(folder / "folder.zip");
	Write(folder / "notes.txt", "x");
	watch.Poll(200000, found, active);
	Check(!watch.Poll(200000 + 1000, found, active), "a file is not offered before its size has stood still");
	Check(watch.Poll(200000 + 1600, found, active) && fs::path(found.Path).filename() == "mod.zip" && found.Size == 5 && found.Kind == DownloadKindType::Zip && !active, "a file whose size has stood still is offered");

	// A file that grows starts the wait again.
	Write(folder / "mod.zip", "1234567890");
	Check(!watch.Poll(300000, found, active) && !watch.Poll(300000 + 1000, found, active), "a growing file waits again");
	Check(watch.Poll(300000 + 1700, found, active) && found.Size == 10, "and is offered once it stops");

	watch.Dismiss(found.Path);
	Check(!watch.Poll(400000, found, active), "a file the player turned down is not offered again");

	Write(folder / "other.7z", "7z");
	watch.Poll(500000, found, active);
	Check(watch.Poll(500000 + 1600, found, active) && found.Kind == DownloadKindType::Packed, "a packed file is found and named as such");
	Write(folder / "setup.exe", "MZ");
	watch.Dismiss(found.Path);
	watch.Poll(600000, found, active);
	Check(watch.Poll(600000 + 1600, found, active) && found.Kind == DownloadKindType::Installer, "an installer is found and named as such");
	fs::remove_all(folder);
}

// The shipped list parses, names only mods that content.ini knows, and the data file points at an https address.
void Test_Shipped_Mod_List(void)
{
	content::DataType data;
	content::ModListType list;
	std::wstring error;
	Check(content::Parse_Data(Read(SHIPPED_CONTENT_INI), data, error) && launcher::Source_Kind(data.ListUrl) == launcher::SourceType::Https && data.ListUrl.rfind(L"https://", 0) == 0, "content.ini names an https address for the mod list");
	Check(content::Parse_Mod_List(Read(SHIPPED_MODLIST_INI), list, error) && list.Version > 0 && !list.Mods.empty() && list.Warnings.empty(), "the shipped mod list parses without warnings");
	bool known = true;
	for (content::ModType const & mod : list.Mods) {
		known = known && data.Find_Mod(mod.Id) != nullptr;
	}
	Check(known, "the shipped mod list names only mods that content.ini lists");
}

// A job on a worker thread runs off the calling thread, keeps only its newest progress line, and stops when asked.
void Test_Worker()
{
	std::thread::id job_thread;
	content::WorkerType quick([&job_thread](std::function<bool()> const &, content::WorkerType::ProgressSinkType const & progress) {
		job_thread = std::this_thread::get_id();
		progress(L"Downloading", 10, 100);
		progress(L"Checking", 20, 100);
	});
	quick.Join();
	std::wstring stage;
	std::uint64_t done = 0;
	std::uint64_t total = 0;
	Check(quick.Finished(), "a worker whose job returned is finished");
	Check(job_thread != std::this_thread::get_id(), "the job ran on a thread of its own");
	Check(quick.Take_Progress(stage, done, total) && stage == L"Checking" && done == 20 && total == 100, "the worker keeps the newest progress line");
	Check(!quick.Take_Progress(stage, done, total), "a progress line is given once");

	// A job that runs until it is cancelled leaves the caller free to ask for the stop.
	std::atomic<int> rounds{0};
	content::WorkerType slow([&rounds](std::function<bool()> const & cancelled, content::WorkerType::ProgressSinkType const & progress) {
		while (!cancelled()) {
			progress(L"Unpacking", rounds++, 0);
			std::this_thread::sleep_for(std::chrono::milliseconds(5));
		}
	});
	while (rounds.load() < 3) {
		std::this_thread::sleep_for(std::chrono::milliseconds(5));
	}
	Check(!slow.Finished(), "a job that has not seen its cancel is still running");
	slow.Cancel();
	slow.Join();
	Check(slow.Finished(), "a cancelled job ends");
	Check(slow.Take_Progress(stage, done, total) && stage == L"Unpacking", "a cancelled job leaves its last progress line");

	// The destructor waits for the job.
	std::atomic<bool> ended{false};
	{
		content::WorkerType brief([&ended](std::function<bool()> const &, content::WorkerType::ProgressSinkType const &) {
			std::this_thread::sleep_for(std::chrono::milliseconds(30));
			ended = true;
		});
	}
	Check(ended.load(), "dropping a worker waits for its job");
}

}


int main()
{
	Test_Parse();
	Test_States();
	Test_Mods();
	Test_Sources();
	Test_Copy();
	Test_Zip();
	Test_Install();
	Test_Install_From_File();
	Test_Add_To_Installed();
	Test_Identify_Mod();
	Test_Install_From_File_Cancel();
	Test_Recover_Mod_Installs();
	Test_Install_Report();
	Test_Packs();
	Test_Install_Official_Archive();
	Test_Move_Folder_Locked();
	Test_Mod_Actions();
	Test_Describe();
	Test_Shipped_Data();
	Test_Worker();
	Test_Mod_List();
	Test_Mod_List_Search();
	Test_Download_Watch();
	Test_Shipped_Mod_List();

	if (Failures != 0) {
		std::printf("%d check(s) failed.\n", Failures);
		return 1;
	}
	std::printf("All launcher content checks passed.\n");
	return 0;
}
