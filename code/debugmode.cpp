/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "debugmode.h"

#include "_map.h"
#include "_rules.h"
#include "data.h"
#include "debugconsole.h"
#include "debugspawn.h"
#include "houstype.h"
#include "dbgprint.h"
#include "dialog.h"
#include "globals.h"
#include "goptions.h"
#include "house.h"
#include "language/language.h"
#include "msglist.h"
#include "object.h"
#include "options.h"
#include "playerdisplay.h"
#include "rules.h"
#include "session.h"
#include "stimer.h"
#include "super.h"
#include "techno.h"

#include <algorithm>
#include <climits>
#include <cstdio>
#include <vector>


namespace
{

// The credits the infinite money cheat holds the player at. A purchase can leave the house below
// it until its next AI update raises it back.
int const CREDIT_FLOOR = 100000;

bool Cheat_On[(int)DebugCheat::COUNT];

// Records the first use of each cheat in a game, so that a bug report from a cheated game shows it.
bool Cheat_Logged[(int)DebugCheat::COUNT];

// The factor the player's units' damage is multiplied by.
int Damage_Multiplier = 1;

// Set when the reveal cheat uncovered the player's map, so that turning it off covers the map again.
bool Reveal_By_Cheat = false;

// The object Destroy_Despite_Cheat is removing. Invulnerability does not block the hit that removes it.
ObjectClass const * Destroying_Object = NULL;


// The cheats from WIN_MISSION on run once; the others are toggles.
bool Is_One_Shot(DebugCheat cheat)
{
	return(cheat >= DebugCheat::WIN_MISSION);
}


void Set_Reveal(bool on)
{
	if (on) {
		// A map the game had already uncovered stays uncovered when the cheat ends.
		Reveal_By_Cheat = !PlayerPtr->IsVisionary;
		Map.Reveal_The_Map(PlayerPtr, true);

	} else if (Reveal_By_Cheat) {
		Reveal_By_Cheat = false;
		Map.Shroud_The_Map(PlayerPtr);
	}
}


// Re-runs the super weapon power check now, since it otherwise runs only when the power state changes.
void Refresh_Power_States(void)
{
	PlayerPtr->RecalcPower = true;
	PlayerPtr->Update_Present_Super_Weapons();
}


// The log name and message name of one cheat. On_Toggle runs after a toggle cheat changes state, with the new state.
struct Cheat_Info
{
	char const * Log_Name;
	int Name_TXT;
	void (*On_Toggle)(bool on);
};


void Unlock_Toggled(bool)
{
	PlayerPtr->Production_Status_Changed();
}


void Power_Toggled(bool)
{
	Refresh_Power_States();
}


// Indexed by DebugCheat, so the rows must stay in enum order.
Cheat_Info const Cheat_Table[] = {
	{ "infinite money", TXT_DEBUG_INFINITE_MONEY, NULL },
	{ "unlock everything", TXT_DEBUG_UNLOCK_ALL, Unlock_Toggled },
	{ "instant build", TXT_DEBUG_INSTANT_BUILD, NULL },
	{ "reveal map", TXT_DEBUG_REVEAL_MAP, Set_Reveal },
	{ "full power", TXT_DEBUG_FULL_POWER, Power_Toggled },
	{ "invulnerable units", TXT_DEBUG_INVULNERABLE_UNITS, NULL },
	{ "fast forward", TXT_DEBUG_FAST_FORWARD, NULL },
	{ "win mission", TXT_DEBUG_WIN_MISSION, NULL },
	{ "lose mission", TXT_DEBUG_LOSE_MISSION, NULL },
	{ "charge superweapons", TXT_DEBUG_CHARGE_SUPERWEAPONS, NULL },
	{ "heal selected", TXT_DEBUG_HEAL_SELECTED, NULL },
	{ "promote selected", TXT_DEBUG_PROMOTE_SELECTED, NULL },
	{ "destroy selected", TXT_DEBUG_DESTROY_SELECTED, NULL },
};
static_assert(ARRAY_SIZE(Cheat_Table) == (int)DebugCheat::COUNT, "Cheat_Table needs one row per DebugCheat");


void Charge_Superweapons(HouseClass * house)
{
	for (int index = 0; index < house->SuperWeapon.Count(); index++) {
		if (house->SuperWeapon[index] != NULL) {
			// Forced_Charge ignores a weapon the house lacks; false keeps it from speaking the ready line.
			house->SuperWeapon[index]->Forced_Charge(false);
		}
	}
	Map.Flag_Strips_To_Redraw();
}


// Does the player command this house? A campaign map can hand the player houses besides his own with PlayerControl=yes.
// Offline every person plays at this machine, so a test run that seats two people there covers both.
bool Is_Commanded_House(HouseClass const * house)
{
	return(house != NULL && (house == PlayerPtr
		|| (Session.Type == GAME_NORMAL && house->Is_Player_Control())
		|| (Session.Type == GAME_SKIRMISH && house->Is_Human_Player())));
}


// The player's selected objects, copied so that a cheat can act on them while the selection changes.
std::vector<ObjectClass *> Player_Selection(void)
{
	std::vector<ObjectClass *> objects;
	for (int index = 0; index < CurrentObject.Count(); index++) {
		if (Is_Commanded_House(CurrentObject[index]->Owner_HouseClass())) {
			objects.push_back(CurrentObject[index]);
		}
	}
	return(objects);
}


bool Still_Selected(ObjectClass const * object)
{
	for (int index = 0; index < CurrentObject.Count(); index++) {
		if (CurrentObject[index] == object) {
			return(true);
		}
	}
	return(false);
}


// The player's objects, and with allies the objects of the player's allies, copied so that a cheat can act on them while the list changes.
std::vector<ObjectClass *> Player_Objects(bool with_allies)
{
	std::vector<ObjectClass *> objects;
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		HouseClass const * owner = techno->Owner_HouseClass();
		if (owner != NULL && (Is_Commanded_House(owner) || (with_allies && PlayerPtr->Is_Ally(owner)))) {
			objects.push_back(techno);
		}
	}
	return(objects);
}


// Restores each object to full strength. A negative hit would not do this for a CanC4=no building, which takes a point of damage instead.
void Heal_Objects(std::vector<ObjectClass *> const & objects)
{
	for (ObjectClass * object : objects) {
		if (object->Is_Techno() && object->Strength > 0) {
			((TechnoClass *)object)->Renovate();
		}
	}
}


// Raises each trainable object by one rank: a rookie to veteran, a veteran to elite.
void Promote_Objects(std::vector<ObjectClass *> const & objects)
{
	for (ObjectClass * object : objects) {
		if (object->Is_Techno()) {
			TechnoClass * techno = (TechnoClass *)object;
			if (techno->TClass->IsTrainable) {
				techno->Veterancy.Set_Rank(techno->Veterancy.Rank() + 1);
			}
		}
	}
}


// Destroys each selected object with a hit as large as its strength, so the normal death path runs.
void Destroy_Selected(void)
{
	std::vector<ObjectClass *> const objects = Player_Selection();
	for (ObjectClass * object : objects) {
		// A kill earlier in this loop can remove a later object from the selection.
		if (Still_Selected(object) && object->Strength > 0) {
			Destroy_Despite_Cheat(object);
		}
	}
}


void Log_First_Use(DebugCheat cheat)
{
	int const index = (int)cheat;
	if (!Cheat_Logged[index]) {
		Cheat_Logged[index] = true;
		DebugString("Debug cheat used: %s\n", Cheat_Table[index].Log_Name);
	}
}


void Show_Cheat_Message(char const * text)
{
	Post_Player_Message(text, TICKS_PER_SECOND * 4);
}

}


bool Debug_Mode_Active(void)
{
	if (!Options.DebugMode || Session.Play) {
		return(false);
	}
	return(Session.Type == GAME_NORMAL || Session.Type == GAME_SKIRMISH);
}


bool Debug_Cheat_Active(DebugCheat cheat)
{
	return(Cheat_On[(int)cheat] && Debug_Mode_Active());
}


bool Debug_Cheat_Active_For(DebugCheat cheat, HouseClass const * house)
{
	// Offline every person plays at this machine, so a test run that seats two people there covers both.
	bool const here = house == PlayerPtr || (house != NULL && Session.Type == GAME_SKIRMISH && house->Is_Human_Player());
	return(house != NULL && here && Debug_Cheat_Active(cheat));
}


bool Debug_Blocks_Damage(ObjectClass const * object)
{
	return(object != Destroying_Object && Debug_Cheat_Active(DebugCheat::INVULNERABLE_UNITS) && Is_Commanded_House(object->Owner_HouseClass()));
}


void Destroy_Despite_Cheat(ObjectClass * object)
{
	// The death of one object can destroy another the same way.
	ObjectClass const * const outer = Destroying_Object;
	int damage = object->Strength;
	Destroying_Object = object;
	object->Take_Damage(damage, 0, Rule->C4Warhead, NULL, true, true);
	Destroying_Object = outer;
}


void Debug_Top_Up_Credits(HouseClass * house)
{
	if (Debug_Cheat_Active_For(DebugCheat::INFINITE_MONEY, house) && house->Credits < CREDIT_FLOOR) {
		house->Credits = CREDIT_FLOOR;
	}
}


// Puts a toggle in a state, without the message.
static void Apply_Toggle(DebugCheat cheat, bool on)
{
	int const index = (int)cheat;
	Cheat_On[index] = on;
	Log_First_Use(cheat);

	if (Cheat_Table[index].On_Toggle != NULL) {
		Cheat_Table[index].On_Toggle(on);
	}
}


void Debug_Cheat_Toggle(DebugCheat cheat)
{
	if (Is_One_Shot(cheat) || !Debug_Mode_Active() || !GameActive || PlayerPtr == NULL) {
		return;
	}
	Debug_Cheat_Set(cheat, !Cheat_On[(int)cheat]);
}


void Debug_Cheat_Set(DebugCheat cheat, bool on)
{
	if (Is_One_Shot(cheat) || !Debug_Mode_Active() || !GameActive || PlayerPtr == NULL || Cheat_On[(int)cheat] == on) {
		return;
	}
	Apply_Toggle(cheat, on);

	char text[160];
	std::snprintf(text, sizeof(text), Fetch_String(TXT_DEBUG_TOGGLE), Fetch_String(Cheat_Table[(int)cheat].Name_TXT), Fetch_String(on ? TXT_DEBUG_ON : TXT_DEBUG_OFF));
	Show_Cheat_Message(text);
}


int Debug_Damage_Multiplier(void)
{
	return(Debug_Mode_Active() ? Damage_Multiplier : 1);
}


void Debug_Damage_Multiplier_Set(int multiplier)
{
	if (!Debug_Mode_Active()) {
		return;
	}
	Damage_Multiplier = std::clamp(multiplier, 1, DEBUG_DAMAGE_MULTIPLIER_MAX);
	char text[160];
	std::snprintf(text, sizeof(text), "Debug: damage multiplier %dx", Damage_Multiplier);
	Show_Cheat_Message(text);
}


int Debug_Scaled_Damage(TechnoClass const * source, int damage)
{
	if (Damage_Multiplier == 1 || damage <= 0 || source == NULL || !Debug_Mode_Active() || !Is_Commanded_House(source->Owner_HouseClass())) {
		return(damage);
	}
	return((int)std::min<long long>((long long)damage * Damage_Multiplier, INT_MAX / 4));
}


namespace
{

std::vector<HouseClass const *> Stopped_Building;
std::vector<HouseClass const *> Stopped_Attacking;

std::vector<HouseClass const *> & Stopped_List(bool attacking)
{
	return(attacking ? Stopped_Attacking : Stopped_Building);
}

}


/// <summary>
/// Is the house a computer player the AI tab lists? The Neutral and Special houses are not.
/// </summary>
bool Debug_Is_Computer(HouseClass const * house)
{
	return(house != NULL && house != PlayerPtr && !house->Is_Human_Player()
		&& stricmp(house->Class->Name(), "Special") != 0 && stricmp(house->Class->Name(), "Neutral") != 0);
}


bool Debug_Ai_Is_Stopped(HouseClass const * house, bool attacking)
{
	std::vector<HouseClass const *> const & list = Stopped_List(attacking);
	return(std::find(list.begin(), list.end(), house) != list.end());
}


bool Debug_Ai_Stopped(HouseClass const * house, bool attacking)
{
	return((!Stopped_Building.empty() || !Stopped_Attacking.empty()) && Debug_Mode_Active() && Debug_Ai_Is_Stopped(house, attacking));
}


void Debug_Ai_Set(HouseClass * house, bool attacking, bool on)
{
	if (!Debug_Mode_Active() || !Debug_Is_Computer(house)) {
		return;
	}
	std::vector<HouseClass const *> & list = Stopped_List(attacking);
	list.erase(std::remove(list.begin(), list.end(), house), list.end());
	if (on) {
		list.push_back(house);
		// What the house's objects are aiming at now stops with the order.
		for (int index = 0; attacking && index < Technos.Count(); index++) {
			TechnoClass * techno = Technos[index];
			if (techno->House == house && !techno->IsInLimbo && techno->TarCom != NULL) {
				techno->Assign_Target(NULL);
			}
		}
	}
}


void Debug_Ai_Stop_All(void)
{
	for (int index = 0; index < Houses.Count(); index++) {
		Debug_Ai_Set(Houses[index], false, true);
		Debug_Ai_Set(Houses[index], true, true);
	}
}


void Debug_Ai_Clear(void)
{
	Stopped_Building.clear();
	Stopped_Attacking.clear();
}


int Debug_Ai_Count(bool attacking)
{
	return((int)Stopped_List(attacking).size());
}


/// <summary>
/// The name the player knows a house by: its country's shown name, with a number after it for the second and later house of the
/// same name, so two opponents of one country can be told apart.
/// </summary>
std::string Debug_House_Name(HouseClass const * house)
{
	std::string const name = house->Class->Full_Name();
	int number = 1;
	for (int index = 0; index < Houses.Count() && Houses[index] != house; index++) {
		number += Houses[index] != NULL && name == Houses[index]->Class->Full_Name();
	}
	return(number > 1 ? name + " (" + std::to_string(number) + ")" : name);
}


void Debug_Give_Credits(HouseClass * house, int amount)
{
	if (!Debug_Mode_Active() || !GameActive || house == NULL) {
		return;
	}
	house->Credits += amount;
	char text[160];
	std::snprintf(text, sizeof(text), "Debug: %d credits given to %s", amount, Debug_House_Name(house).c_str());
	Show_Cheat_Message(text);
}


void Debug_Add_Credits(int amount)
{
	if (!Debug_Mode_Active() || !GameActive || PlayerPtr == NULL) {
		return;
	}
	PlayerPtr->Credits += amount;
	char text[160];
	std::snprintf(text, sizeof(text), "Debug: %d credits added", amount);
	Show_Cheat_Message(text);
}


void Debug_Reveal_Map_Once(void)
{
	if (!Debug_Mode_Active() || !GameActive || PlayerPtr == NULL) {
		return;
	}
	Map.Reveal_The_Map(PlayerPtr, true);
	Show_Cheat_Message("Debug: map revealed");
}


void Debug_Heal_All(void)
{
	if (!Debug_Mode_Active() || !GameActive || PlayerPtr == NULL) {
		return;
	}
	Heal_Objects(Player_Objects(true));
	Show_Cheat_Message("Debug: all friendly units healed");
}


void Debug_Promote_All(void)
{
	if (!Debug_Mode_Active() || !GameActive || PlayerPtr == NULL) {
		return;
	}
	Promote_Objects(Player_Objects(false));
	Show_Cheat_Message("Debug: all units promoted");
}


void Debug_Cheats_Off(void)
{
	if (!Debug_Mode_Active() || !GameActive || PlayerPtr == NULL) {
		return;
	}
	for (int index = 0; index < (int)DebugCheat::COUNT; index++) {
		if (!Is_One_Shot((DebugCheat)index) && Cheat_On[index]) {
			Apply_Toggle((DebugCheat)index, false);
		}
	}
	Damage_Multiplier = 1;
	Debug_Ai_Clear();
	Show_Cheat_Message("Debug: all cheats off");
}


void Debug_Cheat_Run(DebugCheat cheat)
{
	if (!Is_One_Shot(cheat) || !Debug_Mode_Active() || !GameActive || PlayerPtr == NULL) {
		return;
	}

	Log_First_Use(cheat);

	// The scenario's win and lose actions call these for the player's house, so the game ends the same way.
	switch (cheat) {
		case DebugCheat::WIN_MISSION:
			PlayerPtr->Flag_To_Win("debug cheat");
			break;

		case DebugCheat::LOSE_MISSION:
			PlayerPtr->Flag_To_Lose("debug cheat");
			break;

		case DebugCheat::CHARGE_SUPERWEAPONS:
			Charge_Superweapons(PlayerPtr);
			break;

		case DebugCheat::HEAL_SELECTED:
			Heal_Objects(Player_Selection());
			break;

		case DebugCheat::PROMOTE_SELECTED:
			Promote_Objects(Player_Selection());
			break;

		case DebugCheat::DESTROY_SELECTED:
			Destroy_Selected();
			break;

		default:
			break;
	}

	char text[160];
	std::snprintf(text, sizeof(text), Fetch_String(TXT_DEBUG_RUN), Fetch_String(Cheat_Table[(int)cheat].Name_TXT));
	Show_Cheat_Message(text);
}


void Debug_Cheats_Reset(void)
{
	for (int index = 0; index < (int)DebugCheat::COUNT; index++) {
		Cheat_On[index] = false;
		Cheat_Logged[index] = false;
	}
	Reveal_By_Cheat = false;
	Damage_Multiplier = 1;
	Debug_Ai_Clear();
	Debug_Spawn_Reset();
	Debug_Console_Close();
}


bool Debug_Console_Available(void)
{
	return(Debug_Mode_Active() && GameActive && PlayerPtr != NULL);
}


void Debug_Mode_Set(bool on)
{
	bool const full_power = Debug_Cheat_Active(DebugCheat::FULL_POWER);
	Options.DebugMode = on;
	if (!on) {
		if (GameActive && PlayerPtr != NULL) {
			Set_Reveal(false);
			PlayerPtr->Production_Status_Changed();
			if (full_power) {
				Refresh_Power_States();
			}
		}
		Debug_Cheats_Reset();
	}
}
