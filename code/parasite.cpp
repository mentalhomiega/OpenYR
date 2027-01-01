/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "tracker.h"
#include "always.h"

#include "parasite.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "_map.h"
#include "_rules.h"
#include "anim.h"
#include "animtype.h"
#include "cell.h"
#include "ccrand.h"
#include "coord.h"
#include "face.h"
#include "foot.h"
#include "gmmath.h"
#include "globals.h"
#include "house.h"
#include "partsys.h"
#include "phobostarget.h"
#include "rules.h"
#include "savestream.h"
#include "techno.h"
#include "techtype.h"
#include "warhead.h"
#include "weapon.h"


namespace {

// The grapple's constants as gamemd.exe holds them (ParasiteClass::UpdateSquid, 0x6297F0).
constexpr double Squid_Turn_Per_Facing = 9.587672516830327e-05;
constexpr double Squid_Shake_Step = 0.3141592653589793;
constexpr double Squid_Shake_Limit = 0.7853981852531433;
constexpr double Squid_Splash_Spread = 128.0;
constexpr double Squid_Splash_Reach = 64.0;

// The radians per facing step that a bite's roll turns by (ParasiteClass::Update, 0x629FD0; TechnoClass::vt_entry_3D8, 0x70B280).
constexpr double Bite_Turn_Per_Facing = -9.587672516830327e-05;

// The parasites whose grapple holds an animation. A removed animation checks only these, not every techno.
std::vector<ParasiteClass *> GrappleHolders;


/// <summary>
/// Returns the victim's turn in radians from facing 0x3FFF, the angle the grapple's splashes and wakes rotate by.
/// </summary>
double Squid_Victim_Turn(TechnoClass const * victim)
{
	return((victim->PrimaryFacing.Current().Facing - 0x3FFF) * Squid_Turn_Per_Facing);
}


/// <summary>
/// Returns the point side leptons across and ahead leptons forward of where, turned by turn radians. Each axis truncates as the engine does.
/// </summary>
Coord Squid_Offset(Coord const & where, double turn, double side, double ahead)
{
	double const cosine = Gamemd_Cosine(turn);
	double const sine = Gamemd_Sine(turn);
	return(Coord(where.X + (int)(side * cosine - ahead * sine), where.Y + (int)(side * sine + ahead * cosine), where.Z));
}


/// <summary>
/// Sets the paralysis timer of a foot to frames. A null techno or one that is not a foot is left alone.
/// </summary>
void Set_Paralysis(TechnoClass * techno, int frames)
{
	if (techno != nullptr && techno->Is_Foot()) {
		((FootClass *)techno)->ParalysisTimer = frames;
	}
}


/// <summary>
/// Unlimbos the unit at the coordinate with ScenarioInit raised, and returns whether it was placed.
/// </summary>
bool Return_To_Map(TechnoClass * unit, Coord const & at, Dir256 facing)
{
	ScenarioInitScope const scope;
	return(unit->Unlimbo(at, facing));
}


/// <summary>
/// Is ground water, beach or rock with no bridge spanning bridge_cell? A parasite that is not naval cannot come out
/// there (ParasiteClass::CanExistOnVictimCell, 0x62AB40). Low bridge overlays count, except the last two of each set.
/// </summary>
bool Is_Bridgeless_Ground(CellClass const & ground, CellClass const & bridge_cell)
{
	LandType const land = ground.Land_Type();
	if (land != LAND_WATER && land != LAND_BEACH && land != LAND_ROCK) {
		return(false);
	}
	int const overlay = bridge_cell.Overlay;
	bool const low_bridge = (overlay >= OVERLAY_LOWBRIDGE_01 && overlay <= OVERLAY_LOWBRIDGE_26)
		|| (overlay >= OVERLAY_CONCRETE_BRIDGE_FIRST && overlay < OVERLAY_CONCRETE_BRIDGE_END1);
	return(!bridge_cell.IsUnderBridge && !low_bridge);
}


/// <summary>
/// Returns the point a bite rolls its victim from, side leptons from the victim's center. The point lies a quarter turn from the facing, so the roll tilts the victim sideways.
/// </summary>
Coord Bite_Jolt_Point(Coord const & where, short facing, int side)
{
	// gamemd subtracts the facing bias twice, and the first subtraction wraps in 16 bits.
	short const turned = (short)(facing - 0x3FFF);
	double const turn = (double)(turned - 0x3FFF) * Bite_Turn_Per_Facing;
	double const offset = side;
	return(Coord((int)(where.X + offset * Gamemd_Cosine(turn)), (int)(where.Y - offset * Gamemd_Sine(turn)), where.Z));
}

}


ParasiteClass::ParasiteClass(TechnoClass * owner) :
	Owner(owner),
	Victim(nullptr),
	DamageFrame(0),
	SuppressedUntil(0),
	IsReselect(false),
	GrappleAnim(nullptr),
	GrappleState(GrappleStage::Start),
	GrappleAnimFrame(0),
	GrappleAnimDelay(0)
{
}


ParasiteClass::~ParasiteClass(void)
{
	if (GrappleAnim != nullptr) {
		Set_Grapple_Anim(nullptr);
	}
}


/// <summary>
/// Sets the grapple animation and keeps the grapple holder list in step with it. A parasite is
/// on that list exactly while it holds an animation.
/// </summary>
void ParasiteClass::Set_Grapple_Anim(AnimClass * anim)
{
	GrappleAnim = anim;
	auto const found = std::find(GrappleHolders.begin(), GrappleHolders.end(), this);
	if (anim != nullptr && found == GrappleHolders.end()) {
		GrappleHolders.push_back(this);
	} else if (anim == nullptr && found != GrappleHolders.end()) {
		GrappleHolders.erase(found);
	}
}


/// <summary>
/// Can the parasite get into the target (ParasiteClass::CanInfect, 0x62A8E0)? Only a vehicle,
/// soldier or aircraft on the map, alive, of a Parasiteable type, not in a bunker, with no
/// parasite already inside it. A naval parasite also needs the target in water.
/// </summary>
bool ParasiteClass::Can_Infect(TechnoClass const * target) const
{
	if (target == nullptr || !target->Is_Foot() || target->IsInLimbo || !target->IsActive || target->Strength <= 0) {
		return(false);
	}
	if (target->ParasiteEatingMe != nullptr || !target->TClass->IsParasiteable || target->BunkerLinkedItem != nullptr) {
		return(false);
	}
	if (Owner != nullptr && Owner->TClass->IsNaval && Map[target->Center_Coord()].Land_Type() != LAND_WATER) {
		return(false);
	}
	return(true);
}


/// <summary>
/// Gets into the target when the leap lands (ParasiteClass::TryInfect, 0x62A980). A parasite
/// that cannot get in comes back onto the map where it leapt from and enters its idle mission,
/// or is lost if the map refuses it. It drops its target and destination unless it is on an
/// attack-move order.
/// </summary>
void ParasiteClass::Try_Infect(TechnoClass * target)
{
	DamageFrame = Frame;
	Reset_Grapple();
	if (!Can_Infect(target)) {
		Coord const from = Owner->PositionCoord;
		if (!Return_To_Map(Owner, from, Owner->PrimaryFacing.Current().As_Dir256())) {
			Owner->Delete_Me();
			return;
		}
		if (!Owner->Has_Mega_Mission()) {
			Owner->Assign_Target(NULL);
			Owner->Assign_Destination(NULL);
		}
		Owner->Enter_Idle_Mode(false, true);
		return;
	}
	// The owner's drive ends its track here, so it does not carry the owner back along the leap's track when it comes out (ParasiteClass::TryInfect, 0x62AB24).
	if (Owner->Is_Foot()) {
		((FootClass *)Owner)->Locomotion->Force_Track(-1, target->PositionCoord);
	}
	Set_Ref(target, target->ParasiteEatingMe, Owner);
	Set_Ref(Owner, Victim, target);
}


/// <summary>
/// Hurts the victim, which calls this each frame (ParasiteClass::Update, 0x629FD0). A naval
/// organic owner runs the giant squid's grapple instead. Otherwise, every ROF frames of the
/// owner's primary weapon, the victim takes that weapon's Damage through its warhead. An
/// infantry victim instead takes its whole remaining strength, ignoring its defenses, so a
/// soldier dies at the first bite. A victim that is not infantry also throws sparks, plays the
/// weapon's Anim, and is rolled sideways to a random side before the damage lands.
/// </summary>
void ParasiteClass::Update(void)
{
	if (Victim == nullptr || Owner == nullptr) {
		return;
	}
	if (Owner->TClass->IsNaval && Owner->TClass->IsOrganic) {
		Update_Squid();
		return;
	}
	if (Frame < DamageFrame) {
		return;
	}
	WeaponTypeClass const * weapon = Owner->Get_Class_Weapon_Data(0)->Weapon;
	if (weapon == nullptr) {
		return;
	}
	DamageFrame = Frame + weapon->ROF;

	TechnoClass * victim = Victim;
	Coord const where = victim->PositionCoord;
	// A soldier dies at the first bite, and with Parasite.CullingTarget (Phobos) so does any victim of the kinds listed.
	WarheadHoldKeys const * const keys = weapon->WarheadPtr != nullptr ? &weapon->WarheadPtr->Hold : nullptr;
	bool const infantry = keys != nullptr ? Phobos_Techno_Allowed(victim, keys->ParasiteCulls.Flags) : victim->RTTI == RTTI_INFANTRY;
	if (!infantry) {
		ParticleSystemTypeClass const * const sparks = keys != nullptr && keys->ParasiteSystem != nullptr ? keys->ParasiteSystem : Rule->DefaultSparkSystem;
		bool const sparkless = keys != nullptr && keys->IsParasiteSparkless.value_or(Rule->WarheadDefault.Combat.IsParasiteSparkless);
		if (sparks != nullptr && !sparkless) {
			new ParticleSystemClass(sparks, where);
		}
		if (weapon->Anim.Count() > 0) {
			AnimTypeClass const * anim = weapon->Anim[Eight_Facing_Entry(victim->PrimaryFacing.Current(), weapon->Anim.Count())];
			if (anim != nullptr) {
				new AnimClass(anim, where);
			}
		}
	}
	// Each bite sets the victim's paralysis to the warhead's Paralyzes, zero included (ParasiteClass::Update, 0x629FD0).
	Set_Paralysis(victim, weapon->WarheadPtr != nullptr ? weapon->WarheadPtr->Paralyzes : 0);

	// The roll draws its side from the synchronized random number generator, after the sparks and anim (ParasiteClass::Update, 0x629FD0).
	if (!infantry) {
		int const side = Random_Pick(0, 1) == 0 ? 2 : -2;
		victim->Rock(Bite_Jolt_Point(where, victim->PrimaryFacing.Current().Facing, side), 1.5f, false);
	}

	int damage = infantry ? victim->Strength : weapon->Attack;
	victim->Take_Damage(damage, 0, weapon->WarheadPtr, Owner, infantry, true);
}


/// <summary>
/// Runs one frame of the giant squid's grapple on its victim (ParasiteClass::UpdateSquid, 0x6297F0).
/// The victim is held while it is on water or off the map. A victim on land is let go at once.
/// </summary>
void ParasiteClass::Update_Squid(void)
{
	TechnoClass * const victim = Victim;
	WeaponTypeClass const * const weapon = Owner->Get_Class_Weapon_Data(0)->Weapon;
	if (weapon == nullptr || weapon->WarheadPtr == nullptr) {
		return;
	}
	WarheadTypeClass const * const warhead = weapon->WarheadPtr;
	Coord const where = victim->PositionCoord;
	CellClass * const cell = victim->IsInLimbo ? nullptr : &Map[victim->Center_Coord()];

	if (cell != nullptr && cell->Land_Type() != LAND_WATER) {
		Exit_Unit();
		Set_Paralysis(Owner, 0);
		return;
	}

	((FootClass *)victim)->ParalysisTimer = warhead->Paralyzes;

	switch (GrappleState) {
		case GrappleStage::Start:
			victim->AngleRotatedSideways = 0.0f;
			{
				AnimTypeClass const * grapple = warhead->Hold.GrappleAnim != nullptr ? warhead->Hold.GrappleAnim : Rule->WarheadDefault.Visual.GrappleAnim;
				if (grapple == nullptr) {
					AnimType const type = AnimTypeClass::From_Name("SQDG");
					grapple = type != ANIM_NONE ? AnimTypes[type] : nullptr;
				}
				if (grapple != nullptr) {
					Set_Grapple_Anim(new AnimClass(grapple, where));
				}
			}
			Enter_Grapple_Stage(GrappleStage::Grab);
			break;

		case GrappleStage::Grab:
			if (Update_Grapple()) {
				Enter_Grapple_Stage(Random_Pick(0, 1) != 0 ? GrappleStage::Push_Left : GrappleStage::Push_Right);
				Create_Wakes(where);
			}
			break;

		case GrappleStage::Push_Left:
		case GrappleStage::Push_Right:
			{
				double const direction = GrappleState == GrappleStage::Push_Left ? -1.0 : 1.0;
				if (Update_Grapple()) {
					Enter_Grapple_Stage(GrappleStage::Damage);
				}
				victim->AngleRotatedSideways = (float)(Gamemd_Sine(GrappleAnimFrame * direction * Squid_Shake_Step) * Squid_Shake_Limit);
			}
			break;

		case GrappleStage::Damage:
			{
				victim->AngleRotatedSideways = 0.0f;
				int const splashes = Rule->SplashList.Count();
				double const turn = Squid_Victim_Turn(victim);
				for (int i = 0; i < 3; i++) {
					double const ahead = Random_Pick(0, 1) == 0 ? Squid_Splash_Reach : -Squid_Splash_Reach;
					Coord const at = Squid_Offset(where, turn, (i - 1) * Squid_Splash_Spread, ahead);
					if (splashes > 0) {
						new AnimClass(Rule->SplashList[Random_Pick(0, splashes - 1)], at, 2, 1, (ShapeFlags_Type)(SHAPE_CENTER | SHAPE_WIN_REL), -10);
					}
				}

				// A Culling warhead sinks a victim below its Culling.*BelowHealth threshold instead of damaging it: by default a
				// red one, or a yellow one too when the squid is elite.
				if (warhead->IsCulling) {
					if (victim->Is_Culled_By(warhead, Owner)) {
						if (Owner->TClass->IsTrainable) {
							Owner->Veterancy.Made_A_Kill(Owner->TClass->Cost_Of(Owner->House), victim->TClass->Cost_Of(victim->House));
						}
						Exit_Unit();
						if (victim->RTTI == RTTI_UNIT && !victim->TClass->Unit.Motion.IsSunkBySquid.value_or(Rule->UnitDefault.General.IsSunkBySquid)) {
							// The ship then sinks or blows up as its own Sinkable says (Phobos).
							int damage = victim->TClass->MaxStrength;
							victim->Take_Damage(damage, 0, Rule->C4Warhead, Owner, true, false);
						} else {
							victim->IsSinking = true;
							// The culling warhead is the cause of this kill, so only its UnitLost.Suppress applies.
							victim->DamageWarhead = warhead;
							((FootClass *)victim)->Death_Announcement(Owner);
							victim->DamageWarhead = NULL;
							victim->Stun();
						}
						Reset_Grapple();
						Set_Paralysis(Owner, 0);
						return;
					}
				}

				int damage = weapon->Attack;
				victim->Take_Damage(damage, 0, warhead, Owner, false, true);
				if (Victim == nullptr) {
					Reset_Grapple();
					break;
				}
				Enter_Grapple_Stage(Random_Pick(0, 1) != 0 ? GrappleStage::Push_Left : GrappleStage::Push_Right);
				Create_Wakes(where);
			}
			break;
	}

	if (GrappleAnim != nullptr && Owner != nullptr && Victim != nullptr && Victim != GrappleAnim->xObject) {
		GrappleAnim->Attach_To(Victim);

		// gamemd ParasiteClass::UpdateSquid (0x6297F0) draws the grapple through its owner's GetRemapColour,
		// and tints it with the victim's cell brightness when the victim is on a cell.
		GrappleAnim->AlternativeDrawer = Owner->Remap_Converter();
		if (!Victim->IsInLimbo) {
			GrappleAnim->AlternativeBrightness = Map[Victim->Center_Coord()].Brightness;
		}
	}
}


/// <summary>
/// Moves the grapple to the stage and restarts its animation, then runs the first tick of that stage.
/// </summary>
void ParasiteClass::Enter_Grapple_Stage(GrappleStage stage)
{
	GrappleState = stage;
	GrappleAnimDelay = 0;
	GrappleAnimFrame = 0;
	Update_Grapple();
}


/// <summary>
/// Advances the grapple one animation tick (ParasiteClass::UpdateGrapple, 0x629720). Returns true
/// on the tick that finishes the ten frames of the stage, when the frame is set no further.
/// </summary>
bool ParasiteClass::Update_Grapple(void)
{
	int base = 160;
	int delay = 4;
	if (GrappleState == GrappleStage::Start || GrappleState == GrappleStage::Grab) {
		base = 0;
		delay = 3;
	} else if (GrappleState == GrappleStage::Push_Left) {
		base = 80;
	}

	GrappleAnimDelay++;
	if (GrappleAnimDelay < delay) {
		return(false);
	}
	GrappleAnimDelay = 0;
	GrappleAnimFrame++;
	if (GrappleAnimFrame > 9) {
		return(true);
	}
	if (GrappleAnim != nullptr) {
		int const direction = Shape_Facing_Index(Victim->PrimaryFacing.Current(), 8);
		GrappleAnim->Set_Rate(0x80);
		GrappleAnim->Set_Stage(GrappleAnimFrame + direction * 10 + base);
	}
	return(false);
}


/// <summary>
/// Spawns three wakes around the victim's position at where, scattered across and along its
/// heading (FootClass::CreateWakes, 0x629E90, as the grapple calls it).
/// </summary>
void ParasiteClass::Create_Wakes(Coord const & where)
{
	double const turn = Squid_Victim_Turn(Victim);
	for (int i = 0; i < 3; i++) {
		int const side = Random_Pick(-180, 180);
		int const ahead = Random_Pick(-64, 64);
		Spawn_Wake(Squid_Offset(where, turn, side, ahead), Wake_Of(*Victim->TClass, WAKE_GRAPPLE));
	}
}


/// <summary>
/// Ends the grapple stage and removes its animation, so the next grab starts from the first frame.
/// </summary>
void ParasiteClass::Reset_Grapple(void)
{
	GrappleAnimFrame = 0;
	GrappleAnimDelay = 0;
	GrappleState = GrappleStage::Start;
	AnimClass * const anim = GrappleAnim;
	Set_Grapple_Anim(nullptr);
	if (anim != nullptr) {
		anim->Delete_Me();
	}
}


static bool Is_Driven_Out(int damage, WarheadTypeClass const * warhead, TechnoTypeClass const * parasite)
{
	if (warhead == nullptr) {
		return(damage < 0);
	}
	WarheadHoldKeys const & keys = warhead->Hold;
	return(keys.IsParasiteRemoved.value_or(damage < 0) && !keys.KeptParasites.Is_In_List(parasite)
		&& (keys.RemovedParasites.Count() == 0 || keys.RemovedParasites.Is_In_List(parasite)));
}


/// <summary>
/// Notes a hit on the victim (FootClass::ReceiveDamage, 0x4D7330). Damage from anyone but the
/// parasite above the owner type's SuppressionThreshold dooms the owner for twice the damage
/// less the threshold, in frames; healing the victim dooms it for 50 frames and drives it out. The Phobos key
/// RemoveParasite makes every hit with the warhead do that, or none, and its lists pick the parasites.
/// </summary>
void ParasiteClass::Victim_Hit(int damage, TechnoClass const * source, WarheadTypeClass const * warhead)
{
	if (Victim == nullptr) {
		return;
	}
	if (source != Owner && damage > Owner->TClass->SuppressionThreshold) {
		SuppressedUntil = Frame + damage * 2 - Owner->TClass->SuppressionThreshold;
	}
	if (Is_Driven_Out(damage, warhead, Owner->TClass)) {
		SuppressedUntil = Frame + 50;
		Exit_Unit();
	}
}


/// <summary>
/// Brings the parasite out of its victim (ParasiteClass::ExitUnit, 0x62A4A0), paralyzed for
/// three rearm delays and turned a quarter turn from the victim's facing. It comes out on the
/// victim's cell, or on the nearest free cell around the victim when that cell is taken; a
/// naval parasite comes out on the cell beside the victim in that turned direction instead. A
/// doomed parasite that is not naval, or one that has no cell or cannot stand where the victim
/// is (see Can_Exist_On_Victim_Cell), is lost.
/// </summary>
void ParasiteClass::Exit_Unit(void)
{
	TechnoClass * const victim = Victim;
	if (victim == nullptr || Owner == nullptr) {
		return;
	}
	DirType const facing = victim->PrimaryFacing.Current();
	DirType const turned((short)(facing.Facing + (facing.As_Facing() < FACING_SE ? 0x3FFF : -0x3FFF)));

	Cell cell = victim->Get_Cell();
	if (Owner->TClass->IsNaval) {
		cell = Map[cell].Adjacent_Cell(turned.As_Facing()).Fetch_CellID();
	} else if (Frame < SuppressedUntil) {
		Free_Victim();
		Owner->Delete_Me();
		return;
	}

	TechnoTypeClass const * const type = Owner->TClass;
	int const zone = type->MZone != MZONE_NONE ? Map.Get_Cell_Zone(cell, type->MZone, false) : -1;
	if (!Map[cell].Is_Clear_To_Move(type->Speed, false, false, zone, type->MZone, -1, true)) {
		cell = victim->Nearby_Location(nullptr);
	}

	bool const placed = (cell.X != 0 || cell.Y != 0) && Can_Exist_On_Victim_Cell() && Owner->Unlimbo(Map[cell].Center_Coord(), turned.As_Dir256());
	Free_Victim();
	if (!placed) {
		Owner->Delete_Me();
		return;
	}
	Resume_After_Exit();
	WeaponTypeClass const * weapon = Owner->Get_Class_Weapon_Data(0)->Weapon;
	if (weapon != nullptr) {
		Set_Paralysis(Owner, weapon->ROF * 3);
	}
	Reset_Grapple();
}


/// <summary>
/// Lets the parasite out when its victim dies or leaves the map (ParasiteClass::PointerExpired,
/// 0x62A260), facing as the victim faces, at the point Victim_Removed_Exit_Coord gives, and ends
/// any grapple it held. Unlike Exit_Unit, the parasite is not paralyzed, so it takes orders at
/// once. A doomed parasite is lost unless the Iron Curtain protects it, and so is one with no
/// exit point or one the map refuses. Does nothing when there is no victim.
/// </summary>
void ParasiteClass::Victim_Removed(void)
{
	TechnoClass * const victim = Victim;
	if (victim == nullptr || Owner == nullptr) {
		return;
	}
	if (Frame < SuppressedUntil && !Owner->Is_Iron_Curtained()) {
		Free_Victim();
		Owner->Delete_Me();
		return;
	}

	Coord const at = Victim_Removed_Exit_Coord();
	bool const placed = at != COORD_NONE && Return_To_Map(Owner, at, victim->PrimaryFacing.Current().As_Dir256());
	Free_Victim();
	if (!placed) {
		Owner->Delete_Me();
		return;
	}
	Resume_After_Exit();
	Reset_Grapple();
}


/// <summary>
/// Can the parasite stand where its victim is (ParasiteClass::CanExistOnVictimCell, 0x62AB40)?
/// Not when the victim is in the air or its cell holds a structure. A parasite that is not naval
/// also needs a cell that is not water, beach or rock unless a bridge spans it, and a vehicle
/// parasite needs a cell without a tree or other terrain object.
/// </summary>
bool ParasiteClass::Can_Exist_On_Victim_Cell(void) const
{
	if (Victim == nullptr || Victim->In_Air()) {
		return(false);
	}
	CellClass const & cell = Map[Victim->Center_Coord()];
	std::optional<bool> const & own_exit = Owner->TClass->Unit.Motion.IsLeavingVictimOnWater;
	std::optional<bool> const & exits = own_exit ? own_exit : Rule->UnitDefault.General.IsLeavingVictimOnWater;
	if (exits && !*exits) {
		return(false);
	}
	if (!exits.value_or(Owner->TClass->IsNaval)) {
		if (Owner->RTTI == RTTI_UNIT && cell.Cell_Terrain() != nullptr) {
			return(false);
		}
		if (Is_Bridgeless_Ground(cell, cell)) {
			return(false);
		}
	}
	return(cell.Cell_Building() == nullptr);
}


/// <summary>
/// Returns where the parasite comes out when its victim is removed (0x62AC30), and sets whether
/// the parasite stands on a bridge. Where it can stand on the victim's cell, that is the victim's
/// position, or for a vehicle parasite the center of that cell. Otherwise it is a free spot on
/// the cell the victim faces, which a parasite that is not naval cannot use when that cell is
/// water, beach or rock and no bridge spans the victim's cell; COORD_NONE is returned then.
/// </summary>
Coord ParasiteClass::Victim_Removed_Exit_Coord(void)
{
	TechnoClass const * const victim = Victim;
	bool const vehicle = Owner->RTTI == RTTI_UNIT;
	if (Can_Exist_On_Victim_Cell()) {
		Coord at = victim->PositionCoord;
		if (vehicle) {
			at = Map[at].Center_Coord();
			if (victim->IsOnBridge) {
				at.Z += BRIDGE_LEPTON_HEIGHT;
			}
		}
		Owner->IsOnBridge = victim->IsOnBridge;
		return(at);
	}

	CellClass const & here = Map[victim->Center_Coord()];
	CellClass const & next = here.Adjacent_Cell(victim->PrimaryFacing.Current().As_Facing());
	if (!Owner->TClass->IsNaval && Is_Bridgeless_Ground(next, here)) {
		return(COORD_NONE);
	}
	Coord at = next.Closest_Free_Spot(next.Center_Coord());
	if (vehicle) {
		at = Map[at].Center_Coord();
	}
	bool const raise = Map[at].IsUnderBridge && (victim->IsOnBridge || here.Center_Coord().Z > at.Z);
	if (raise) {
		at.Z += BRIDGE_LEPTON_HEIGHT;
	}
	Owner->IsOnBridge = raise;
	return(at);
}


/// <summary>
/// Clears the link between the parasite and its victim, and ends the victim's paralysis and roll.
/// </summary>
void ParasiteClass::Free_Victim(void)
{
	TechnoClass * const victim = Victim;
	victim->AngleRotatedSideways = 0.0f;
	Set_Paralysis(victim, 0);
	Set_Ref(victim, victim->ParasiteEatingMe, nullptr);
	Set_Ref(Owner, Victim, nullptr);
}


/// <summary>
/// Sets the parasite that has just come back onto the map to idle (ParasiteClass::ExitUnit,
/// 0x62A4A0, and ParasiteClass::PointerExpired, 0x62A260): it is selected again if it should
/// be, rejoins the team a LimboLaunch shot took it from when the team takes it, drops its
/// target and destination, and enters its idle mission, which is Area Guard for a type with
/// DefaultToGuardArea. A parasite still on an attack-move order once it is back on the map keeps its
/// target and destination (FootClass::HaveMegaMission, 0x4DF1C0), and its idle mode carries the order on.
/// </summary>
void ParasiteClass::Resume_After_Exit(void)
{
	if (IsReselect && Owner->House->Is_Player_Control()) {
		IsReselect = false;
		Owner->Select();
	}
	if (Owner->OldTeam != nullptr && Owner->Is_Foot()) {
		Owner->OldTeam->Add((FootClass *)Owner);
	}
	if (!Owner->Has_Mega_Mission()) {
		Owner->ArchiveTarget = NULL;
		Owner->Assign_Target(NULL);
		Owner->Assign_Destination(NULL);
	}
	Owner->Enter_Idle_Mode(false, true);
}


void ParasiteClass::Detach(AbstractClass const * target)
{
	// A scenario being cleared only drops the links; the parasite is not placed back on the map.
	if (ObjectTeardown::Is_Active()) {
		if (target == Owner) {
			Owner = nullptr;
		}
		if (target == GrappleAnim) {
			Set_Grapple_Anim(nullptr);
		}
		if (target == Victim) {
			Set_Ref(Owner, Victim, nullptr);
		}
		return;
	}
	if (target == Owner) {
		Owner = nullptr;
		return;
	}
	if (target == GrappleAnim) {
		Set_Grapple_Anim(nullptr);
		return;
	}
	if (target == Victim) {
		Victim_Removed();
	}
}


void ParasiteClass::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(Owner);
	stream.Serialize(Victim);
	stream.Serialize(DamageFrame);
	stream.Serialize(SuppressedUntil);
	stream.Serialize(IsReselect);
	stream.Serialize(GrappleAnim);
	stream.Serialize(GrappleState);
	stream.Serialize(GrappleAnimFrame);
	stream.Serialize(GrappleAnimDelay);
}


/// <summary>
/// Clears each grapple that holds target, which is an animation being removed. The list is
/// walked from its end, since a parasite that drops its animation leaves the list.
/// </summary>
void Detach_Grapple_Holders(AbstractClass const * target)
{
	for (std::size_t index = GrappleHolders.size(); index-- > 0; ) {
		GrappleHolders[index]->Detach(target);
	}
}


/// <summary>
/// Replaces the grapple holder list with every parasite whose GrappleAnim is set now.
/// </summary>
void Rebuild_Grapple_Holders(void)
{
	GrappleHolders.clear();
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass * const techno = Technos[index];
		if (techno->ParasiteImUsing && techno->ParasiteImUsing->GrappleAnim != nullptr) {
			GrappleHolders.push_back(&techno->ParasiteImUsing.value());
		}
	}
}
