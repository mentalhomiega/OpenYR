/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.

#include "always.h"

#include "phobosdebug.h"

#include "aitrig.h"
#include "autotest.h"
#include "building.h"
#include "ccini.h"
#include "cell.h"
#include "dbgprint.h"
#include "dialog.h"
#include "factory.h"
#include "flyingtext.h"
#include "font.h"
#include "foot.h"
#include "gamedirs.h"
#include "globals.h"
#include "house.h"
#include "houstype.h"
#include "infantry.h"
#include "map.h"
#include "playercolor.h"
#include "playerdisplay.h"
#include "rawfile.h"
#include "scenario.h"
#include "scheme.h"
#include "script.h"
#include "session.h"
#include "taskforc.h"
#include "team.h"
#include "teamtype.h"

#include <cstdarg>
#include <cstdio>
#include <deque>
#include <string>
#include <unordered_map>
#include <vector>


namespace {

bool AreDamageNumbersOn = false;

// Where the next number over an object starts, in pixels from its middle, so that several at once stand side by side. The
// object is only a key here.
std::unordered_map<void const *, int> NumberOffsets;

bool IsStepping = false;
int StepUntilFrame = 0;

int const MESSAGE_TICKS = TICKS_PER_SECOND * 10;


bool Is_Tool_Allowed(void)
{
	if (!Session.Has_Peers()) {
		return(true);
	}
	Post_Player_Message("Not available in a game with other players.", TICKS_PER_SECOND * 5);
	return(false);
}


void Say(char const * format, ...)
{
	char text[512];
	va_list arguments;
	va_start(arguments, format);
	vsnprintf(text, sizeof(text), format, arguments);
	va_end(arguments);
	DebugString("%s\n", text);
	Post_Player_Message(text, MESSAGE_TICKS);
}


// Names a target or destination, with its distance in cells.
void Say_Target(char const * what, TechnoClass const & techno, AbstractClass const * target)
{
	if (target == NULL) {
		return;
	}
	ObjectClass const * const object = target->As_ObjectClass();
	Cell const cell = target->Center_Coord().As_Cell();
	Say("%s = %s, Distance = %d, Location = (%d, %d)", what, object != NULL ? object->Class_Of()->Name() : "Cell",
		techno.Distance_To(target) / CELL_LEPTON, cell.X, cell.Y);
}


void Say_Team(TeamClass const & team)
{
	for (int index = 0; index < AITriggerTypes.Count(); index++) {
		AITriggerTypeClass * const trigger = AITriggerTypes[index];
		if (trigger->Get_First_TeamType() == team.Class || trigger->Get_Second_TeamType() == team.Class) {
			Say("Trigger ID = %s, weight = %f", trigger->Name(), trigger->Get_Current_Weight());
			break;
		}
	}
	Say("Team ID = %s, Script ID = %s, Taskforce ID = %s", team.Class->Name(), team.Script->Get_Type()->Name(),
		team.Class->TaskForce != NULL ? team.Class->TaskForce->Name() : "none");
	int const line = team.Script->Get_Line();
	if (line >= 0) {
		TeamMissionClass const mission = team.Script->Get_Current_Mission();
		Say("Current Script [Line = Action, Argument]: %d = %d,%d", line, (int)mission.Mission, (int)mission.Data.Value);
	} else {
		Say("Current Script [Line = Action, Argument]: %d", line);
	}
}


void Say_Foot(FootClass const & foot)
{
	if (foot.Team != NULL) {
		Say_Team(*foot.Team);
	}
	if (foot.Cargo.Is_Something_Attached()) {
		std::string names;
		for (ObjectClass const * passenger = foot.Cargo.Attached_Object(); passenger != NULL; passenger = passenger->Next) {
			names += (names.empty() ? "" : ", ") + std::string(passenger->Class_Of()->Name());
		}
		Say("%d Passengers: %s", foot.Cargo.How_Many(), names.c_str());
	}
}


void Say_Building(BuildingClass const & building)
{
	if (building.Factory != NULL && building.Factory->Get_Object() != NULL) {
		Say("Production: %s (%d%%)", building.Factory->Get_Object()->TClass->Name(), building.Factory->Completion() * 100 / FactoryClass::STEP_COUNT);
	}
	if (building.Class->IsRefinery) {
		Say("Money: %d", building.House->Available_Money());
	}
	if (building.Occupants.Count() > 0) {
		std::string names;
		for (int index = 0; index < building.Occupants.Count(); index++) {
			names += (names.empty() ? "" : ", ") + std::string(building.Occupants[index]->TClass->Name());
		}
		Say("Occupants: %s", names.c_str());
	}
	if (building.Class->Upgrades > 0) {
		std::string names;
		for (BuildingTypeClass const * upgrade : building.Upgrades) {
			names += (names.empty() ? "" : ", ") + std::string(upgrade != NULL ? upgrade->Name() : "<none>");
		}
		Say("Upgrades (%d/%d): %s", (int)building.UpgradeLevel, building.Class->Upgrades, names.c_str());
	}
}

}


void Toggle_Damage_Numbers(void)
{
	if (Is_Tool_Allowed()) {
		AreDamageNumbersOn = !AreDamageNumbersOn;
		NumberOffsets.clear();
	}
}


void Show_Damage_Number(int damage, DamageNumberType type, void const * target, Coord const & coord)
{
	if (!AreDamageNumbersOn || damage == 0) {
		return;
	}
	static RGBClass const COLORS[][2] = {
		{RGBClass(255, 0, 0), RGBClass(0, 255, 0)},
		{RGBClass(0, 160, 255), RGBClass(0, 255, 230)},
		{RGBClass(255, 128, 128), RGBClass(128, 255, 128)},
	};
	int const scheme = Custom_Color_Scheme_Index(Player_Color_From_RGB(COLORS[(int)type][damage < 0 ? 1 : 0]));
	std::string const text = std::to_string(damage);
	int const width = Font_From_TPF(TPF_EFNT)->String_Pixel_Width(text.c_str());
	int const limit = 30;	// Half a cell.
	int & offset = NumberOffsets.try_emplace(target, -limit).first->second;
	if (offset >= limit) {
		offset = -limit;
	}
	// A flying text is centered on its place.
	Add_Flying_Text(text.c_str(), coord, scheme, Point2D(offset, 0));
	AUTOTEST_LOG("damage number frame %d type %d %s offset %d\n", Frame, (int)type, text.c_str(), offset);
	offset += width;
}


void Dump_Object_Info(void)
{
	if (!Is_Tool_Allowed()) {
		return;
	}
	ObjectClass const * object = Map.HoverObject;
	if (object == NULL && CurrentObject.Count() > 0) {
		if (CurrentObject.Count() > 1) {
			Say("Only one of the selected objects is shown.");
		}
		object = CurrentObject[CurrentObject.Count() - 1];
	}
	TechnoClass const * const techno = object != NULL ? object->As_TechnoClass() : NULL;
	if (techno == NULL) {
		return;
	}
	TechnoTypeClass const & type = *techno->TClass;
	Cell const cell = techno->Get_Cell();
	Say("ID = %s, Owner = %s (%s), Location = (%d, %d), Mission = %d (%s), Status = %d", type.Name(), techno->House->Class->Name(),
		(char const *)techno->House->IniName, cell.X, cell.Y, (int)techno->Get_Mission(), MissionClass::Mission_Name(techno->Get_Mission()), techno->Status);
	if (techno->Is_Foot()) {
		Say_Foot(*static_cast<FootClass const *>(techno));
	} else if (techno->RTTI == RTTI_BUILDING) {
		Say_Building(*static_cast<BuildingClass const *>(techno));
	}
	Say_Target("Target", *techno, techno->TarCom);
	if (techno->Is_Foot()) {
		Say_Target("Destination", *techno, static_cast<FootClass const *>(techno)->NavCom);
	}
	std::string health = "Current HP = (" + std::to_string((int)techno->Strength) + " / " + std::to_string((int)type.MaxStrength) + ")";
	if (techno->Shield.Type() != nullptr) {
		health += ", Current Shield HP = (" + std::to_string(techno->Shield.Current_Strength()) + " / " + std::to_string(techno->Shield.Type()->Strength) + ")";
	}
	if (type.MaxAmmo > 0) {
		health += ", Ammo = (" + std::to_string(techno->Ammo) + " / " + std::to_string(type.MaxAmmo) + ")";
	}
	Say("%s", health.c_str());
}


void Toggle_Frame_Step(void)
{
	if (!Is_Tool_Allowed()) {
		return;
	}
	IsStepping = !IsStepping;
	StepUntilFrame = Frame + 1;
	Say(IsStepping ? "Entering Stepping Mode..." : "Exiting Stepping Mode...");
}


void Step_Frames(int count)
{
	if (IsStepping) {
		Say("Stepping %d frames...", count);
		StepUntilFrame = Frame + count;
	}
}


bool Is_Frame_Step_Waiting(void)
{
	if (!IsStepping || Frame < StepUntilFrame || SpecialDialog != SDLG_NONE || Session.Has_Peers()) {
		return(false);
	}
	// The menu opens through an order, which no frame is there to carry out.
	for (size_t left = OutList.size(); left > 0; left--) {
		EventClass event = OutList.front();
		OutList.pop_front();
		if (event.Type == EventClass::OPTIONS) {
			event.Execute();
		} else {
			OutList.push_back(event);
		}
	}
	// A test script counts frames, so it could never end the wait itself.
	static int _waited = 0;
	static int _waited_at = -1;
	if (AutoTest_Active()) {
		if (_waited_at != Frame) {
			_waited_at = Frame;
			_waited = 0;
		}
		if (++_waited > 100) {
			AUTOTEST_LOG("frame step waited in frame %d\n", Frame);
			StepUntilFrame = Frame + 1;
		}
	}
	return(SpecialDialog == SDLG_NONE);
}


void Reset_Debug_Tools(void)
{
	AreDamageNumbersOn = false;
	NumberOffsets.clear();
	IsStepping = false;
}


void Save_Variables_To_Files(void)
{
	for (bool const is_global : {false, true}) {
		std::string const path = User_File_Write_Name(is_global ? "globals.ini" : "locals.ini");
		RawFileClass file(path.c_str());
		CCINIClass ini;
		if (file.Is_Available()) {
			ini.Load(file, false);
		}
		int count = 0;
		Scen->For_Each_Variable(is_global, [&](char const * name, int value) {
			ini.Put_Int(Scen->ScenarioName, name, value);
			count++;
		});
		ini.Save(file, false);
		DebugString("Variables: %d of %s written to %s\n", count, Scen->ScenarioName, path.c_str());
	}
}
