/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The debug console's action table and presenter, run against a fake of the cheats they call.

#include <cstdio>
#include <cstring>
#include <set>
#include <string>

#include "debugconsole.h"
#include "debugspawn.h"
#include "debugmode.h"


namespace
{

bool Mode = true;
bool Switches[(int)DebugCheat::COUNT];
int Multiplier = 1;
int Credits = 0;
int Runs[(int)DebugCheat::COUNT];
int HealAll = 0;
int PromoteAll = 0;
int RevealOnce = 0;
int Offs = 0;

}


bool Debug_Mode_Active(void) {return(Mode);}
bool Debug_Cheat_Active(DebugCheat cheat) {return(Mode && Switches[(int)cheat]);}
void Debug_Cheat_Set(DebugCheat cheat, bool on) {Switches[(int)cheat] = on;}
void Debug_Cheat_Run(DebugCheat cheat) {Runs[(int)cheat]++;}
int Debug_Damage_Multiplier(void) {return(Multiplier);}
void Debug_Damage_Multiplier_Set(int multiplier) {Multiplier = multiplier;}
void Debug_Add_Credits(int amount) {Credits += amount;}
void Debug_Reveal_Map_Once(void) {RevealOnce++;}
void Debug_Heal_All(void) {HealAll++;}
int StoppedBuilding = 0;
int StoppedAttacking = 0;
int AiStopAll = 0;
void Debug_Ai_Stop_All(void) {AiStopAll++;}
int Debug_Ai_Count(bool attacking) {return(attacking ? StoppedAttacking : StoppedBuilding);}
void Debug_Promote_All(void) {PromoteAll++;}
void Debug_Cheats_Off(void)
{
	Offs++;
	std::memset(Switches, 0, sizeof(Switches));
	Multiplier = 1;
}


int Picked = -1;

std::vector<DebugListEntry> Debug_List_Entries(DebugTab tab, std::string const &)
{
	std::vector<DebugListEntry> entries;
	for (int index = 0; tab == DebugTab::SUPERWEAPONS && index < 11; index++) {
		entries.push_back(DebugListEntry{index + 100, "Weapon " + std::to_string(index), "ID" + std::to_string(index)});
	}
	return(entries);
}
void Debug_List_Draw(DebugTab, int, Surface &, Point2D const &) {}
int Debug_Spawn_Owner_Count(void) {return(3);}
std::string Debug_Spawn_Owner_Name(int owner) {return(owner == 0 ? "You" : "House" + std::to_string(owner));}
std::string Debug_List_Pick(DebugTab, int id) {Picked = id; return("Gave " + std::to_string(id));}
std::string AiAct;
std::string Debug_Ai_Act(std::string const & what, int id) {AiAct = what + std::to_string(id); return("Did " + what);}


static int failures = 0;

static void Check(char const * what, bool ok)
{
	std::printf("%-72s %s\n", what, ok ? "ok" : "FAILED");
	if (!ok) failures++;
}

static DebugViewItem const * Find(DebugView const & view, char const * id)
{
	for (DebugViewGroup const & group : view.Groups) {
		for (DebugViewItem const & item : group.Items) {
			if (item.Id == id) return(&item);
		}
	}
	return(nullptr);
}

static bool Has(DebugTab tab, char const * id)
{
	DebugAction const * action = Debug_Action_Find(id);
	return(action != nullptr && action->Tab == tab);
}


int main(void)
{
	Check("every action has an id, a group, a label and a tip", [] {
		for (DebugAction const & action : Debug_Actions()) {
			if (!action.Id[0] || !action.Group[0] || !action.Label[0] || !action.Tip[0]) return false;
		}
		return true;
	}());
	Check("action ids are distinct", [] {
		std::set<std::string> ids;
		for (DebugAction const & action : Debug_Actions()) {
			if (!ids.insert(action.Id).second) return false;
		}
		return true;
	}());
	Check("every action names a tab and has the functions its kind needs", [] {
		for (DebugAction const & action : Debug_Actions()) {
			if ((int)action.Tab < 0 || (int)action.Tab >= (int)DebugTab::COUNT || action.Run == nullptr) return false;
			if (action.Kind == DebugActionKind::SWITCH && action.Is_On == nullptr) return false;
			if (action.Kind == DebugActionKind::CHOICE && (action.Value == nullptr || action.Choices.empty())) return false;
		}
		return true;
	}());
	Check("the General tab has the cheats the brief lists", [] {
		for (char const * id : {"money", "credits10k", "credits100k", "unlock", "instant", "power", "revealonce", "reveal", "fast", "win", "lose"}) {
			if (!Has(DebugTab::GENERAL, id)) return false;
		}
		return true;
	}());
	Check("the Combat tab has the multiplier, godmode and the heal, elite and destroy buttons", [] {
		for (char const * id : {"damage", "godmode", "healall", "healsel", "eliteall", "elitesel", "destroysel"}) {
			if (!Has(DebugTab::COMBAT, id)) return false;
		}
		return true;
	}());
	Check("the Superweapons tab has All ready now", Has(DebugTab::SUPERWEAPONS, "superready"));
	Check("win and lose ask first", Debug_Action_Find("win")->Confirm && Debug_Action_Find("lose")->Confirm);
	Check("no other button asks first", [] {
		for (DebugAction const & action : Debug_Actions()) {
			if (action.Confirm && std::strcmp(action.Id, "win") != 0 && std::strcmp(action.Id, "lose") != 0) return false;
		}
		return true;
	}());

	Check("the window starts closed", !Debug_Console_Open());
	Mode = false;
	Debug_Console_Toggle();
	Check("it does not open without Debug mode", !Debug_Console_Open());
	Mode = true;
	Debug_Console_Toggle();
	Check("it opens with Debug mode", Debug_Console_Open());
	Mode = false;
	Check("it counts as closed when Debug mode ends", !Debug_Console_Open());
	Mode = true;
	Debug_Console_Close();
	Check("close closes it", !Debug_Console_Open());

	Debug_Console_Toggle();
	DebugView view = Debug_Console_View();
	Check("the view has the five tabs, General shown", view.Tabs.size() == 5 && view.Tabs[0].Active && !view.Tabs[1].Active && view.Tabs[3].Label == "Unit spawner");
	Check("General shows Resources first", !view.Groups.empty() && view.Groups[0].Title == "Resources" && Find(view, "money") != nullptr);
	Check("a switch says OFF before it is on", Find(view, "money")->State == "OFF" && !Find(view, "money")->On);

	Check("a click on a switch runs it", Debug_Console_Act("run", 0, "money") && Switches[(int)DebugCheat::INFINITE_MONEY]);
	view = Debug_Console_View();
	Check("the switch then says ON and the footer lists it", Find(view, "money")->State == "ON" && view.Active == "Active: Infinite money");
	Check("a key and the window share the state", [&] {
		Debug_Cheat_Set(DebugCheat::INFINITE_MONEY, false);
		return Find(Debug_Console_View(), "money")->State == "OFF";
	}());

	Debug_Console_Act("run", 0, "credits100k");
	Check("a button runs with its argument", Credits == 100000);
	Debug_Console_Act("run", 0, "healall");
	Debug_Console_Act("run", 0, "eliteall");
	Debug_Console_Act("run", 0, "revealonce");
	Check("the new buttons call their cheats", HealAll == 1 && PromoteAll == 1 && RevealOnce == 1);
	Debug_Console_Act("run", 0, "superready");
	Check("a one-shot button runs its cheat", Runs[(int)DebugCheat::CHARGE_SUPERWEAPONS] == 1);

	Debug_Console_Act("run", 0, "win");
	view = Debug_Console_View();
	Check("win asks first and has not run", Runs[(int)DebugCheat::WIN_MISSION] == 0 && view.Question == "Win mission?" && Find(view, "win")->Asking);
	Debug_Console_Act("no", 0, "");
	Check("no drops the question", Runs[(int)DebugCheat::WIN_MISSION] == 0 && Debug_Console_View().Question.empty());
	Debug_Console_Act("run", 0, "lose");
	Debug_Console_Set_Tab(DebugTab::COMBAT);
	Check("a change of tab drops the question", Debug_Console_View().Question.empty());
	Debug_Console_Set_Tab(DebugTab::GENERAL);
	Debug_Console_Act("run", 0, "win");
	Debug_Console_Act("yes", 0, "");
	Check("yes runs the asked cheat once", Runs[(int)DebugCheat::WIN_MISSION] == 1 && Runs[(int)DebugCheat::LOSE_MISSION] == 0);

	Debug_Console_Set_Tab(DebugTab::COMBAT);
	view = Debug_Console_View();
	Check("Combat shows the multiplier at 1x with six presets", Find(view, "damage")->Value == 1 && Find(view, "damage")->Choices.size() == 6 && Find(view, "damage")->Choices[0].On);
	Debug_Console_Act("choose", 10, "damage");
	view = Debug_Console_View();
	Check("a preset sets the multiplier and lights alone", Multiplier == 10 && Find(view, "damage")->ValueText == "10x" && Find(view, "damage")->Choices[3].On && !Find(view, "damage")->Choices[0].On);
	Check("the footer lists the multiplier", view.Active == "Active: Damage multiplier 10x");
	Debug_Console_Act("step", 1, "damage");
	Check("plus steps by one", Multiplier == 11);
	Debug_Console_Act("choose", 100, "damage");
	Debug_Console_Act("step", 1, "damage");
	Check("plus stops at 100", Multiplier == 100);
	Debug_Console_Act("choose", 1, "damage");
	Debug_Console_Act("step", -1, "damage");
	Check("minus stops at 1", Multiplier == 1);

	Debug_Console_Act("run", 0, "godmode");
	Debug_Console_Act("choose", 5, "damage");
	Debug_Console_Act("alloff", 0, "");
	view = Debug_Console_View();
	Check("Reset All turns everything off", Offs == 1 && Multiplier == 1 && view.Active == "Active: none");

	Check("an unknown intent is refused", !Debug_Console_Act("nothing", 0, "") && !Debug_Console_Act("run", 0, "nothing"));

	Debug_Console_Move(40, 50);
	int x;
	int y;
	Debug_Console_Place(x, y);
	Check("the place is kept", x == 40 && y == 50);
	Debug_Console_Set_Cover(40, 50, 100, 80);
	Check("the cover holds its own points only", Debug_Console_Covers(40, 50) && Debug_Console_Covers(139, 129) && !Debug_Console_Covers(140, 50) && !Debug_Console_Covers(39, 60));
	Debug_Console_Close();
	Check("a closed window covers nothing", !Debug_Console_Covers(50, 60));
	Debug_Console_Act("close", 0, "");
	Debug_Console_Toggle();
	Debug_Console_Place(x, y);
	Check("the place and the tab survive a close", x == 40 && y == 50 && Debug_Console_Tab() == DebugTab::COMBAT);

	Debug_Console_Set_Tab(DebugTab::SUPERWEAPONS);
	view = Debug_Console_View();
	Check("a tab with a list shows a page of eight", view.List.Shown && view.List.Count == 8 && view.List.Rows[0].Id == 100 && view.List.Paged && view.List.PageText == "1 / 2");
	Debug_Console_Act("page", 1, "");
	view = Debug_Console_View();
	Check("the next page holds the rest", view.List.Count == 3 && view.List.Rows[0].Id == 108 && view.List.Rows[0].Slot == 0 && view.List.PageText == "2 / 2");
	Debug_Console_Act("page", 1, "");
	view = Debug_Console_View();
	Check("the page stops at the last", view.List.PageText == "2 / 2");
	Debug_Console_Act("page", -5, "");
	view = Debug_Console_View();
	Check("the page stops at the first", view.List.PageText == "1 / 2");
	Debug_Console_Act("pick", 103, "");
	view = Debug_Console_View();
	Check("a pick reaches the tab and its answer shows in the footer", Picked == 103 && view.Active == "Gave 103");
	Debug_Console_Act("run", 0, "superready");
	Check("the next action clears the answer", Debug_Console_View().Active == "Active: none");
	Debug_Console_Set_Tab(DebugTab::SPAWNER);
	Debug_Console_Act("choose", 3, "spawnfilter");
	Debug_Console_Act("choose", 5, "spawncount");
	Debug_Console_Act("step", 1, "spawnowner");
	Debug_Console_Act("step", 1, "spawnowner");
	Debug_Console_Act("step", 1, "spawnowner");
	view = Debug_Console_View();
	DebugViewItem const * owner = Find(view, "spawnowner");
	Check("the spawner choices are kept", Debug_Spawn_Filter() == DebugSpawnFilter::AIRCRAFT && Debug_Spawn_Count() == 5);
	Check("the owner steps stop at the last player", Debug_Spawn_Owner() == 2 && owner != nullptr && owner->ValueText == "House2" && owner->Presets == false && owner->Stepper == true);
	Check("a filter shows presets without a stepper", Find(view, "spawnfilter")->Presets && !Find(view, "spawnfilter")->Stepper && Find(view, "spawnfilter")->ValueText == "Aircraft");
	Check("the spawner choices are not listed as active", view.Active == "Active: none");
	Check("the search box takes keys only after a click on it", !Debug_Console_Typing());
	Debug_Console_Act("search", 0, "");
	Debug_Console_Type('t'); Debug_Console_Type('a'); Debug_Console_Type(7); Debug_Console_Backspace(); Debug_Console_Type('n');
	view = Debug_Console_View();
	Check("typing fills the search box and a click elsewhere ends it", Debug_Console_Typing() && view.List.Typing && view.List.Search == "tn");
	Debug_Console_Act("page", 1, "");
	Check("a click on the window ends the typing", !Debug_Console_Typing());
	Debug_Spawn_Arm(200009);
	Check("a tab shows the armed text and Close stops the placing", Debug_Console_View().Active.find("Click the map") == 0);
	Debug_Console_Act("close", 0, "");
	Check("closing stops the placing", Debug_Spawn_Armed() == -1);
	Debug_Console_Toggle();
	Debug_Console_Set_Tab(DebugTab::AI);
	view = Debug_Console_View();
	Check("the AI tab shows its list with a note when it is empty", view.List.Shown && view.List.Ai && view.List.Empty == "No computer players in this game.");
	Debug_Console_Act("aibuild", 3, "");
	Check("an AI switch reaches the game with the row and answers in the footer", AiAct == "build3" && Debug_Console_View().Active == "Did build");
	Debug_Console_Act("aigive", 2, "");
	Check("a give reaches the game", AiAct == "give2");
	Debug_Console_Act("run", 0, "aistop");
	Check("Stop all runs", AiStopAll == 1);
	StoppedBuilding = 2;
	StoppedAttacking = 1;
	Check("the footer counts what is stopped", Debug_Console_Active_Text() == "AI building stopped (2), AI attacking stopped (1)");
	StoppedBuilding = 0;
	StoppedAttacking = 0;
	Debug_Console_Set_Tab(DebugTab::GENERAL);
	Check("a tab without a list shows none", !Debug_Console_View().List.Shown);

	return failures == 0 ? 0 : 1;
}
