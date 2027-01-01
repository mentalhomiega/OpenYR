/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.

#pragma once

#include "classid.h"
#include "phobosbanner.h"
#include "phobosinsignia.h"
#include "nettiming.h"
#include "mission.hh"

#include <array>
#include <optional>
#include <string>
#include <vector>

class CCINIClass;
class SaveStreamClass;
class TechnoTypeClass;


/*
 * The keys of [General], [AudioVisual], [CombatDamage] and [CrateRules] that Phobos adds for the computer player's teams,
 * structures, crates and other parts that no object type owns. Every default keeps the game as it is without the key.
 */
struct PhobosGeneralKeys
{
	void Read(CCINIClass const & ini);
	void Serialize(SaveStreamClass & stream);

	// Which players TeamDelays.Count<n> counts.
	enum TeamDelayKind : int {
		TEAM_DELAY_STARTING_POINT,	// The start positions of the map.
		TEAM_DELAY_PLAYER_COUNT,
		TEAM_DELAY_ALLIES,
		TEAM_DELAY_ENEMIES,
		TEAM_DELAY_ALIVE_COUNT,
		TEAM_DELAY_ALIVE_ALLIES,
		TEAM_DELAY_ALIVE_ENEMIES,
		TEAM_DELAY_NONE,
	};
	static constexpr int TEAM_DELAY_COUNTS = 8;

	struct TeamDelayType
	{
		std::array<int, 3> Frames = {};		// By the computer player's difficulty, as TeamDelays.

		template<typename S>
		void Serialize(S & stream)
		{
			for (int & frames : Frames) {
				stream.Serialize(frames);
			}
		}
	};

	TeamDelayKind TeamDelaysCounted = TEAM_DELAY_STARTING_POINT;
	std::array<TeamDelayType, TEAM_DELAY_COUNTS> TeamDelays;

	// The frames between two teams when this many players are counted, or 0 to keep TeamDelays.
	int Team_Delay(int players, int difficulty) const;

	// SetRecruitableOnLiberate: above 0 a unit that leaves a team may join another one, 0 it may not, below 0 it stays as it is.
	int RecruitableOnLiberate = -1;

	// The superweapons with which a computer player's team chronoshifts, or empty for those of the house.
	std::string AIChronoSphere;
	std::string AIChronoWarp;

	// AllowDeployControlledMCV: may a construction vehicle or yard under mind control deploy and pack up?
	bool IsControlledMCVDeployAllowed = false;

	// Crates: may they land on water, how many vehicles a house may have before a vehicle crate turns into money (no limit below
	// 0), and how much money a player without a base needs for a crate to become a construction vehicle.
	bool IsCrateOnlyOnLand = false;
	int UnitCrateVehicleCap = 50;
	int FreeMCVCredits = 1500;

	// Storage.TiberiumIndex: the ore type as which a refinery with Refinery.UseStorage stores every ore, or -1 for its own.
	int StorageTiberium = -1;

	// The KeepAlive of the types that set none and are neither Insignificant nor DontScore.
	bool IsInfantryKeepAlive = false;
	bool IsUnitKeepAlive = false;
	bool IsAircraftKeepAlive = false;
	bool IsBuildingKeepAlive = true;
	bool IsDefenseKeepAlive = true;
	bool IsKeepAliveSet = false;
	bool Is_Kept_Alive_By(TechnoTypeClass const & type) const;

	// What a computer player does when it is finished: AIFireSale after AIFireSaleDelay frames, and AIAllToHunt.
	bool IsAIFireSale = true;
	int AIFireSaleDelay = 0;
	bool IsAIAllToHunt = true;

	// GatherWhenMCVDeploy: do the units of a computer player gather at the base when its construction vehicle deploys?
	bool IsGatheringOnDeploy = true;

	// The beacon keys: beacons in a game without other players, and the oldest beacon making room for a fourth one.
	bool IsBeaconInSinglePlayer = false;
	bool IsEarliestBeaconRemoved = false;

	// The keys of [CombatDamage].
	int AdjacentWallDamage = 200;
	bool IsScatterPrevented = false;			// Warhead.PreventScatter
	bool IsControlledInsignificantTarget = true;	// AutoTarget.InsignificantWhenMindControlled
	bool IsBerzerkOnAllies = false;
	MissionType BerzerkMission = MISSION_HUNT;

	// How much of the light that a map adds with height an aircraft and a jumpjet take. Without the key, and without the rules of
	// Ares that come with Phobos, each keeps the original's reckoning.
	std::optional<double> AircraftLevelLight;
	std::optional<double> JumpjetLevelLight;

	// The sparkle over a chronoshifted object: the frames between two, and where a structure shows it.
	enum SparklePlaceType : int {
		SPARKLE_NONE = 0,
		SPARKLE_BUILDING = 1,
		SPARKLE_OCCUPANTS = 2,
		SPARKLE_OCCUPANT_SLOTS = 4,
		SPARKLE_ALL = 7,
	};
	int ChronoSparkleDelay = 24;
	int ChronoSparklePlaces = SPARKLE_OCCUPANT_SLOTS;

	// The color scheme, by name, of an animation with AltPalette that belongs to nobody. Empty for the first one.
	std::string AnimRemapScheme;

	// The index of the color scheme with that name, shaded for the light of the map or not, or the fallback without the name.
	static int Scheme_Index(char const * name, bool is_shaded, int fallback);

	// Extra brightness of an object under the Iron Curtain or a Force Shield, 1000 for normal light.
	int IronCurtainExtraLight = 0;
	int ForceShieldExtraLight = 0;

	// IvanBombAttachToCenter: is a bomb at the middle of what carries it?
	bool IsBombAtCenter = false;

	// PoseDir for an aircraft that leaves its factory and for one that lands in the field, of 256 directions.
	std::optional<int> PoseDirProduction;
	std::optional<int> PoseDirField;

	// NoWobbles and Crash of [JumpjetControls], the defaults of the types.
	bool IsJumpjetNoWobbles = false;
	double JumpjetCrash = 5;

	// ColorAddUse8BitRGB: does [ColorAdd] count red, green and blue to 255, and not to 31 and 63?
	bool IsColorAdd8Bit = false;

	// FixRepairStepCost: is the number of steps in the price of a repair a fraction?
	bool IsRepairCostExact = false;

	// Temporal.KillPoweredAnim: do the powered animations of a structure go while a temporal weapon holds it?
	bool IsPoweredAnimKilled = true;

	// Anim.ShouldUseCellDrawer, for the animation types that do not say.
	bool IsCellDrawerUsed = true;

	// VoxelLightSource: the direction from which voxels are lit, in the world, and UseFixedVoxelLighting: does the highlight follow
	// that light alone, and not the viewer?
	std::optional<std::array<float, 3>> VoxelLight;
	bool IsVoxelLightFixed = false;
	void Apply_Voxel_Light(void) const;

	// ArtImageSwap: does Image in the art section of a soldier, vehicle or aircraft name the file of its picture? Read before the types.
	bool IsArtImageSwapped = false;
	void Read_Before_Types(CCINIClass const & ini);

	// Notes whether an INI makes the rules Phobos rules (Are_Phobos_Rules). It comes before everything that asks.
	void Read_Kind(CCINIClass const & ini);
	bool IsPhobos(void) const {return(PhobosChoice >= 0 ? PhobosChoice != 0 : HasPhobosLists);}
	bool HasPhobosLists = false;
	int PhobosChoice = -1;			// PhobosRules, or -1 when no file sets it.

	// SaveVariablesOnScenarioEnd: are the variables of a map written to files when it ends?
	bool IsVariablesSavedAtEnd = false;

	// CustomGS: the speed numbers that the frames of a game without other players take turns in, for each game speed from 0 for
	// the fastest. Every so many frames one has the changed speed and the others the default one. An interval below 1 has none.
	struct CustomSpeedType
	{
		int Interval = -1;
		int Changed = -1;
		int Default = -1;

		template<typename S>
		void Serialize(S & stream)
		{
			stream.Serialize(Interval);
			stream.Serialize(Changed);
			stream.Serialize(Default);
		}
	};
	static constexpr int GAME_SPEEDS = 7;
	bool IsCustomSpeed = false;
	std::array<CustomSpeedType, GAME_SPEEDS> CustomSpeeds;

	// The length of a frame at a game speed with CustomGS, and that of an average frame.
	NetTiming::FramePeriod Custom_Frame_Period(int speed, int frame) const;
	NetTiming::FramePeriod Custom_Average_Period(int speed) const;

	// The types of [InsigniaTypes]. Each object type copies what it uses as it is read, so they need no saving.
	std::vector<InsigniaTypeEntry> InsigniaTypes;

	// The types of [BannerTypes].
	std::vector<PhobosBannerType> BannerTypes;
};


// Reads the kind of TeamDelays.DynamicType. An unknown word keeps the fallback.
PhobosGeneralKeys::TeamDelayKind Team_Delay_Kind_From_Name(char const * text, PhobosGeneralKeys::TeamDelayKind fallback);

// Reads the list of ChronoSparkleBuildingDisplayPositions. A list with an unknown word, or an empty one, keeps the fallback.
int Sparkle_Places_From_Names(char const * text, int fallback);

// The locomotor that the Locomotor key of a type or a warhead names with one of the words of Phobos, such as Drive or Jumpjet. Any
// other text, a class identifier included, gives the fallback.
ClassID Locomotor_By_Name(CCINIClass const & ini, char const * section, ClassID const & fallback);


// Whether the rules are written for Phobos: PhobosRules says so, or they declare one of the lists of types that only Phobos has. What
// Phobos changes without a key of its own happens only then, so a mod for Ares alone keeps the behaviour of Ares.
bool Are_Phobos_Rules(void);
