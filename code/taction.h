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

/* $Header: /CounterStrike/TACTION.H 1     3/03/97 10:25a Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : ACTION.H                                                     *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : 11/28/95                                                     *
 *                                                                                             *
 *                  Last Update : November 28, 1995 [JLB]                                      *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#pragma once

#include "abstract.h"
#include "rect.h"
#include "types.h"

#include "anim.hh"
#include "attach.hh"
#include "blight.hh"
#include "crate.hh"
#include "dialog.hh"
#include "meteor.hh"
#include "need.hh"
#include "partsys.hh"
#include "quarry.hh"
#include "revent.hh"
#include "scrspeed.hh"
#include "super.hh"
#include "taction.hh"
#include "theme.hh"
#include "vanim.hh"
#include "voc.hh"
#include "vox.hh"
#include "voxel.hh"
#include "vq.hh"
#include "weapon.hh"


template<class T> class DynamicVectorClass;
class ObjectClass;
class SuperClass;
class TagTypeClass;
class TeamTypeClass;
class TriggerTypeClass;
class TriggerClass;


TActionType Action_From_Name(char const * name);
char const * Name_From_Action(TActionType action);
NeedType Action_Needs(TActionType action);

/*
**	This elaborates the information necessary to carry out
**	a trigger's action.
*/
class TActionClass : public AbstractClass
{
		typedef AbstractClass BASECLASS;

	public:

		/*
		 * This is the index of this action within the Actions vector, assigned as the action
		 * is created and returned by Fetch_Heap_ID.
		 */
		int HeapID;

		/*
		 * This points to the next action of the trigger this one belongs to. A trigger's
		 * actions are chained in the order they were read, and every one of them is carried
		 * out when the trigger springs.
		 */
		TActionClass * Next;

		TActionType Action;	// Action to perform.

		TeamTypeClass * Team;	// Team type pointer for this action (if needed).

		// The scenario format stores this rectangle for every action; extended actions reuse its fields.
		Rect TriggerRect;

		/*
		 * This is the waypoint the action takes effect at, for those actions that happen
		 * somewhere in particular -- a lightning strike, a reinforcement arrival, a sound
		 * effect. If -1, then no waypoint was given for this action.
		 */
		WAYPOINT EffectLocation;

		/*
		 * This points to the tag type this action names, for the actions that work upon a tag
		 * rather than upon an object. If NULL, then this action does not concern a tag.
		 */
		TagTypeClass * Tag;

		TriggerTypeClass * Trigger;	// Trigger type pointer for this action (if needed).

		/*
		 * A Yuri's Revenge map names some things in the action rather than numbering them: a
		 * CSF label, a sound, a theme, an EVA line, an object type. This is that name, as the map
		 * wrote it, or empty when the action takes a number.
		 */
		char Text[64];

		/*
		 * A second number for the actions that take one after the name, such as how many frames
		 * to flash a cameo for. The map writes it where the other actions write a waypoint.
		 */
		int Extra;

		union {
			ThemeType					Theme;		// Musical theme.
			VocType						Sound;		// Sound effect.
			VoxType						Speech;		// Speech identifier.
			HousesType					House;		// House to be affected.
			SuperWeaponType				Special;	// Special weapon ability.
			QuarryType					Quarry;		// Preferred target for attack.
			VQType						Movie;		// The movie to play.
			LightBehaviorType			LightBehavior;
			ScrollSpeedType				Speed;
			RadarEventType				RadarEvent;
			ParticleSystemType			PAnim;
			MeteorShowerType			MeteorShower;
			AnimType					Anim;
			WeaponType					Weapon;
			VoxelAnimType				VAnim;
			CrateType					Crate;
			bool						Bool;		// Boolean value.
			int							Value;
			float						Float;
		} Data;

		TActionClass(void);
		virtual ~TActionClass(void) override;

		virtual ClassID Class_ID(void) const override;

		virtual void Serialize(SaveStreamClass & stream) override;

		virtual void Compute_CRC(CRCEngine & crc) const override;
		virtual RTTIType Fetch_RTTI(void) const override {return(RTTI_ACTION);}
		virtual int Fetch_Heap_ID(void) const override {return(HeapID);};

		virtual void Detach(AbstractClass const * target, bool all=true) override;
		void Read_INI(void);
		void Build_INI_Entry(char * buffer) const;

		Coord Waypoint_As_Coord(void);

		bool operator() (HouseClass * house, ObjectClass * object, TriggerClass * trigger, Cell const & cell);

		bool operator == (TActionClass const & rvalue) const {return(memcmp(this, &rvalue, sizeof(*this)) == 0);}
		bool operator != (TActionClass const & rvalue) const {return(!(*this == rvalue));}

	private:
		bool TAction_WIN(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_LOSE(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_BEGIN_PRODUCTION(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_CREATE_TEAM(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_DESTROY_TEAM(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_ALL_HUNT(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_REINFORCEMENTS(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_DZ(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_FIRE_SALE(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_PLAY_MOVIE(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_TEXT_TRIGGER(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_DESTROY_TRIGGER(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_AUTOCREATE(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_CHANGE_HOUSE(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_ALLOWWIN(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_REVEAL_ALL(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_REVEAL_SOME(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_REVEAL_ZONE(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_PLAY_SOUND(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_PLAY_MUSIC(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_PLAY_SPEECH(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_FORCE_TRIGGER(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_START_TIMER(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_STOP_TIMER(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_ADD_TIMER(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_SUB_TIMER(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_SET_TIMER(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_SET_GLOBAL(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_CLEAR_GLOBAL(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_BASE_BUILDING(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_CREEP_SHADOW(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_DESTROY_OBJECT(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_1_SPECIAL(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_FULL_SPECIAL(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_PREFERRED_TARGET(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_ALL_CHANGE_HOUSE(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_MAKE_ALLY(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_MAKE_ENEMY(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_CHANGE_ZOOM(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_RESIZE_PLAYER_VIEW(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_PLAY_ANIM(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_DO_EXPLOSION(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_METEOR_IMPACT(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_ION_STORM_START(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_ION_STORM_STOP(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_LOCK_INPUT(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_UNLOCK_INPUT(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_CENTER_VIEWPOINT(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_ZOOM_IN(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_ZOOM_OUT(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_RESHROUD(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_CHANGE_SPOTLIGHT_BEHAVIOR(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_ENABLE_TRIGGER(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_DISABLE_TRIGGER(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_RADAR_EVENT(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_SET_LOCAL(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_CLEAR_LOCAL(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_METEOR_SHOWER(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_REDUCE_TIBERIUM(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_SELL_ATTACHED(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_TURN_OFF_ATTACHED(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_TURN_ON_ATTACHED(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_DAMAGE(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_LIGHT_SMALL(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_LIGHT_MEDIUM(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_LIGHT_LARGE(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_ANNOUNCE_WIN(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_ANNOUNCE_LOSE(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_FORCE_END(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_DESTROY_TAG(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_SET_AMBIENT_STEP(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_SET_AMBIENT_RATE(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_SET_AMBIENT_LIGHT(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_BEGIN_AI_TRIGGERS(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_STOP_AI_TRIGGERS(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_SET_AI_TRIGGER_TEAM_RATIO(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_SET_TEAM_AIRCRAFT_RATIO(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_SET_TEAM_INFANTRY_RATIO(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_SET_TEAM_UNIT_RATIO(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_REINFORCEMENTS_SPECIAL(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_WAKEUP_SELF(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_WAKEUP_ALL_SLEEP(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_WAKEUP_ALL_HARMLESS(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_WAKEUP_GROUP(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_VEIN_GROWTH(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_TIB_GROWTH(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_ICE_GROWTH(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_PARTICLE_ANIM(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_REMOVE_PARTICLE_ANIM(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_ION_LIGHTNING_STRIKE(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_GO_BERZERK(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_ACTIVATE_FIRESTORM(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_DEACTIVATE_FIRESTORM(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_ION_CANNON(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_MULTI_MISSILE(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_CHEM_MISSILE(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_TOGGLE_TRAIN_CARGO(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_PLAY_SOUND_RANDOM(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_PLAY_SOUND_AT(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_PLAY_INGAME_MOVIE(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_FLASH_TEAM(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_AUXILIARY_POWER(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_KILL_DRIVERS_OF(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_SET_EVA_VOICE(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_DISABLE_SPEECH(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_ENABLE_SPEECH(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_SET_GROUP_ID(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_TALK_BUBBLE(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_GIVE_CREDITS(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_ENABLE_SHORT_GAME(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_DISABLE_SHORT_GAME(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_CREATE_BUILDING_AT(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_HOUSE_DESTROY_ALL(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_MAKE_ELITE(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_ENABLE_ALLY_REVEAL(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_DISABLE_ALLY_REVEAL(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_CREATE_AUTOSAVE(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_DELETE_OBJECT(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_ALL_ASSIGN_MISSION(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_MAKE_ALLY_ONE_WAY(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_MAKE_ENEMY_ONE_WAY(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_CHEER(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_DESTROY_ALL(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_DESTROY_ALL_BUILDINGS(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_DESTROY_ALL_LAND_UNITS(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_DESTROY_ALL_NAVAL_UNITS(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_CREATE_BUILDING(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_JUMP_CAMERA(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_JUMP_CAMERA_HOME(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		HouseClass * Named_House(TriggerClass const * trig) const;
		bool TAction_SET_DEFENSIVE_TARGET_CELL(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_CLEAR_DEFENSIVE_TARGET_CELL(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_PAUSE_GAME(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_RESTORE_STARTING_UNITS(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_MIND_CONTROL_BASE(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_RESTORE_MIND_CONTROLLED_BASE(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_IRON_CURTAIN_AT(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_LIGHTNING_STORM_STRIKE(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_RETINT_RED(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_RETINT_GREEN(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_RETINT_BLUE(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_SET_TECH_LEVEL(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_CREATE_CRATE(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_REINFORCEMENTS_CHRONO(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_EVICT_OCCUPIERS(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_SET_TAB(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_FLASH_CAMEO(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_CLEAR_SMUDGES(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_FLASH_BUILDINGS(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_BLACKOUT_RADAR(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_SET_SUPER_CHARGE(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_SUPER_SET_RECHARGE_TIME(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_SUPER_RESET_RECHARGE_TIME(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_SUPER_RESET(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		SuperClass * Super_Of_House(HouseClass * house) const;
		bool TAction_SET_PREFERRED_TARGET_CELL(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_CLEAR_PREFERRED_TARGET_CELL(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_CENTER_BASE_CELL_SET(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_CENTER_BASE_CELL_CLEAR(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_TIMER_TEXT(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_RESHROUD_AT(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_RESTORE_STARTING_BUILDINGS(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_TELEPORT_ALL_TO(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_STOP_SOUNDS_AT(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
		bool TAction_CHRONO_SCREEN_EFFECT(HouseClass * house, ObjectClass * object, TriggerClass * trig, Cell const & cell);
};

AttachType Attaches_To(TActionType event);
void Show_Trigger_Text(char const * message);

extern DynamicVectorClass<TActionClass *> Actions;
