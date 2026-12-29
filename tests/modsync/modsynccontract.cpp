/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Exercises the mod signature a joining player sends the host: what it hashes, how it is
// written and read, and how two signatures are compared. Every file it hashes is one the
// harness writes itself.

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "buildidentity.h"
#include "lanjoin.h"
#include "modsync.h"
#include "peercheck.h"
#include "testscratch.h"

namespace {

int Failures = 0;


void Check(bool condition, char const * what)
{
	std::printf("%-70s %s\n", what, condition ? "ok" : "FAILED");

	if (!condition) {
		Failures++;
	}
}


void Check_Text(std::string const & actual, std::string const & expected, char const * what)
{
	Check(actual == expected, what);

	if (actual != expected) {
		std::printf("    got [%s]\n    expected [%s]\n", actual.c_str(), expected.c_str());
	}
}


void Write_File(std::filesystem::path const & path, std::string const & content)
{
	std::filesystem::create_directories(path.parent_path());
	std::ofstream file(path, std::ios::binary | std::ios::trunc);
	file << content;
}


// A mod folder under the root, with a mod.ini naming a rules overlay.
ModClass Make_Mod(std::filesystem::path const & root, std::string const & name, std::string const & rules)
{
	std::filesystem::path const folder = root / name;
	Write_File(folder / "mod.ini", "[Mod]\nName=" + name + "\nRules=rules.ini\n");
	Write_File(folder / "rules.ini", rules);

	ModClass mod;
	mod.Folder = folder.string() + std::string(1, static_cast<char>(std::filesystem::path::preferred_separator));
	mod.Name = name;
	mod.RulesFile = (folder / "rules.ini").string();
	return(mod);
}


ModSync::Signature Sign(std::vector<ModClass> const & mods)
{
	return(ModSync::Describe(mods));
}


BuildIdentity Release(char const * commit, std::uint32_t time, char const * name)
{
	return{Build_Id(commit, false, "x64", 0x200), time, name};
}


void Test_Build_Identity(void)
{
	BuildIdentity const older = Release("aaaaaaaaa", 1000, "Beta 37");
	BuildIdentity const newer = Release("bbbbbbbbb", 2000, "Beta 37.1");

	Check_Text(Build_Identity_Encode(newer), "bbbbbbbbb/x64/200;2000;Beta 37.1", "a build is written as id, time and name");
	BuildIdentity const read = Build_Identity_Decode(Build_Identity_Encode(newer));
	Check(read.Id == newer.Id && read.Time == newer.Time && read.Name == newer.Name, "a written build reads back");
	Check(read.Same_Build(newer) && !read.Same_Build(older), "builds are the same when their ids are");

	Check_Text(Build_Difference_Text(older, newer, "The host"), "The host has Beta 37.1. You have Beta 37. Update OpenYR to play together.", "the older side is told to update");
	Check_Text(Build_Difference_Text(newer, older, "Bob"), "Bob has Beta 37. You have Beta 37.1. Bob must update OpenYR.", "the newer side is told who has to update");
	Check_Text(Build_Difference_Text(newer, BuildIdentity(), "The host"), "The host has an older version of OpenYR. You have Beta 37.1. The host must update OpenYR.", "a build that names none is an older one");

	BuildIdentity const dev = Release("ccccccccc", 3000, "Dev build after Beta 37");
	BuildIdentity const other_dev = Release("ddddddddd", 3000, "Dev build after Beta 37");
	Check_Text(Build_Difference_Text(dev, other_dev, "Bob"),
		"Bob has Dev build after Beta 37 (ddddddddd). You have Dev build after Beta 37 (ccccccccc). You both need the same version.", "two builds of one name show their commits");
	BuildIdentity arm = newer;
	arm.Id = Build_Id("bbbbbbbbb", false, "arm64", 0x200);
	Check_Text(Build_Difference_Text(newer, arm, "Bob"),
		"Bob has Beta 37.1 (bbbbbbbbb/arm64/200). You have Beta 37.1 (bbbbbbbbb/x64/200). You both need the same version.", "one release on two platforms shows the whole ids");

	BuildIdentity const hostile = Build_Identity_Decode(std::string("a/b/c;12x;%s\n\x01<b>") + std::string(300, 'n'));
	Check(hostile.Name.rfind("%s<b>nnn", 0) == 0 && hostile.Name.size() == 56, "a name from the network is cleaned and cut");
	Check(Build_Identity_Encode(Build_Identity_Decode(std::string(300, 'i') + ";4294967295;" + std::string(300, 'n'))).size() < BUILD_IDENTITY_MAX,
		"the longest build fits its packet field");
	Check(Build_Identity_Decode("").Id.empty(), "an empty field names no build");
}


// The rules a LAN host applies to a request to join.
void Test_Lan_Join(void)
{
	PeerCheck::Facts host;
	host.Build = PeerCheck::Network_Build(0x000200u, 2, "x64");
	host.Identity = Release("bbbbbbbbb", 2000, "Beta 37.1");
	host.Rules = 11;
	PeerCheck::Facts const same = host;

	std::vector<LanSeat> room = {{"Host", false}};
	for (char const * name : {"Two", "Three", "Four", "Five", "Six", "Seven", "Eight"}) {
		Check(Lan_Judge_Join(room, 8, name, host, same).Answer == LanJoinAnswer::ACCEPT, "a player with the same game is let in while the room has a place");
		room.push_back({name, false});
	}
	Check(Lan_Judge_Join(room, 8, "Nine", host, same).Answer == LanJoinAnswer::ROOM_FULL, "a full room lets nobody in");

	room = {{"Host", false}, {"Two", true}};
	Check(Lan_Judge_Join(room, 8, "Two", host, same).Answer == LanJoinAnswer::REPEAT, "a request sent again changes nothing");
	Check(Lan_Judge_Join(room, 2, "Two", host, same).Answer == LanJoinAnswer::REPEAT, "a request sent again is known in a full room");
	Check(Lan_Judge_Join(room, 8, "Host", host, same).Answer == LanJoinAnswer::NAME_TAKEN, "nobody joins under the host's name");
	room[1].IsJoiner = false;
	Check(Lan_Judge_Join(room, 8, "Two", host, same).Answer == LanJoinAnswer::NAME_TAKEN, "nobody joins under a name from another address");
	for (char const * name : {"", "One,Two", "One:1"}) {
		Check(Lan_Judge_Join(room, 8, name, host, same).Answer == LanJoinAnswer::NAME_TAKEN, "nobody joins under a name that breaks the options text");
	}

	PeerCheck::Facts beta37 = same;
	beta37.Build = PeerCheck::Network_Build(0x000200u, 0, "x64");
	beta37.Identity = BuildIdentity();
	LanJoinDecision decision = Lan_Judge_Join(room, 8, "Bob", host, beta37);
	Check(decision.Answer == LanJoinAnswer::REFUSED && decision.Verdict.Differs == PeerCheck::Level::BUILD, "a player on Beta 37 is refused for the build");
	Check_Text(decision.Verdict.Text, "Bob has an older version of OpenYR. You have Beta 37.1. Bob must update OpenYR.", "the host reads who has to update");

	PeerCheck::Facts next = same;
	next.Identity = Release("ccccccccc", 3000, "Beta 38");
	next.Rules = 12;
	decision = Lan_Judge_Join(room, 8, "Bob", host, next);
	Check(decision.Answer == LanJoinAnswer::REFUSED && decision.Verdict.Differs == PeerCheck::Level::BUILD, "two releases with one version number are different builds");

	PeerCheck::Facts edited = same;
	edited.Rules = 12;
	decision = Lan_Judge_Join(room, 8, "Bob", host, edited);
	Check(decision.Answer == LanJoinAnswer::REFUSED && decision.Verdict.Differs == PeerCheck::Level::DATA, "a player with other rules is refused for the files");
}


ModSync::Difference Differ(ModSync::Signature const & here, ModSync::Signature const & there)
{
	return(ModSync::Compare(here, there));
}

}	// namespace


int main(void)
{
	std::filesystem::path const root = TestScratch::Folder("modsync");

	ModClass const alpha = Make_Mod(root, "Alpha", "[GAPOWR]\nCost=800\n");
	ModClass const beta = Make_Mod(root, "Beta", "[HTNK]\nCost=900\n");

	/*
	 * A signature of no mods is the empty text, which is also what a build without the check
	 * sends, so the two agree.
	 */
	{
		ModSync::Signature none = Sign({});
		Check_Text(ModSync::Encode(none), "", "no mods encode to the empty text");

		ModSync::Signature read;
		Check(ModSync::Decode("", read) && read.Mods.empty() && !read.IsDigest, "the empty text reads as no mods");
		Check(Differ(none, read).Same(), "no mods match an empty field from an older build");
		Check_Text(ModSync::List_Names(none), "none", "no mods are listed as none");
	}

	/*
	 * Writing and reading give the same list back, and the same mods hash the same.
	 */
	{
		ModSync::Signature first = Sign({alpha, beta});
		ModSync::Signature second = Sign({alpha, beta});
		Check(first.Mods.size() == 2 && first.Mods[0].Name == "Alpha" && first.Mods[1].Name == "Beta", "the mods are named in order by folder");
		Check(first.Mods[0].Hash == second.Mods[0].Hash, "the same mod hashes the same twice");
		Check(first.Mods[0].Hash != first.Mods[1].Hash, "different mods hash differently");

		std::string const text = ModSync::Encode(first);
		ModSync::Signature read;
		Check(ModSync::Decode(text, read), "an encoded signature decodes");
		Check(read.Mods.size() == 2 && read.Mods[0].Name == "Alpha" && read.Mods[1].Hash == first.Mods[1].Hash, "decoding gives back the names and hashes");
		Check(Differ(first, read).Same(), "a signature matches itself after a round trip");
		Check(text.size() < ModSync::CAPACITY, "two mods fit the packet field");
	}

	/*
	 * The text other players receive keeps its form: each hash is eight lowercase hex digits, and a
	 * digest's count is decimal.
	 */
	{
		ModSync::Signature wire;
		wire.Mods.push_back({"Alpha", 0x0000ABCDu});
		wire.Mods.push_back({"Beta", 0xFFFFFFFFu});
		Check_Text(ModSync::Encode(wire), "Alpha=0000abcd,Beta=ffffffff", "each hash is written as eight lowercase hex digits");

		ModSync::Signature digest;
		digest.IsDigest = true;
		digest.DigestCount = 12;
		digest.DigestHash = 0x00000001u;
		Check_Text(ModSync::Encode(digest), "#12=00000001", "a digest is its count in decimal and its hash in eight hex digits");
	}

	/*
	 * A game list names the mods of another machine's game, and says that there are none only to a player who runs some.
	 */
	{
		ModSync::Signature wire;
		wire.Mods.push_back({"Alpha", 1});
		wire.Mods.push_back({"Beta", 2});
		ModSync::Signature const plain;
		Check_Text(ModSync::Game_Tag(wire, plain), ModSync::List_Names(wire), "a game with mods shows their names");
		Check_Text(ModSync::Game_Tag(wire, wire), ModSync::List_Names(wire), "a game with this machine's own mods shows them too");
		Check_Text(ModSync::Game_Tag(plain, wire), "No mods", "a game without mods says so to a player with mods");
		Check_Text(ModSync::Game_Tag(plain, plain), "", "a game without mods shows nothing to a player without any");
	}

	/*
	 * The hash follows the file, archive and lobby keys of mod.ini and the contents of the overlays it names, and nothing else.
	 */
	{
		std::uint32_t const before = ModSync::Hash_Mod(alpha);

		Write_File(root / "Alpha" / "rules.ini", "[GAPOWR]\nCost=801\n");
		std::uint32_t const edited = ModSync::Hash_Mod(alpha);
		Check(before != edited, "changing an overlay changes the hash");

		Write_File(root / "Alpha" / "rules.ini", "[GAPOWR]\r\nCost=801\r\n");
		Check(edited == ModSync::Hash_Mod(alpha), "line endings do not change the hash");

		Write_File(root / "Alpha" / "mod.ini", "[Mod]\nName=Other\nRules=rules.ini\n");
		Check(edited == ModSync::Hash_Mod(alpha), "a new name in mod.ini does not change the hash");

		Write_File(root / "Alpha" / "mod.ini", "[Mod]\nName=Alpha\nVersion=3.3.6\nType=total\nRules=rules.ini\n\n[Menu]\nFollowMenuButtons=no\n");
		Check(edited == ModSync::Hash_Mod(alpha), "a version, a type and menu keys in mod.ini do not change the hash");

		Write_File(root / "Alpha" / "mod.ini", "[Mod]\nRules=rules.ini\n\n[Files]\nRules=RULESMO.INI\nArt=ARTMO.INI\n");
		std::uint32_t const files = ModSync::Hash_Mod(alpha);
		Check(files != edited, "a replaced base file changes the hash");

		Write_File(root / "Alpha" / "mod.ini", "; written by hand\n[Files]\nart = ARTMO.INI\nrules = RULESMO.INI\n\n[Mod]\nRules=rules.ini\n");
		Check(files == ModSync::Hash_Mod(alpha), "comments, spaces and the order of the keys do not change the hash");

		Write_File(root / "Alpha" / "mod.ini", "[Mod]\nRules=rules.ini\n\n[Files]\nRules=RULESMO.INI\nArt=ARTMO.INI\n\n[Lobby]\nCoopEnemiesAllied=no\n");
		Check(files != ModSync::Hash_Mod(alpha), "a lobby key changes the hash");

		Write_File(root / "Alpha" / "picture.png", "not hashed");
		std::uint32_t const with_picture = ModSync::Hash_Mod(alpha);
		Write_File(root / "Alpha" / "picture.png", "changed, still not hashed");
		Check(with_picture == ModSync::Hash_Mod(alpha), "a file mod.ini does not name is not hashed");

		ModClass missing = alpha;
		missing.RulesFile = (root / "Alpha" / "absent.ini").string();
		Check(ModSync::Hash_Mod(missing) != with_picture, "an overlay that is named but missing changes the hash");
	}

	/*
	 * Comparing finds what differs and says which mods are meant.
	 */
	{
		ModClass const alpha_fresh = Make_Mod(root, "Alpha", "[GAPOWR]\nCost=800\n");
		ModSync::Signature const both = Sign({alpha_fresh, beta});
		ModSync::Signature const only_alpha = Sign({alpha_fresh});
		ModSync::Signature const reversed = Sign({beta, alpha_fresh});
		ModSync::Signature const none = Sign({});

		ModSync::Difference host_has_more = Differ(only_alpha, both);
		Check(!host_has_more.Same() && host_has_more.OnlyThere.size() == 1 && host_has_more.OnlyThere[0] == "Beta" && host_has_more.OnlyHere.empty(), "a mod only the other machine has is named");

		ModSync::Difference host_has_less = Differ(both, only_alpha);
		Check(host_has_less.OnlyHere.size() == 1 && host_has_less.OnlyHere[0] == "Beta" && host_has_less.OnlyThere.empty(), "a mod only this machine has is named");

		ModSync::Difference order = Differ(both, reversed);
		Check(order.OrderDiffers && order.OnlyHere.empty() && order.OnlyThere.empty() && order.Changed.empty(), "the same mods in a different order differ by order");

		Write_File(root / "Beta" / "rules.ini", "[HTNK]\nCost=901\n");
		ModClass const beta_edited = Make_Mod(root, "Beta", "[HTNK]\nCost=901\n");
		ModSync::Difference changed = Differ(both, Sign({alpha_fresh, beta_edited}));
		Check(changed.Changed.size() == 1 && changed.Changed[0] == "Beta" && !changed.OrderDiffers, "a mod with different files is named as changed");

		Check(!Differ(none, both).Same() && !Differ(both, none).Same(), "a player with mods and a player without differ");

		ModSync::Signature upper = both;
		upper.Mods[0].Name = "ALPHA";
		Check(Differ(both, upper).Same(), "mod names compare without regard to case");

		std::string const text = ModSync::Describe_Difference(host_has_more, only_alpha, both, "The host");
		Check(text.find("Beta") != std::string::npos && text.find("The host uses mods: Alpha, Beta") != std::string::npos, "the message names the host's mods and the missing one");
		ModClass titled = beta;
		titled.Name = "Beta the Mod";
		Check_Text(ModSync::Describe_Difference(host_has_more, only_alpha, both, "The host", {titled}), "The host uses mods: Alpha, Beta the Mod. You use: Alpha. You lack: Beta the Mod.", "the message gives an installed mod its title");
		Check_Text(ModSync::Describe_Difference(order, both, reversed, "Bob"), "Bob uses mods: Beta, Alpha. You use: Alpha, Beta. The order differs.", "the message reports a different order");
	}

	/*
	 * A list too long for the packet is sent as a digest, which still tells equal lists from
	 * different ones.
	 */
	{
		std::vector<ModClass> many;
		for (int index = 0; index < 12; index++) {
			many.push_back(Make_Mod(root, "A mod with a rather long folder name " + std::to_string(index), "[X]\nY=" + std::to_string(index) + "\n"));
		}

		ModSync::Signature const full = Sign(many);
		std::string const text = ModSync::Encode(full);
		Check(text.size() < ModSync::CAPACITY && text[0] == '#', "a long list is written as a digest that fits");

		ModSync::Signature read;
		Check(ModSync::Decode(text, read) && read.IsDigest && read.DigestCount == 12, "a digest decodes with its count");
		Check(Differ(full, read).Same() && Differ(read, full).Same(), "a digest matches the full list it stands for");

		std::vector<ModClass> fewer(many.begin(), many.end() - 1);
		ModSync::Difference opaque = Differ(Sign(fewer), read);
		Check(opaque.IsOpaque && !opaque.Same(), "a digest differs from another list and cannot name the mods");
		Check_Text(ModSync::List_Names(read), "12 mods", "a digest is listed by its count");
		ModSync::Signature fewer_digest = read;
		fewer_digest.DigestCount = 11;
		Check_Text(ModSync::Describe_Difference(Differ(fewer_digest, read), fewer_digest, read, "The host"), "The host uses mods: 12 mods. You use: 11 mods. The mod lists differ in names, order, or files.", "a digest that differs says the lists differ and names no mods");

		ModSync::Signature same_count = read;
		same_count.DigestHash ^= 1u;
		ModSync::Difference const equal_counts = Differ(read, same_count);
		Check(equal_counts.IsOpaque && !equal_counts.Same(), "digests of equal counts with different hashes differ");
		Check_Text(ModSync::Describe_Difference(equal_counts, read, same_count, "Bob"), "Bob uses mods: 12 mods. You use: 12 mods. The mod lists differ in names, order, or files.", "a digest of equal count still says the lists differ");
	}

	/*
	 * Names that would break the text form are cleaned, and bad text is refused.
	 */
	{
		ModClass odd = alpha;
		odd.Folder = (root / "A,B=C").string() + std::string(1, static_cast<char>(std::filesystem::path::preferred_separator));
		ModSync::Signature const signature = Sign({odd});
		Check(signature.Mods[0].Name == "A_B_C", "separators in a folder name are replaced");

		ModSync::Signature read;
		Check(!ModSync::Decode("Alpha", read), "text with no hash is refused");
		Check(!ModSync::Decode("Alpha=12345", read), "a hash that is not eight digits is refused");
		Check(!ModSync::Decode("Alpha=1234567g", read), "a hash with a non-hex digit is refused");
		Check(!ModSync::Decode("=12345678", read), "an empty name is refused");
		Check(!ModSync::Decode("#x=12345678", read), "a digest with a bad count is refused");
		Check(read.Mods.empty(), "refused text reads as no mods");
		Check(ModSync::Decode("Alpha=0000abcd,Beta=FFFFFFFF", read) && read.Mods.size() == 2 && read.Mods[1].Hash == 0xFFFFFFFFu, "upper and lower case hex both read");
	}

	/*
	 * A launch-file match judges the build, the mods and the data, coarsest first.
	 */
	{
		PeerCheck::Facts here;
		here.Build = 7;
		here.Rules = 11;
		here.Art = 12;
		here.AI = 13;
		here.Mods = Sign({alpha});
		PeerCheck::Facts there = here;
		Check(PeerCheck::Judge(here, there, "Bob").Differs == PeerCheck::Level::SAME, "equal facts are the same");
		Check(PeerCheck::Judge(here, there, "Bob").Text.empty(), "equal facts give no text");

		there.Switches = PeerCheck::SWITCH_HARNESS;
		PeerCheck::Verdict verdict = PeerCheck::Judge(here, there, "Bob");
		Check(verdict.Differs == PeerCheck::Level::SWITCHES, "a harness on one side only is a switch difference");
		Check(verdict.Text.find("the autotest harness") != std::string::npos, "the switch text names the harness");
		here.Switches = PeerCheck::SWITCH_HARNESS;
		Check(PeerCheck::Judge(here, there, "Bob").Differs == PeerCheck::Level::SAME, "a harness on both sides is the same");
		there.Switches |= PeerCheck::SWITCH_PATH_AHEAD_OFF;
		Check(PeerCheck::Judge(here, there, "Bob").Differs == PeerCheck::Level::SWITCHES, "a forced path-ahead rule on one side only is a switch difference");
		here.Switches = 0;
		there.Switches = 0;

		there.Rules = 99;
		verdict = PeerCheck::Judge(here, there, "Bob");
		Check(verdict.Differs == PeerCheck::Level::DATA, "different rules with the same mods are a data difference");
		Check_Text(verdict.Text, "Bob has different game data. These files differ: rules.", "the data text names the file");
		there.AI = 5;
		Check_Text(PeerCheck::Judge(here, there, "Bob").Text, "Bob has different game data. These files differ: rules, AI.", "the data text lists each file");

		there.Mods = Sign({alpha, beta});
		verdict = PeerCheck::Judge(here, there, "Bob");
		Check(verdict.Differs == PeerCheck::Level::MODS, "a different mod list outranks data");
		Check(verdict.Text.find("You lack: Beta") != std::string::npos, "the mod text names the missing mod");

		there.Build = 8;
		verdict = PeerCheck::Judge(here, there, "Bob");
		Check(verdict.Differs == PeerCheck::Level::BUILD, "a different build outranks everything");
		Check_Text(verdict.Text, "Bob runs game build 0.0.8, 32-bit or older. You run build 0.0.7, 32-bit or older.", "the build text gives both builds");

		here.Build = PeerCheck::Network_Build(0x000200u, 0, "x64");
		there.Build = PeerCheck::Network_Build(0x000200u, 0, "x86");
		Check(here.Build == 0x01000200u, "a 64-bit build carries platform 1 above the version");
		Check(there.Build == 0x000200u, "a 32-bit build keeps the plain packed version, as older builds of either platform sent");
		Check(PeerCheck::Network_Build(0x000200u, 0, "arm64") == 0x02000200u, "an ARM64 build carries platform 2");
		Check(PeerCheck::Network_Build(0xAB000200u, 0, "x64") == 0x01000200u, "the version's top byte never reaches the platform");
		verdict = PeerCheck::Judge(here, there, "Bob");
		Check(verdict.Differs == PeerCheck::Level::BUILD, "the same version on another platform is a different build");
		Check_Text(verdict.Text, "Bob runs game build 0.2.0, 32-bit or older. You run build 0.2.0, 64-bit.", "the build text names both platforms");
		Check_Text(PeerCheck::Describe_Build(0x07000102u), "0.1.2, platform 7", "an unknown platform is named by its number");
		Check_Text(PeerCheck::Describe_Build(PeerCheck::Network_Build(0x000200u, 2, "x64")), "0.2.2, 64-bit", "Beta 37 reads the network revision as the last part of the version");
		there.Build = 8;

		Check(PeerCheck::Mode_From_Text("") == PeerCheck::Mode::REFUSE, "no key refuses");
		Check(PeerCheck::Mode_From_Text("nonsense") == PeerCheck::Mode::REFUSE, "an unknown value refuses");
		Check(PeerCheck::Mode_From_Text("Warn") == PeerCheck::Mode::WARN, "Warn warns");
		Check(PeerCheck::Mode_From_Text("OFF") == PeerCheck::Mode::OFF, "Off turns the check off");

		PeerCheck::Roster roster;
		Check(!roster.Has(1), "a seat that sent nothing is unknown");
		roster.Note(1, there);
		Check(roster.Has(1) && roster.Get(1).Build == 8, "a noted report is kept");
		roster.Note(8, there);
		roster.Note(15, there);
		Check(roster.Has(8) && roster.Has(15), "the ninth to the sixteenth player are judged like the first eight");
		roster.Note(PeerCheck::Roster::SEATS, there);
		Check(!roster.Has(PeerCheck::Roster::SEATS), "a seat past the limit is ignored");
		roster.Clear();
		Check(!roster.Has(1), "clearing forgets every report");
	}

	/*
	 * The starting state of a match: equal games give no text, and each value that differs is named
	 * with both numbers, checksums in hexadecimal.
	 */
	{
		using PeerCheck::StartValue;

		PeerCheck::StartState here;
		here[StartValue::NEXT_ID] = 1010023;
		here[StartValue::UNITS] = 4;
		here[StartValue::MAP] = 0xDEADBEEF;
		here[StartValue::RANDOM] = 0x1234;
		PeerCheck::StartState there = here;
		Check(PeerCheck::Start_Differences(here, there, "Bob").empty(), "equal starting states give no text");
		Check_Text(PeerCheck::Describe_Start(here),
			"next object ID 1010023, units 4, infantry 0, buildings 0, aircraft 0, terrain objects 0, overlay cells 0, "
			"ore cells due to grow or spread 0, triggers 0, teams 0, game mode 0, map checksum DEADBEEF, random generator checksum 00001234, match options 00000000, "
			"special flags 00000000, rules files 00000000, rules 00000000, house countries 00000000, house difficulties 00000000, "
			"house credits 00000000, house alliances 00000000, house start positions 00000000",
			"a starting state lists every value");

		there[StartValue::NEXT_ID] += 7;
		Check_Text(PeerCheck::Start_Differences(here, there, "Bob"), "next object ID (here 1010023, Bob 1010030)",
			"a shifted object ID is named with both numbers");
		there[StartValue::TEAMS] = 2;
		there[StartValue::MAP] = 1;
		Check_Text(PeerCheck::Start_Differences(here, there, "Bob"),
			"next object ID (here 1010023, Bob 1010030), teams (here 0, Bob 2), map checksum (here DEADBEEF, Bob 00000001)",
			"each value that differs is listed in order");

		there = here;
		there[StartValue::RULES] = 0xAB;
		Check_Text(PeerCheck::Start_Differences(here, there, "Bob"), "rules (here 00000000, Bob 000000AB)",
			"rules that differ on the same files are named");
		there[StartValue::RULES_FILES] = 5;
		Check(PeerCheck::Start_Differences(here, there, "Bob").empty(), "rules read from different files are not held against a player");
	}

	/*
	 * A report that arrives while a save loads comes before its sender has a house. It is kept under the
	 * sender's address, so the house the address has when the games are judged is the one it is held against.
	 */
	{
		struct Seat
		{
			std::uint64_t Address;
			int House;
		};
		Seat seats[] = {{0x7F000001601Bull, 0}, {0x7F000001601Cull, -1}};

		PeerCheck::StartState theirs;
		theirs[PeerCheck::StartValue::NEXT_ID] = 1010030;

		PeerCheck::StartReports reports;
		reports.Note(seats[1].Address, 602, theirs);
		seats[1].House = 1;

		Check(!reports.Has(seats[0].Address, 602), "a report that arrived early is not held against house 0");
		Check(reports.Has(seats[1].Address, 602), "the sender's report is found once he has a house");
		Check(!reports.Take(seats[1].Address, 0), "a report of another frame waits");
		std::optional<PeerCheck::StartState> const taken = reports.Take(seats[1].Address, 602);
		Check(taken && (*taken)[PeerCheck::StartValue::NEXT_ID] == 1010030, "the report is taken with its values");
		Check(!reports.Has(seats[1].Address, 602), "a report is judged once");
		reports.Note(seats[1].Address, 602, theirs);
		reports.Clear();
		Check(!reports.Has(seats[1].Address, 602), "clearing forgets every report");
	}

	Test_Build_Identity();
	Test_Lan_Join();

	std::filesystem::remove_all(root);

	std::printf("%d failures\n", Failures);
	return(Failures == 0 ? 0 : 1);
}
