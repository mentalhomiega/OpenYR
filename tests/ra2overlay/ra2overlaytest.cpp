/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Checks the rules a Red Alert 2 mission gets (ra2overlay.h) with rules made here, and the shipped files ui/ra2rules.ini,
// ui/ra2campaigns.ini and ui/yrcampaigns.ini, for what the game needs of them. Needs no game data.

#include "always.h"

#include "campaignname.hh"
#include "ini.h"
#include "ra2overlay.h"
#include "rawfile.h"
#include "xstraw.h"

#include <cstdio>
#include <set>
#include <string>

namespace {

int Failures = 0;


void Check(bool passed, char const * what)
{
	if (!passed) {
		Failures++;
		std::printf("FAILED: %s\n", what);
	}
}


void Load_Text(INIClass & ini, char const * text)
{
	BufferStraw straw(text, (int)strlen(text));
	ini.Load(straw);
}


void Load_Shipped(INIClass & ini, char const * name)
{
	std::string const path = std::string(SHIPPED_UI_DIR) + name;
	RawFileClass file(path.c_str());
	Check(file.Is_Available(), name);
	ini.Load(file);
}


char const * const Overlay =
	"[RedAlert2.SectionNames]\nOldMissile=NewMissile\n"
	"[RedAlert2.OriginalValues]\nGUN=Damage,ROF , Missing\nABSENT=Damage\n"
	"[RedAlert2.Player]\nNewTypes=no\n"
	"[TANK]\nBuildTimeMultiplier=1.0\nSight=4\n";

char const * const Original =
	"[InfantryTypes]\n1=SOLDIER\n2=HIDDEN\n[VehicleTypes]\n1=TANK\n[BuildingTypes]\n1=House\n"
	"[SOLDIER]\nTechLevel=0\n[HIDDEN]\nTechLevel=-1\n[TANK]\nTechLevel=2\n[House]\nTechLevel=10\n"
	"[GUN]\nDamage=15\nROF=60\nRange=8\n";


void Test_Combine(void)
{
	INIClass overlay;
	INIClass original;
	INIClass map;
	INIClass mod;
	Load_Text(overlay, Overlay);
	Load_Text(original, Original);
	Load_Text(map, "[OldMissile]\nRechargeTime=20\nShowTimer=no\n");
	Load_Text(mod, "[TANK]\nSight=9\n[GUN]\nROF=5\n");

	INIClass plain;
	RA2_Overlay_Combine({overlay, original, map, {}}, plain);
	Check(plain.Get_String("TANK", "BuildTimeMultiplier") == "1.0" && plain.Get_Int("TANK", "Sight") == 4, "our own values are taken");
	Check(plain.Get_Int("GUN", "Damage") == 15 && plain.Get_Int("GUN", "ROF") == 60, "the original values asked for are taken");
	Check(!plain.Is_Present("GUN", "Range") && !plain.Is_Present("GUN", "Missing"), "and no other, nor one the original lacks");
	Check(!plain.Section_Present("ABSENT"), "a section the original lacks adds nothing");
	Check(plain.Get_Int("NewMissile", "RechargeTime") == 20 && plain.Get_String("NewMissile", "ShowTimer") == "no",
		"a renamed section of the map is read under the new name");
	Check(plain.Section_Count() == 3, "the sections that steer the overlay are no rules");

	INIClass modded;
	RA2_Overlay_Combine({overlay, original, map, {&mod}}, modded);
	Check(!modded.Is_Present("TANK", "Sight") && !modded.Is_Present("GUN", "ROF"), "a key a mod sets is left to the mod");
	Check(modded.Get_Int("GUN", "Damage") == 15 && modded.Is_Present("TANK", "BuildTimeMultiplier"), "and the others are still taken");
}


void Test_Buildable(void)
{
	INIClass overlay;
	INIClass original;
	INIClass empty;
	Load_Text(overlay, Overlay);
	Load_Text(original, Original);

	std::set<std::string> const types = RA2_Overlay_Buildable({overlay, original, empty, {}});
	Check(types == std::set<std::string>{"SOLDIER", "TANK", "HOUSE"}, "the types with a tech level may be built");
	Check(RA2_Overlay_Buildable({empty, original, empty, {}}).empty(), "nothing is limited unless the overlay asks for it");
	Check(RA2_Overlay_Buildable({overlay, empty, empty, {}}).empty(), "nor without the original rules");
}


// Values that change with the difficulty have no place in the shipped file, and it copies none of the game's difficulty sections.
void Test_Shipped_Rules(void)
{
	INIClass rules;
	Load_Shipped(rules, "ra2rules.ini");
	Check(rules.Get_String("RedAlert2.SectionNames", "MultiSpecial") == "NukeSpecial", "the nuclear missile's section is renamed");
	for (char const * section : {"Easy", "Normal", "Difficult"}) {
		Check(!rules.Section_Present(section) && !rules.Is_Present("RedAlert2.OriginalValues", section), "no value depends on the difficulty");
	}
}


void Test_Shipped_Campaigns(void)
{
	INIClass list;
	Load_Shipped(list, "ra2campaigns.ini");
	int boot_camp = 0;
	int allied = 0;
	int soviet = 0;
	int other = 0;
	std::set<std::string> maps;
	for (int index = 0; index < list.Entry_Count("Battles"); index++) {
		std::string const name = list.Get_String("Battles", list.Get_Entry("Battles", index));
		Check(list.Section_Present(name.c_str()) && name.size() < 24, "each entry has a section with a name that fits");
		std::string archive;
		std::string map;
		if (!Campaign_Split_Scenario(list.Get_String(name.c_str(), "Scenario"), archive, map)) {
			Check(map.empty(), "an entry without the RA2 prefix is a header");
			continue;
		}
		maps.insert(map);
		(Campaign_Is_Boot_Camp_Map(map) ? boot_camp : Campaign_Side_Of_Map(map) == CAMPAIGN_SIDE_ALLIED ? allied
			: Campaign_Side_Of_Map(map) == CAMPAIGN_SIDE_SOVIET ? soviet : other)++;
	}
	Check(boot_camp == 2 && allied == 12 && soviet == 12 && other == 0, "2 Boot Camp, 12 Allied and 12 Soviet missions");
	Check(maps.size() == 26, "each map is listed once");
}


void Test_Shipped_YR_Campaigns(void)
{
	INIClass list;
	Load_Shipped(list, "yrcampaigns.ini");
	int allied = 0;
	int soviet = 0;
	std::set<std::string> maps;
	for (int index = 0; index < list.Entry_Count("Battles"); index++) {
		std::string const name = list.Get_String("Battles", list.Get_Entry("Battles", index));
		std::string const map = list.Get_String(name.c_str(), "Scenario");
		Check(Campaign_Is_Mission_File(map) && !list.Get_Bool(name.c_str(), "DebugOnly", true), "each Yuri's Revenge entry offers a map to the player");
		maps.insert(map);
		(Campaign_Side_Of_Map(map) == CAMPAIGN_SIDE_ALLIED ? allied : soviet)++;
	}
	Check(allied == 6 && soviet == 6 && maps.size() == 12, "6 more Allied and 6 more Soviet missions, each map once");
}

}


int main(void)
{
	Test_Combine();
	Test_Buildable();
	Test_Shipped_Rules();
	Test_Shipped_Campaigns();
	Test_Shipped_YR_Campaigns();
	std::printf("%s\n", Failures == 0 ? "All checks passed." : "There were failures.");
	return(Failures == 0 ? 0 : 1);
}
