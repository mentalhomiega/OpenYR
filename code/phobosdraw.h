/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), src/Ext/Techno/Hooks.Misc.cpp,
// src/Ext/Techno/Hooks.Pips.cpp and src/Ext/Techno/Body.Visuals.cpp, GPL-3.0-only.
#pragma once

#include "keytable.h"
#include "objectdisplayrules.h"
#include "phobosdrawrules.h"

#include <optional>
#include <vector>

class ConvertClass;
class FootClass;
class HouseClass;
class LocomotionClass;
class ShapeSet;
class TechnoClass;
class TechnoTypeClass;
class UnitClass;
class UnitTypeClass;


// The keys for the picture of an object that Phobos adds to its own section in the rules.
struct TechnoDrawKeys
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("NotHuman.RandomDeathSequence", self.IsDeathRandom);
		visit("Wake", self.Wake);
		visit("Wake.Grapple", self.GrappleWake);
		visit("Wake.Sinking", self.SinkingWake);
		visit("MakesWake", self.MakesWake);
		visit("AmmoPipFrame", self.AmmoPipFrame);
		visit("EmptyAmmoPipFrame", self.EmptyAmmoPipFrame);
		visit("AmmoPipWrapStartFrame", self.AmmoPipWrapFrame);
		visit("AmmoPipSize", self.AmmoPipSize);
		visit("AmmoPipOffset", self.AmmoPipOffset);
		visit("ShowSpawnsPips", self.IsShowingSpawnPips);
		visit("SpawnsPipFrame", self.SpawnPipFrame);
		visit("EmptySpawnsPipFrame", self.EmptySpawnPipFrame);
		visit("SpawnsPipSize", self.SpawnPipSize);
		visit("SpawnsPipOffset", self.SpawnPipOffset);
		visit("AirstrikeLineColor", self.AirstrikeLineColor);
		visit("LaserTargetColor", self.LaserTargetColor);
		visit("OreGathering.Anims", self.GatherAnims);
		visit("OreGathering.FramesPerDir", self.GatherFrames);
		visit("OreGathering.Tiberiums", self.GatherTiberiums);
		visit("WaterImage.ConditionYellow", self.YellowWaterImage);
		visit("WaterImage.ConditionRed", self.RedWaterImage);
		visit("JumpjetTilt", self.IsJumpjetTilted);
		visit("JumpjetTilt.ForwardAccelFactor", self.TiltForwardAccel);
		visit("JumpjetTilt.ForwardSpeedFactor", self.TiltForwardSpeed);
		visit("JumpjetTilt.SidewaysRotationFactor", self.TiltSidewaysRotation);
		visit("JumpjetTilt.SidewaysSpeedFactor", self.TiltSidewaysSpeed);
		visit("ShadowSizeCharacteristicHeight", self.ShadowHeight);
	}

	std::optional<bool> IsDeathRandom;
	KeyTable::Named<AnimTypeClass> Wake;
	KeyTable::Named<AnimTypeClass> GrappleWake;
	KeyTable::Named<AnimTypeClass> SinkingWake;
	std::optional<bool> MakesWake;
	int AmmoPipFrame = 13;
	// Below zero an ammunition pip that is used up is not drawn.
	int EmptyAmmoPipFrame = -1;
	int AmmoPipWrapFrame = 14;
	std::optional<TPoint2D<int>> AmmoPipSize;
	TPoint2D<int> AmmoPipOffset = TPoint2D<int>(0, 0);
	bool IsShowingSpawnPips = true;
	int SpawnPipFrame = 1;
	int EmptySpawnPipFrame = 0;
	std::optional<TPoint2D<int>> SpawnPipSize;
	TPoint2D<int> SpawnPipOffset = TPoint2D<int>(0, 0);
	std::optional<RGBClass> AirstrikeLineColor;
	std::optional<int> LaserTargetColor;
	// The sparkles of a harvester, a picture and a number of frames for each kind of Tiberium listed.
	TypeList<AnimTypeClass const *> GatherAnims;
	std::vector<int> GatherFrames;
	std::vector<int> GatherTiberiums;
	UnitTypeClass const * YellowWaterImage = nullptr;
	UnitTypeClass const * RedWaterImage = nullptr;
	std::optional<bool> IsJumpjetTilted;
	std::optional<double> TiltForwardAccel;
	std::optional<double> TiltForwardSpeed;
	std::optional<double> TiltSidewaysRotation;
	std::optional<double> TiltSidewaysSpeed;
	// The height in leptons at which the shadow has the scale AirShadowBaseScale.
	std::optional<int> ShadowHeight;
};


// The turrets and barrels a voxel vehicle has beside its own. The offsets are in leptons, those of a barrel to its left.
struct ExtraTurretKeys
{
	void Read(CCINIClass const & ini, char const * section, char const * key);

	template<class S>
	void Serialize(S & stream)
	{
		stream.Serialize(Turrets);
		stream.Serialize(Barrels);
		stream.Serialize(BurstPerTurret);
	}

	void Compute_CRC(CRCEngine & crc) const;
	bool Is_Any(void) const {return(!Turrets.empty() || !Barrels.empty());}

	std::vector<TPoint3D<int>> Turrets;
	std::vector<int> Barrels;
	// The shots each turret fires before the next one takes over, or zero to fire from the vehicle's own alone.
	int BurstPerTurret = 0;
};


// Those it adds to the object's section in the art file.
struct TechnoDrawArtKeys
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("OnlyUseLandSequences", self.IsOnlyLandSequences);
		visit("SecondaryFireSequenceLandOnly", self.IsSecondaryFireLandOnly);
		visit("FireUp", self.FireUp);
		visit("FireUp.ResetInRetarget", self.IsFireUpReset);
		visit("BarrelOverTurret", self.IsBarrelOver);
		visit("BarrelOffset", self.BarrelOffset);
		visit("ExtraTurretCount", self.Extra);
		visit("TurretShadow", self.IsTurretShadowed);
		visit("ShadowIndices", self.ShadowLayers);
		visit("ShadowIndices.Frame", self.ShadowLayerFrames);
		visit("ShadowIndex.Frame", self.ShadowFrame);
	}

	bool Is_Shadow_Keyed(void) const {return(!ShadowLayers.empty() || ShadowFrame != 0 || IsTurretShadowed.has_value());}

	std::optional<bool> IsOnlyLandSequences;
	std::optional<bool> IsSecondaryFireLandOnly;
	// The frame of its firing sequence on which a vehicle without a turret and with a shape fires, below zero for the first.
	int FireUp = -1;
	bool IsFireUpReset = true;
	// By the facing of the turret when it is not set.
	std::optional<bool> IsBarrelOver;
	int BarrelOffset = 0;
	ExtraTurretKeys Extra;
	std::optional<bool> IsTurretShadowed;
	// The parts of the body that cast the shadow in place of ShadowIndex, and the frame of each; below zero is the frame shown.
	std::vector<int> ShadowLayers;
	std::vector<int> ShadowLayerFrames;
	int ShadowFrame = 0;
};


// The values in [General] for the types without their own.
struct DrawGeneralKeys
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("NotHuman.RandomDeathSequence", self.IsDeathRandom);
		visit("OnlyUseLandSequences", self.IsOnlyLandSequences);
		visit("SecondaryFireSequenceLandOnly", self.IsSecondaryFireLandOnly);
		visit("DisguiseBlinkingVisibility", self.DisguiseBlinkHouses);
	}

	bool IsDeathRandom = false;
	bool IsOnlyLandSequences = false;
	// Phobos changes this without a key, so it follows Are_Phobos_Rules when it is not set.
	std::optional<bool> IsSecondaryFireLandOnly;
	// The houses that see a disguised object blink between its disguise and itself: the owner when it is not set.
	KeyTable::MaybeHouses DisguiseBlinkHouses;
};


// The values in [AudioVisual].
struct DrawVisualKeys
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("WalkLocomotorMakesWake", self.IsWalkWake);
		visit("DriveLocomotorMakesWake", self.IsDriveWake);
		// Phobos documents the names with Locomotor and reads those with LocomotionClass, so both count.
		visit("HoverLocomotionClassMakesWake", self.IsHoverWake);
		visit("HoverLocomotorMakesWake", self.IsHoverWake);
		visit("ShipLocomotionClassMakesWake", self.IsShipWake);
		visit("ShipLocomotorMakesWake", self.IsShipWake);
		visit("Pips.Generic.Size", self.PipSize);
		visit("Pips.Generic.Buildings.Size", self.StructurePipSize);
		visit("Pips.Ammo.Size", self.AmmoPipSize);
		visit("Pips.Ammo.Buildings.Size", self.StructureAmmoPipSize);
		visit("Pips.Tiberiums.EmptyFrame", self.EmptyTiberiumPipFrame);
		visit("Pips.Tiberiums.Frames", self.TiberiumPipFrames);
		visit("Pips.Tiberiums.DisplayOrder", self.TiberiumPipOrder);
		visit("Pips.Tiberiums.WeedFrame", self.WeedPipFrame);
		visit("Pips.Tiberiums.WeedEmptyFrame", self.EmptyWeedPipFrame);
		visit("AirstrikeLineColor", self.AirstrikeLineColor);
		visit("JumpjetTilt", self.IsJumpjetTilted);
		visit("JumpjetTilt.ForwardAccelFactor", self.TiltForwardAccel);
		visit("JumpjetTilt.ForwardSpeedFactor", self.TiltForwardSpeed);
		visit("JumpjetTilt.SidewaysRotationFactor", self.TiltSidewaysRotation);
		visit("JumpjetTilt.SidewaysSpeedFactor", self.TiltSidewaysSpeed);
		visit("AirShadowBaseScale", self.AirShadowScale);
		visit("HeightShadowScaling", self.IsShadowScaledByHeight);
		visit("HeightShadowScaling.MinScale", self.LeastShadowScale);
		visit("DrawTurretShadow", self.IsTurretShadowed);
		visit("DrawInsignia.OnlyOnSelected", self.IsInsigniaForSelected);
		visit("DrawInsignia.AdjustPos.Infantry", self.InfantryInsigniaOffset);
		visit("DrawInsignia.AdjustPos.Buildings", self.BuildingInsigniaOffset);
		visit("DrawInsignia.AdjustPos.Units", self.UnitInsigniaOffset);
		visit("DrawInsignia.AdjustPos.BuildingsAnchor", self.BuildingInsigniaCorner);
		visit("DrawInsignia.UsePixelSelectionBracketDelta", self.IsInsigniaUsingBracketDelta);
	}

	static constexpr unsigned NO_CORNER = ~0u;
	static constexpr PhobosRules::FlagName CORNER_NAMES[] = {
		{"none", NO_CORNER}, {"top", ObjectDisplayRules::CORNER_TOP}, {"lefttop", ObjectDisplayRules::CORNER_LEFT_TOP},
		{"leftbottom", ObjectDisplayRules::CORNER_LEFT_BOTTOM}, {"bottom", ObjectDisplayRules::CORNER_BOTTOM},
		{"rightbottom", ObjectDisplayRules::CORNER_RIGHT_BOTTOM}, {"righttop", ObjectDisplayRules::CORNER_RIGHT_TOP}
	};

	bool IsWalkWake = false;
	bool IsDriveWake = true;
	bool IsHoverWake = true;
	bool IsShipWake = true;

	// The step from one pip of a row to the next.
	TPoint2D<int> PipSize = TPoint2D<int>(4, 0);
	TPoint2D<int> StructurePipSize = TPoint2D<int>(4, 2);
	TPoint2D<int> AmmoPipSize = TPoint2D<int>(4, 0);
	TPoint2D<int> StructureAmmoPipSize = TPoint2D<int>(4, 2);

	int EmptyTiberiumPipFrame = 0;
	std::vector<int> TiberiumPipFrames;
	std::vector<int> TiberiumPipOrder;
	// Phobos gives a weed eater a row of its own without a key, so these follow Are_Phobos_Rules when they are not set.
	std::optional<int> WeedPipFrame;
	std::optional<int> EmptyWeedPipFrame;

	RGBClass AirstrikeLineColor = RGBClass(255, 0, 0);

	bool IsJumpjetTilted = false;
	double TiltForwardAccel = 1.0;
	double TiltForwardSpeed = 1.0;
	double TiltSidewaysRotation = 1.0;
	double TiltSidewaysSpeed = 1.0;

	// Phobos scales the shadow of a ConsideredAircraft object by a half without a key, so this follows Are_Phobos_Rules when it is not set.
	std::optional<double> AirShadowScale;
	bool IsShadowScaledByHeight = false;
	double LeastShadowScale = 0.0;
	bool IsTurretShadowed = false;

	bool IsInsigniaForSelected = false;
	TPoint2D<int> InfantryInsigniaOffset = TPoint2D<int>(5, 2);
	TPoint2D<int> BuildingInsigniaOffset = TPoint2D<int>(10, 6);
	TPoint2D<int> UnitInsigniaOffset = TPoint2D<int>(10, 6);
	KeyTable::Choice<CORNER_NAMES> BuildingInsigniaCorner;
	bool IsInsigniaUsingBracketDelta = false;
};


enum WakeKind {
	WAKE_MOVING,
	WAKE_GRAPPLE,
	WAKE_SINKING,
};

// The wake animation of a type, NULL for none.
AnimTypeClass const * Wake_Of(TechnoTypeClass const & type, WakeKind kind);

// Leaves the wake of a moving object at a coordinate on every tenth frame while it is on water and its locomotor makes one.
void Leave_Moving_Wake(LocomotionClass & locomotor, FootClass const & foot, Coord const & where);

// The death sequence of a NotHuman soldier from 1 to 5. The warhead's choice goes first; 0 is none.
int Not_Human_Death(TechnoTypeClass const & type, int of_warhead);

bool Is_Only_Using_Land_Sequences(TechnoTypeClass const & type);
bool Is_Secondary_Fire_For_Land(TechnoTypeClass const & type);

// The color of the line an airstrike designator draws to its target.
RGBClass Airstrike_Line_Color(TechnoTypeClass const & type);

// The picture of the sparkles of a harvester, or false for that of the game.
struct GatherPicture
{
	ShapeSet const * Shapes = NULL;
	ConvertClass * Drawer = NULL;
	int Frames = 15;
};
bool Find_Gather_Picture(UnitClass const & unit, GatherPicture & picture);

// How far a flying jumpjet vehicle leans, in steps of a 128th of a circle: forwards by its speed and sideways by its turn.
struct JumpjetLean
{
	int Forwards = 0;
	int Sideways = 0;
};
JumpjetLean Jumpjet_Lean(FootClass const & foot, double speed, double accel, int turn);

// The share of its size the shadow of an object in the air has. Is_changing is set when it changes with the height.
double Air_Shadow_Scale(FootClass const & foot, TechnoTypeClass const & image, int height, bool & is_changing);

// The type a damaged vehicle is drawn as, or NULL for its own.
UnitTypeClass const * Damaged_Vehicle_Image(UnitClass const & unit);

// The step from one pip of the object's row to the next.
Point2D Pip_Step(TechnoClass const & object);

// The frames of the row of pips for the ore or the weeds the object holds.
std::vector<int> Tiberium_Pip_Frames(TechnoClass const & object, int count);

// Draws a pip, or notes it instead while an autotest step asks for the pips of an object.
struct PipDrawn
{
	int Frame;
	Point2D At;
};
extern std::vector<PipDrawn> * PipsNoted;
void Draw_Pip(ShapeSet const * shapes, int frame, Point2D const & at, Rect const & rect);

// Where the rank insignia of an object stands, from the point of the object on the screen.
Point2D Insignia_Place(TechnoClass const & object);
bool Is_Insignia_Wanted(TechnoClass const & object);

// Whether the local player sees the disguised objects of the house blink, and whether it follows Phobos altogether there.
bool Is_Disguise_Blinking_To_Player(HouseClass const & owner);
bool Is_Disguise_By_Phobos(void);
