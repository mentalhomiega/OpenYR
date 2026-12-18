/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "debugactions.h"

#include "debugmode.h"
#include "debugspawn.h"

#include <cstring>


namespace
{

constexpr int MULTIPLIERS[] = {1, 2, 5, 10, 50, 100};
constexpr int FILTERS[] = {0, 1, 2, 3, 4, 5};
constexpr int COUNTS[] = {1, 5, 10};
constexpr int OWNERS[] = {0};

DebugAction Switch(char const * id, DebugTab tab, char const * group, char const * label, char const * tip, bool (*is_on)(void), void (*run)(int), bool wide = false)
{
	return(DebugAction{id, tab, group, label, tip, DebugActionKind::SWITCH, wide, false, 0, {}, is_on, run, nullptr, nullptr, nullptr, false, false});
}

DebugAction Button(char const * id, DebugTab tab, char const * group, char const * label, char const * tip, void (*run)(int), int argument = 0, bool confirm = false)
{
	return(DebugAction{id, tab, group, label, tip, DebugActionKind::BUTTON, false, confirm, argument, {}, nullptr, run, nullptr, nullptr, nullptr, false, false});
}

template<DebugCheat CHEAT>
bool Cheat_Is_On(void)
{
	return(Debug_Cheat_Active(CHEAT));
}

template<DebugCheat CHEAT>
void Cheat_Set(int on)
{
	Debug_Cheat_Set(CHEAT, on != 0);
}

template<DebugCheat CHEAT>
void Cheat_Run(int)
{
	Debug_Cheat_Run(CHEAT);
}

DebugAction const Actions[] = {
	Switch("money", DebugTab::GENERAL, "Resources", "Infinite money", "Holds the credits at 100,000.", Cheat_Is_On<DebugCheat::INFINITE_MONEY>, Cheat_Set<DebugCheat::INFINITE_MONEY>),
	Button("credits10k", DebugTab::GENERAL, "Resources", "Add 10,000 credits", "Adds 10,000 credits once.", [](int amount) {Debug_Add_Credits(amount);}, 10000),
	Button("credits100k", DebugTab::GENERAL, "Resources", "Add 100,000 credits", "Adds 100,000 credits once.", [](int amount) {Debug_Add_Credits(amount);}, 100000),
	Switch("unlock", DebugTab::GENERAL, "Resources", "Unlock all", "Everything can be built, whatever the tech tree says.", Cheat_Is_On<DebugCheat::UNLOCK_ALL>, Cheat_Set<DebugCheat::UNLOCK_ALL>),
	Switch("instant", DebugTab::GENERAL, "Resources", "Instant build", "Production finishes at once.", Cheat_Is_On<DebugCheat::INSTANT_BUILD>, Cheat_Set<DebugCheat::INSTANT_BUILD>),
	Switch("power", DebugTab::GENERAL, "Resources", "Full power", "The base counts as fully powered.", Cheat_Is_On<DebugCheat::FULL_POWER>, Cheat_Set<DebugCheat::FULL_POWER>),
	Button("revealonce", DebugTab::GENERAL, "Map and speed", "Reveal map once", "Uncovers the map; it stays uncovered.", [](int) {Debug_Reveal_Map_Once();}),
	Switch("reveal", DebugTab::GENERAL, "Map and speed", "Keep map revealed", "Shows the whole map while it is on.", Cheat_Is_On<DebugCheat::REVEAL_MAP>, Cheat_Set<DebugCheat::REVEAL_MAP>),
	Switch("fast", DebugTab::GENERAL, "Map and speed", "Fast forward", "Runs the game as fast as the computer allows.", Cheat_Is_On<DebugCheat::FAST_FORWARD>, Cheat_Set<DebugCheat::FAST_FORWARD>, true),
	Button("win", DebugTab::GENERAL, "Mission", "Win mission", "Ends the game as a win for you.", Cheat_Run<DebugCheat::WIN_MISSION>, 0, true),
	Button("lose", DebugTab::GENERAL, "Mission", "Lose mission", "Ends the game as a loss for you.", Cheat_Run<DebugCheat::LOSE_MISSION>, 0, true),

	DebugAction{"damage", DebugTab::COMBAT, "Damage multiplier (1x to 100x)", "Damage multiplier", "Multiplies the damage your units deal.", DebugActionKind::CHOICE, true, false, 0, MULTIPLIERS, nullptr,
		[](int value) {Debug_Damage_Multiplier_Set(value);}, Debug_Damage_Multiplier, nullptr, nullptr, false, false},
	Switch("godmode", DebugTab::COMBAT, "Instant battlefield actions", "Godmode", "Your units take no damage.", Cheat_Is_On<DebugCheat::INVULNERABLE_UNITS>, Cheat_Set<DebugCheat::INVULNERABLE_UNITS>),
	Button("healall", DebugTab::COMBAT, "Instant battlefield actions", "Heal all friendly", "Restores your units and your allies' units to full strength.", [](int) {Debug_Heal_All();}),
	Button("healsel", DebugTab::COMBAT, "Instant battlefield actions", "Heal selected", "Restores the selected units to full strength.", Cheat_Run<DebugCheat::HEAL_SELECTED>),
	Button("eliteall", DebugTab::COMBAT, "Instant battlefield actions", "All units to elite", "Makes every unit of yours elite.", [](int) {Debug_Promote_All();}),
	Button("elitesel", DebugTab::COMBAT, "Instant battlefield actions", "Selected to elite", "Makes the selected units elite.", Cheat_Run<DebugCheat::PROMOTE_SELECTED>),
	Button("destroysel", DebugTab::COMBAT, "Instant battlefield actions", "Destroy selected", "Destroys the selected units and buildings.", Cheat_Run<DebugCheat::DESTROY_SELECTED>),

	DebugAction{"spawnfilter", DebugTab::SPAWNER, "Choose a type and click the map", "Type filter", "Shows only this kind of type.", DebugActionKind::CHOICE, true, false, 0, FILTERS, nullptr,
		[](int value) {Debug_Spawn_Set_Filter(value);}, []() {return((int)Debug_Spawn_Filter());}, [](int value) {return(std::string(Debug_Spawn_Filter_Label(value)));}, nullptr, false, true},
	DebugAction{"spawnowner", DebugTab::SPAWNER, "Choose a type and click the map", "Owner", "The player who owns what you place.", DebugActionKind::CHOICE, false, false, 0, OWNERS, nullptr,
		[](int value) {Debug_Spawn_Set_Owner(value);}, Debug_Spawn_Owner, Debug_Spawn_Owner_Name, []() {return(Debug_Spawn_Owner_Count() - 1);}, true, false},
	DebugAction{"spawncount", DebugTab::SPAWNER, "Choose a type and click the map", "Count", "How many each click places.", DebugActionKind::CHOICE, false, false, 0, COUNTS, nullptr,
		[](int value) {Debug_Spawn_Set_Count(value);}, Debug_Spawn_Count, [](int value) {return(std::to_string(value));}, nullptr, false, true},

	Button("aistop", DebugTab::AI, "All computer players", "Stop all", "Every computer player stops building and attacking.", [](int) {Debug_Ai_Stop_All();}),

	Button("superready", DebugTab::SUPERWEAPONS, "Your superweapons", "All ready now", "Charges every superweapon you have.", Cheat_Run<DebugCheat::CHARGE_SUPERWEAPONS>),
};

}


std::span<DebugAction const> Debug_Actions(void)
{
	return(Actions);
}


DebugAction const * Debug_Action_Find(char const * id)
{
	for (DebugAction const & action : Actions) {
		if (std::strcmp(action.Id, id) == 0) {
			return(&action);
		}
	}
	return(nullptr);
}


char const * Debug_Tab_Label(DebugTab tab)
{
	static char const * const labels[] = {"General", "Combat", "Superweapons", "Unit spawner", "AI"};
	return(labels[(int)tab]);
}
