/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2025 Electronic Arts Inc.
 * Copyright 2026 OpenTS contributors
 *
 * Contains material derived from Electronic Arts source code.
 * Modified by OpenTS contributors, 2026.
 * EA's GPLv3 Section 7 additional terms and supplemental warranty
 * disclaimers apply; see LICENSE.md.
 ******************************************************************************/

/* $Header: /CounterStrike/TACTION.CPP 1     3/03/97 10:25a Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : ACTION.CPP                                                   *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : 11/28/95                                                     *
 *                                                                                             *
 *                  Last Update : July 17, 1996 [JLB]                                          *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 *   Action_From_Name -- retrieves ActionType for given name                                   *
 *   Action_Needs -- Figures out what data an action object needs.                             *
 *   Name_From_Action -- retrieves name for ActionType                                         *
 *   TActionClass::Build_INI_Entry -- Builds an INI entry for this trigger action.             *
 *   TActionClass::Code_Pointers -- Convert embedded pointers into a transportable format.     *
 *   TActionClass::Decode_Pointers -- Converts coded pointers into usable format.              *
 *   TActionClass::Detach -- Removes any attachment from associated action.                    *
 *   TActionClass::Read_INI -- Converts INI text into appropriate action data.                 *
 *   TActionClass::operator -- Performs the action that this object does.                      *
 *   ActionChoiceClass::Draw_It -- Display the action choice as part of a list box.            *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "always.h"
#include "mapparse.h"

#include "taction.h"

#include "armortypes.h"
#include "_keyboar.h"
#include "_map.h"
#include "_rules.h"
#include "_tactica.h"
#include "_weapon.h"
#include "anim.h"
#include "messageboard.h"
#include "savemgr.h"
#include "blight.h"
#include "building.h"
#include "builtype.h"
#include "bullet.h"
#include "ccrand.h"
#include "campaign.h"
#include "cell.h"
#include "combat.h"
#include "conquer.h"
#include "empulse.h"
#include "foot.h"
#include "gapshroud.h"
#include "globals.h"
#include "house.h"
#include "houstype.h"
#include "ra2lists.h"
#include "incdec.h"
#include "init.h"
#include "infantry.h"
#include "ion.h"
#include "ionblast.h"
#include "lstorm.h"
#include "map.h"
#include "mapnumbers.h"
#include "movie.h"
#include "partsys.h"
#include "phobosaction.h"
#include "reinf.h"
#include "revent.h"
#include "rules.h"
#include "scheme.h"
#include "side.h"
#include "savestream.h"
#include "scenario.h"
#include "session.h"
#include "sun.h"
#include "super.h"
#include "suprtype.h"
#include "swizzle.h"
#include "tactical.h"
#include "tag.h"
#include "tagtype.h"
#include "team.h"
#include "teamtype.h"
#include "techtype.h"
#include "csf.h"
#include "dbgprint.h"
#include "autotest.h"
#include "agentbridge.h"
#include "theme.h"
#include "tracker.h"
#include "trigger.h"
#include "trigtype.h"
#include "tutorial.h"
#include "vanim.h"
#include "vector.h"
#include "unit.h"
#include "velocity.h"
#include "viewzoom.h"
#include "voc.h"
#include "vox.h"
#include "voxqueue.h"
#include "warhead.h"
#include "waypoint.h"
#include "weapon.h"

#include "draw.hh"
#include "need.hh"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <string>
#include <vector>

DynamicVectorClass<TActionClass *> Actions;

#ifdef _DEBUG
/// Sourced from FA2 sources, adjusted for Tiberian Sun
static const struct {
	char const * Name;
	char const * Description;
} _ActionText[TACTION_COUNT] = {
	{"-No Action-", "This is a null action. It will do nothing and is equivalent to not having an action at all. Why use it?"},
	{"Winner is...", "The winner will be forced to be the house specified. The game will end immediately. Typically, the player's house is specified."},
	{"Loser is...", "The loser will be force to be the house specified. The game will end immediately. Typically, the player's house is specified."},
	{"Production Begins...", "The computer's house (as specified) will begin production of units and structures."},
	{"Create Team...", "Creates a team of the type specified (owned by the house of this trigger). The team member are NOT automatically created however."},
	{"Destroy Team...", "Destroys all instances of the team type specified. The units in those existing teams will remain and be available for recruiting into other teams."},
	{"All to Hunt...", "Forces all units, of the house specified, into 'hunt' mode. They will seek out and destroy their enemies."},
	{"Reinforcement (team)...", "Create a reinforcement of the specified team. The members of the team WILL be created magically by this action."},
	{"Drop Zone Flare (waypoint)...", "Display a drop zone flair at the waypoint specified. The map will also be reaveald around that location."},
	{"Fire Sale...", "Cause all buildings of the specified house to be sold (for cash and prizes). Typically this is used in the final assault by the computer."},
	{"Play Movie...", "Displays the specified movie (full screen). The game is paused while this occurs and resumes normally after it completes."},
	{"Text Trigger...", "Display the text identified by the string file <label>."},
	{"Destroy Trigger...", "Destroy all current instances of the trigger type specified. This does not prevent future instances of that trigger >from being created."},
	{"Autocreate Begins...", "Initiates autocreate for the house specified. This will cause the computer's house to build autocreate teams as it sees fit."},
	{"Change House...", "Changes owning house to the one specified for attached objects."},
	{"Allow Win", "Removes one 'blockage' from allowing the player to win. The blockage number is equal the number of triggers created that have this action."},
	{"Reveal all map", "Reveals the entire map to the player."},
	{"Reveal around waypoint...", "Reveals a region of the map to the player around the waypoint specified."},
	{"Reveal zone of waypoint...", "Reveals all cells that share the same zone as the waypoing specified. This yields some wierd results. Use with caution."},
	{"Play sound effect...", "Plays the sound effect specified."},
	{"Play music theme...", "Plays the music theme specified."},
	{"Play speech...", "Plays the speech sound specified."},
	{"Force Trigger...", "Force all triggers of this specified type to spring regardless of what it's event flags may indicate."},
	{"Timer Start", "Start the global mission timer."},
	{"Timer Stop", "Stop the global mission timer."},
	{"Timer Extend...", "Extend the global mission timer by the time specified."},
	{"Timer Shorten...", "Short the global mission timer by the time specified. It can never be reduced below 'zero' time."},
	{"Timer Set...", "Set the global mission timer to the value specified."},
	{"Global Set...", "Set the global flag. Global flags are named in the file Globals.INI. Global flags can be either 'on/set/true' or 'off/clear/false'."},
	{"Global Clear...", "Clear the global flag. Global flags are named in the file Globals.INI. Global flags can either be 'on/set/true' or 'off/clear/false'."},
	{"Auto Base Building...", "Initialize the computer skirmish mode build control to either 'on' or 'off' state. When 'on', the computer takes over as if it were in skirmish mode. (gs make sure he has a con yard)"},
	{"Grow shroud one 'step'", "Increase the shroud darkness by one step (cell)."},
	{"Destroy attached building", "Destroy any buildings, bridges, or units that this trigger is attached to."},
	{"Add 1-time special weapon...", "Add a one-shot special weapon (as indicated) to the trigger's house."},
	{"Add repeating special weapon...", "Add a permanent special weapon (as indicated) to the trigger's house."},
	{"Preferred target...","Specify what the trigger's house should use as its preferred target when using special weapon attacks."},
	{"All change house...", "All objects of one house change ownership to specified house."},
	{"Make ally...", "Cause this trigger's house to ally with the house specified."},
	{"Make enemy...", "Cause this trigger's house to un-ally (declare war) with the house specified."},
	{"Change Zoom Level...", "Changes the zoom out level of the player's radar map.  Use 1 for normal view, 2 for zoomed out."},
	{"Resize Player View...", "Changes the player's viewing rectangle into the map.  Enter as:   x,y,w,h   where x,y gives the upper left corner and w,h give the width and height."},
	{"Play Anim At...", "Plays the specified anim in the specified cell."},
	{"Do Explosion At...", "Creates an explosion in the specified cell, using the specified warhead."},
	{"Meteor Impact At...", "Sends a meteor at the specified cell."},
	{"Ion Storm start...", "Calls a lightning storm to rage for the specified number of game frames."},
	{"Ion Storm stop...", "Ends the lightning storm that is raging."},
	{"Lock input", "Disables user input."},
	{"Unlock input", "Enables user input."},
	{"Center Camera at Waypoint...", "Moves the tactical view to a specified waypoint."},
	{"Zoom in", "Zooms the tactical map in."},
	{"Zoom out", "Zooms the tactical map out."},
	{"Reshroud Map", "Reshrouds the entire map."},
	{"Change Light Behavior", "Changes the way a building spotlight behaves. Attach this trigger to a building that casts a spotlight."},
	{"Enable Trigger", "Enables the target trigger."},
	{"Disable Trigger", "Disables the target trigger."},
	{"Create Radar Event", "Creates a radar event at the specified waypoint"},
	{"Local Set...", "Set the local flag. Local flags can be either 'on/set/true' or 'off/clear/false'."},
	{"Local Clear...", "Clear the local flag. Local flags can either be 'on/set/true' or 'off/clear/false'."},
	{"Meteor Shower At...", "Creates a meteor shower around the specified waypoint."},
	{"Reduce Tiberium At...", "Reduces Tiberium around the specified waypoint."},
	{"Sell building", "Sells the building attached to this trigger."},
	{"Turn off building", "Turn off building attached to this trigger."},
	{"Turn on building", "Turn on building attached to this trigger."},
	{"Apply 100 damage at...", "Applies 100 points of HE damage at location."},
	{"Light flash (small) at...", "Shows a small light flash at location."},
	{"Light flash (medium) at...", "Shows a medium light flash at location."},
	{"Light flash (large) at...", "Shows a large light flash at location."},
	{"Announce Win", "Announce that player has won."},
	{"Announce Lose", "Announce that player has lost."},
	{"Force end", "Force end of scenario."},
	{"Destroy Tag...", "Destroy tag and all attached triggers."},
	{"Set ambient step...", "Sets ambient light fade step value."},
	{"Set ambient rate...", "Sets ambient light fade rate."},
	{"Set ambient light...", "Fades ambient light to new lighting level."},
	{"AI triggers begin...", "Start AI triggers for specified house."},
	{"AI triggers stop...", "Stop AI triggers for specified house."},
	{"Ratio of AI trigger teams...", "AI percentage of teams created for AI triggers (100 = all for AI trigger teams, 0 = all for regular teams)"},
	{"Ratio of team aircraft...", "AI percentage of aircraft created for teams (100 = all for teams, 0 = all random)"},
	{"Ratio of team infantry...", "AI percentage of infantry created for teams (100 = all for teams, 0 = all random)"},
	{"Ratio of team units...", "AI percentage of units created for teams (100 = all for teams, 0 = all random)"},
	{"Reinforcement (team) [at waypoint]...", "Create reinforcement team at special waypoint location."},
	{"Wakeup self", "Breaks out of sleep or harmless mode so as to enter guard mode."},
	{"Wakeup all sleepers", "Breaks all units out of sleep mode."},
	{"Wakeup all harmless", "Breaks all out of harmless mode."},
	{"Wakeup group...", "Wakeup all units of specified group."},
	{"Vein growth...", "Control if veins grow or not."},
	{"Tiberium growth...", "Control if Tiberium grows or not."},
	{"Ice growth...", "Control if ice grows or not."},
	{"Particle Anim at...", "Show particle animation at location."},
	{"Remove Particle Anim at...", "Delete particle anims at specified location."},
	{"Lightning strike at...", "A single Ion Storm lightning strike."},
	{"Go Berzerk", "Attached object (cyborg) goes berzerk."},
	{"Activate Firestorm Defense", "Turns on a house's firestorm defense."},
	{"Deactivate Firestorm Defense", "Turns off a house's firestorm defense."},
	{"Ion-cannon strike...", "Fires Ion-Cannon at waypoint specified."},
	{"Nuke strike...", "Fires Nuke at waypoint specified from nearest edge."},
	{"Chem-missile strike...", "Fires Chemical missile at waypoint specified."},
	{"Toggle Train Cargo", "Toggles state of cargo train dropping crate."},
	{"Play Sound Effect (Random)...", "Plays sound effect at random waypoint."},
	{"Play Sound Effect At...", "Plays sound effect specified at waypoint specified. "},
	{"Play Ingame Movie...", "Displays the specified movie ingame. Player still has control of interface and units."},
	{"Reshroud Map At...", "Reshrouds the map around the specified waypoint."},
	{"Lightning Storm strike...", "Starts a lightning storm at the specified waypoint."},
	{"Timer Text...", "Sets the label the mission timer is shown with."},
	{"Flash Team...", "Flashes the specified team for the specified number of frames"},
	{"Talk Bubble...", "Displays talk bubble over unit"},
	{"Set Object's Tech Level...", "Changes the tech level an object type is available at."},
	{"Reinforcement by Chrono...", "Create reinforcement team at the specified waypoint, chronoshifted in."},
	{"Create Crate...", "Places a crate of the specified kind at the specified waypoint."},
	{"Iron Curtain At...", "Applies the Iron Curtain at the specified waypoint."},
	{"Pause Game...", "Pauses the game for the specified number of seconds."},
	{"Evict Occupiers", "Forces the infantry out of the attached building."},
	{"Center (Jump) Camera at Waypoint...", "Moves the tactical view to the specified waypoint at once."},
	{"Make house cheer...", "All infantry of the specified house cheer if they can."},
	{"Set Tab to...", "Switches the sidebar to the specified tab."},
	{"Flash Cameo...", "Flashes the cameo of the specified object type for a number of frames."},
	{"Stop Sounds At...", "Stops the sounds started at the specified waypoint."},
	{"Play Ingame Movie (pause game)...", "Displays the specified movie ingame. The game stands still while it plays."},
	{"Clear all smudges", "Removes every smudge from the map."},
	{"Destroy all of...", "Kills everything the specified house owns."},
	{"Destroy all Buildings of...", "Kills every building the specified house owns."},
	{"Destroy all Land Units of...", "Kills every land unit, infantry and aircraft the specified house owns."},
	{"Destroy all Naval Units of...", "Kills every naval unit the specified house owns."},
	{"Mind Control Base of...", "The trigger's house mind controls the base of the specified house."},
	{"Restore Mind Controlled Base to...", "Returns a mind controlled base to the specified house."},
	{"Create Building At...", "Places a building of the specified type for the trigger's house at the specified waypoint."},
	{"Restore Starting Units of...", "Respawns the units the specified house started with."},
	{"Chrono Screen Effect for...", "Shows the chronoshift screen effect for the specified number of frames."},
	{"Teleport All to...", "Teleports every unit of the trigger's house to the specified waypoint."},
	{"Set Superweapon Charge...", "Sets how charged the specified super weapon is, in percent."},
	{"Restore Starting Buildings of...", "Respawns the buildings the specified house started with."},
	{"Flash Buildings of Type...", "Flashes every building of the specified type for a number of frames."},
	{"Superweapon Set Recharge Time...", "Sets the recharge time of the specified super weapon."},
	{"Superweapon Reset Recharge Time...", "Puts the recharge time of the specified super weapon back to normal."},
	{"Superweapon Reset...", "Resets the specified super weapon."},
	{"Set Preferred Target Cell...", "Aims every super weapon of the trigger's house at the specified waypoint."},
	{"Clear Preferred Target Cell", "Goes back to the normal super weapon targeting."},
	{"Center Base Cell Set...", "Makes the specified waypoint the center of the AI's base."},
	{"Center Base Cell Clear", "Lets the AI work out the center of its base again."},
	{"Blackout Radar...", "Blacks out the radar for the specified number of frames."},
	{"Set Defensive Target Cell...", "Aims force shields at the specified waypoint."},
	{"Clear Defensive Target Cell", "Goes back to the normal force shield targeting."},
	{"Retint Red...", "Changes the red screen tint to the specified percent."},
	{"Retint Green...", "Changes the green screen tint to the specified percent."},
	{"Retint Blue...", "Changes the blue screen tint to the specified percent."},
	{"Jump camera home", "Moves the tactical view to the player's construction yard at once."},
	{"Auxiliary Power...", "Adds to the power the house always has, whatever its buildings make. A negative amount takes it away again."},
	{"Kill Drivers Of...", "Kills the drivers of the attached vehicles, which then change to the house named."},
	{"Set EVA Voice...", "Changes the player's EVA voice to the voice at the index given, or switches EVA off with -1."},
	{"Set Group ID...", "Sets the group ID of the attached object."},
	{"Disable Speech", "Disables EVA speech."},
	{"Enable Speech", "Enables EVA speech."},
	{"Give Credits...", "Gives or removes credits from the specified house. A positive amount gives money, a negative amount subtracts it."},
	{"Enable Short Game", "Turns the short game rule on: a house is defeated once it has no structures and no base unit left."},
	{"Disable Short Game", "Turns the short game rule off: a house is defeated only once it has nothing left."},
	{"Create Building For...", "Places a building of the specified type for the specified house at the waypoint. Forced placement ignores the placement rules."},
	{"Destroy all of (and defeat)...", "Kills everything of the specified house and marks it as defeated."},
	{"Make Elite", "All objects attached to this trigger are promoted to elite status."},
	{"Enable Ally Reveal", "Turns ally reveal on, so allied players see the terrain each other reveals."},
	{"Disable Ally Reveal", "Turns ally reveal off, so allied players no longer see the terrain each other reveals."},
	{"Create Autosave", "Saves the game once the current frame has finished."},
	{"Delete Attached Objects", "Removes every object attached to this trigger from the map silently, without destroying it."},
	{"All Assign Mission...", "Gives every infantry, vehicle and aircraft of the trigger's house the specified mission."},
	{"Make Ally (One-Way)...", "Cause this trigger's house to ally with the specified house, without the reverse alliance."},
	{"Make Enemy (One-Way)...", "Cause this trigger's house to declare war on the specified house."}
};
#endif

/// <summary>
/// The first field of an action in a map says what kind of thing the second field holds. The
/// numbers are the ones Yuri's Revenge maps use.
/// </summary>
enum ParamCodeType {
	PARAM_CODE_OTHER,			// A plain number.
	PARAM_CODE_TEAM,			// A team type.
	PARAM_CODE_TRIGGER,			// A trigger type.
	PARAM_CODE_TAG,				// A tag type.
	PARAM_CODE_TEXT,			// A CSF label.
	PARAM_CODE_TEAM_AND_TIME,	// A team type, with a number of frames in the last field.
	PARAM_CODE_EVA,				// The name of an EVA line.
	PARAM_CODE_SOUND,			// The name of a sound.
	PARAM_CODE_THEME,			// The name of a music theme.
	PARAM_CODE_TECHNO,			// The ID of an object type, with a number in the last field.
	PARAM_CODE_BUILDING,		// The ID of a building type.
	PARAM_CODE_SUPER,			// A super weapon number, with a number in the last field.
};


// Phobos numbers its own actions from 500. This one saves the game, as Create Autosave does here.
constexpr int PHOBOS_ACTION_SAVE_GAME = 500;


/// <summary>
/// Constructor for the trigger action object.
/// The new action is registered with the action heap and the trackers, but does nothing at
/// all until the scenario reader fills in which action it is and what it acts upon.
/// </summary>
TActionClass::TActionClass(void) :
	HeapID(-1),
	Next(NULL),
	Action(TACTION_NONE),
	Team(NULL),
	Trigger(NULL),
	Tag(NULL),
	Extra(0),
	TriggerRect(0,0,0,0),
	EffectLocation(0),
	Text()
{
	Actions.Add(this);
	HeapID = Actions.ID(this);

	EventActionPtrTracker.Add(this);
	Data.Value = 0;
}


/// <summary>
/// Destructor for the trigger action object.
/// This routine will sever every reference the game still holds to this action before it
/// drops out of the action heap and the various trackers.
/// </summary>
TActionClass::~TActionClass(void)
{
	Detach_This_From_All(this, true);

	EventActionPtrTracker.Delete(this);
	Actions.Delete(this);
}


/***********************************************************************************************
 * TActionClass::Detach -- Removes any attachment from associated action.                      *
 *                                                                                             *
 *    This routine will remove any action reference to the team type specified. This routine   *
 *    is called when the team type is being destroyed. All references to that team type must   *
 *    also be severed. This routine does that with respect to trigger actions.                 *
 *                                                                                             *
 * INPUT:   target-- The target object or type to remove from this taction object.             *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   02/22/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void TActionClass::Detach(AbstractClass const * target, bool all)
{
	BASECLASS::Detach(target, all);

	if (Next == target) {
		Next = Next->Next;
	}
	if (Team == target) {
		Team = NULL;
	}
	if (Trigger == target) {
		Trigger = NULL;
	}
	if (Tag == target) {
		Tag = NULL;
	}
}


/***********************************************************************************************
 * TActionClass::Build_INI_Entry -- Builds an INI entry for this trigger action.               *
 *                                                                                             *
 *    This routine will build the text (INI entry) format for the data of this trigger         *
 *    action object. Typical use of this is when the INI file is being written.                *
 *                                                                                             *
 * INPUT:   ptr   -- Pointer to the location to build the INI text to. The buffer is presumed  *
 *                   to be big enough.                                                         *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   The buffer passed to this routine must be big enough to hold the largest        *
 *             text that will be created into it.                                              *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   02/22/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void TActionClass::Build_INI_Entry(char * ptr) const
{
	NeedType need = Action_Needs(Action);
	ParamCodeType code = PARAM_CODE_OTHER;
	int val = Data.Value;
	char const * str = NULL;

	if (Team != NULL && need == NEED_TEAM_AND_TIME) {
		code = PARAM_CODE_TEAM_AND_TIME;
		if (Team == NULL) {
			val = -1;
		} else {
			val = Team->HeapID;
			str = Team->IniName;
		}
	}
	if (Team != NULL && (need == NEED_TEAM || need == NEED_TEAM_AND_LOCATION)) {
		code = PARAM_CODE_TEAM;
		if (Team == NULL) {
			val = -1;
		} else {
			val = Team->HeapID;
			str = Team->IniName;
		}
	}
	else if (Trigger != NULL && need == NEED_TRIGGER) {
		code = PARAM_CODE_TRIGGER;
		if (Trigger == NULL) {
			val = -1;
		} else {
			val = Trigger->HeapID;
			str = Trigger->IniName;
		}
	}
	else if (Tag != NULL && need == NEED_TAG) {
		code = PARAM_CODE_TAG;
		if (Tag == NULL) {
			val = -1;
		} else {
			val = Tag->HeapID;
			str = Tag->IniName;
		}
	}

	ptr += strlen(ptr);
	if (Action == TACTION_AUXILIARY_POWER) {
		// Ares writes this one with code 11 and the amount where other actions write a waypoint.
		sprintf(ptr, "%d,%d,%d,%d,%d,%d,%d,%d", Action, PARAM_CODE_SUPER, val, TriggerRect.X, TriggerRect.Y,
			TriggerRect.Width, TriggerRect.Height, Extra);
	}
	else if (code == PARAM_CODE_TEAM_AND_TIME) {
		sprintf(ptr, "%d,%d,%s,%d,%d,%d,%d,%d",
			Action,
			code,
			str,
			TriggerRect.X,
			TriggerRect.Y,
			TriggerRect.Width,
			TriggerRect.Height,
			Data.Value
			);
	}
	else if (code != PARAM_CODE_OTHER) {
		sprintf(ptr, "%d,%d,%s,%d,%d,%d,%d,%s",
			Action,
			code,
			str,
			TriggerRect.X,
			TriggerRect.Y,
			TriggerRect.Width,
			TriggerRect.Height,
			Waypoint_To_Name(EffectLocation)
			);
	}
	else {
		sprintf(ptr, "%d,%d,%d,%d,%d,%d,%d,%s",
			Action,
			code,
			val,
			TriggerRect.X,
			TriggerRect.Y,
			TriggerRect.Width,
			TriggerRect.Height,
			Waypoint_To_Name(EffectLocation)
			);
	}
}


/***********************************************************************************************
 * TActionClass::Read_INI -- Converts INI text into appropriate action data.                   *
 *                                                                                             *
 *    This routine will convert INI data into the right values within this trigger action      *
 *    object. Typical use of this routine is when the INI file is being read. It is the        *
 *    counterpart to the Build_INI_Entry function.                                             *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   02/22/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void TActionClass::Read_INI(void)
{
	Data.Value = 0;
	Extra = 0;
	Text[0] = '\0';
	int action = MapParse::Next_Int();
	if (action == PHOBOS_ACTION_SAVE_GAME) {
		action = TACTION_CREATE_AUTOSAVE;
	}
	Action = TActionType(action);
	bool const is_phobos = MapNumbers::Is_Run(MapNumbers::PhobosActions, action);
	if ((action < TACTION_NONE || action >= TACTION_COUNT) && !is_phobos) {
		char problem[128];
		snprintf(problem, sizeof(problem), "action %s does nothing in this engine", MapNumbers::Describe(MapNumbers::PhobosActions, action).c_str());
		MapParse::Report(problem);
		Action = TACTION_NONE;
	}
	ParamCodeType code = (ParamCodeType)MapParse::Next_Int();
	// The editor's list gives the codes of some Phobos actions as negative numbers.
	if (is_phobos && code < 0) {
		code = (ParamCodeType)-code;
	}
	char * text = strtok(NULL, ",");
	if (text == NULL) {
		text = const_cast<char *>("0");
	}
	int val = atoi(text);
	switch (code)
	{
		case PARAM_CODE_OTHER:
			Data.Value = val;
			if (Action_Needs(Action) == NEED_HOUSE) {
				Data.House = HouseTypeClass::From_RA2_Number(Data.House);
			} else if (Action_Needs(Action) == NEED_ANIM_AND_LOCATION) {
				Data.Anim = RA2_Anim_Position(Data.Anim);
			} else if (Action_Needs(Action) == NEED_WEAPON_AND_LOCATION) {
				Data.Weapon = RA2_Weapon_Position(Data.Weapon);
			}
			break;

		case PARAM_CODE_TEAM:
		case PARAM_CODE_TEAM_AND_TIME:
			if (val == -1) {
				Team = NULL;
			} else {
				if (strlen(text) < 3) {
					Team = MapParse::Index_Fits(val, TeamTypes.Count(), "team type") ? TeamTypes[val] : NULL;
				} else {
					Team = TeamTypeClass::Find_Or_Make(text);
				}
			}
			break;

		case PARAM_CODE_TRIGGER:
			if (val == -1) {
				Trigger = NULL;
			} else {
				if (strlen(text) < 3) {
					Trigger = MapParse::Index_Fits(val, TriggerTypes.Count(), "trigger") ? TriggerTypes[val] : NULL;
				} else {
					Trigger = TriggerTypeClass::Find_Or_Make(text);
				}
			}
			break;
		case PARAM_CODE_TAG:
			if (val == -1) {
				Tag = NULL;
			} else {
				if (strlen(text) < 3) {
					Tag = MapParse::Index_Fits(val, TagTypes.Count(), "tag") ? TagTypes[val] : NULL;
				} else {
					Tag = TagTypeClass::Find_Or_Make(text);
				}
			}
			break;

		case PARAM_CODE_SUPER:
			Data.Value = val;
			break;

		/*
		**	A Yuri's Revenge map names these things instead of numbering them, so the name is
		**	kept and looked up when the action runs, once every list it names from is loaded.
		*/
		case PARAM_CODE_TEXT:
		case PARAM_CODE_EVA:
		case PARAM_CODE_TECHNO:
		case PARAM_CODE_BUILDING:
			snprintf(Text, sizeof(Text), "%s", text);
			/*
			**	A Red Alert 2 map gives an object type as its position in one list of every type, buildings first, where
			**	Yuri's Revenge writes its ID (the action reads it by name, as 0x6E4150 does).
			*/
			if (code == PARAM_CODE_TECHNO && Scenario_Is_From_RA2() && text[0] >= '0' && text[0] <= '9') {
				std::string const name = RA2_Techno_Name(atoi(text));
				if (!name.empty()) {
					snprintf(Text, sizeof(Text), "%s", name.c_str());
				}
			}
			break;

		/*
		**	A sound and a theme are found by name as the map is read, as the rules that name
		**	them are loaded by then.
		*/
		case PARAM_CODE_SOUND:
			snprintf(Text, sizeof(Text), "%s", text);
			Data.Sound = VocClass::From_Name(text);
			break;

		case PARAM_CODE_THEME:
			snprintf(Text, sizeof(Text), "%s", text);
			Data.Theme = Theme.From_Name(text);
			break;
	}

	TriggerRect.X = MapParse::Next_Int();
	TriggerRect.Y = MapParse::Next_Int();
	TriggerRect.Width = MapParse::Next_Int();
	TriggerRect.Height = MapParse::Next_Int();
	char *temp = strtok(NULL, ",");
	if (temp != NULL) {
		if (code == PARAM_CODE_TEAM_AND_TIME) {
			Data.Value = atoi(temp);
		}
		else if (code == PARAM_CODE_TECHNO || code == PARAM_CODE_SUPER || Action == TACTION_AUXILIARY_POWER) {
			Extra = atoi(temp);
		}
		else {
			EffectLocation = Waypoint_From_Name(temp);
		}
	}
}


/// <summary>
/// Does this action act on the house that owns the trigger?
/// A campaign map has triggers whose owner nobody plays, which run with no house, so these are the
/// actions that have nothing to act on then.
/// </summary>
/// <param name="action">The action to look at.</param>
/// <returns>bool; Does the action need the trigger's house?</returns>
static bool Action_Needs_Trigger_House(TActionType action)
{
	switch (action) {
		case TACTION_ACTIVATE_FIRESTORM:
		case TACTION_DEACTIVATE_FIRESTORM:
		case TACTION_WAKEUP_ALL_SLEEP:
		case TACTION_WAKEUP_ALL_HARMLESS:
		case TACTION_ALL_CHANGE_HOUSE:
		case TACTION_MAKE_ALLY:
		case TACTION_MAKE_ENEMY:
		case TACTION_PREFERRED_TARGET:
		case TACTION_BASE_BUILDING:
		case TACTION_1_SPECIAL:
		case TACTION_FULL_SPECIAL:
		case TACTION_SET_AI_TRIGGER_TEAM_RATIO:
		case TACTION_SET_TEAM_AIRCRAFT_RATIO:
		case TACTION_SET_TEAM_INFANTRY_RATIO:
		case TACTION_SET_TEAM_UNIT_RATIO:
		case TACTION_ALL_ASSIGN_MISSION:
		case TACTION_MAKE_ALLY_ONE_WAY:
		case TACTION_MAKE_ENEMY_ONE_WAY:
		case TACTION_CREATE_BUILDING:
		case TACTION_FLASH_BUILDINGS:
		case TACTION_BLACKOUT_RADAR:
		case TACTION_SET_SUPER_CHARGE:
		case TACTION_SUPER_SET_RECHARGE_TIME:
		case TACTION_SUPER_RESET_RECHARGE_TIME:
		case TACTION_SUPER_RESET:
		case TACTION_SET_PREFERRED_TARGET_CELL:
		case TACTION_CLEAR_PREFERRED_TARGET_CELL:
		case TACTION_CENTER_BASE_CELL_SET:
		case TACTION_CENTER_BASE_CELL_CLEAR:
		case TACTION_TELEPORT_ALL_TO:
		case TACTION_SET_DEFENSIVE_TARGET_CELL:
		case TACTION_CLEAR_DEFENSIVE_TARGET_CELL:
		case TACTION_MIND_CONTROL_BASE:
		case TACTION_RESTORE_MIND_CONTROLLED_BASE:
		case TACTION_RESTORE_STARTING_UNITS:
			return(true);

		default:
			break;
	}
	return(false);
}


/***********************************************************************************************
 * TActionClass::operator -- Performs the action that this object does.                        *
 *                                                                                             *
 *    This routine is called when the action associated with this action object must be        *
 *    performed. Typically, this occurs when a trigger has "sprung" and now it must take       *
 *    effect. The action object is what carries out this effect.                               *
 *                                                                                             *
 * INPUT:   house -- The owner of this action. This information is necessary since some        *
 *                   actions depend on who the trigger was owned by.                           *
 *                                                                                             *
 *          object-- Pointer to the object that the springing trigger was attached to. If      *
 *                   this parameter is null, then the trigger wasn't attached to any object.   *
 *                                                                                             *
 *          id    -- Trigger ID (only if forced) otherwise -1.                                 *
 *                                                                                             *
 *          cell  -- The cell this trigger is attached to (if any).                            *
 *                                                                                             *
 * OUTPUT:  bool; Was this action able to perform what it needed to do? Failure could be       *
 *                because a reinforcement couldn't be generated, for example.                  *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   02/22/1996 JLB : Created.                                                                 *
 *   04/10/1996 JLB : Added the ID parameter.                                                  *
 *=============================================================================================*/
bool TActionClass::operator() (HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell)
{
	Cell waypoint;
	Coord coord;

	bool success = true;

	/*
	**	Ensure that the specified object is not actually dead. A dead object could
	**	be passed to this routine in the case of a multiple event trigger that
	**	had the first event kill the object.
	*/
	if (object != NULL && !object->IsActive) {
		object = NULL;
	}

	if (house == NULL && Action_Needs_Trigger_House(Action)) {
		return(false);
	}

	/* 
	 * AircraftClass debug prints expose that mission functions were named TAction_MISSION_X.
	 * This suggests that switches on enums like this used a macro taking the enum as input.
	 * 
	 * Simplifies invoking the right function and checking we aren't missing any case.
	 */
	#define INVOKE(e) case TACTION_ ## e: success = TAction_ ## e (house, object, trig, cell); break;

	switch (Action) {
		INVOKE(TOGGLE_TRAIN_CARGO);
		INVOKE(ION_CANNON);
		INVOKE(MULTI_MISSILE);
		INVOKE(CHEM_MISSILE);
		INVOKE(ACTIVATE_FIRESTORM);
		INVOKE(DEACTIVATE_FIRESTORM);
		INVOKE(GO_BERZERK);
		INVOKE(WAKEUP_SELF);
		INVOKE(VEIN_GROWTH);
		INVOKE(TIB_GROWTH);
		INVOKE(ICE_GROWTH);
		INVOKE(WAKEUP_ALL_SLEEP);
		INVOKE(WAKEUP_ALL_HARMLESS);
		INVOKE(WAKEUP_GROUP);
		INVOKE(ANNOUNCE_WIN);
		INVOKE(ANNOUNCE_LOSE);
		INVOKE(FORCE_END);
		INVOKE(DAMAGE);
		INVOKE(LIGHT_SMALL);
		INVOKE(LIGHT_MEDIUM);
		INVOKE(LIGHT_LARGE);
		INVOKE(SELL_ATTACHED);
		INVOKE(TURN_OFF_ATTACHED);
		INVOKE(TURN_ON_ATTACHED);
		INVOKE(CHANGE_HOUSE);
		INVOKE(ALL_CHANGE_HOUSE);
		INVOKE(TEXT_TRIGGER);
		INVOKE(MAKE_ALLY);
		INVOKE(MAKE_ENEMY);
		INVOKE(PREFERRED_TARGET);
		INVOKE(BASE_BUILDING);
		INVOKE(CREEP_SHADOW);
		INVOKE(SET_GLOBAL);
		INVOKE(CLEAR_GLOBAL);
		INVOKE(REDUCE_TIBERIUM);
		INVOKE(REVEAL_SOME);
		INVOKE(REVEAL_ZONE);
		INVOKE(REVEAL_ALL);
		INVOKE(START_TIMER);
		INVOKE(STOP_TIMER);
		INVOKE(ADD_TIMER);
		INVOKE(SUB_TIMER);
		INVOKE(SET_TIMER);
		INVOKE(PLAY_MOVIE);
		INVOKE(PLAY_SOUND);
		INVOKE(PLAY_SOUND_RANDOM);
		INVOKE(PLAY_SOUND_AT);
		INVOKE(PLAY_MUSIC);
		INVOKE(PLAY_SPEECH);
		INVOKE(1_SPECIAL);
		INVOKE(FULL_SPECIAL);
		INVOKE(DZ);
		INVOKE(WIN);
		INVOKE(LOSE);
		INVOKE(BEGIN_PRODUCTION);
		INVOKE(FIRE_SALE);
		INVOKE(AUTOCREATE);
		INVOKE(CREATE_TEAM);
		INVOKE(DESTROY_TEAM);
		INVOKE(REINFORCEMENTS);
		INVOKE(REINFORCEMENTS_SPECIAL);
		INVOKE(ALL_HUNT);
		INVOKE(DESTROY_OBJECT);
		INVOKE(CHANGE_ZOOM);
		INVOKE(RESIZE_PLAYER_VIEW);
		INVOKE(PLAY_ANIM);
		INVOKE(DO_EXPLOSION);
		INVOKE(METEOR_IMPACT);
		INVOKE(ION_STORM_START);
		INVOKE(ION_STORM_STOP);
		INVOKE(LOCK_INPUT);
		INVOKE(UNLOCK_INPUT);
		INVOKE(CENTER_VIEWPOINT);
		INVOKE(ZOOM_IN);
		INVOKE(ZOOM_OUT);
		INVOKE(RESHROUD);
		INVOKE(CHANGE_SPOTLIGHT_BEHAVIOR);
		INVOKE(DESTROY_TRIGGER);
		INVOKE(DESTROY_TAG);
		INVOKE(FORCE_TRIGGER);
		INVOKE(ENABLE_TRIGGER);
		INVOKE(DISABLE_TRIGGER);
		INVOKE(RADAR_EVENT);
		INVOKE(SET_LOCAL);
		INVOKE(CLEAR_LOCAL);
		INVOKE(METEOR_SHOWER);
		INVOKE(SET_AMBIENT_STEP);
		INVOKE(SET_AMBIENT_RATE);
		INVOKE(SET_AMBIENT_LIGHT);
		INVOKE(BEGIN_AI_TRIGGERS);
		INVOKE(STOP_AI_TRIGGERS);
		INVOKE(SET_AI_TRIGGER_TEAM_RATIO);
		INVOKE(SET_TEAM_AIRCRAFT_RATIO);
		INVOKE(SET_TEAM_INFANTRY_RATIO);
		INVOKE(SET_TEAM_UNIT_RATIO);
		INVOKE(PARTICLE_ANIM);
		INVOKE(REMOVE_PARTICLE_ANIM);
		INVOKE(ION_LIGHTNING_STRIKE);
		INVOKE(PLAY_INGAME_MOVIE);
		INVOKE(FLASH_TEAM);
		INVOKE(AUXILIARY_POWER);
		INVOKE(KILL_DRIVERS_OF);
		INVOKE(SET_EVA_VOICE);
		INVOKE(SET_GROUP_ID);
		INVOKE(DISABLE_SPEECH);
		INVOKE(ENABLE_SPEECH);
		INVOKE(TALK_BUBBLE);
		INVOKE(GIVE_CREDITS);
		INVOKE(ENABLE_SHORT_GAME);
		INVOKE(DISABLE_SHORT_GAME);
		INVOKE(CREATE_BUILDING_AT);
		INVOKE(HOUSE_DESTROY_ALL);
		INVOKE(MAKE_ELITE);
		INVOKE(ENABLE_ALLY_REVEAL);
		INVOKE(DISABLE_ALLY_REVEAL);
		INVOKE(CREATE_AUTOSAVE);
		INVOKE(DELETE_OBJECT);
		INVOKE(ALL_ASSIGN_MISSION);
		INVOKE(MAKE_ALLY_ONE_WAY);
		INVOKE(MAKE_ENEMY_ONE_WAY);
		INVOKE(CHEER);
		INVOKE(DESTROY_ALL);
		INVOKE(DESTROY_ALL_BUILDINGS);
		INVOKE(DESTROY_ALL_LAND_UNITS);
		INVOKE(DESTROY_ALL_NAVAL_UNITS);
		INVOKE(CREATE_BUILDING);
		INVOKE(JUMP_CAMERA);
		INVOKE(SET_TECH_LEVEL);
		INVOKE(CREATE_CRATE);
		INVOKE(REINFORCEMENTS_CHRONO);
		INVOKE(EVICT_OCCUPIERS);
		INVOKE(SET_TAB);
		INVOKE(FLASH_CAMEO);
		INVOKE(CLEAR_SMUDGES);
		INVOKE(FLASH_BUILDINGS);
		INVOKE(BLACKOUT_RADAR);
		INVOKE(SET_SUPER_CHARGE);
		INVOKE(SUPER_SET_RECHARGE_TIME);
		INVOKE(SUPER_RESET_RECHARGE_TIME);
		INVOKE(SUPER_RESET);
		INVOKE(CENTER_BASE_CELL_CLEAR);
		INVOKE(TIMER_TEXT);
		INVOKE(RESHROUD_AT);
		INVOKE(CHRONO_SCREEN_EFFECT);
		INVOKE(STOP_SOUNDS_AT);
		INVOKE(TELEPORT_ALL_TO);
		INVOKE(RESTORE_STARTING_BUILDINGS);
		INVOKE(CENTER_BASE_CELL_SET);
		INVOKE(CLEAR_PREFERRED_TARGET_CELL);
		INVOKE(SET_PREFERRED_TARGET_CELL);
		INVOKE(JUMP_CAMERA_HOME);
		INVOKE(RETINT_RED);
		INVOKE(RETINT_GREEN);
		INVOKE(RETINT_BLUE);
		INVOKE(IRON_CURTAIN_AT);
		INVOKE(LIGHTNING_STORM_STRIKE);
		INVOKE(MIND_CONTROL_BASE);
		INVOKE(RESTORE_MIND_CONTROLLED_BASE);
		INVOKE(RESTORE_STARTING_UNITS);
		INVOKE(PAUSE_GAME);
		INVOKE(SET_DEFENSIVE_TARGET_CELL);
		INVOKE(CLEAR_DEFENSIVE_TARGET_CELL);

		/*
		**	The same movie, but the game stands still while it plays (gamemd 0x6df90e).
		*/
		case TACTION_PLAY_INGAME_MOVIE_PAUSED:
			success = TAction_PLAY_INGAME_MOVIE(house, object, trig, cell);
			break;

		/*
		**	Do no action at all.
		*/
		case TACTION_NONE:
			break;

		default:
			Run_Phobos_Action(*this, house, trig);
			break;
	}
	return(success);
}


/// <summary>
/// Does the Firestorm action work on this house? Only in Ares rules, which support them for computer houses only,
/// and FirestormTriggerHumans=yes extends them to the houses a player controls. Yuri's Revenge does nothing for
/// either action and counts it a success.
/// </summary>
static bool Firestorm_Action_Applies(HouseClass const * house)
{
	return(!house->Is_Human_Player() || Rule->IsFirestormTriggerHumans);
}


/// <summary>
/// Switches the house's firestorm defense off. Yuri's Revenge does nothing for this action (gamemd's
/// 0x6DD8D0 dispatcher breaks out of cases 0x5C and 0x5D); this is Ares's Deactivate Firestorm, meant for
/// a defense Activate Firestorm raised, and it lowers any defense of a computer house.
/// </summary>
/// <returns>bool; Was the action applicable to the house?</returns>
bool TActionClass::TAction_DEACTIVATE_FIRESTORM(HouseClass * house, ObjectClass *, TriggerClass *, Cell const & )
{
	if (!Are_Ares_Rules()) {
		return(true);
	}
	if (!Firestorm_Action_Applies(house)) {
		return(false);
	}
	house->Deactivate_Firestorm();
	AUTOTEST_LOG("  firestorm of %s lowered\n", house->Class->Name());
	return(true);
}


/// <summary>
/// Raises the house's firestorm defense whatever the super weapon's charge, without draining the charge. Ares's
/// Activate Firestorm, for computer houses. The defense drops when the house runs short of power, and a house that
/// is already short of power is left alone.
/// </summary>
/// <returns>bool; Is the defense up?</returns>
bool TActionClass::TAction_ACTIVATE_FIRESTORM(HouseClass * house, ObjectClass *, TriggerClass *, Cell const & )
{
	if (!Are_Ares_Rules()) {
		return(true);
	}
	if (!Firestorm_Action_Applies(house) || house->Power_Fraction() < 1.0) {
		return(false);
	}
	house->Activate_Firestorm();
	house->IsFirestormFromTrigger = house->FirestormDefenseActivated;
	AUTOTEST_LOG("  firestorm of %s raised: %d\n", house->Class->Name(), (int)house->FirestormDefenseActivated);
	if (house == PlayerPtr) {
		house->IsRecalcNeeded = true;
		Map.Flag_Strips_To_Redraw();
	}
	return(house->FirestormDefenseActivated);
}


/// <summary>
/// Calls down a lightning bolt at the effect waypoint.
/// </summary>
bool TActionClass::TAction_ION_LIGHTNING_STRIKE(HouseClass *, ObjectClass *, TriggerClass *, Cell const & )
{
	IonStormClass::Lightning_Bolt(Scen->Get_Waypoint_Cell(EffectLocation));
	return(true);
}


/// <summary>
/// Removes the particle systems at the effect waypoint.
/// </summary>
bool TActionClass::TAction_REMOVE_PARTICLE_ANIM(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Cell cell2 = Scen->Get_Waypoint_Cell(EffectLocation);

	for (int index = 0; index < ParticleSystems.Count(); index++) {
		ParticleSystemClass * psys = ParticleSystems[index];

		if (psys->IsActive && psys->PositionCell == cell2) {
			psys->Delete_Me();
		}
	}
	return(true);
}


/// <summary>
/// Creates a particle system at the effect waypoint.
/// The system is placed on the ground at the waypoint, and its type comes from
/// the trigger action's own data.
/// </summary>
bool TActionClass::TAction_PARTICLE_ANIM(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if ((unsigned)Data.PAnim >= (unsigned)ParticleSystemTypes.Count()) {
		DebugString("TAction: particle system %d is not in the particle system list\n", (int)Data.PAnim);
		return(true);
	}
	Cell cell2 = Scen->Get_Waypoint_Cell(EffectLocation);
	Coord coord = Coord(cell2);
	coord.Z = Map.Get_Height_GL(cell2);
	new ParticleSystemClass(ParticleSystemTypes[Data.PAnim], coord, NULL);
	return(true);
}


/// <summary>
/// Wakes the objects this trigger is attached to.
/// Sleeping and harmless objects carrying the trigger's tag are put back on
/// guard. Buildings are left as they are.
/// </summary>
bool TActionClass::TAction_WAKEUP_SELF(HouseClass * , ObjectClass * , TriggerClass * trigger, Cell const & )
{
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (techno->RTTI != RTTI_BUILDING && techno->IsActive && techno->IsDown && techno->Tag != NULL && techno->Tag->Is_Trigger_Attached(trigger)) {
			if (techno->Mission == MISSION_SLEEP || techno->Mission == MISSION_HARMLESS) {
				techno->Assign_Mission(MISSION_GUARD);
			}
		}
	}
	return(true);
}


/// <summary>
/// Turns vein growth on or off for the scenario.
/// </summary>
bool TActionClass::TAction_VEIN_GROWTH(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Scen->IsVeinGrowth = Data.Bool;
	return(true);
}


/// <summary>
/// Turns tiberium growth on or off for the scenario.
/// </summary>
bool TActionClass::TAction_TIB_GROWTH(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Scen->IsTibGrowth = Data.Bool;
	return(true);
}


/// <summary>
/// Turns ice growth on or off for the scenario.
/// </summary>
bool TActionClass::TAction_ICE_GROWTH(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Scen->IsIceGrowth = Data.Bool;
	return(true);
}


/// <summary>
/// Wakes every sleeping unit the house does not own.
/// Used to rouse a dormant enemy force once the player trips the trigger.
/// </summary>
bool TActionClass::TAction_WAKEUP_ALL_SLEEP(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	for (int index = 0; index < Feet.Count(); index++) {
		FootClass * techno = Feet[index];
		if (techno->Mission == MISSION_SLEEP && techno->Strength > 0 && techno->IsActive && techno->IsDown && !techno->IsInLimbo && house != techno->House ) {
			techno->Assign_Mission(MISSION_GUARD);
		}
	}
	return(true);
}


/// <summary>
/// Wakes every harmless unit the house owns.
/// </summary>
bool TActionClass::TAction_WAKEUP_ALL_HARMLESS(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	for (int index = 0; index < Feet.Count(); index++) {
		FootClass * techno = Feet[index];
		if (techno->Mission == MISSION_HARMLESS && techno->Strength > 0 && techno->IsActive && techno->IsDown && !techno->IsInLimbo && techno->House == house) {
			techno->Assign_Mission(MISSION_GUARD);
		}
	}
	return(true);
}


/// <summary>
/// Wakes every dormant unit in the team group.
/// Sleeping and harmless units whose group matches the trigger action's own
/// data are put back on guard.
/// </summary>
bool TActionClass::TAction_WAKEUP_GROUP(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	for (int index = 0; index < Feet.Count(); index++) {
		FootClass * foot = Feet[index];
		if (foot->Group == Data.Value &&
				(foot->Mission == MISSION_SLEEP || foot->Mission == MISSION_HARMLESS) &&
				foot->Strength > 0 &&
				foot->IsActive &&
				foot->IsDown &&
				!foot->IsInLimbo) {
			foot->Assign_Mission(MISSION_GUARD);
		}
	}
	return(true);
}


static std::string Trigger_Reason(char const * what, TriggerClass const * trig)
{
	if (trig == NULL) {
		return(what);
	}
	return(std::string(what) + " of trigger " + (char const *)trig->Class->IniName + " '" + (char const *)trig->Class->GivenName + "'");
}


/// <summary>
/// Flags the player as having won the scenario.
/// </summary>
bool TActionClass::TAction_ANNOUNCE_WIN(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	PlayerPtr->Flag_To_Win(Trigger_Reason("Announce Win", trig).c_str(), true);
	return(true);
}


/// <summary>
/// Flags the player as having lost the scenario.
/// </summary>
bool TActionClass::TAction_ANNOUNCE_LOSE(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	PlayerPtr->Flag_To_Lose(Trigger_Reason("Announce Lose", trig).c_str(), true);
	return(true);
}


/// <summary>
/// Brings the scenario to an immediate end.
/// </summary>
bool TActionClass::TAction_FORCE_END(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	PlayerPtr->Flag_To_End();
	return(true);
}


/// <summary>
/// Detonates a cluster of explosions at the waypoint.
/// This routine handles the trigger action that demolishes a scripted target. Any bridge
/// spanning the waypoint is knocked down as well, and the tactical map is told to redraw
/// the wreckage.
/// </summary>
bool TActionClass::TAction_DAMAGE(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	int damage = 100;
	Explosion_Damage(Waypoint_As_Coord(), damage, NULL, Rule->C4Warhead);
	damage = 100;
	Explosion_Damage(Waypoint_As_Coord() + Coord(CELL_LEPTON_W/3, CELL_LEPTON_H/3, 0), damage, NULL, Rule->C4Warhead);
	damage = 100;
	Explosion_Damage(Waypoint_As_Coord() + Coord(-CELL_LEPTON_W/3, CELL_LEPTON_H/3, 0), damage, NULL, Rule->C4Warhead);
	damage = 100;
	Explosion_Damage(Waypoint_As_Coord() + Coord(CELL_LEPTON_W/3, -CELL_LEPTON_H/3, 0), damage, NULL, Rule->C4Warhead);
	damage = 100;
	Explosion_Damage(Waypoint_As_Coord() + Coord(-CELL_LEPTON_W/3, -CELL_LEPTON_H/3, 0), damage, NULL, Rule->C4Warhead);

	if (Scen->Is_Valid_Waypoint(Data.Value)) {
		Cell cell = Scen->Get_Waypoint_Cell(Data.Value);
		int tries=3;
		while (Map.Damage_Bridge(cell) == false && tries-- > 0) {};
		Point2D point;
		Coord coord = Coord(cell);
		coord.Z += BRIDGE_LEPTON_HEIGHT;
		TacticalMap->Coord_To_Pixel(coord, point);
		Rect dirty (point.X-128, point.Y-128, 256, 256);
		TacticalMap->Register_Dirty_Area(dirty);
	}

	return(true);
}


/// <summary>
/// Flashes a small lighting burst at the waypoint.
/// This routine handles the trigger action used to light a scripted explosion. Nothing is
/// harmed -- the flash is for the benefit of the audience.
/// </summary>
bool TActionClass::TAction_LIGHT_SMALL(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	int damage = 50;
	Combat_Lighting(Waypoint_As_Coord(), damage, Rule->C4Warhead);
	return(true);
}


/// <summary>
/// Flashes a medium lighting burst at the waypoint.
/// This routine handles the trigger action used to light a scripted explosion. Nothing is
/// harmed -- the flash is for the benefit of the audience.
/// </summary>
bool TActionClass::TAction_LIGHT_MEDIUM(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	int damage = 100;
	Combat_Lighting(Waypoint_As_Coord(), damage, Rule->C4Warhead);
	return(true);
}


/// <summary>
/// Flashes a large lighting burst at the waypoint.
/// This routine handles the trigger action used to light a scripted explosion. Nothing is
/// harmed -- the flash is for the benefit of the audience.
/// </summary>
bool TActionClass::TAction_LIGHT_LARGE(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	int damage = 300;
	Combat_Lighting(Waypoint_As_Coord(), damage, Rule->C4Warhead);
	return(true);
}


/// <summary>
/// Sells the buildings attached to the trigger.
/// This routine handles the trigger action that refunds the tagged structures back to
/// whoever owns them at the time.
/// </summary>
/// <returns>bool; Was any building sold?</returns>
bool TActionClass::TAction_SELL_ATTACHED(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	bool success = false;

	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass * building = Buildings[index];
		if (building->Is_Tagged_By(trig)) {

			building->Sell_Back(1);
			AUTOTEST_LOG("  sell attached %s of %s buildup %d mission %s\n", building->Class->Name(), building->House->Class->Name(), (int)building->HasBuildupData, MissionClass::Mission_Name(building->Get_Mission()));
			success = true;
		}
	}
	return(success);
}


/// <summary>
/// Sends the infantry attached to the trigger berserk.
/// This routine handles the trigger action that drives the tagged infantry into a rampage
/// against whatever happens to be nearby.
/// </summary>
/// <returns>bool; Did any infantry go berserk?</returns>
bool TActionClass::TAction_GO_BERZERK(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	bool success = false;

	for (int index = 0; index < Infantry.Count(); index++) {
		InfantryClass * infantry = Infantry[index];
		if (infantry->Is_Tagged_By(trig)) {

			infantry->Berzerk();
			success = true;
		}
	}
	return(success);
}


/// <summary>
/// Turns off the buildings attached to the trigger.
/// This routine handles the trigger action that shuts tagged structures down so that they
/// stop functioning until something switches them back on.
/// </summary>
/// <returns>bool; Was any building turned off?</returns>
bool TActionClass::TAction_TURN_OFF_ATTACHED(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	bool success = false;
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass * building = Buildings[index];
		if (building->Is_Tagged_By(trig) &&
				building->IsOn) {

			building->Turn_Off();
			success = true;
		}
	}
	return(success);
}


/// <summary>
/// Turns on the buildings attached to the trigger.
/// This routine handles the trigger action that brings tagged structures back into service
/// after they have been switched off.
/// </summary>
/// <returns>bool; Was any building turned on?</returns>
bool TActionClass::TAction_TURN_ON_ATTACHED(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	bool success = false;
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass * building = Buildings[index];
		if (building->Is_Tagged_By(trig) && !building->IsOn) {
			building->Turn_On();
			success = true;
		}
	}
	return(success);
}


/// <summary>
/// Hands the objects attached to the trigger over to another house.
/// This routine handles the trigger action that captures the tagged units and buildings for
/// the house named in the action data.
/// </summary>
/// <returns>bool; Was anything captured?</returns>
bool TActionClass::TAction_CHANGE_HOUSE(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	bool success = false;

	HouseClass * newowner = Named_House(trig);
	if (newowner == NULL) {
		return(false);
	}

	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (techno->Is_Tagged_By(trig)) {

			// The action helper at 0x6E0AA0 (action 0x0E) calls SetOwningHouse without an announcement.
			techno->Set_Owning_House(newowner, false);
			success = true;
		}
	}
	return(success);
}


/// <summary>
/// Assigns the triggering object to a numbered group.
/// This routine handles the trigger action that drops an object into one of the player's
/// team hotkey groups. Anything that is not a techno is quietly ignored.
/// </summary>
/// <param name="object">The object that sprung the trigger.</param>
bool TActionClass::TAction_SET_GROUP_ID(HouseClass * , ObjectClass * object, TriggerClass *, Cell const & )
{
	if (object && object->Is_Techno()) {
		((TechnoClass *)object)->Group = Data.Value;
		AUTOTEST_LOG("  group %d set on %s\n", Data.Value, ((TechnoClass *)object)->TClass->Name());
	}
	return(true);
}


/// <summary>
/// Hands every object owned by a house over to another house.
/// This routine handles the trigger action that defects an entire side, units and buildings
/// alike, to the house named in the action data.
/// </summary>
/// <param name="house">The house whose forces are to change hands.</param>
/// <returns>bool; Was anything captured?</returns>
bool TActionClass::TAction_ALL_CHANGE_HOUSE(HouseClass * house, ObjectClass * , TriggerClass * trig, Cell const & )
{
	bool retval = false;

	HouseClass * hptr = Named_House(trig);
	if (hptr == NULL) {
		return(false);
	}

	for (int index = 0; index < Technos.Count(); index++) {
		if (Technos[index]->House == house) {
			// The action helper at 0x6E0B60 (action 0x24) calls SetOwningHouse without an announcement.
			Technos[index]->Set_Owning_House(hptr, false);
			retval = true;
		}
	}

	return(retval);
}


/// <summary>
/// Displays a line of tutorial text to the player.
/// This routine handles the trigger action that posts a message onto the tactical map. The
/// message expires after the message delay specified in the rules.
/// </summary>
bool TActionClass::TAction_TEXT_TRIGGER(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	/*
	**	Display a text message overlayed onto the tactical map.
	*/
	std::string label_text;
	char const * message = NULL;
	if (Text[0] != '\0') {
		// Yuri's Revenge names a string table label rather than numbering a line of text.
		label_text = StringTable.Find_UTF8(Text);
		message = label_text.c_str();
	} else {
		message = TutorialText.Fetch(Data.Value);
	}
	Show_Trigger_Text(message);
	return(true);
}


/// <summary>
/// Shows a line of text of a trigger in the list at the top left of the map.
/// </summary>
void Show_Trigger_Text(char const * message)
{
	// The player's side may name the color scheme of this text with MessageTextColor.
	int color = 0;
	SideType const side = PlayerPtr != NULL ? PlayerPtr->Class->Side : SIDE_NONE;
	if (side != SIDE_NONE && side < Sides.Count() && !Sides[side]->MessageTextColor.empty()) {
		int const scheme = Fetch_Scheme_Index_By_Name(Sides[side]->MessageTextColor.c_str());
		if (scheme >= 0) {
			color = scheme;
		}
	}
	AgentBridge_Note_Message(message);
	if (Message_Board_Add(message, Rule->MessageDelay * TICKS_PER_MINUTE)) {
		return;
	}
	Session.Messages.Add_Message(NULL, 0, message, color, TextPrintType(TPF_6PT_GRAD|TPF_USE_GRAD_PAL|TPF_FULLSHADOW), Rule->MessageDelay * TICKS_PER_MINUTE);
}


/// <summary>
/// Makes two houses allies of one another.
/// This routine handles the trigger action that forms an alliance. Both houses turn
/// friendly, so the arrangement is mutual.
/// </summary>
bool TActionClass::TAction_MAKE_ALLY(HouseClass * house, ObjectClass * , TriggerClass * trig, Cell const & )
{
	HouseClass * house2 = Named_House(trig);
	if (house2 != NULL) {
		// gamemd's action forms the alliance without an announcer line.
		house->Make_Ally(house2, false);
		house2->Make_Ally(house, false);
	}
	return(true);
}


/// <summary>
/// Makes two houses enemies of one another.
/// This routine handles the trigger action that breaks an alliance. Both houses turn
/// hostile, so the falling out is mutual.
/// </summary>
bool TActionClass::TAction_MAKE_ENEMY(HouseClass * house, ObjectClass * , TriggerClass * trig, Cell const & )
{
	HouseClass * house2 = Named_House(trig);
	if (house2 != NULL) {
		house->Make_Enemy(house2);
		house2->Make_Enemy(house);
	}
	return(true);
}


/// <summary>
/// Sets the preferred target for the house.
/// This routine handles the trigger action that tells a computer house what sort of quarry
/// its attack teams should hunt for from now on.
/// </summary>
bool TActionClass::TAction_PREFERRED_TARGET(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	if (house != NULL) {
		house->PreferredTarget = Data.Quarry;
	}
	return(true);
}


/// <summary>
/// Turns base building on or off for the house.
/// This routine handles the trigger action that lets a computer house begin or abandon
/// expanding its base. When switched on, the base is re-centered on the house's
/// construction yard so that new structures cluster around it.
/// </summary>
bool TActionClass::TAction_BASE_BUILDING(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	if (Data.Bool) {
		house->IsBaseBuilding = true;
		if (house->ConYards.Count() > 0) {
			BuildingClass *building = house->ConYards[0];
			Cell base_cell = building->Get_Coord().As_Cell();
			house->Center = Coord(base_cell);
			house->BaseSpawnCell = base_cell;
			house->Base.PlacementCenter = base_cell;
		}
	} else {
		house->IsBaseBuilding = false;
	}
	return(true);
}


/// <summary>
/// Creeps the shadow back in over the map.
/// This routine handles the trigger action that re-shrouds terrain the player is no longer
/// keeping an eye on.
/// </summary>
bool TActionClass::TAction_CREEP_SHADOW(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Map.Encroach_Shadow();
	return(true);
}


/// <summary>
/// Sets a scenario global variable.
/// This routine handles the trigger action that switches a global on. Mission designers use
/// these globals to chain one scenario event onto another.
/// </summary>
bool TActionClass::TAction_SET_GLOBAL(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Scen->Set_Global_To(Data.Value, true);
	return(true);
}


/// <summary>
/// Clears a scenario global variable.
/// This routine handles the trigger action that switches a global off so that any trigger
/// watching for it will stop firing.
/// </summary>
bool TActionClass::TAction_CLEAR_GLOBAL(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Scen->Set_Global_To(Data.Value, false);
	return(true);
}


/// <summary>
/// The coordinate gamemd looks from when an action reveals or reshrouds around a waypoint: the waypoint's cell
/// (raised by the bridge height under a bridge) moved back by half its height on both axes, at that height.
/// </summary>
static Coord Waypoint_Sight_Coord(Cell const & waypoint)
{
	int const height = Map[waypoint].Height + ((Map[waypoint].IsUnderBridge || Map[waypoint].WasUnderBridge) ? BRIDGE_CELL_HEIGHT : 0);
	return(Coord(waypoint - Cell(height / 2, height / 2)) + Coord(0, 0, height * LEVEL_LEPTON_H));
}


/// <summary>
/// Reveals the map around a waypoint to every player who has not already been granted full
/// vision. The radius comes from the rules file.
/// </summary>
bool TActionClass::TAction_REVEAL_SOME(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Coord const sight = Waypoint_Sight_Coord(Scen->Get_Waypoint_Cell(Data.Value));
	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass * house = Houses[index];
		if (house->Is_Player_View() && !house->IsVisionary) {
			Map.Sight_From(sight, Rule->RevealTriggerRadius, house, false ,false, false, true);
		}
	}
	return(true);
}


/// <summary>
/// Reduces the tiberium growing around a waypoint.
/// This routine handles the trigger action that thins out a tiberium field, typically to
/// starve a harvesting opponent.
/// </summary>
bool TActionClass::TAction_REDUCE_TIBERIUM(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Cell cell1 = Scen->Get_Waypoint_Cell(Data.Value);
	Map.Area_Reduce_Tiberium(cell1);
	return(true);
}


/// <summary>
/// Reveals the movement zone that a waypoint sits in to every player who has not already
/// been granted full vision, leaving terrain that cannot be driven to still shrouded.
/// </summary>
bool TActionClass::TAction_REVEAL_ZONE(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	int zone = Map.Get_Cell_Zone(Scen->Get_Waypoint_Cell(Data.Value), MZONE_CRUSHER);

	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass * house = Houses[index];
		if (!house->Is_Player_View() || house->IsVisionary) continue;

		Map.Reset_Local_Iterator();
		CellClass *cellptr = Map.Local_Iterate();

		while (cellptr) {
			if (Map.Get_Cell_Zone(cellptr->CellID, MZONE_CRUSHER) == zone) {
				int height = cellptr->Height/2;
				Map.Sight_From(Coord(cellptr->CellID - Cell(height/2, height/2)) + Coord(0, 0, height * LEVEL_LEPTON_H), 2, house, false, false, false, true);
			}
			cellptr = Map.Local_Iterate();
		}

	}
	return(true);
}


/// <summary>
/// Reveals the entire map to every player and marks each as visionary, so that the later
/// reveal actions know there is nothing left to uncover for them.
/// </summary>
bool TActionClass::TAction_REVEAL_ALL(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass * house = Houses[index];
		if (!house->Is_Player_View() || house->IsVisionary) continue;

		house->IsVisionary = true;
		Lift_Gaps_For(house);

		Map.Reset_Iterator();
		CellClass *cellptr = Map.Iterate();

		while (cellptr) {
			Map.Map_Cell(cellptr->CellID, house);
			cellptr = Map.Iterate();
		}
		if (house == PlayerPtr) {
			Map.Flag_To_Redraw(GS_REDRAW_TACTICAL);
		}
	}
	return(true);
}


/// <summary>
/// Starts the mission countdown timer.
/// This routine handles the trigger action that sets a timed objective running. The tab is
/// refreshed so the clock appears. A timer that is already running is left as it is.
/// </summary>
bool TActionClass::TAction_START_TIMER(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (!Scen->MissionTimer.Is_Active()) {
		Scen->MissionTimer.Start();
		Map.Redraw_Tab();
	}
	return(true);
}


/// <summary>
/// Stops the mission countdown timer.
/// This routine handles the trigger action that calls off a timed objective. The tab is
/// refreshed so the clock disappears.
/// </summary>
bool TActionClass::TAction_STOP_TIMER(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (Scen->MissionTimer.Is_Active()) {
		Scen->MissionTimer.Stop();
		Map.Redraw_Tab();
	}
	return(true);
}


/// <summary>
/// Adds seconds to the mission timer.
/// This routine is used to give the player a reprieve on a timed objective.
/// </summary>
bool TActionClass::TAction_ADD_TIMER(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Scen->MissionTimer = Scen->MissionTimer + Data.Value * TICKS_PER_SECOND;
	Map.Redraw_Tab();
	return(true);
}


/// <summary>
/// Takes seconds off the mission timer.
/// The timer will not run past zero, so a generous subtraction merely expires it.
/// </summary>
bool TActionClass::TAction_SUB_TIMER(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (Scen->MissionTimer <= Data.Value * TICKS_PER_SECOND) {
		Scen->MissionTimer = 0;
	} else {
		Scen->MissionTimer = Scen->MissionTimer - Data.Value * TICKS_PER_SECOND;
	}
	Map.Redraw_Tab();
	return(true);
}


/// <summary>
/// Starts the mission timer running.
/// The timer is set to the number of seconds the action calls for, and a label that Timer
/// Text gave goes back to the default.
/// </summary>
bool TActionClass::TAction_SET_TIMER(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Scen->MissionTimer = Data.Value * TICKS_PER_SECOND;
	Scen->MissionTimer.Start();
	Scen->MissionTimerText[0] = '\0';
	Map.Redraw_Tab();
	return(true);
}


/// <summary>
/// Converts the movie a trigger action names into an entry of Movies.
/// A Red Alert 2 mission numbers its movies by Red Alert 2's list, so its index is read as that list's name. Yuri's Revenge
/// missions use their index unchanged.
/// </summary>
/// <returns>VQType; the movie, or VQ_NONE when a Red Alert 2 name is not in Movies.</returns>
static VQType Trigger_Movie(VQType index)
{
	if (Scen->Campaign < 0 || Scen->Campaign >= Campaigns.Count() || Campaigns[Scen->Campaign] == nullptr
		|| Campaigns[Scen->Campaign]->ScenarioArchive != "RA2") {
		return(index);
	}

	char const * name = Movies_RA2_Name(index);
	return(name != NULL ? VQ_From_Name(name) : VQ_NONE);
}


/// <summary>
/// Plays a full screen movie.
/// The mission is interrupted while the movie runs, and no music plays over it.
/// </summary>
bool TActionClass::TAction_PLAY_MOVIE(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Play_Movie(Trigger_Movie(Data.Movie), THEME_NONE, true);
	return(true);
}


/// <summary>
/// Plays a movie without leaving the battlefield.
/// This routine is used for the small in-game transmissions, which play over the
/// mission rather than interrupting it the way PLAY_MOVIE does. The paused form holds a solo
/// game still while the movie plays.
/// </summary>
bool TActionClass::TAction_PLAY_INGAME_MOVIE(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Play_Ingame_Movie(Trigger_Movie(Data.Movie), Action == TACTION_PLAY_INGAME_MOVIE_PAUSED);
	return(true);
}


/// <summary>
/// Plays a sound effect.
/// The sound has no position on the map, so the player hears it wherever the view
/// happens to be.
/// </summary>
bool TActionClass::TAction_PLAY_SOUND(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Sound_Effect(Data.Sound);
	return(true);
}


/// <summary>
/// Plays a sound effect at a randomly chosen waypoint.
/// This routine is used to make a noise somewhere out on the map without the designer
/// having to say where.
/// </summary>
bool TActionClass::TAction_PLAY_SOUND_RANDOM(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	std::vector<WAYPOINT> const placed = Scen->Placed_Waypoints();
	int const pick = Random_Pick(0, (int)placed.size() - 1);

	if (!placed.empty()) {
		Sound_Effect(Data.Sound, Coord(Scen->Get_Waypoint_Cell(placed[pick])));
	}
	return(true);
}


/// <summary>
/// Plays a sound effect at the trigger's waypoint.
/// The sound is positioned on the map, so the player hears it only while the view is
/// somewhere near the waypoint. A looping sound stays at the waypoint, follows the
/// view in and out of range, and travels with a save.
/// </summary>
bool TActionClass::TAction_PLAY_SOUND_AT(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Static_Sound(Data.Sound, Scen->Get_Waypoint_Coord(EffectLocation), STATIC_SOUND_TRIGGER);
	return(true);
}


/// <summary>
/// Queues up a music theme.
/// The new theme takes over once whatever is currently playing has finished.
/// </summary>
bool TActionClass::TAction_PLAY_MUSIC(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Theme.Queue_Song(Data.Theme);
	return(true);
}


/// <summary>
/// Plays an EVA speech line.
/// </summary>
bool TActionClass::TAction_PLAY_SPEECH(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	// gamemd asks for the line as an INTERRUPT one, which cuts the line playing (TActionClass::Execute, 0x6de904).
	// Yuri's Revenge names the line instead of numbering it.
	if (Text[0] != '\0') {
		Speak_Eva_Index_As(Eva_Line(Text), VOXC_INTERRUPT, -1);
		return(true);
	}

	// With an announcer file the number is a position in its list, as in Yuri's Revenge.
	if (Is_Eva_Loaded()) {
		Speak_Eva_Index_As((int)Data.Speech, VOXC_INTERRUPT, -1);
	} else {
		Speak(Data.Speech);
	}
	return(true);
}


/// <summary>
/// Grants a house a single shot of a super weapon.
/// This routine is used to hand out a one-off special weapon, adding its button to
/// the sidebar if the local player is the one being favored.
/// </summary>
bool TActionClass::TAction_1_SPECIAL(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	if (Super_Of_House(house) == NULL) {
		return(false);
	}
	house->SuperWeapon[Data.Special]->Enable(true, false);

	if (PlayerPtr == house) {
		house->Add_Super_Cameo(Data.Special);
	}
	return(true);
}


/// <summary>
/// Grants a house a super weapon outright.
/// This routine differs from 1_SPECIAL in that the weapon keeps recharging for as
/// long as the house lives, and it no longer needs the building that normally
/// provides it. The recipient's sidebar gains the button for it.
/// </summary>
bool TActionClass::TAction_FULL_SPECIAL(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	if (Super_Of_House(house) == NULL) {
		return(false);
	}
	house->SuperWeapon[Data.Special]->Enable(false, false);
	house->SuperWeapon[Data.Special]->NeedsBuilding = false;

	if (PlayerPtr == house) {
		house->Add_Super_Cameo(Data.Special);
	}
	return(true);
}


/// <summary>
/// Drops a flare on the trigger's waypoint.
/// This routine marks a drop zone so the player knows where reinforcements are about
/// to arrive. The flare is inert and sits on top of any bridge over the cell.
/// </summary>
bool TActionClass::TAction_DZ(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Cell waypoint = Scen->Get_Waypoint_Cell(EffectLocation);
	Coord coord = Coord(waypoint);
	coord.Z = Map.Get_Height_GL(coord);
	if ( Map[waypoint].IsUnderBridge || Map[waypoint].WasUnderBridge ) {
		coord.Z += BRIDGE_LEPTON_HEIGHT;
	}

	AnimClass * anim = new AnimClass(Rule->FlareAnim, coord);
	anim->IsInert = true;
	return(true);
}


/// <summary>
/// Declares the mission won for a house.
/// The player wins if the action names their own house, and loses if it names
/// somebody else's.
/// </summary>
bool TActionClass::TAction_WIN(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	AUTOTEST_LOG("  win for house %d, the player is %s (%d)\n", (int)Data.House, PlayerPtr->Class->Name(), (int)PlayerPtr->Class->House);
	std::string const reason = Trigger_Reason("Win action", trig);
	if (House_Matches(PlayerPtr, Data.House)) {
		PlayerPtr->Flag_To_Win(reason.c_str());
	} else {
		PlayerPtr->Flag_To_Lose(reason.c_str());
	}
	return(true);
}


/// <summary>
/// Declares the mission lost for a house.
/// The player loses if the action names their own house, and wins if it names
/// somebody else's.
/// </summary>
bool TActionClass::TAction_LOSE(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	std::string const reason = Trigger_Reason("Lose action", trig);
	if (!House_Matches(PlayerPtr, Data.House)) {
		PlayerPtr->Flag_To_Win(reason.c_str());
	} else {
		PlayerPtr->Flag_To_Lose(reason.c_str());
	}
	return(true);
}


/// <summary>
/// Allows a house to start building.
/// This routine is used to hold a computer house idle until the mission is ready for
/// it to start turning out units and structures.
/// </summary>
bool TActionClass::TAction_BEGIN_PRODUCTION(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	HouseClass * hptr = Named_House(trig);
	if (hptr != NULL) {
		hptr->Begin_Production();
	}
	return(true);
}


/// <summary>
/// Orders a house to sell off everything it owns.
/// The house is put into its endgame state, where it liquidates its base and throws
/// whatever that buys at the enemy.
/// </summary>
bool TActionClass::TAction_FIRE_SALE(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	HouseClass * hptr = Named_House(trig);
	if (hptr != NULL) {
		hptr->State = STATE_ENDGAME;
	}
	return(true);
}


/// <summary>
/// Puts a house on alert.
/// An alerted house will build and dispatch its autocreate teams, which is how a
/// computer opponent is woken up part way through a mission.
/// </summary>
bool TActionClass::TAction_AUTOCREATE(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	HouseClass * hptr = Named_House(trig);
	if (hptr != NULL) {
		hptr->IsAlerted = true;
	}
	return(true);
}


/// <summary>
/// Creates one team of the trigger's team type.
/// The team is assembled as if the scenario were still initializing, so its members
/// are gathered without the usual production fanfare.
/// </summary>
bool TActionClass::TAction_CREATE_TEAM(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	{
		ScenarioInitScope const scope;
		if (Team != NULL) {
			Team->Create_One_Of();
		}
	}
	return(true);
}


/// <summary>
/// Disbands every team of the trigger's team type.
/// The members themselves survive; only the teams that were holding them together
/// are broken up.
/// </summary>
bool TActionClass::TAction_DESTROY_TEAM(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (Team != NULL) {
		Team->Destroy_All_Of();
	}
	return(true);
}


/// <summary>
/// Flashes the members of the trigger's team.
/// This routine is used to point the player at a particular team, usually alongside a
/// line of briefing text that refers to it.
/// </summary>
bool TActionClass::TAction_FLASH_TEAM(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (Team != NULL) {
		Team->Flash(Data.Value);
	}
	return(true);
}


/// <summary>
/// Adds to the power the house always has (Ares's Auxiliary Power). Applying it again adds again, and a negative
/// amount takes power away. The house is the first number and the amount is the one where other actions put a waypoint.
/// </summary>
/// <returns>bool; Was the house found?</returns>
bool TActionClass::TAction_AUXILIARY_POWER(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	HouseClass * target = House_From_HousesType(Data.House);
	if (target == NULL) {
		return(false);
	}

	target->Add_Auxiliary_Power(Extra);
	AUTOTEST_LOG("  auxiliary power %+d for %s, now %d\n", Extra, target->Class->Name(), target->AuxiliaryPower);
	return(true);
}


/// <summary>
/// Takes the drivers of the vehicles attached to the trigger (Ares's Kill Drivers Of). The vehicles go to the house
/// the action names, or to Special for -1. A vehicle whose driver is protected, or that stands under the Iron Curtain
/// or a force shield, is left as it was.
/// </summary>
/// <returns>bool; Was any driver taken?</returns>
bool TActionClass::TAction_KILL_DRIVERS_OF(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	HouseClass * owner = Data.Value == -1 ? House_From_Name("Special") : House_From_HousesType(Data.House);
	if (owner == NULL) {
		return(false);
	}

	bool success = false;
	for (int index = 0; index < Units.Count(); index++) {
		UnitClass * unit = Units[index];
		if (unit->Is_Tagged_By(trig) && unit->Can_Lose_Driver(1.0) && unit->Take_Driver(owner, false)) {
			AUTOTEST_LOG("  killed the driver of %s, now %s's\n", unit->TClass->Name(), owner->Class->Name());
			success = true;
		}
	}
	return(success);
}


/// <summary>
/// Changes the player's EVA voice to the declared voice at the index, or switches EVA off with -1 (Ares's Set EVA
/// Voice).
/// </summary>
/// <returns>bool; Did the index name a voice?</returns>
bool TActionClass::TAction_SET_EVA_VOICE(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	bool const done = Set_Eva_Voice(Data.Value);
	AUTOTEST_LOG("  set eva voice %d: %s, speech %s\n", Data.Value, done ? "done" : "no such voice", Get_Speech_State() ? "on" : "off");
	return(done);
}


/// <summary>
/// Silences the EVA speech channel.
/// This routine is used to keep EVA from talking over a scripted sequence.
/// </summary>
bool TActionClass::TAction_DISABLE_SPEECH(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Set_Speech_State(false);
	return(true);
}


/// <summary>
/// Allows EVA to speak again.
/// This routine undoes DISABLE_SPEECH once the sequence it was covering is over.
/// </summary>
bool TActionClass::TAction_ENABLE_SPEECH(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Set_Speech_State(true);
	return(true);
}


/// <summary>
/// Hangs a talk bubble over a member of the trigger's team.
/// This routine is used to put words in a character's mouth during a scripted
/// conversation. A trigger with no team clears the current talker instead.
/// </summary>
bool TActionClass::TAction_TALK_BUBBLE(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (Team != NULL) {
		TeamClass * team = Team->Find_First_Of_Type();

		if (team != NULL) {
			TechnoClass * talker = team->Get_Member();
			TechnoClass::Set_Talker(talker, (TalkType)Data.Value);
		}
	} else {
		TechnoClass::Set_Talker(NULL);
	}

	return(true);
}


/// <summary>
/// Delivers the trigger's team as reinforcements.
/// The team arrives by whatever means its team type specifies, so this covers
/// everything from a truck driving on to a dropship landing.
/// </summary>
/// <returns>bool; Were the reinforcements delivered?</returns>
bool TActionClass::TAction_REINFORCEMENTS(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (Team != NULL) {
		return(Do_Reinforcements(Team));
	}
	return(false);
}


/// <summary>
/// Delivers the trigger's team as reinforcements at a chosen waypoint.
/// This routine differs from REINFORCEMENTS in that the team arrives at the
/// waypoint the action names rather than the one its own team type calls for.
/// </summary>
/// <returns>bool; Were the reinforcements delivered?</returns>
bool TActionClass::TAction_REINFORCEMENTS_SPECIAL(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (Team != NULL && EffectLocation != -1) {
		return(Do_Reinforcements(Team, EffectLocation));
	}
	return(false);
}


/// <summary>
/// Sends every unit of a house off to hunt.
/// This routine is used to throw a house at the player all at once, typically as a
/// last ditch reaction to it losing its base.
/// </summary>
bool TActionClass::TAction_ALL_HUNT(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	HouseClass * hptr = Named_House(trig);
	if (hptr == NULL) {
		return(false);
	}
	hptr->All_To_Hunt();
	return(true);
}


/// <summary>
/// Destroys every object attached to this trigger.
/// The objects are killed by damage rather than simply removed, so they die with the
/// explosions and death animations the player expects. When the trigger names a cell,
/// any bridge spanning it is dropped as well.
/// </summary>
/// <param name="trig">The trigger whose attached objects are to be destroyed.</param>
/// <param name="cell">The cell holding the bridge to drop, or CELL_NONE for none.</param>
/// <returns>bool; Was at least one attached object destroyed?</returns>
bool TActionClass::TAction_DESTROY_OBJECT(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & cell)
{
	bool any = false;
	bool process = true;
	while (process) {
		process = false;
		for (int index = 0; index < Technos.Count(); index++) {
			TechnoClass * techno = Technos[index];
			if (techno->Strength > 0 && techno->Is_Tagged_By(trig)) {
				int damage = techno->Strength;
				techno->Take_Damage(damage, 0, Rule->C4Warhead, 0, true);
				// An object the damage cannot hurt, such as an invulnerable one, is passed over; trying again would never end.
				if (index < Technos.Count() && Technos[index] == techno && techno->Strength >= damage) {
					continue;
				}
				any = true;
				process = true;
				index--;
			}
		}
	}

	if (cell != CELL_NONE) {
		int tries = 3;
		while (Map.Damage_Bridge(cell) == false && tries-- > 0) {};
		Point2D point;
		Coord coord = Coord(cell);
		coord.Z += BRIDGE_LEPTON_HEIGHT;
		TacticalMap->Coord_To_Pixel(coord, point);
		Rect dirty (point.X-128, point.Y-128, 256, 256);
		TacticalMap->Register_Dirty_Area (dirty);
	}
	return(any);
}


/// <summary>
/// Handles the change zoom trigger action.
/// The action is still accepted from a scenario, but it no longer has any effect on
/// the tactical view.
/// </summary>
bool TActionClass::TAction_CHANGE_ZOOM(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	return(true);
}


/// <summary>
/// Resizes the playable area of the map.
/// This routine is used to open up (or close down) part of the map part way through a
/// mission. The cells, movement zones, radar and every building's radar position are
/// brought back into step with the new bounds.
/// </summary>
bool TActionClass::TAction_RESIZE_PLAYER_VIEW(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Map.LocalRect = TriggerRect;

	// A smaller area can leave the view past its new edge, so the view is clamped to the new area.
	if (TacticalMap != NULL) {
		TacticalMap->Set_Tactical_Position(TacticalMap->Get_Tactical_Position());
	}
	Map.Reset_Radar();

	Map.Reset_Iterator();
	CellClass *cptr = Map.Iterate();

	while (cptr) {
		cptr->Recalc_Attributes();
		cptr = Map.Iterate();
	}

	Map.Zone_Reset();
	Map.Reset_All_Subzones();

	Map.Complete_Radar_Refresh();

	for (int i = Buildings.Count() - 1; i >= 0; i--) {
		Buildings[i]->Update_Radar_Position(true);
	}

	return(true);
}


/// <summary>
/// Plays an animation at the trigger's waypoint.
/// The animation is inert, so it is pure decoration -- whatever happens to be standing
/// there takes no harm from it. A third parameter (Phobos) makes it a real one of the trigger's
/// house, which makes its sounds and does its damage.
/// </summary>
bool TActionClass::TAction_PLAY_ANIM(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	if ((unsigned)Data.Anim >= (unsigned)AnimTypes.Count()) {
		DebugString("TAction: play animation %d is not in the animation list\n", (int)Data.Anim);
		return(false);
	}
	Cell waypoint = Scen->Get_Waypoint_Cell(EffectLocation);
	Coord coord = Coord (waypoint);
	coord.Z = Map.Get_Height_GL(coord);
	if ( Map[waypoint].IsUnderBridge || Map[waypoint].WasUnderBridge ) {
		coord.Z += BRIDGE_LEPTON_HEIGHT;
	}
	AUTOTEST_LOG("  play animation %s\n", AnimTypes[Data.Anim]->Name());
	AnimClass * anim = new AnimClass(AnimTypes[Data.Anim], coord);
	anim->IsInert = TriggerRect.X == 0;
	if (!anim->IsInert && house != NULL) {
		anim->OwnerHouse = (HousesType)house->HeapID;
	}
	return(true);
}


/// <summary>
/// Detonates a weapon at the trigger's waypoint.
/// This routine is used to stage a scripted explosion. The weapon's warhead supplies
/// the damage, the combat animation and the lighting flash, and an EM pulse weapon
/// throws its pulse as well.
/// </summary>
/// <returns>bool; Did the position name a weapon to detonate?</returns>
bool TActionClass::TAction_DO_EXPLOSION(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	WeaponType weapon = Data.Weapon;
	if ((unsigned)weapon >= (unsigned)Weapons.Count()) {
		return(false);
	}

	Cell waypoint = Scen->Get_Waypoint_Cell(EffectLocation);
	Coord coord = Coord (waypoint);
	coord.Z = Map.Get_Height_GL(coord);
	if ( Map[waypoint].IsUnderBridge || Map[waypoint].WasUnderBridge ) {
		coord.Z += BRIDGE_LEPTON_HEIGHT;
	}
	int damage = Weapons[weapon]->Attack;

	WeaponTypeClass * ww = Weapons[weapon];
	AnimTypeClass const * aptr = Combat_Anim(damage, ww->WarheadPtr, Map[coord].Land_Type(), coord);

	if (aptr) {
		new AnimClass(aptr, coord, 0, 1, ShapeFlags_Type(SHAPE_CENTER|SHAPE_WIN_REL|SHAPE_ZGRAD), Get_Explosion_Z(coord));
	}

	Combat_Lighting(coord, damage, Weapons[weapon]->WarheadPtr);
	Explosion_Damage(coord, damage, NULL, Weapons[weapon]->WarheadPtr);
	if (stricmp(ww->IniName, "empulseweapon") == 0) {
		new EMPulseClass(coord.As_Cell(), ww->WarheadPtr->SpreadFactor, damage, NULL);
	}
	return(true);
}


/// <summary>
/// Drops a meteor onto the trigger's waypoint.
/// The meteor lands at ground level, or on top of a bridge if one covers the cell.
/// </summary>
bool TActionClass::TAction_METEOR_IMPACT(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if ((unsigned)Data.VAnim >= (unsigned)VoxelAnimTypes.Count()) {
		DebugString("TAction: meteor voxel animation %d is not in the voxel animation list\n", (int)Data.VAnim);
		return(true);
	}
	Cell waypoint = Scen->Get_Waypoint_Cell(EffectLocation);
	Coord coord = Coord (waypoint);
	coord.Z = Map.Get_Height_GL(coord);
	if ( Map[waypoint].IsUnderBridge || Map[waypoint].WasUnderBridge ) {
		coord.Z += BRIDGE_LEPTON_HEIGHT;
	}
	new VoxelAnimClass(VoxelAnimTypes[Data.VAnim], coord, NULL);
	return(true);
}


/// <summary>
/// Calls a lightning storm over a random cell, as Yuri's Revenge's action 44 does. The storm
/// lasts the action's number of game frames, after the LightningDeferment warning. No house owns
/// it, so every house loses its radar while it rages.
/// </summary>
/// <returns>bool; Was the storm called? A storm already raging blocks a new one.</returns>
bool TActionClass::TAction_ION_STORM_START(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (LightningStormClass::Is_Active()) {
		return(false);
	}
	LightningStormClass::Start(Data.Value, Rule->LightningStormDeferment, CELL_NONE, NULL);
	return(true);
}


/// <summary>
/// Ends the lightning storm that is raging.
/// </summary>
/// <returns>bool; Was there a storm raging to end?</returns>
bool TActionClass::TAction_ION_STORM_STOP(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (!LightningStormClass::Is_Active()) {
		return(false);
	}

	LightningStormClass::End();
	return(true);
}


/// <summary>
/// Takes control of the game away from the player.
/// This routine is used ahead of a scripted sequence so that the player cannot
/// interfere with it. Any pending build placement or special mouse mode is cleared
/// first.
/// </summary>
bool TActionClass::TAction_LOCK_INPUT(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Map.PendingObjectPtr = NULL;
	Map.PendingObject = NULL;
	Map.PendingHouse = HOUSE_NONE;
	Map.Set_Cursor_Shape(NULL);
	Map.Cancel_Order_Modes(true);

	Lock_Scenario_Input();
	Scripted_View_Zoom(true);

	return(true);
}


/// <summary>
/// Returns control of the game to the player.
/// This routine undoes LOCK_INPUT once a scripted sequence has run its course.
/// </summary>
bool TActionClass::TAction_UNLOCK_INPUT(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Unlock_Scenario_Input();
	Release_Scene_View_Zoom();
	return(true);
}


/// <summary>
/// Scrolls the tactical view to the trigger's waypoint.
/// This routine is used by scripted sequences to draw the player's attention somewhere.
/// The view travels there at the speed the action specifies rather than jumping.
/// </summary>
bool TActionClass::TAction_CENTER_VIEWPOINT(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Cell waypoint = Scen->Get_Waypoint_Cell(EffectLocation);
	Coord coord = Coord (waypoint);
	coord.Z = Map.Get_Height_GL(coord);

	if (Map[waypoint].IsUnderBridge || Map[waypoint].WasUnderBridge) {
		coord.Z += BRIDGE_LEPTON_HEIGHT;
	}

	TacticalMap->Setup_Trigger_Scroll(coord, Data.Speed);
	Scripted_View_Zoom(Scen->IsInputLocked);
	return(true);
}


/// <summary>
/// Zooms the tactical view in on the battlefield.
/// This routine is used by scripted sequences to push the camera in close. Input is
/// locked out and the mouse hidden, since the player is only meant to watch.
/// </summary>
bool TActionClass::TAction_ZOOM_IN(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	TacticalMap->ZoomFactor = Rule->ZoomInFactor;
	IgnoreInput = true;
	// Keyboard->Clear(); /// should do this too?? ZOOM_OUT does...

	Hide_Mouse();
	Map.Abort_Drag_Select();
	Map.Flag_To_Redraw();
	Map.Render();

	Sleep(1000);
	return(true);
}


/// <summary>
/// Returns the tactical view to its normal zoom level.
/// This routine reverses ZOOM_IN, bringing the mouse back and handing input control
/// back to whatever the scenario had set.
/// </summary>
bool TActionClass::TAction_ZOOM_OUT(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	TacticalMap->ZoomFactor = 1;
	Keyboard->Clear();
	IgnoreInput = Scen->IsInputLocked;
	if (!Scen->IsInputLocked) {
		Release_Scene_View_Zoom();
	}

	Show_Mouse();
	Map.Flag_To_Redraw();
	Map.Render();

	return(true);
}


/// <summary>
/// Shrouds the entire map again for every player, except one who sees the whole map.
/// </summary>
bool TActionClass::TAction_RESHROUD(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass * house = Houses[index];
		if (house->Is_Player_View() && !house->Sees_Whole_Map()) {
			Map.Shroud_The_Map(house);
		}
	}
	return(true);
}


/// <summary>
/// Changes the sweep behavior of the attached spotlights.
/// Every live building that carries a spotlight and shares this trigger's tag picks up
/// the new behavior, so a scenario can have the searchlights start hunting on cue.
/// </summary>
/// <returns>bool; Was at least one spotlight changed?</returns>
bool TActionClass::TAction_CHANGE_SPOTLIGHT_BEHAVIOR(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	bool success = false;
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass * ptr = Buildings[index];
		if (ptr->Strength > 0 &&
				ptr->IsActive &&
				ptr->IsDown &&
				!ptr->IsInLimbo &&
				ptr->Class->HasSpotlight &&
				ptr->BuildingLight != NULL &&
				ptr->Tag != NULL &&
				ptr->Tag->Is_Trigger_Attached(trig)) {
			ptr->BuildingLight->Set_Behavior_Type(Data.LightBehavior);
			success = true;
		}
	}
	return(success);
}


/// <summary>
/// Destroys every trigger of the type this action names.
/// Unlike disabling, this is permanent -- the triggers are gone for the rest of the
/// scenario and no later action can bring them back.
/// </summary>
bool TActionClass::TAction_DESTROY_TRIGGER(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (Trigger != NULL) {
		for (int index = Triggers.Count() - 1; index >= 0; index--) {
			if (Triggers[index]->Class == Trigger) {
				Triggers[index]->Mark_To_Delete();
			}
		}
	}
	return(true);
}


/// <summary>
/// Destroys every tag of the type this action names.
/// Whatever those tags were attached to loses its link to the trigger, so the trigger can
/// no longer be sprung by that object or cell.
/// </summary>
bool TActionClass::TAction_DESTROY_TAG(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (Tag != NULL) {
		for (int index = Tags.Count() - 1; index >= 0; index--) {
			if (Tags[index]->Class == Tag) {
				Tags[index]->Mark_To_Delete();
			}
		}
	}
	return(true);
}


/// <summary>
/// Springs every trigger of the type this action names.
/// The triggers fire whether or not their own events have occurred, which lets a
/// scenario set off consequences on its own schedule.
/// </summary>
bool TActionClass::TAction_FORCE_TRIGGER(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (Trigger != NULL) {
		for (int index = 0; index < Triggers.Count(); index++) {
			if (Triggers[index]->Class == Trigger) {
				Triggers[index]->Spring(NULL, CELL_NONE);
			}
		}
	}
	return(true);
}


/// <summary>
/// Enables every trigger of the type this action names.
/// This is the counterpart of the disable action, and is how a scenario arms triggers
/// that were left dormant when the mission began.
/// </summary>
bool TActionClass::TAction_ENABLE_TRIGGER(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (Trigger != NULL && Trigger->Is_Enabled_At(Scen->Difficulty)) {
		for (int index = 0; index < Triggers.Count(); index++) {
			if (Triggers[index]->Class == Trigger) {
				Triggers[index]->Enable();
			}
		}
	}
	return(true);
}


/// <summary>
/// Disables every trigger of the type this action names.
/// A disabled trigger stops watching for its events, so it cannot spring until something
/// enables it again.
/// </summary>
bool TActionClass::TAction_DISABLE_TRIGGER(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (Trigger != NULL) {
		for (int index = 0; index < Triggers.Count(); index++) {
			if (Triggers[index]->Class == Trigger) {
				Triggers[index]->Disable();
			}
		}
	}
	return(true);
}


/// <summary>
/// Submits a radar event at the action's waypoint.
/// This routine is used to draw the player's attention to a place on the map with the
/// usual radar ping.
/// </summary>
bool TActionClass::TAction_RADAR_EVENT(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Submit_Radar_Event(Data.RadarEvent, Scen->Get_Waypoint_Cell(EffectLocation));
	return(true);
}


/// <summary>
/// Sets one of the scenario's local variables.
/// Local variables are the scenario's own flags, and triggers watch them to chain one
/// piece of scripting onto another.
/// </summary>
bool TActionClass::TAction_SET_LOCAL(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Scen->Set_Local_To(Data.Value, true);
	return(true);
}


/// <summary>
/// Clears one of the scenario's local variables.
/// Local variables are the scenario's own flags, and triggers watch them to chain one
/// piece of scripting onto another.
/// </summary>
bool TActionClass::TAction_CLEAR_LOCAL(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Scen->Set_Local_To(Data.Value, false);
	return(true);
}


/// <summary>
/// Rains a shower of meteors down around the action's waypoint.
/// The meteors are scattered about the waypoint in a mixture of sizes.
/// </summary>
bool TActionClass::TAction_METEOR_SHOWER(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	static const int _scale = 70;
	static int _counts[SHOWER_COUNT] = {1, 5, 9, 15};

	Cell waypoint = Scen->Get_Waypoint_Cell(EffectLocation);
	Coord coord = Coord (waypoint);
	coord.Z = Map.Get_Height_GL(coord);
	if ( Map[waypoint].IsUnderBridge || Map[waypoint].WasUnderBridge ) {
		coord.Z += BRIDGE_LEPTON_HEIGHT;
	}
	if ((unsigned)Data.MeteorShower >= (unsigned)SHOWER_COUNT) {
		DebugString("TAction: meteor shower size %d is not a known size\n", (int)Data.MeteorShower);
		return(true);
	}
	int count = _counts[Data.MeteorShower] + abs(Scen->RandomNumber) % 3;
	AnimType met_large = Anim_From_Name("METLARGE");
	AnimType met_small = Anim_From_Name("METSMALL");

	int distance = count * _scale;
	for (int i = 0; i < count; i++) {
		// The east-west offset is drawn before the north-south one, as in gamemd (0x6E2C40).
		int const x_offset = Scen->RandomNumber % distance;
		int const y_offset = Scen->RandomNumber % distance;
		Coord meteor_coord = coord + Coord(x_offset, y_offset);
		meteor_coord.Z = Map.Get_Height_GL(meteor_coord);

		AnimType const meteor = abs(Scen->RandomNumber) % 2 ? met_large : met_small;
		if ((unsigned)meteor < (unsigned)AnimTypes.Count()) {
			new AnimClass(AnimTypes[meteor], meteor_coord);
		}
	}

	return(true);
}


/// <summary>
/// Sets how far the ambient light moves per adjustment.
/// Together with the change rate, this controls how leisurely the map fades from one
/// lighting level to the next.
/// </summary>
bool TActionClass::TAction_SET_AMBIENT_STEP(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Rule->AmbientLightChangeStep = (double)Data.Float;
	return(true);
}


/// <summary>
/// Sets how often the ambient light level is adjusted.
/// Together with the step size, this controls how leisurely the map fades from one
/// lighting level to the next.
/// </summary>
bool TActionClass::TAction_SET_AMBIENT_RATE(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Rule->AmbientLightChangeRate = (double)Data.Float;
	return(true);
}


/// <summary>
/// Sets the ambient light level of the scenario.
/// The map fades toward the new level right away, unless an ion storm is running -- the
/// storm owns the lighting while it lasts, and the new level takes hold when it clears.
/// </summary>
bool TActionClass::TAction_SET_AMBIENT_LIGHT(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Scen->AmbientLight = Data.Value;
	if ( !IonStormClass::Is_Ion_Storm_Active() ) {
		Scen->DesiredAmbientLight = Scen->AmbientLight;
	}
	return(true);
}


/// <summary>
/// Switches on AI trigger processing for a house.
/// This routine is how a scenario holds an AI opponent's team building back until the
/// script decides the mission is ready for it.
/// </summary>
bool TActionClass::TAction_BEGIN_AI_TRIGGERS(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	HouseClass * hptr = Named_House(trig);
	if (hptr != NULL) {
		hptr->IsAITriggersOn = true;
	}
	return(true);
}


/// <summary>
/// Switches off AI trigger processing for a house.
/// The house named by the action stops evaluating its AI triggers, so it will raise no
/// further teams from them until the matching start action runs.
/// </summary>
bool TActionClass::TAction_STOP_AI_TRIGGERS(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	HouseClass * hptr = Named_House(trig);
	if (hptr != NULL) {
		hptr->IsAITriggersOn = false;
	}
	return(true);
}


/// <summary>
/// Sets the house's share of effort spent on AI trigger teams.
/// This governs how much of the house's production the AI is willing to divert into the
/// teams its AI triggers ask for.
/// </summary>
bool TActionClass::TAction_SET_AI_TRIGGER_TEAM_RATIO(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	if (house != NULL) {
		house->RatioAITriggerTeam = Data.Value;
	}
	return(true);
}


/// <summary>
/// Sets the house's aircraft share of its team building effort.
/// The house's AI weighs this against its infantry and unit shares when it decides what
/// to produce for the teams it wants to assemble.
/// </summary>
bool TActionClass::TAction_SET_TEAM_AIRCRAFT_RATIO(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	if (house != NULL) {
		house->RatioTeamAircraft = Data.Value;
	}
	return(true);
}


/// <summary>
/// Sets the house's infantry share of its team building effort.
/// The house's AI weighs this against its aircraft and unit shares when it decides what
/// to produce for the teams it wants to assemble.
/// </summary>
bool TActionClass::TAction_SET_TEAM_INFANTRY_RATIO(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	if (house != NULL) {
		house->RatioTeamInfantry = Data.Value;
	}
	return(true);
}


/// <summary>
/// Sets the house's unit share of its team building effort.
/// The house's AI weighs this against its aircraft and infantry shares when it decides
/// what to produce for the teams it wants to assemble.
/// </summary>
bool TActionClass::TAction_SET_TEAM_UNIT_RATIO(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	if (house != NULL) {
		house->RatioTeamUnits = Data.Value;
	}
	return(true);
}


/// <summary>
/// Fires an ion cannon blast at the action's waypoint.
/// The blast is the same one the super weapon delivers, so the scenario gets the full
/// strike without a satellite having to be charged.
/// </summary>
bool TActionClass::TAction_ION_CANNON(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Cell waypoint = Scen->Get_Waypoint_Cell(EffectLocation);
	Coord coord = Coord (waypoint);
	coord.Z = Map.Get_Height_GL(coord);

	new IonBlastClass(coord);
	return(true);
}


// The ground point of `location`, raised onto a bridge deck when the cell is under one.
static Coord Missile_Target_Coord(WAYPOINT location)
{
	Cell waypoint = Scen->Get_Waypoint_Cell(location);
	Coord coord = Coord (waypoint);
	coord.Z = Map.Get_Height_GL(coord);
	if (Map[waypoint].IsUnderBridge) {
		coord.Z += BRIDGE_LEPTON_HEIGHT;
	}
	return(coord);
}


// The weapon a missile action fires, or NULL after logging when the rules give no weapon of that name with a
// projectile; the action then fires nothing.
static WeaponTypeClass const * Missile_Weapon(TActionType action, char const * weapon_name)
{
	WeaponTypeClass const * weapon = WeaponTypeClass::Find_Declared(weapon_name);
	if (weapon == NULL || weapon->Bullet == NULL) {
		DebugString("Trigger action %d fires nothing: the rules have no weapon %s with a Projectile.\n", (int)action, weapon_name);
		return(NULL);
	}
	return(weapon);
}


// Flies a missile of the super weapon `launcher_name` in from the nearest map edge onto `location`. Returns
// false when the bullet could not be created.
static bool Launch_Missile_At_Waypoint(TActionType action, WAYPOINT location, char const * launcher_name, int max_speed)
{
	Coord const coord = Missile_Target_Coord(location);
	Cell closest = Map.Closest_Edge_Cell(coord.As_Cell());

	WeaponTypeClass const * weapon_type = Missile_Weapon(action, launcher_name);
	if (weapon_type == NULL) {
		return(false);
	}
	BulletClass * bullet = Create_Bullet(weapon_type->Bullet, &Map[coord], NULL, weapon_type->Attack, weapon_type->WarheadPtr, max_speed, false);

	if (bullet != NULL) {
		TVelocity3D<double> velocity(DIR_E, DIR_N, 100);
		bullet->Unlimbo(closest, velocity);
		return(true);
	}

	return(false);
}


/// <summary>
/// Drops a nuclear missile onto the action's waypoint.
/// As gamemd's action 95 (0x6E3410) does, the NukePayload weapon's projectile appears 20000 leptons above the
/// waypoint and falls straight down at 100 leptons a frame, with the weapon's damage and warhead. Rules without
/// a NukePayload weapon that has a projectile make the action fire nothing.
/// </summary>
/// <returns>bool; Was the missile launched?</returns>
bool TActionClass::TAction_MULTI_MISSILE(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Coord const coord = Missile_Target_Coord(EffectLocation);
	WeaponTypeClass const * weapon = Missile_Weapon(Action, "NukePayload");
	if (weapon == NULL) {
		return(false);
	}

	BulletClass * bullet = Create_Bullet(weapon->Bullet, &Map[coord], NULL, weapon->Attack, weapon->WarheadPtr, 50, false);
	if (bullet == NULL) {
		return(false);
	}
	bullet->Weapon = weapon;
	Coord const above(coord.X, coord.Y, coord.Z + 20000);
	if (!bullet->Unlimbo(above, TVelocity3D<double>(0.0, 0.0, -100.0))) {
		delete bullet;
	}
	return(true);
}


/// <summary>
/// Launches a chemical missile at the action's waypoint.
/// The missile is flown in from the nearest map edge just as the chemical missile super
/// weapon does, so the player sees the usual approach before the impact.
/// </summary>
/// <returns>bool; Was the missile launched?</returns>
bool TActionClass::TAction_CHEM_MISSILE(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	return(Launch_Missile_At_Waypoint(Action, EffectLocation, "ChemLauncher", 20));
}


/// <summary>
/// Toggles whether the scenario's trains carry cargo.
/// </summary>
bool TActionClass::TAction_TOGGLE_TRAIN_CARGO(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Scen->IsTrainCargo = (Scen->IsTrainCargo == false);
	return(true);
}


/// <summary>
/// Gives credits to the named house, or takes them away when the amount is negative.
/// </summary>
/// <returns>bool; Was the amount applied?</returns>
bool TActionClass::TAction_GIVE_CREDITS(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	HouseClass * hptr = House_From_HousesType(Data.House);
	if (hptr == NULL) {
		return(false);
	}

	int amount = TriggerRect.X;
	if (amount >= 0) {
		if (hptr->Credits > std::numeric_limits<int>::max() - amount) return(false);
		hptr->Refund_Money(amount);
	} else {
		if (amount == std::numeric_limits<int>::min()) return(false);
		hptr->Spend_Money(-amount);
	}
	return(true);
}


/// <summary>
/// Enables the short game defeat rule.
/// </summary>
bool TActionClass::TAction_ENABLE_SHORT_GAME(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Session.Options.ShortGame = true;
	return(true);
}


/// <summary>
/// Disables the short game defeat rule.
/// </summary>
bool TActionClass::TAction_DISABLE_SHORT_GAME(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Session.Options.ShortGame = false;
	return(true);
}


/// <summary>
/// Places a building of the named type for the named house at the action's waypoint.
/// A forced placement ignores the placement rules and skips the build-up; otherwise the
/// building goes up as though just placed and is refused on ground it cannot occupy.
/// </summary>
/// <returns>bool; Was the building placed?</returns>
bool TActionClass::TAction_CREATE_BUILDING_AT(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (!Scen->Is_Valid_Waypoint(EffectLocation)) {
		return(false);
	}

	HouseClass * hptr = House_From_HousesType(Data.House);
	int type = TriggerRect.X;
	if (hptr == NULL || type < 0 || type >= BuildingTypes.Count()) {
		return(false);
	}

	BuildingTypeClass const * btype = BuildingTypes[type];
	Cell cell = Scen->Get_Waypoint_Cell(EffectLocation);

	if (TriggerRect.Y > 0) {
		return(hptr->Place_Scenario_Building(btype, cell));
	}

	BuildingClass * building = new BuildingClass(btype, hptr);
	if (building == nullptr) return(false);
	building->Assign_Mission(MISSION_CONSTRUCTION);
	if (!building->Unlimbo(Coord(cell))) {
		delete building;
		return(false);
	}
	if (building->IsActive) {
		building->Revealed(hptr);
		building->IsReadyToCommence = true;
	}
	return(true);
}


/// <summary>
/// Destroys everything the named house owns and marks it defeated.
/// </summary>
/// <returns>bool; Is the named house in play?</returns>
bool TActionClass::TAction_HOUSE_DESTROY_ALL(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	HouseClass * hptr = House_From_HousesType(Data.House);
	if (hptr == NULL) {
		return(false);
	}

	hptr->Defeat_Now(Trigger_Reason("Destroy All action", trig).c_str());
	return(true);
}


/// <summary>
/// Promotes every object attached to the trigger to elite.
/// </summary>
/// <returns>bool; Was anything promoted?</returns>
bool TActionClass::TAction_MAKE_ELITE(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	bool success = false;

	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (techno->Is_Tagged_By(trig)) {

			techno->Veterancy.Set_Elite(true);
			success = true;
		}
	}
	return(success);
}


/// <summary>
/// Lets allied houses see the terrain each other reveals.
/// </summary>
bool TActionClass::TAction_ENABLE_ALLY_REVEAL(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Rule->IsAllyReveal = true;
	return(true);
}


/// <summary>
/// Stops allied houses seeing the terrain each other reveals.
/// </summary>
bool TActionClass::TAction_DISABLE_ALLY_REVEAL(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Rule->IsAllyReveal = false;
	return(true);
}


/// <summary>
/// Requests an autosave after the frame has finished retiring dead objects. Save Game of Phobos names a text that goes into the
/// description of the save, after the mission's name.
/// </summary>
bool TActionClass::TAction_CREATE_AUTOSAVE(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	bool const is_named = Text[0] != '\0' && strcmp(Text, "0") != 0;
	SaveManager.Request_Trigger_Save(is_named ? Mission_UI_Text(Text).value_or(std::string(Text)) : std::string());
	return(true);
}


/// <summary>
/// Removes every object attached to the trigger from the map without destroying it.
/// </summary>
/// <returns>bool; Was anything removed?</returns>
bool TActionClass::TAction_DELETE_OBJECT(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	bool success = false;

	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * techno = Technos[index];
		if (techno->Is_Tagged_By(trig)) {

			techno->Delete_Me();
			success = true;
		}
	}
	return(success);
}


/// <summary>
/// Gives every infantry, vehicle and aircraft of the trigger's house the named mission.
/// </summary>
/// <returns>bool; Was the mission one the engine knows?</returns>
bool TActionClass::TAction_ALL_ASSIGN_MISSION(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	MissionType mission = MissionType(Data.Value);
	if (house == NULL || mission < MISSION_FIRST || mission >= MISSION_COUNT) {
		return(false);
	}

	for (int index = 0; index < Feet.Count(); index++) {
		FootClass * foot = Feet[index];
		if (foot->House == house &&
				foot->Strength > 0 &&
				foot->IsActive &&
				foot->IsDown &&
				!foot->IsInLimbo) {

			foot->Assign_Mission(mission);
		}
	}
	return(true);
}


/// <summary>
/// Allies the trigger's house with the named house without the reverse alliance, even where
/// the alliance limits would refuse it.
/// </summary>
/// <returns>bool; Is the named house in play?</returns>
bool TActionClass::TAction_MAKE_ALLY_ONE_WAY(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	HouseClass * house2 = House_From_HousesType(Data.House);
	if (house == NULL || house2 == NULL || house2 == house) {
		return(false);
	}

	{
		ScenarioInitScope const scope;
		house->Make_Ally(house2);
	}
	return(true);
}


/// <summary>
/// Has the trigger's house declare war on the named house. An alliance the named house held
/// with this one is broken as well, since breaking one is bilateral.
/// </summary>
/// <returns>bool; Is the named house in play?</returns>
bool TActionClass::TAction_MAKE_ENEMY_ONE_WAY(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	HouseClass * house2 = House_From_HousesType(Data.House);
	if (house == NULL || house2 == NULL || house2 == house) {
		return(false);
	}

	{
		ScenarioInitScope const scope;
		house->Make_Enemy(house2);
	}
	return(true);
}

// Returns false and runs nothing when there is no house.
static bool Run_On_House_Of(HouseClass * hptr, void (HouseClass::* action)(void))
{
	if (hptr == NULL) {
		return(false);
	}
	(hptr->*action)();
	return(true);
}


/// <summary>
/// Makes the infantry of the named house cheer, as Yuri's Revenge's action 113 does.
/// </summary>
/// <returns>bool; Is the named house in play?</returns>
bool TActionClass::TAction_CHEER(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	return(Run_On_House_Of(Named_House(trig), &HouseClass::Cheer));
}


/// <summary>
/// Destroys everything the named house owns, without marking the house as defeated.
/// </summary>
/// <returns>bool; Is the named house in play?</returns>
bool TActionClass::TAction_DESTROY_ALL(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	return(Run_On_House_Of(Named_House(trig), &HouseClass::Destroy_All));
}


/// <summary>
/// Destroys every building the named house owns.
/// </summary>
/// <returns>bool; Is the named house in play?</returns>
bool TActionClass::TAction_DESTROY_ALL_BUILDINGS(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	return(Run_On_House_Of(Named_House(trig), &HouseClass::Destroy_All_Buildings));
}


/// <summary>
/// Destroys every infantry, aircraft and vehicle the named house owns, apart from the naval ones.
/// </summary>
/// <returns>bool; Is the named house in play?</returns>
bool TActionClass::TAction_DESTROY_ALL_LAND_UNITS(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	return(Run_On_House_Of(Named_House(trig), &HouseClass::Destroy_All_Non_Buildings_Non_Naval));
}


/// <summary>
/// Destroys every naval vehicle the named house owns.
/// </summary>
/// <returns>bool; Is the named house in play?</returns>
bool TActionClass::TAction_DESTROY_ALL_NAVAL_UNITS(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	return(Run_On_House_Of(Named_House(trig), &HouseClass::Destroy_All_Non_Buildings_Naval));
}


/// <summary>
/// Sets a building down on its waypoint as gamemd's BuildingClass::ForceCreate does (0x458A80). The foundation must hold
/// nothing but soldiers, vehicles and aircraft: a structure, a tree or anything else that is not one of those makes the
/// building impossible. Those that stand there are lifted off, and once the building is up each is set down again on the
/// nearest cell it can stand on, or destroyed when there is none. If the building cannot go up they are put back.
/// </summary>
/// <param name="building">The building that has been created and not yet placed.</param>
/// <param name="coord">The coordinate its first foundation cell is at.</param>
/// <returns>bool; Is the building on the map?</returns>
static bool Force_Create_Building(BuildingClass * building, Coord const & coord)
{
	Cell const origin = coord.As_Cell();
	std::vector<FootClass *> lifted;
	for (Cell const * offset = building->Class->Occupy_List(true); *offset != REFRESH_EOL; offset++) {
		for (ObjectClass * object = Map[origin + *offset].Cell_Occupier(); object != NULL; object = object->Next) {
			if (!object->Is_Foot()) {
				return(false);
			}
			if (std::find(lifted.begin(), lifted.end(), object) == lifted.end()) {
				lifted.push_back(static_cast<FootClass *>(object));
			}
		}
	}

	std::vector<Coord> places;
	for (FootClass * foot : lifted) {
		places.push_back(foot->Center_Coord());
		foot->Limbo();
	}

	if (!building->Unlimbo(coord)) {
		for (std::size_t index = lifted.size(); index-- > 0;) {
			if (!lifted[index]->Unlimbo(places[index])) {
				lifted[index]->Delete_Me();
			}
		}
		return(false);
	}

	for (std::size_t index = lifted.size(); index-- > 0;) {
		FootClass * foot = lifted[index];
		Cell const nearby = Map.Nearby_Location(places[index].As_Cell(), foot->TClass->Speed);
		if (nearby == CELL_NONE || !foot->Unlimbo(Map[nearby].Cell_Coord())) {
			foot->Delete_Me();
		}
	}
	return(true);
}


/// <summary>
/// Places the building the action names for the trigger's house at the action's waypoint, as
/// Yuri's Revenge's action 125 does. The building goes straight up without a build-up. Soldiers
/// and vehicles that stand on its foundation are moved aside; any other object there stops it.
/// With Phobos rules the building does build up unless the third parameter is above 0, and a fourth
/// one above 0 has a computer house of a mission keep it repaired and build it again.
/// </summary>
/// <returns>bool; Was the building placed?</returns>
bool TActionClass::TAction_CREATE_BUILDING(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	if (!Scen->Is_Valid_Waypoint(EffectLocation)) {
		return(false);
	}

	StructType type = BuildingTypeClass::From_Name(Text);
	if (type == STRUCT_NONE) {
		return(false);
	}

	ScenarioInitScope const scope;
	BuildingClass * building = new BuildingClass(BuildingTypes[type], house);
	bool placed = building != nullptr && Force_Create_Building(building, Coord(Scen->Get_Waypoint_Cell(EffectLocation)));
	if (!placed) {
		delete building;
		return(false);
	}
	if (building->IsActive) {
		if (Are_Phobos_Rules() && TriggerRect.X <= 0) {
			building->Start_Buildup();
		}
		if (Session.Type == GAME_NORMAL && !house->Is_Human_Player()) {
			building->IsToRebuild = TriggerRect.Y > 0;
		}
	}
	return(true);
}


/// <summary>
/// Moves the tactical view to the action's waypoint at once, rather than scrolling there.
/// </summary>
bool TActionClass::TAction_JUMP_CAMERA(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Cell waypoint = Scen->Get_Waypoint_Cell(EffectLocation);
	Coord coord = Coord (waypoint);
	coord.Z = Map.Get_Height_GL(coord);

	if (Map[waypoint].IsUnderBridge || Map[waypoint].WasUnderBridge) {
		coord.Z += BRIDGE_LEPTON_HEIGHT;
	}

	TacticalMap->Set_Tactical_Position(coord);
	Scripted_View_Zoom(Scen->IsInputLocked);
	return(true);
}


// Whether the trigger's next action sets a part of the lighting tint too. Maps set red, green and blue in three
// actions in a row, and each application builds every palette again, so only the last of them applies the tint.
static bool Is_Retint_Next(TActionClass const * next)
{
	return(next != NULL && (next->Action == TACTION_RETINT_RED || next->Action == TACTION_RETINT_GREEN || next->Action == TACTION_RETINT_BLUE));
}


/// <summary>
/// Sets the red part of the scenario's lighting tint to the action's number, in hundredths, and
/// tints terrain and objects in it at once, or with the next action when that one sets the tint too.
/// </summary>
/// <returns>bool; Always true.</returns>
bool TActionClass::TAction_RETINT_RED(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	IonStormClass::Retint(Data.Value, Scen->GreenTint, Scen->BlueTint, !Is_Retint_Next(Next));
	return(true);
}


/// <summary>
/// Sets the green part of the scenario's lighting tint to the action's number, in hundredths.
/// </summary>
/// <returns>bool; Always true.</returns>
bool TActionClass::TAction_RETINT_GREEN(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	IonStormClass::Retint(Scen->RedTint, Data.Value, Scen->BlueTint, !Is_Retint_Next(Next));
	return(true);
}


/// <summary>
/// Sets the blue part of the scenario's lighting tint to the action's number, in hundredths.
/// </summary>
/// <returns>bool; Always true.</returns>
bool TActionClass::TAction_RETINT_BLUE(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	IonStormClass::Retint(Scen->RedTint, Scen->GreenTint, Data.Value, !Is_Retint_Next(Next));
	return(true);
}


/// <summary>
/// Puts everything on the waypoint's cell and the eight around it under the Iron Curtain for
/// IronCurtainDuration, after the invoke animation starts over the waypoint. The curtain is not
/// credited to any house, so infantry and organic vehicles it kills count for nobody.
/// </summary>
/// <returns>bool; Does the waypoint exist?</returns>
bool TActionClass::TAction_IRON_CURTAIN_AT(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (!Scen->Is_Valid_Waypoint(EffectLocation)) {
		return(false);
	}

	Cell const waypoint = Scen->Get_Waypoint_Cell(EffectLocation);
	Coord coord = Map[waypoint].Center_Coord();
	coord.Z += 5;
	if (Rule->IronCurtainInvokeAnim != NULL) {
		new AnimClass(Rule->IronCurtainInvokeAnim, coord);
	}

	// The curtain kills infantry, so everything is gathered before any of it is covered.
	DynamicVectorClass<TechnoClass *> covered;
	for (int dy = -1; dy <= 1; dy++) {
		for (int dx = -1; dx <= 1; dx++) {
			Cell const where = waypoint + Cell(dx, dy);
			if (!Map.In_Radar(where)) {
				continue;
			}
			for (ObjectClass * object = Map[where].Cell_Occupier(); object != NULL; object = object->Next) {
				if (object->Is_Techno()) {
					covered.Add((TechnoClass *)object);
				}
			}
		}
	}
	for (int index = 0; index < covered.Count(); index++) {
		TechnoClass * techno = covered[index];
		if (techno->IsActive && !techno->IsInLimbo) {
			techno->Iron_Curtain(Rule->IronCurtainDuration, NULL, false);
		}
	}
	return(true);
}


/// <summary>
/// Calls a lightning storm centered on the waypoint for the trigger's house, as the Lightning
/// Storm super weapon does with LightningStormDuration and LightningDeferment. The storm rages
/// after the warning period, and the house's enemies lose their radar while it lasts. A waypoint
/// the map does not place sends the storm to a random cell on the map.
/// </summary>
/// <returns>bool; Was the storm called? It fails while another storm is raging.</returns>
bool TActionClass::TAction_LIGHTNING_STORM_STRIKE(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	if (LightningStormClass::Is_Active()) {
		return(false);
	}
	Cell const target = Scen->Is_Valid_Waypoint(EffectLocation) ? Scen->Get_Waypoint_Cell(EffectLocation) : Cell(0, 0);
	LightningStormClass::Start(Rule->LightningStormDuration, Rule->LightningStormDeferment, target, house);
	return(true);
}


/// <summary>
/// Fetches the house the action names. Number 8997 names the triggering house, the owner of
/// the object that last satisfied one of the trigger's entry, zone or line-crossing events.
/// </summary>
/// <param name="trig">The trigger the action runs for.</param>
/// <returns>HouseClass *; The house, or NULL when the action names none in play. Number 8997
/// names none while the trigger is missing or no such event has been satisfied.</returns>
HouseClass * TActionClass::Named_House(TriggerClass const * trig) const
{
	if (Data.Value == 8997) {
		return(trig != NULL ? trig->Triggering_House() : NULL);
	}
	if (Data.Value == -1) {
		return(NULL);
	}
	return(House_From_HousesType(Data.House));
}


/// <summary>
/// The trigger's house takes every structure of the named house, with their cargo and the
/// vehicles docked at them, until Restore Mind Controlled Base gives them back. Nothing is
/// announced. A house that names itself marks its own structures as mind controlled, which keeps
/// engineers from capturing them.
/// </summary>
/// <returns>bool; Does the trigger have a house, and is the named house in play?</returns>
bool TActionClass::TAction_MIND_CONTROL_BASE(HouseClass * house, ObjectClass * , TriggerClass * trig, Cell const & )
{
	HouseClass * target = Named_House(trig);
	if (target == NULL) {
		return(false);
	}
	house->Mind_Control_Base(target);
	return(true);
}


/// <summary>
/// Gives the named house back the structures the trigger's house took from it with Mind Control
/// Base. Structures that changed hands another way since stay where they are.
/// </summary>
/// <returns>bool; Does the trigger have a house, and is the named house in play?</returns>
bool TActionClass::TAction_RESTORE_MIND_CONTROLLED_BASE(HouseClass * house, ObjectClass * , TriggerClass * trig, Cell const & )
{
	HouseClass * target = Named_House(trig);
	if (target == NULL) {
		return(false);
	}
	house->Restore_Mind_Controlled_Base(target);
	return(true);
}


/// <summary>
/// Puts back what the named house had on the map when the scenario finished loading: its
/// structures, vehicles, infantry and aircraft, each in its starting cell.
/// </summary>
/// <returns>bool; Does the trigger have a house, and is the named house in play?</returns>
bool TActionClass::TAction_RESTORE_STARTING_UNITS(HouseClass * house, ObjectClass * , TriggerClass * trig, Cell const & )
{
	HouseClass * target = Named_House(trig);
	if (target == NULL) {
		return(false);
	}
	target->Restore_Starting_Forces();
	return(true);
}


/// <summary>
/// Freezes the game for the action's number of seconds. Nothing in the scenario moves, the mission
/// clock stops and input is ignored until the time is up.
/// </summary>
/// <returns>bool; Always true.</returns>
bool TActionClass::TAction_PAUSE_GAME(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Pause_Game_For(Data.Value);
	return(true);
}


/// <summary>
/// Centers the view on the local player's base, as the CenterBase key does.
/// </summary>
/// <returns>bool; Always true.</returns>
bool TActionClass::TAction_JUMP_CAMERA_HOME(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Execute_Command("CenterBase");
	Scripted_View_Zoom(Scen->IsInputLocked);
	return(true);
}


/// <summary>
/// Changes the tech level the named object type becomes available at, and has every house work
/// out again what it may build.
/// </summary>
/// <returns>bool; Is there an object type of that name?</returns>
bool TActionClass::TAction_SET_TECH_LEVEL(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	TechnoTypeClass * const type = TechnoTypeClass::From_Name(Text);
	if (type != NULL) {
		type->Level = Extra;
		for (int house = 0; house < Houses.Count(); house++) {
			Houses[house]->Production_Status_Changed();
		}
		return(true);
	}
	return(false);
}


/// <summary>
/// Places a crate at the action's waypoint. A crate type from the number the action gives is
/// fixed; any other number leaves what the crate holds to chance.
/// </summary>
/// <returns>bool; Was the crate placed?</returns>
bool TActionClass::TAction_CREATE_CRATE(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (!Scen->Is_Valid_Waypoint(EffectLocation)) {
		return(false);
	}
	return(Map.Place_Crate(Scen->Get_Waypoint_Cell(EffectLocation), Data.Value));
}


/// <summary>
/// Delivers the trigger's team as reinforcements at the action's waypoint, brought in by chronoshift
/// (gamemd 0x65EC30): the members are placed near the waypoint and warp in with the chrono arrival.
/// </summary>
/// <returns>bool; Were the reinforcements delivered?</returns>
bool TActionClass::TAction_REINFORCEMENTS_CHRONO(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (Team != NULL && EffectLocation != -1) {
		return(Do_Chrono_Reinforcements(Team, EffectLocation));
	}
	return(false);
}


/// <summary>
/// Forces the infantry out of the first building this trigger is attached to, as Yuri's Revenge's
/// action 111 does. Only the first attached building is emptied.
/// </summary>
/// <returns>bool; Was there a building attached to the trigger?</returns>
bool TActionClass::TAction_EVICT_OCCUPIERS(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass * building = Buildings[index];
		if (building->Is_Tagged_By(trig)) {

			building->Eject_Occupants();
			return(true);
		}
	}
	return(false);
}


/// <summary>
/// Switches the sidebar to the tab the action names, if that tab has anything in it.
/// </summary>
/// <returns>bool; Was the tab shown?</returns>
bool TActionClass::TAction_SET_TAB(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	int tab = Data.Value;
	if (tab < 0 || tab >= SidebarClass::COLUMNS || Map.Column[tab].BuildableCount <= 0) {
		return(false);
	}
	Map.Set_Tab(tab);
	return(true);
}


/// <summary>
/// Flashes the sidebar cameo of the object type the action names for the number of frames the
/// action gives. A type that is not on the sidebar at the time is left alone.
/// </summary>
/// <returns>bool; Is there an object type of that name?</returns>
bool TActionClass::TAction_FLASH_CAMEO(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	TechnoTypeClass * const type = TechnoTypeClass::From_Name(Text);
	if (type != NULL) {
		AUTOTEST_LOG("  flash cameo %s for %d frames\n", type->Name(), Extra);
		Map.Flash_Cameo(type, Extra);
		return(true);
	}
	DebugString("TAction: flash cameo names %s, which is not an object type\n", Text);
	return(false);
}


/// <summary>
/// Removes every smudge from the map: craters, scorch marks and the pads under buildings.
/// </summary>
bool TActionClass::TAction_CLEAR_SMUDGES(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Map.Reset_Iterator();
	CellClass * cellptr = Map.Iterate();
	while (cellptr) {
		if (cellptr->Smudge != SMUDGE_NONE) {
			cellptr->Smudge = SMUDGE_NONE;
			cellptr->SmudgeData = 0;
		}
		cellptr = Map.Iterate();
	}
	Map.Flag_To_Redraw(GS_REDRAW_TACTICAL);
	return(true);
}


/// <summary>
/// Flashes every building of the trigger's house that is of the type the action names, for the
/// number of frames the action gives.
/// </summary>
/// <returns>bool; Does the trigger have a house?</returns>
bool TActionClass::TAction_FLASH_BUILDINGS(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass * building = Buildings[index];
		if (building->House == house && stricmp(building->Class->Name(), Text) == 0) {
			building->FlashCount = Extra;
		}
	}
	return(true);
}


/// <summary>
/// Blacks out the trigger's house's radar for the number of frames the action gives.
/// </summary>
/// <returns>bool; Does the trigger have a house?</returns>
bool TActionClass::TAction_BLACKOUT_RADAR(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	house->Start_Radar_Blackout(Data.Value);
	return(true);
}


/// <summary>
/// Finds the super weapon of the house that the action's number names. The number is a place in
/// the list of super weapon types.
/// </summary>
/// <param name="house">The house whose super weapon is wanted.</param>
/// <returns>SuperClass *; The super weapon, or NULL if the house or the number is not in play.</returns>
SuperClass * TActionClass::Super_Of_House(HouseClass * house) const
{
	if (house == NULL || Data.Value < 0 || Data.Value >= house->SuperWeapon.Count()) {
		return(NULL);
	}
	return(house->SuperWeapon[Data.Value]);
}


/// <summary>
/// Sets how charged one of the trigger's house's super weapons is, in percent. The weapon has to
/// be one the house has.
/// </summary>
/// <returns>bool; Was the charge set?</returns>
bool TActionClass::TAction_SET_SUPER_CHARGE(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	SuperClass * super = Super_Of_House(house);
	if (super == NULL || !super->Is_Present() || Extra < 0 || Extra > 100) {
		return(false);
	}
	super->Set_Charge(Extra);
	Map.Flag_Strips_To_Redraw();
	return(true);
}


/// <summary>
/// Gives one of the trigger's house's super weapons a charge time of its own, in frames.
/// </summary>
/// <returns>bool; Does the house have that super weapon?</returns>
bool TActionClass::TAction_SUPER_SET_RECHARGE_TIME(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	SuperClass * super = Super_Of_House(house);
	if (super == NULL) {
		return(false);
	}
	super->Set_Recharge_Time(Extra);
	return(true);
}


/// <summary>
/// Puts one of the trigger's house's super weapons back to the charge time its type gives.
/// </summary>
/// <returns>bool; Does the house have that super weapon?</returns>
bool TActionClass::TAction_SUPER_RESET_RECHARGE_TIME(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	SuperClass * super = Super_Of_House(house);
	if (super == NULL) {
		return(false);
	}
	super->Reset_Recharge_Time();
	return(true);
}


/// <summary>
/// Starts one of the trigger's house's super weapons charging over from nothing.
/// </summary>
/// <returns>bool; Does the house have that super weapon?</returns>
bool TActionClass::TAction_SUPER_RESET(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	SuperClass * super = Super_Of_House(house);
	if (super == NULL) {
		return(false);
	}
	super->Reset();
	Map.Flag_Strips_To_Redraw();
	return(true);
}


/// <summary>
/// Aims the super weapons the computer fires for the trigger's house at the action's waypoint.
/// </summary>
/// <returns>bool; Does the trigger have a house, and does the waypoint exist?</returns>
bool TActionClass::TAction_SET_PREFERRED_TARGET_CELL(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	if (!Scen->Is_Valid_Waypoint(EffectLocation)) {
		return(false);
	}
	house->PreferredTargetCell = Scen->Get_Waypoint_Cell(EffectLocation);
	return(true);
}


/// <summary>
/// Wants the force shield of the trigger's house over the action's waypoint for the next
/// AISuperDefenseFrames frames. Only a computer house raises its force shield by itself.
/// </summary>
/// <returns>bool; Does the trigger have a house, and does the waypoint exist?</returns>
bool TActionClass::TAction_SET_DEFENSIVE_TARGET_CELL(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	if (!Scen->Is_Valid_Waypoint(EffectLocation)) {
		return(false);
	}
	house->PreferredDefensiveCell = Scen->Get_Waypoint_Cell(EffectLocation);
	house->PreferredDefensiveCellStartTime = Frame;
	return(true);
}


/// <summary>
/// Drops the cell the trigger's house wants its force shield over, and the time it was set.
/// </summary>
/// <returns>bool; Does the trigger have a house?</returns>
bool TActionClass::TAction_CLEAR_DEFENSIVE_TARGET_CELL(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	house->PreferredDefensiveCell = CELL_NONE;
	house->PreferredDefensiveCell2 = CELL_NONE;
	house->PreferredDefensiveCellStartTime = -100;
	return(true);
}


/// <summary>
/// Lets the computer choose targets for the trigger's house's super weapons again.
/// </summary>
/// <returns>bool; Does the trigger have a house?</returns>
bool TActionClass::TAction_CLEAR_PREFERRED_TARGET_CELL(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	house->PreferredTargetCell = CELL_NONE;
	return(true);
}


/// <summary>
/// Makes the action's waypoint the center of the trigger's house's base, whatever buildings the
/// house has.
/// </summary>
/// <returns>bool; Does the trigger have a house, and does the waypoint exist?</returns>
bool TActionClass::TAction_CENTER_BASE_CELL_SET(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	if (!Scen->Is_Valid_Waypoint(EffectLocation)) {
		return(false);
	}
	house->CenterOverride = Scen->Get_Waypoint_Cell(EffectLocation);
	house->Recalc_Center();
	return(true);
}


/// <summary>
/// Lets the center of the trigger's house's base follow its buildings again.
/// </summary>
/// <returns>bool; Does the trigger have a house?</returns>
bool TActionClass::TAction_CENTER_BASE_CELL_CLEAR(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	house->CenterOverride = CELL_NONE;
	house->Recalc_Center();
	return(true);
}


/// <summary>
/// Sets the string table label the mission timer is shown under. A map that names no label takes
/// the label away.
/// </summary>
bool TActionClass::TAction_TIMER_TEXT(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	snprintf(Scen->MissionTimerText, sizeof(Scen->MissionTimerText), "%s", Text);
	Map.Redraw_Tab();
	return(true);
}


/// <summary>
/// Shrouds the map again in a circle around a waypoint, for every player who does not see the
/// whole map. The circle is as wide as the radius the rules give for revealing around a waypoint,
/// and what the players' units see there at the time is not looked at again until they move.
/// The waypoint is the number the action holds, as in Yuri's Revenge.
/// </summary>
bool TActionClass::TAction_RESHROUD_AT(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (!Scen->Is_Valid_Waypoint(Data.Value)) {
		return(true);
	}

	Cell const center = Map.Sight_Center_Cell(Waypoint_Sight_Coord(Scen->Get_Waypoint_Cell(Data.Value)));
	int const radius = Rule->RevealTriggerRadius;

	for (int index = 0; index < Houses.Count(); index++) {
		HouseClass * house = Houses[index];
		if (!house->Is_Player_View() || house->Sees_Whole_Map()) {
			continue;
		}

		for (int y = -radius - 2; y < radius + 2; y++) {
			for (int x = -radius - 2; x < radius + 2; x++) {
				if (x * x + y * y >= (radius + 1) * (radius + 1)) {
					continue;
				}
				Cell const cell = center + Cell(x, y);
				if (!Map.Is_Valid(cell)) {
					continue;
				}
				CellClass & cellptr = Map[cell];
				cellptr.IsMapped.Clear(house);
				Note_Cell_Mapping(cellptr);
				cellptr.IsVisible.Clear(house);
				cellptr.IsFogMapped.Clear(house);
				cellptr.IsFogVisible.Clear(house);
				if (house == PlayerPtr) {
					TacticalMap->Flag_Cell(cellptr);
				}
			}
		}

		if (house == PlayerPtr) {
			Map.Complete_Radar_Refresh();
			Map.Flag_To_Redraw(GS_REDRAW_TACTICAL);
		}
	}
	return(true);
}


/// <summary>
/// Puts back the buildings the scenario placed for the house the action names: one that is gone
/// is built again where it stood, and one that still stands is mended.
/// </summary>
/// <returns>bool; Is the named house in play?</returns>
bool TActionClass::TAction_RESTORE_STARTING_BUILDINGS(HouseClass * , ObjectClass * , TriggerClass * trig, Cell const & )
{
	return(Run_On_House_Of(Named_House(trig), &HouseClass::Restore_Starting_Buildings));
}


/// <summary>
/// Moves every vehicle and soldier of the trigger's house to the action's waypoint at once, with
/// no effect. They fill the cells around the waypoint nearest first, one cell for each, skipping
/// any that the unit cannot enter. Passengers, aircraft and anything not on the map stay where
/// they are.
/// </summary>
/// <returns>bool; Does the trigger have a house, and does the waypoint exist?</returns>
bool TActionClass::TAction_TELEPORT_ALL_TO(HouseClass * house, ObjectClass * , TriggerClass * , Cell const & )
{
	if (!Scen->Is_Valid_Waypoint(EffectLocation)) {
		return(false);
	}

	Cell const waypoint = Scen->Get_Waypoint_Cell(EffectLocation);
	int const spread = Cell_Spread_Count(CELL_SPREAD_MAX);
	int next = 0;

	for (int index = Technos.Count() - 1; index >= 0; index--) {
		TechnoClass * techno = Technos[index];
		if (techno->House != house || !techno->IsActive || techno->IsInLimbo || techno->IsInTransport || techno->Transporter != NULL) {
			continue;
		}
		if (techno->RTTI != RTTI_UNIT && techno->RTTI != RTTI_INFANTRY) {
			continue;
		}
		FootClass * foot = (FootClass *)techno;

		// The next cell this unit can enter, nearest the waypoint first. A unit that finds none, such as
		// a ship with only land around, is left where it is and the cells stay for the others.
		Cell cell = CELL_NONE;
		int probe = next;
		for (; probe < spread; probe++) {
			Cell const trycell = waypoint + Cell_Spread_Offset(probe);
			if (Map.In_Radar(trycell) && foot->Can_Enter_Cell(&Map[trycell]) == MOVE_OK) {
				cell = trycell;
				break;
			}
		}
		if (cell == CELL_NONE) {
			continue;
		}
		next = probe + 1;

		Coord dest = Coord(cell);
		if (foot->RTTI == RTTI_INFANTRY) {
			dest = Map[cell].Closest_Free_Spot(dest);
		}
		foot->Teleport_To(dest);
		foot->Per_Cell_Process(PCP_END);
	}

	Map.Flag_To_Redraw(GS_REDRAW_TACTICAL);
	return(true);
}


/// <summary>
/// Stops the sounds Play Sound Effect At started at the action's waypoint, which is how a map ends
/// the looping ambient sounds it sets out.
/// </summary>
bool TActionClass::TAction_STOP_SOUNDS_AT(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	if (Scen->Is_Valid_Waypoint(EffectLocation)) {
		Static_Sounds_Stop(Scen->Get_Waypoint_Coord(EffectLocation), STATIC_SOUND_TRIGGER);
	}
	return(true);
}


/// <summary>
/// Twirls the battlefield into white and back, as the chronoshift screen effect does. Each
/// swirl lasts the number of frames the action gives, with 45 frames of white between them. The
/// player's input is locked while the effect runs, unless it was locked already. A number of
/// frames of none or less starts nothing.
/// </summary>
/// <returns>bool; Always true.</returns>
bool TActionClass::TAction_CHRONO_SCREEN_EFFECT(HouseClass * , ObjectClass * , TriggerClass * , Cell const & )
{
	Start_Chrono_Screen_Effect(Data.Value);
	return(true);
}

#ifdef _DEBUG
/***********************************************************************************************
 * Action_From_Name -- retrieves ActionType for given name                                     *
 *                                                                                             *
 * INPUT:                                                                                      *
 *      name         name to get ActionType for                                                *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *      ActionType for given name                                                              *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *      none.                                                                                  *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   11/29/1994 BR : Created.                                                                  *
 *=============================================================================================*/
TActionType Action_From_Name (char const * name)
{
	if (name == NULL) {
		return(TACTION_NONE);
	}

	for (TActionType i = TACTION_NONE; i < TACTION_COUNT; ++i) {
		if (!stricmp(name, _ActionText[i].Name)) {
			return(i);
		}
	}

	return(TACTION_NONE);
}

/***********************************************************************************************
 * Name_From_Action -- retrieves name for ActionType                                           *
 *                                                                                             *
 * INPUT:                                                                                      *
 *      action      ActionType to get name for                                                 *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *      name of ActionType                                                                     *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *      none.                                                                                  *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   11/29/1994 BR : Created.                                                                  *
 *=============================================================================================*/
char const * Name_From_Action(TActionType action)
{
	if (action >= TACTION_COUNT) {
		MapNumbers::RangeType const * range = MapNumbers::Find(MapNumbers::PhobosActions, action);
		return(range != nullptr ? range->Name : "");
	}
	return(_ActionText[action].Name);
}
#endif

/***********************************************************************************************
 * Action_Needs -- Figures out what data an action object needs.                               *
 *                                                                                             *
 *    Use this routine to determine what extra data is needed for the specified action. This   *
 *    data will be prompted for in the scenario editor.                                        *
 *                                                                                             *
 * INPUT:   action   -- The action that is to be queried.                                      *
 *                                                                                             *
 * OUTPUT:  Returns with the data type (enumeration) needed for this action type.              *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   02/22/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
NeedType Action_Needs(TActionType action)
{
	switch (action) {
		case TACTION_1_SPECIAL:
		case TACTION_FULL_SPECIAL:
			return(NEED_SPECIAL);

		case TACTION_FIRE_SALE:
		case TACTION_WIN:
		case TACTION_LOSE:
		case TACTION_ALL_HUNT:
		case TACTION_BEGIN_PRODUCTION:
		case TACTION_AUTOCREATE:
		case TACTION_MAKE_ALLY:
		case TACTION_MAKE_ENEMY:
		case TACTION_CHANGE_HOUSE:
		case TACTION_ALL_CHANGE_HOUSE:
		case TACTION_BEGIN_AI_TRIGGERS:
		case TACTION_STOP_AI_TRIGGERS:
		case TACTION_HOUSE_DESTROY_ALL:
		case TACTION_MAKE_ALLY_ONE_WAY:
		case TACTION_MAKE_ENEMY_ONE_WAY:
			return(NEED_HOUSE);

		case TACTION_VEIN_GROWTH:
		case TACTION_TIB_GROWTH:
		case TACTION_ICE_GROWTH:
		case TACTION_BASE_BUILDING:
			return(NEED_BOOL);

		case TACTION_CREATE_TEAM:
		case TACTION_DESTROY_TEAM:
		case TACTION_REINFORCEMENTS:
		case TACTION_TALK_BUBBLE:
			return(NEED_TEAM);

		case TACTION_FLASH_TEAM:
			return(NEED_TEAM_AND_TIME);

		case TACTION_REINFORCEMENTS_SPECIAL:
			return(NEED_TEAM_AND_LOCATION);

		case TACTION_PARTICLE_ANIM:
			return(NEED_PARTICLE_AND_LOCATION);

		case TACTION_FORCE_TRIGGER:
		case TACTION_DESTROY_TRIGGER:
		case TACTION_ENABLE_TRIGGER:
		case TACTION_DISABLE_TRIGGER:
			return(NEED_TRIGGER);

		case TACTION_DZ:
		case TACTION_DAMAGE:
		case TACTION_LIGHT_SMALL:
		case TACTION_LIGHT_MEDIUM:
		case TACTION_LIGHT_LARGE:
		case TACTION_REDUCE_TIBERIUM:
		case TACTION_REVEAL_SOME:
		case TACTION_REVEAL_ZONE:
		case TACTION_REMOVE_PARTICLE_ANIM:
		case TACTION_ION_LIGHTNING_STRIKE:
		case TACTION_ION_CANNON:
		case TACTION_MULTI_MISSILE:
		case TACTION_CHEM_MISSILE:
			return(NEED_WAYPOINT);

		case TACTION_PLAY_MUSIC:
			return(NEED_THEME);

		case TACTION_PLAY_MOVIE:
		case TACTION_PLAY_INGAME_MOVIE:
			return(NEED_MOVIE);

		case TACTION_PLAY_SOUND:
		case TACTION_PLAY_SOUND_RANDOM:
			return(NEED_SOUND);

		case TACTION_PLAY_SPEECH:
			return(NEED_SPEECH);

		case TACTION_DESTROY_TAG:
			return(NEED_TAG);

		case TACTION_WAKEUP_GROUP:
		case TACTION_ADD_TIMER:
		case TACTION_SUB_TIMER:
		case TACTION_SET_TIMER:
		case TACTION_TEXT_TRIGGER:
		case TACTION_SET_AMBIENT_LIGHT:
		case TACTION_SET_AI_TRIGGER_TEAM_RATIO:
		case TACTION_SET_TEAM_AIRCRAFT_RATIO:
		case TACTION_SET_TEAM_INFANTRY_RATIO:
		case TACTION_SET_TEAM_UNIT_RATIO:
		case TACTION_SET_GROUP_ID:
		case TACTION_AUXILIARY_POWER:
		case TACTION_KILL_DRIVERS_OF:
		case TACTION_SET_EVA_VOICE:
			return(NEED_NUMBER);

		case TACTION_SET_GLOBAL:
		case TACTION_CLEAR_GLOBAL:
			return(NEED_GLOBAL);

		case TACTION_SET_LOCAL:
		case TACTION_CLEAR_LOCAL:
			return(NEED_LOCAL);

		case TACTION_PREFERRED_TARGET:
			return(NEED_QUARRY);

		case TACTION_CHANGE_ZOOM:
			return(NEED_NUMBER);

		case TACTION_RESIZE_PLAYER_VIEW:
			return(NEED_RECT);

		case TACTION_PLAY_ANIM:
			return(NEED_ANIM_AND_LOCATION);

		case TACTION_PLAY_SOUND_AT:
			return(NEED_SOUND_AND_LOCATION);

		case TACTION_DO_EXPLOSION:
			return(NEED_WEAPON_AND_LOCATION);

		case TACTION_METEOR_IMPACT:
			return(NEED_METEOR_AND_LOCATION);

		case TACTION_CENTER_VIEWPOINT:
			return(NEED_SPEED_AND_LOCATION);

		case TACTION_ION_STORM_START:
			return(NEED_NUMBER);

		case TACTION_CHANGE_SPOTLIGHT_BEHAVIOR:
			return(NEED_LIGHT_BEHAVIOR);

		case TACTION_RADAR_EVENT:
			return(NEED_EVENT_AND_LOCATION);

		case TACTION_METEOR_SHOWER:
			return(NEED_SHOWER_AND_LOCATION);

		case TACTION_SET_AMBIENT_STEP:
		case TACTION_SET_AMBIENT_RATE:
			return(NEED_FLOAT);

		case TACTION_GIVE_CREDITS:
			return(NEED_HOUSE_AND_CREDITS);

		case TACTION_CREATE_BUILDING_AT:
			return(NEED_STRUCTURE_PLACEMENT);

		case TACTION_ALL_ASSIGN_MISSION:
			return(NEED_MISSION);

		case TACTION_CHEER:
		case TACTION_DESTROY_ALL:
		case TACTION_DESTROY_ALL_BUILDINGS:
		case TACTION_DESTROY_ALL_LAND_UNITS:
		case TACTION_DESTROY_ALL_NAVAL_UNITS:
		case TACTION_MIND_CONTROL_BASE:
		case TACTION_RESTORE_MIND_CONTROLLED_BASE:
		case TACTION_RESTORE_STARTING_UNITS:
		case TACTION_RESTORE_STARTING_BUILDINGS:
			return(NEED_HOUSE);

		case TACTION_REINFORCEMENTS_CHRONO:
			return(NEED_TEAM_AND_LOCATION);

		case TACTION_RESHROUD_AT:
		case TACTION_LIGHTNING_STORM_STRIKE:
		case TACTION_IRON_CURTAIN_AT:
		case TACTION_JUMP_CAMERA:
		case TACTION_STOP_SOUNDS_AT:
		case TACTION_TELEPORT_ALL_TO:
		case TACTION_SET_PREFERRED_TARGET_CELL:
		case TACTION_CENTER_BASE_CELL_SET:
		case TACTION_SET_DEFENSIVE_TARGET_CELL:
			return(NEED_WAYPOINT);

		case TACTION_PLAY_INGAME_MOVIE_PAUSED:
			return(NEED_MOVIE);

		case TACTION_PAUSE_GAME:
		case TACTION_SET_TAB:
		case TACTION_CHRONO_SCREEN_EFFECT:
		case TACTION_BLACKOUT_RADAR:
		case TACTION_RETINT_RED:
		case TACTION_RETINT_GREEN:
		case TACTION_RETINT_BLUE:
		case TACTION_CREATE_CRATE:
			return(NEED_NUMBER);

		default:
			break;
	}
	return(NEED_NONE);
}


ClassID TActionClass::Class_ID(void) const
{
	return(ClassID_ActionClass);
}


/// <summary>
/// Lists the members this action carries.
/// </summary>
/// <param name="stream">The stream carrying the members.</param>
void TActionClass::Serialize(SaveStreamClass & stream)
{
	BASECLASS::Serialize(stream);

	stream.Serialize(HeapID);
	stream.Serialize(Next);
	stream.Serialize(Action);
	stream.Serialize(Team);
	stream.Serialize(TriggerRect);
	stream.Serialize(EffectLocation);
	stream.Serialize(Tag);
	stream.Serialize(Trigger);
	stream.Serialize_Bytes(Text, sizeof(Text));
	stream.Serialize(Extra);

	/*
	 * Which alternative of the data is live depends on the action, but every one of them
	 * is a plain scalar and none holds a pointer, so the union travels as its raw image.
	 */
	stream.Serialize_Bytes(&Data, sizeof(Data));
}


/// <summary>
/// Submits this action's state to the game CRC.
/// This routine is used by the network synchronization check, so only the data that must
/// agree between machines is folded in.
/// </summary>
/// <param name="crc">The CRC accumulator to submit this action's data to.</param>
void TActionClass::Compute_CRC(CRCEngine & crc) const
{
	BASECLASS::Compute_CRC(crc);

	if (Next != NULL) crc(Next->Fetch_ID());
	crc(Action);
	if (Team != NULL) crc(Team->Fetch_ID());
	if (Tag != NULL) crc(Tag->Fetch_ID());
	if (Trigger != NULL) crc(Trigger->Fetch_ID());
	crc((int)Data.Value);
}


/// <summary>
/// Determines what an action must be attached to.
/// This routine is used by the map editor and by the trigger logic to tell which actions
/// only make sense when the trigger is wired to an object.
/// </summary>
/// <param name="event">The action to examine.</param>
/// <returns>Returns with the attachment requirement of the action, or ATTACH_NONE if it can
/// stand on its own.</returns>
AttachType Attaches_To(TActionType event)
{
	AttachType attach = ATTACH_NONE;

	switch (event) {
		case TACTION_DESTROY_OBJECT:
		case TACTION_SELL_ATTACHED:
		case TACTION_TURN_OFF_ATTACHED:
		case TACTION_TURN_ON_ATTACHED:
		case TACTION_CHANGE_HOUSE:
		case TACTION_GO_BERZERK:
		case TACTION_SET_GROUP_ID:
		case TACTION_KILL_DRIVERS_OF:
		case TACTION_MAKE_ELITE:
		case TACTION_DELETE_OBJECT:
		case TACTION_EVICT_OCCUPIERS:
			attach = AttachType(attach | ATTACH_OBJECT);
			break;

		default:
			break;
	}
	return(attach);
}


/// <summary>
/// Fetches the coordinate of the waypoint this action refers to.
/// This routine is used by the actions that need somewhere on the map to happen at,
/// such as the missile and lighting effects.
/// </summary>
/// <returns>Returns with the coordinate of the action's waypoint.</returns>
Coord TActionClass::Waypoint_As_Coord(void)
{
	return(Scen->Get_Waypoint_Coord(Data.Value));
}
