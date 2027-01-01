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

/* $Header: /CounterStrike/ADATA.CPP 3     3/07/97 4:27p Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : ADATA.CPP                                                    *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : May 30, 1994                                                 *
 *                                                                                             *
 *                  Last Update : July 9, 1996 [JLB]                                           *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 *   AnimTypeClass::AnimTypeClass -- Constructor for animation types.                          *
 *   AnimTypeClass::One_Time -- Performs one time action for animation types.                  *
 *   AnimTypeClass::Init -- Load any animation artwork that is theater specific.               *
 *   Anim_Name -- Fetches the ASCII name of the animation type specified.                      *
 *   AnimTypeClass::As_Reference -- Fetch a reference to the animation type specified.         *
 *   AnimTypeClass::Init_Heap -- Initialize the animation type system.                         *
 *   AnimTypeClass::operator new -- Allocate an animation type object from private pool.       *
 *   AnimTypeClass::operator delete -- Returns an anim type class object back to the pool.     *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "always.h"

#include "animtype.h"

#include "_mixfile.h"
#include "_rules.h"
#include "_theater.h"
#include "ccfile.h"
#include "computerai.h"
#include "data.h"
#include "dbgprint.h"
#include "findmake.h"
#include "globals.h"
#include "incdec.h"
#include "mission.h"
#include "mixfile.h"
#include "overtype.h"
#include "psystype.h"
#include "ptype.h"
#include "rules.h"
#include "savestream.h"
#include "scenario.h"
#include "shapeset.h"
#include "strutil.h"
#include "techtype.h"
#include "sun.h"
#include "swizzle.h"
#include "tracker.h"
#include "truecolour.h"
#include "emissive.h"
#include "warhead.h"
#include "weapon.h"


/// <summary>
/// Releases shape data that this type loaded through the file layer.
/// </summary>
static void Free_Demand_Loaded_Shape(void const *& data)
{
	TrueColour_Forget_Range(data, 1);
	delete [] (char *)data;
	data = NULL;
}


/// <summary>
/// Reads the shape file a demand loaded animation names.
/// When that file is missing, the same name is tried again with G as its second letter, as
/// gamemd does, so the generic art stands in for a theater's own art that does not exist.
/// </summary>
/// <param name="name">The file name to read. Its second letter is changed to G for the retry.</param>
/// <returns>Returns with the shape data, which Free_Demand_Loaded_Shape releases, or NULL if neither file exists.</returns>
static void * Load_Demand_Shape(char * name)
{
	CCFileClass file(name);
	void * data = Load_Alloc_Data(file);
	if (data == NULL && name[0] != '\0' && name[1] != '\0') {
		name[1] = 'G';
		CCFileClass generic(name);
		data = Load_Alloc_Data(generic);
	}
	return(data);
}


// Maps a Layer= name to its layer, matched without case. A name not listed returns the fallback.
static LayerType Layer_Named(char const * name, LayerType fallback)
{
	struct LayerName {
		char const * Name;
		LayerType Layer;
	};
	static LayerName const NAMES[] = {
		{"underground", LAYER_UNDERGROUND},
		{"surface", LAYER_SURFACE},
		{"ground", LAYER_GROUND},
		{"air", LAYER_AIR},
		{"top", LAYER_TOP},
	};
	for (LayerName const & entry : NAMES) {
		if (stricmp(name, entry.Name) == 0) {
			return(entry.Layer);
		}
	}
	return(fallback);
}


/***********************************************************************************************
 * AnimTypeClass::AnimTypeClass -- Constructor for animation types.                            *
 *                                                                                             *
 *    This is the constructor for static objects that elaborate the various animation types    *
 *    allowed in the game. Each animation in the game is of one of these types.                *
 *                                                                                             *
 * INPUT:   see below...                                                                       *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/23/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
AnimTypeClass::AnimTypeClass(char const *ininame) :
	BASECLASS(ininame),
	HeapID(ANIM_NONE),
	MiddleFrameIndex(0),
	MiddleFrameWidth(0),
	MiddleFrameHeight(0),
	Damage(0.0),
	DamageDelay(0),
	Delay(1),
	Start(0),
	LoopStart(0),
	LoopEnd(0),
	Stages(0),
	Loops(0),
	Sound(VOC_NONE),
	ChainTo(NULL),
	SpawnsParticle(PARTICLE_NONE),
	NumParticles(0),
	SpawnsParticleRangeMinimum(0.0),
	SpawnsParticleRangeMaximum(0.0),
	DetailLevel(0),
	TranslucencyDetailLevel(0),
	RandomLoopDelayMin(0),
	RandomLoopDelayMax(0),
	RandomRateMin(0),
	RandomRateMax(0),
	Translucency(0),
	Spawns(NULL),
	SpawnCount(0),
	StartSound(VOC_NONE),
	BounceSound(VOC_NONE),
	ExpireSound(VOC_NONE),
	StopSound(VOC_NONE),
	BounceAnim(NULL),
	ExpireAnim(NULL),
	TrailerAnim(NULL),
	TrailerSeperation(0),
	Elasticity(0.8f),
	MinZVel(3.5),
	MaxZVel(3.5),
	MaxXYVel(15.0),
	Warhead(NULL),
	Weapon(NULL),
	DamageRadius(0),
	TiberiumSpawnType(NULL),
	TiberiumSpreadRadius(0),
	YSortAdjust(0),
	YDrawOffset(0),
	ZAdjust(0),
	RunningFrames(0),
	IsFlamingGuy(false),
	IsVeins(false),
	IsMeteor(false),
	IsTiberiumChainReaction(false),
	IsTiberium(false),
	IsHideIfNoOre(false),
	IsBouncer(false),
	IsTiled(false),
	ShouldUseCellDrawer(-1),
	IsUseNormalLight(false),
	IsDemandLoad(false),
	IsFreeAfterPlaying(false),
	IsAnimatedTiberium(false),
	IsAltPalette(false),
	IsNormalized(false),
	MakeInfantry(-1),
	MakeInfantryOwner(MAKE_OWNER_INVOKER),
	Layer(LAYER_AIR),
	IsFlat(false),
	IsDoubleThick(false),
	IsTranslucent(false),
	EmissiveStrength(0),
	IsEmissiveKeyed(false),
	IsScorcher(false),
	IsFlameThrower(false),
	IsCraterForming(false),
	IsForceBigCraters(false),
	IsSticky(false),
	IsPingPong(false),
	IsReverse(false),
	IsShadow(false),
	IsPsiWarning(false),
	IsShouldFogRemove(true),
	IsArtMissing(false),
	ArtMissingTheater(THEATER_NONE)
{
	Create_ID();
	IsSentient = true;
	IsStealthy = true;
	IsSelectable = false;
	IsLegalTarget = false;
	IsInsignificant = true;
	IsImmune = true;
	IsFootprint = false;

	AnimTypes.Add(this);
	AnimTypePtrTracker.Add(this);

	if (ininame != NULL) {
		Load_Image(THEATER_NONE);
	}

	HeapID = (AnimType)AnimTypes.ID(this);
}


/// <summary>
/// Destroys this animation type.
/// Any artwork that was demand loaded is released and the type removes itself from the
/// heaps that track it.
/// </summary>
AnimTypeClass::~AnimTypeClass(void)
{
	if (IsDemandLoad && ImageData) {
		Free_Demand_Loaded_Shape(ImageData);
	}

	AnimTypePtrTracker.Delete(this);
	AnimTypes.Delete(this);
}


bool AnimTypeClass::Is_Cell_Drawer_Used(void) const
{
	return(ShouldUseCellDrawer < 0 ? Rule->PhobosGeneral.IsCellDrawerUsed : ShouldUseCellDrawer != 0);
}


/***********************************************************************************************
 * AnimTypeClass::Init -- Load any animation artwork that is theater specific.                 *
 *                                                                                             *
 *    This routine will examine all the animation types and for any that are theater           *
 *    specific, it will fetch a pointer to the artwork appropriate for the theater specified.  *
 *                                                                                             *
 * INPUT:   theater  -- The theater to align the animation artwork with.                       *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   Call this routine when the theater changes.                                     *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/06/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void AnimTypeClass::Init(TheaterType theater)
{
	AnimType index;

	if (Debug_Map || theater != LastTheater) {
		for (index = ANIM_FIRST; index < AnimTypes.Count(); index++) {
			AnimTypeClass * anim = AnimTypes[index];

			if (!anim->IsDemandLoad) {
				if (anim->IsTheater) {
					char fullname[_MAX_FNAME+_MAX_EXT];	// Fully constructed iconset name.
					_makepath(fullname, NULL, NULL, anim->Name(), TheaterClass::As_Reference(theater).Suffix);
					anim->ImageData = MFCD::Retrieve(fullname);
					if (anim->ImageData == NULL) {
						_makepath(fullname, NULL, NULL, anim->Name(), ".SHP");
						anim->ImageData = MFCD::Retrieve(fullname);
					}
				} else if (anim->IsNewTheater) {
					anim->Load_Image(theater);
					anim->Set_Middle_Frame();
				}
			} else {
				if (anim->IsTheater || anim->IsNewTheater) {
					if (anim->ImageData != NULL) {
						Free_Demand_Loaded_Shape(anim->ImageData);
					}
				}
			}
		}
	} else {
		for (index = ANIM_FIRST; index < AnimTypes.Count(); index++) {
			AnimTypeClass * anim = AnimTypes[index];
			// The art.ini values are read again for each game, so the frame counts the image fills in are too.
			if (anim->IsNewTheater) {
				anim->Load_Image(theater);
				anim->Set_Middle_Frame();
			}
		}
	}
}


/// <summary>
/// Loads any theater specific artwork for this animation.
/// This is the single animation counterpart of Init, used when an animation type comes
/// into being after the theater has already been established.
/// </summary>
/// <param name="theater">The theater to align the animation artwork with.</param>
void AnimTypeClass::Init_Theater(TheaterType theater)
{
	if (Debug_Map || theater != LastTheater) {
		if (!IsTheater || IsDemandLoad) {
			if (IsNewTheater) {
				Load_Image(theater);
				Set_Middle_Frame();
			}
		} else {
			char fullname[_MAX_FNAME+_MAX_EXT];	// Fully constructed iconset name.
			_makepath(fullname, NULL, NULL, Name(), TheaterClass::As_Reference(theater).Suffix);
			ImageData = MFCD::Retrieve(fullname);
		}
	}
}


/// <summary>
/// Loads the artwork for this animation and takes its measurements.
/// This routine fetches the shape file appropriate for the theater specified and then
/// notes the animation's frame count, so that sensible values stand in for anything the
/// rules did not bother to state. It does not set the Middle frame; Set_Middle_Frame does.
/// </summary>
/// <param name="theater">The theater to align the animation artwork with.</param>
void AnimTypeClass::Load_Image(TheaterType theater)
{
	if (!IsDemandLoad && !IsTheater && IsNewTheater) {

		// As in Yuri's Revenge, the theater's art or the generic 'G' art replaces the unrenamed
		// file read with the type; that file stays only when neither exists.
		char fullname[_MAX_FNAME+_MAX_EXT];
		_makepath(fullname, NULL, NULL, !GraphicName.empty() ? Graphic_Name() : Name(), ".SHP");
		Theater_Naming_Convention(fullname, theater);
		void const * themed = Retrieve_Theater_Art(fullname);
		if (themed != NULL) {
			ImageData = themed;
		}

	} else if (!IsDemandLoad && ImageData == NULL) {
		if (IsTheater) {
			Fetch_Normal_Image();
		} else {
			char fullname[_MAX_FNAME+_MAX_EXT];
			_makepath(fullname, NULL, NULL, !GraphicName.empty() ? Graphic_Name() : Name(), ".SHP");
			Theater_Naming_Convention(fullname, theater);
			// A missing file is retried with 'G' as its second letter, as gamemd's GetImage (0x428C30) does through FUN_005F9710.
			ImageData = Retrieve_Theater_Art(fullname);
		}
	}

	ShapeSet const * shape = (ShapeSet const *)ImageData;
	if (shape != NULL) {
		if (Stages == 0) {
			Stages = IsShadow ? shape->Get_Count() / 2 : shape->Get_Count();
		}
		if (LoopEnd == 0) {
			LoopEnd = Stages;
		}
	}
}


/// <summary>
/// Sets the Middle frame from the artwork in memory: the frame count halved, with both sizes
/// left at -1 for Middle to measure. Leaves the Middle frame unchanged when no artwork is in
/// memory. Only the paths that load artwork for the type call this. The constructor's
/// name-based load does not, because gamemd's constructor loads nothing.
/// </summary>
void AnimTypeClass::Set_Middle_Frame(void)
{
	ShapeSet const * shape = (ShapeSet const *)ImageData;
	if (shape != NULL) {
		MiddleFrameIndex = shape->Get_Count() / 2;
		MiddleFrameWidth = -1;
		MiddleFrameHeight = -1;
	}
}


/***********************************************************************************************
 * Anim_Name -- Fetches the ASCII name of the animation type specified.                        *
 *                                                                                             *
 *    This will convert the animation type specified into a text name. This name can be used   *
 *    for uniquely identifying the animation.                                                  *
 *                                                                                             *
 * INPUT:   anim  -- The anim type to convert to a text string.                                *
 *                                                                                             *
 * OUTPUT:  Returns with a pointer to the ASCII string that identifies this animation.         *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/06/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
char const * AnimTypeClass::Name_From(AnimType anim)
{
	if ((unsigned)anim > (unsigned)AnimTypes.Count()) return("");

	return(AnimTypes[anim]->Name());
}


/// <summary>
/// Converts an ASCII animation name into an animation type number.
/// This is the counterpart of Name_From and is used when translating the rules and the
/// scenario scripts into something the game can work with.
/// </summary>
/// <param name="name">The animation name to search for.</param>
/// <returns>
/// Returns with the matching animation type, or ANIM_NONE if the name is not recognized.
/// </returns>
AnimType AnimTypeClass::From_Name(char const * name)
{
	if (name != NULL) {
		for (int classid = ANIM_FIRST; classid < AnimTypes.Count(); classid++) {
			if (stricmp(AnimTypes[classid]->Name(), name) == 0) {
				return(AnimType)classid;
			}
		}
	}
	return(ANIM_NONE);
}


// Reads the CreateUnit keys (Phobos); a key the section leaves out keeps its value. A name that is no object type, or that
// names a structure, leaves the animation making nothing.
void AnimTypeClass::Read_Create_Unit_INI(CCINIClass const & ini)
{
	CreateUnitRules & rules = CreateUnit;
	if (ini.Is_Present(Name(), "CreateUnit")) {
		TechnoTypeClass const * type = TechnoTypeClass::From_Name(ini.Get_String(Name(), "CreateUnit").c_str());
		rules.Type = (type != NULL && type->RTTI != RTTI_BUILDINGTYPE) ? type : NULL;
	}
	if (rules.Type == NULL) {
		return;
	}

	std::string const owner = Trimmed(ini.Get_String(Name(), "CreateUnit.Owner"), TRIM_SPACE_TAB);
	static char const * const owners[] = {"invoker", "killer", "victim", "civilian", "special", "neutral", "random"};
	for (int index = 0; index < 7; index++) {
		if (stricmp(owner.c_str(), owners[index]) == 0) {
			rules.Owner = index;
		}
	}
	rules.IsRequireOwner = ini.Get_Bool(Name(), "CreateUnit.RequireOwner", rules.IsRequireOwner);
	rules.IsRemapAnim = ini.Get_Bool(Name(), "CreateUnit.RemapAnim", rules.IsRemapAnim);
	if (ini.Is_Present(Name(), "CreateUnit.Mission")) {
		MissionType const mission = MissionClass::Mission_From_Name(ini.Get_String(Name(), "CreateUnit.Mission").c_str());
		if (mission != MISSION_NONE) {
			rules.Mission = mission;
		}
	}
	if (ini.Is_Present(Name(), "CreateUnit.AIMission")) {
		rules.AIMission = MissionClass::Mission_From_Name(ini.Get_String(Name(), "CreateUnit.AIMission").c_str());
	}
	rules.Facing = ini.Get_Int(Name(), "CreateUnit.Facing", rules.Facing) & 0xFF;
	rules.IsRandomFacing = ini.Get_Bool(Name(), "CreateUnit.RandomFacing", rules.IsRandomFacing);
	rules.IsInheritFacings = ini.Get_Bool(Name(), "CreateUnit.InheritFacings", rules.IsInheritFacings);
	rules.IsInheritTurretFacings = ini.Get_Bool(Name(), "CreateUnit.InheritTurretFacings", rules.IsInheritTurretFacings);
	rules.IsAlwaysSpawnOnGround = ini.Get_Bool(Name(), "CreateUnit.AlwaysSpawnOnGround", rules.IsAlwaysSpawnOnGround);
	rules.IsSpawnParachutedInAir = ini.Get_Bool(Name(), "CreateUnit.SpawnParachutedInAir", rules.IsSpawnParachutedInAir);
	rules.IsConsiderPathfinding = ini.Get_Bool(Name(), "CreateUnit.ConsiderPathfinding", rules.IsConsiderPathfinding);
	rules.SpawnAnim = TGet_TypeList<AnimTypeClass>(ini, Name(), "CreateUnit.SpawnAnim", rules.SpawnAnim);
	rules.SpawnHeight = ini.Get_Int(Name(), "CreateUnit.SpawnHeight", rules.SpawnHeight);
}


/// <summary>
/// Fetches this animation type's settings from the rules.
/// This routine gathers the animation's timing, artwork, sound and behavior settings from
/// the rules and art databases. The artwork is consulted for anything the rules chose to
/// leave unstated, such as the frame count.
/// </summary>
/// <param name="ini">The rules database to read this animation's section from.</param>
/// <returns>bool; Was the animation type's data read?</returns>
bool AnimTypeClass::Read_INI(CCINIClass const & ini)
{
	if (!ini.Section_Present(IniName)) {
		return(false);
	}

	if (IsDemandLoad && ImageData != NULL) {
		Free_Demand_Loaded_Shape(ImageData);
	}

	if (BASECLASS::Read_INI(ini)) {
		IsArtMissing = false;
		if (!GraphicName.empty()) {
			if (ImageData == NULL) {
				IsTheater = ArtINI.Get_Bool(Name(), "Theater", IsTheater);
				IsNewTheater = ArtINI.Get_Bool(Name(), "NewTheater", IsNewTheater);
			}
			Load_Image(THEATER_NONE);
		}

		StartSound = ini.Get_VocType(Name(), "StartSound", StartSound);
		Sound = StartSound != VOC_NONE ? StartSound : ArtINI.Get_VocType(Name(), "Report", Sound);
		IsAltPalette = ArtINI.Get_Bool(Name(), "AltPalette", IsAltPalette);
		char palette[64];
		ArtINI.Get_String(Name(), "CustomPalette", CustomPalette.c_str(), palette, sizeof(palette));
		CustomPalette = palette;
		IsDoubleThick = ini.Get_Bool(Name(), "DoubleThick", IsDoubleThick);
		IsFlat = ini.Get_Bool(Name(), "Flat", IsFlat);
		IsFlameThrower = ini.Get_Bool(Name(), "Flamer", IsFlameThrower);
		IsNormalized = ini.Get_Bool(Name(), "Normalized", IsNormalized);
		MakeInfantry = ini.Get_Int(Name(), "MakeInfantry", MakeInfantry);
		{
			char owner[24];
			if (ini.Get_String(Name(), "MakeInfantryOwner", "", owner, sizeof(owner)) > 0) {
				static char const * const names[] = {"invoker", "killer", "victim", "civilian", "special", "neutral", "random"};
				for (int index = 0; index < 7; index++) {
					if (stricmp(owner, names[index]) == 0) {
						MakeInfantryOwner = index;
					}
				}
			}
		}
		Read_Create_Unit_INI(ini);
		// Surface= is an older key for the ground layer. A recognised Layer= value overrides it,
		// and a key left out keeps the layer already set.
		LayerType layer = Layer;
		if (ini.Get_Bool(Name(), "Surface", layer == LAYER_GROUND)) {
			layer = LAYER_GROUND;
		} else if (layer == LAYER_GROUND) {
			layer = LAYER_AIR;
		}
		char layer_name[16];
		if (ini.Get_String(Name(), "Layer", "", layer_name, sizeof(layer_name)) > 0) {
			layer = Layer_Named(layer_name, layer);
		}
		Layer = layer;
		IsTranslucent = ini.Get_Bool(Name(), "Translucent", IsTranslucent);
		IsScorcher = ini.Get_Bool(Name(), "Scorch", IsScorcher);
		IsCraterForming = ini.Get_Bool(Name(), "Crater", IsCraterForming);
		IsForceBigCraters = ini.Get_Bool(Name(), "ForceBigCraters", IsForceBigCraters);
		IsSticky = ini.Get_Bool(Name(), "Sticky", IsSticky);
		IsPingPong = ini.Get_Bool(Name(), "PingPong", IsPingPong);
		IsReverse = ini.Get_Bool(Name(), "Reverse", IsReverse);
		IsPsiWarning = ini.Get_Bool(Name(), "PsiWarning", IsPsiWarning);
		// The image was counted before Shadow was known, and its second half holds the shadows. The halved counts are the defaults of
		// End and LoopEnd below, so an animation that names only End still loops within the body frames (gamemd 0x427D00).
		bool const was_shadow = IsShadow;
		IsShadow = ini.Get_Bool(Name(), "Shadow", IsShadow);
		if (IsShadow != was_shadow) {
			Stages = IsShadow ? Stages / 2 : Stages * 2;
			LoopEnd = std::min(LoopEnd, Stages);
		}
		IsTiberiumChainReaction = ini.Get_Bool(Name(), "TiberiumChainReaction", IsTiberiumChainReaction);

		int delay = ini.Get_Int(Name(), "Rate", -1);
		if (delay != -1) {
			Delay = (delay > 0) ? TICKS_PER_MINUTE / delay : 0;
		}

		Damage = ini.Get_Float(Name(), "Damage", Damage);
		DamageDelay = ini.Get_Int(Name(), "Damage.Delay", DamageDelay);
		Start = ini.Get_Int(Name(), "Start", Start);
		Stages = ini.Get_Int(Name(), "End", Stages);
		LoopStart = ini.Get_Int(Name(), "LoopStart", LoopStart);
		LoopEnd = ini.Get_Int(Name(), "LoopEnd", LoopEnd);

		Loops = ini.Get_Int(Name(), "LoopCount", Loops);
		ChainTo = TGet_Class(ini, Name(), "Next", ChainTo);

		char particle[64] = "";
		if (ini.Get_String(Name(), "SpawnsParticle", "", particle, sizeof(particle)) > 0) {
			SpawnsParticle = ParticleTypeClass::From_Name(particle);
		}
		NumParticles = ini.Get_Int(Name(), "NumParticles", NumParticles);
		SpawnsParticleRangeMinimum = ini.Get_Double(Name(), "SpawnsParticle.RangeMinimum", SpawnsParticleRangeMinimum);
		SpawnsParticleRangeMaximum = ini.Get_Double(Name(), "SpawnsParticle.RangeMaximum", SpawnsParticleRangeMaximum);

		DetailLevel = ini.Get_Int(Name(), "DetailLevel", DetailLevel);
		TranslucencyDetailLevel = ini.Get_Int(Name(), "TranslucencyDetailLevel", TranslucencyDetailLevel);

		Point2D loop_random_delay = ini.Get_Point(Name(), "RandomLoopDelay", Point2D(RandomLoopDelayMin, RandomLoopDelayMax));
		RandomLoopDelayMin = loop_random_delay.X;
		RandomLoopDelayMax = loop_random_delay.Y;

		Translucency = ini.Get_Int(Name(), "Translucency", Translucency);
		IsTiberium = ini.Get_Bool(Name(), "IsTiberium", IsTiberium);
		IsHideIfNoOre = ini.Get_Bool(Name(), "HideIfNoOre", IsHideIfNoOre);
		YSortAdjust = ini.Get_Int(Name(), "YSortAdjust", YSortAdjust);

		IsDemandLoad = ini.Get_Bool(Name(), "DemandLoad", IsDemandLoad);
		IsFreeAfterPlaying = ini.Get_Bool(Name(), "FreeAfterPlaying", IsFreeAfterPlaying);
		if (IsDemandLoad) {
			ImageData = NULL;
		} else if (!IsTheater || ini.Is_Present(Name(), "Image")) {
			// The Image name defaults to the type's own, so its artwork is loaded and measured here without the key as well
			// (AnimTypeClass::LoadFromINI, 0x427D00; the measuring at 0x427C62). Theater art is loaded later, unmeasured.
			Set_Middle_Frame();
		}

		Elasticity = ini.Get_Float(Name(), "Elasticity", Elasticity);
		MaxXYVel = ini.Get_Float(Name(), "MaxXYVel", MaxXYVel);
		MinZVel = ini.Get_Float(Name(), "MinZVel", MinZVel);

		Spawns = TGet_Class(ini, Name(), "Spawns", Spawns);
		SpawnCount = ini.Get_Int(Name(), "SpawnCount", SpawnCount);
		IsMeteor = ini.Get_Bool(Name(), "IsMeteor", IsMeteor);
		IsVeins = ini.Get_Bool(Name(), "IsVeins", IsVeins);
		TiberiumSpreadRadius = ini.Get_Int(Name(), "TiberiumSpreadRadius", TiberiumSpreadRadius);
		TiberiumSpawnType = TGet_Class(ini, Name(), "TiberiumSpawnType", TiberiumSpawnType);

		IsAnimatedTiberium = ini.Get_Bool(Name(), "IsAnimatedTiberium", IsAnimatedTiberium);
		IsShouldFogRemove = ini.Get_Bool(Name(), "ShouldFogRemove", IsShouldFogRemove);
		IsFlamingGuy = ini.Get_Bool(Name(), "IsFlamingGuy", IsFlamingGuy);
		RunningFrames = ini.Get_Int(Name(), "RunningFrames", RunningFrames);
		YDrawOffset = ini.Get_Int(Name(), "YDrawOffset", YDrawOffset);
		ZAdjust = ini.Get_Int(Name(), "ZAdjust", ZAdjust);

		BounceSound = ini.Get_VocType(Name(), "BounceSound", BounceSound);
		ExpireSound = ini.Get_VocType(Name(), "ExpireSound", ExpireSound);
		StopSound = ini.Get_VocType(Name(), "StopSound", StopSound);

		BounceAnim = TGet_Class(ini, Name(), "BounceAnim", BounceAnim);
		ExpireAnim = TGet_Class(ini, Name(), "ExpireAnim", ExpireAnim);
		TrailerAnim = TGet_Class(ini, Name(), "TrailerAnim", TrailerAnim);

		TrailerSeperation = ini.Get_Int(Name(), "TrailerSeperation", TrailerSeperation);
		DamageRadius = ini.Get_Int(Name(), "DamageRadius", DamageRadius);
		Warhead = TGet_Class(ini, Name(), "Warhead", Warhead);
		Weapon = TGet_Class(ini, Name(), "Weapon", Weapon);

		IsBouncer = ini.Get_Bool(Name(), "Bouncer", IsBouncer);
		IsTiled = ini.Get_Bool(Name(), "Tiled", IsTiled);
		if (ini.Is_Present(Name(), "ShouldUseCellDrawer")) {
			ShouldUseCellDrawer = ini.Get_Bool(Name(), "ShouldUseCellDrawer", true) ? 1 : 0;
		}
		IsUseNormalLight = ini.Get_Bool(Name(), "UseNormalLight", IsUseNormalLight);
		AttachedSystem = TGet_Class(ini, Name(), "AttachedSystem", AttachedSystem);
		KeyTable::Read(Visibility, ini, Name());
		Visibility.Translucency.Read(ini, Name(), "Translucency");
		Note_Invoker_Keys();
		KeyTable::Read(DamageKeys, ini, Name());
		KeyTable::Read(Impact, ini, Name());
		KeyTable::Read(Fires, ini, Name());
		// Phobos documents this name and reads XDrawOffset.ApplyBracketWidth.
		Place.IsXFromBracket = ini.Get_Bool(Name(), "XDrawOffset.ApplyBracketHeight", Place.IsXFromBracket);
		KeyTable::Read(Place, ini, Name());
		IsEmissiveKeyed = !ini.Get_String(Name(), "Emissive", "").empty();
		EmissiveStrength = Emissive_Parse_Strength(ini.Get_String(Name(), "Emissive", "").c_str(), std::max(Emissive_Anim_Default(IsTranslucent, IsUseNormalLight, Translucency, IsAnimatedTiberium), Emissive_Anim_Name_Default(Name())));

		Point2D random_rate = ini.Get_Point(Name(), "RandomRate", Point2D(-1, -1));
		if (random_rate.X != -1) {
			RandomRateMin = (random_rate.X > 0) ? TICKS_PER_MINUTE / random_rate.X : 0;
		}
		if (random_rate.Y != -1) {
			RandomRateMax = (random_rate.Y > 0) ? TICKS_PER_MINUTE / random_rate.Y : 0;
		}
		if (RandomRateMax < 0) {
			RandomRateMax = 0;
		}
		if (RandomRateMin > RandomRateMax) {
			RandomRateMin = RandomRateMax;
		}

		return(true);
	}
	return(false);
}


/// <summary>
/// Re-attaches the artwork this animation type names, for the theater the scenario is
/// being restored into.
/// </summary>
void AnimTypeClass::Post_Load(void)
{
	BASECLASS::Post_Load();

	Fetch_Voxel_Image();

	// Fetching the art fills frame counts of 0 and measures the middle frame, which decides the scorch an animation leaves.
	// The saved game may hold other values, so those are kept.
	int const stages = Stages;
	int const loop_end = LoopEnd;
	int const middle_index = MiddleFrameIndex;
	int const middle_width = MiddleFrameWidth;
	int const middle_height = MiddleFrameHeight;

	// The same files in the same order as for a new game: the file read with the type, then the one of the theater.
	if (!IsDemandLoad) {
		if (IsTheater) {
			char fullname[_MAX_FNAME+_MAX_EXT];	// Fully constructed iconset name.
			_makepath(fullname, NULL, NULL, Name(), TheaterClass::As_Reference(Scen->Theater).Suffix);
			ImageData = MFCD::Retrieve(fullname);
			if (ImageData == NULL) {
				_makepath(fullname, NULL, NULL, Name(), ".SHP");
				ImageData = MFCD::Retrieve(fullname);
			}
		} else {
			Load_Image(THEATER_NONE);
			if (IsNewTheater) {
				Load_Image(Scen->Theater);
				Set_Middle_Frame();
			}
		}
	}
	Stages = stages;
	LoopEnd = loop_end;
	MiddleFrameIndex = middle_index;
	MiddleFrameWidth = middle_width;
	MiddleFrameHeight = middle_height;
}


/// <summary>
/// Lists the members this animation type carries.
/// </summary>
/// <param name="stream">The stream carrying the members.</param>
void AnimTypeClass::Serialize(SaveStreamClass & stream)
{
	BASECLASS::Serialize(stream);

	stream.Serialize(HeapID);
	stream.Serialize(MiddleFrameIndex);
	// Art fetched on demand is fetched and measured again after a load.
	if (!stream.Is_Steady() || !IsDemandLoad) {
		stream.Serialize(MiddleFrameWidth);
		stream.Serialize(MiddleFrameHeight);
	}
	stream.Serialize(Damage);
	stream.Serialize(DamageDelay);
	stream.Serialize(Delay);
	stream.Serialize(Start);
	stream.Serialize(LoopStart);
	stream.Serialize(LoopEnd);
	stream.Serialize(Stages);
	stream.Serialize(Loops);
	stream.Serialize(Sound);
	stream.Serialize(ChainTo);
	stream.Serialize(DetailLevel);
	stream.Serialize(TranslucencyDetailLevel);
	stream.Serialize(RandomLoopDelayMin);
	stream.Serialize(RandomLoopDelayMax);
	stream.Serialize(RandomRateMin);
	stream.Serialize(RandomRateMax);
	stream.Serialize(Translucency);
	stream.Serialize(Spawns);
	stream.Serialize(SpawnCount);
	stream.Serialize(StartSound);
	stream.Serialize(BounceSound);
	stream.Serialize(ExpireSound);
	stream.Serialize(StopSound);
	stream.Serialize(BounceAnim);
	stream.Serialize(ExpireAnim);
	stream.Serialize(TrailerAnim);
	stream.Serialize(TrailerSeperation);
	stream.Serialize(Elasticity);
	stream.Serialize(MinZVel);
	stream.Serialize(MaxZVel);
	stream.Serialize(MaxXYVel);
	stream.Serialize(Warhead);
	stream.Serialize(Weapon);
	stream.Serialize(DamageRadius);
	stream.Serialize(TiberiumSpawnType);
	stream.Serialize(TiberiumSpreadRadius);
	stream.Serialize(YSortAdjust);
	stream.Serialize(YDrawOffset);
	stream.Serialize(ZAdjust);
	stream.Serialize(RunningFrames);
	stream.Serialize(IsFlamingGuy);
	stream.Serialize(IsVeins);
	stream.Serialize(IsMeteor);
	stream.Serialize(IsTiberiumChainReaction);
	stream.Serialize(IsTiberium);
	stream.Serialize(IsHideIfNoOre);
	stream.Serialize(IsBouncer);
	stream.Serialize(IsTiled);
	stream.Serialize(ShouldUseCellDrawer);
	stream.Serialize(IsUseNormalLight);
	stream.Serialize(IsDemandLoad);
	stream.Serialize(IsFreeAfterPlaying);
	stream.Serialize(IsAnimatedTiberium);
	stream.Serialize(IsAltPalette);
	stream.Serialize(CustomPalette);
	stream.Serialize(IsNormalized);
	stream.Serialize(MakeInfantry);
	stream.Serialize(MakeInfantryOwner);
	stream.Serialize(CreateUnit.Type);
	stream.Serialize(CreateUnit.Owner);
	stream.Serialize(CreateUnit.IsRequireOwner);
	stream.Serialize(CreateUnit.IsRemapAnim);
	stream.Serialize(CreateUnit.Mission);
	stream.Serialize(CreateUnit.AIMission);
	stream.Serialize(CreateUnit.Facing);
	stream.Serialize(CreateUnit.IsRandomFacing);
	stream.Serialize(CreateUnit.IsInheritFacings);
	stream.Serialize(CreateUnit.IsInheritTurretFacings);
	stream.Serialize(CreateUnit.IsAlwaysSpawnOnGround);
	stream.Serialize(CreateUnit.IsSpawnParachutedInAir);
	stream.Serialize(CreateUnit.IsConsiderPathfinding);
	stream.Serialize(CreateUnit.SpawnAnim);
	stream.Serialize(CreateUnit.SpawnHeight);
	stream.Serialize(Layer);
	stream.Serialize(IsFlat);
	stream.Serialize(IsDoubleThick);
	stream.Serialize(IsTranslucent);
	stream.Serialize(IsScorcher);
	stream.Serialize(IsFlameThrower);
	stream.Serialize(IsCraterForming);
	stream.Serialize(IsForceBigCraters);
	stream.Serialize(IsSticky);
	stream.Serialize(IsPingPong);
	stream.Serialize(IsReverse);
	stream.Serialize(IsShadow);
	stream.Serialize(IsShouldFogRemove);
	stream.Serialize(SpawnsParticle);
	stream.Serialize(NumParticles);
	stream.Serialize(SpawnsParticleRangeMinimum);
	stream.Serialize(SpawnsParticleRangeMaximum);
	stream.Serialize(IsPsiWarning);
	stream.Serialize(EmissiveStrength);
	stream.Serialize(IsEmissiveKeyed);
	if (stream.Revision() >= PHOBOS_KEYS_REVISION) {
		KeyTable::Serialize(Visibility, stream);
		stream.Serialize(AttachedSystem);
		KeyTable::Serialize(Place, stream);
		KeyTable::Serialize(Fires, stream);
		KeyTable::Serialize(Impact, stream);
		KeyTable::Serialize(DamageKeys, stream);
		stream.Serialize(Visibility.Translucency);
	}
	Note_Invoker_Keys();
	// IsArtMissing -- a cache of one failed art lookup; the lookup is made again.
	// ArtMissingTheater
}


ClassID AnimTypeClass::Class_ID(void) const
{
	return(ClassID_AnimTypeClass);
}


/// <summary>
/// Submits this animation type to the game state checksum.
/// This routine is used by the network sync check to prove that every machine in the game
/// is playing by the same rules.
/// </summary>
/// <param name="crc">The checksum engine to submit this object's data to.</param>
void AnimTypeClass::Compute_CRC(CRCEngine & crc) const
{
	BASECLASS::Compute_CRC(crc);
	crc(IsNormalized);
	crc(static_cast<int>(Layer));
	crc(IsFlat);
	crc(IsTranslucent);
	crc(IsScorcher);
	crc(IsFlameThrower);
	crc(IsCraterForming);
	crc(IsForceBigCraters);
	crc(IsSticky);
	crc(IsPingPong);
	crc(IsReverse);
	crc(IsShadow);
	crc(MiddleFrameIndex);
	crc(Damage);
	crc(DamageDelay);
	crc(IsTiberiumChainReaction);
	crc(IsHideIfNoOre);
	crc(Delay);
	crc(Start);
	crc(LoopStart);
	crc(LoopEnd);
	crc(Stages);
	crc(Sound);
	crc(DetailLevel);
	crc(TranslucencyDetailLevel);
	crc(RandomLoopDelayMin);
	crc(RandomLoopDelayMax);
	crc(Translucency);
	crc(IsTiled);
	crc(SpawnsParticle);
	crc(NumParticles);
	crc(IsPsiWarning);
	KeyTable::Compute_CRC(Place, crc);
	KeyTable::Compute_CRC(Fires, crc);
	KeyTable::Compute_CRC(Impact, crc);
	KeyTable::Compute_CRC(DamageKeys, crc);
	KeyTable::Compute_CRC(Visibility, crc);
}


/// <summary>
/// Fetches the animation type of the name specified, creating it if need be.
/// This routine is used while the rules are being processed, so that one section may refer
/// to an animation whose own section has not been reached yet.
/// </summary>
/// <param name="name">The INI name of the animation type to find.</param>
/// <returns>Returns with a pointer to the animation type that carries that name.</returns>
AnimTypeClass * AnimTypeClass::Find_Or_Make(char const * name)
{
	return(TFind_Or_Make<AnimTypeClass>(name, AnimTypes));
}


/// <summary>
/// Removes this animation type's references to the object specified.
/// This routine is called when an object is about to leave the game, so that the animation
/// will not chain to something that no longer exists.
/// </summary>
/// <param name="target">The object that is about to be removed from the game.</param>
void AnimTypeClass::Detach(AbstractClass const * target, bool all)
{
	if (ChainTo == target) {
		ChainTo = NULL;
	}
	KeyTable::Detach(Impact, target);
	KeyTable::Detach(Fires, target);
	if (target == AttachedSystem) {
		AttachedSystem = NULL;
	}
	if (Weapon == (WeaponTypeClass *)target) {
		Weapon = NULL;
	}
}


/// <summary>
/// Fetches the shape data to draw this animation with.
/// A demand loaded animation has no artwork read at scenario start, so this routine will
/// pull the shape file in the first time something actually needs to draw the animation.
/// </summary>
/// <returns>
/// Returns with a pointer to the shape data. Otherwise, NULL is returned. The miss is kept until
/// another theater misses or the type's art is read again, so repeated calls do not reopen the file.
/// </returns>
void const * AnimTypeClass::Get_Image_Data(void) const
{
	void const * data = ImageData;
	if (data == NULL && IsDemandLoad && !(IsArtMissing && ArtMissingTheater == Scen->Theater)) {
		DebugString("Demand loading image for %s\n", Full_Name());

		char fullname[_MAX_FNAME + _MAX_EXT];
		_makepath(fullname, NULL, NULL, !GraphicName.empty() ? Graphic_Name() : Name(), ".SHP");

		if (IsTheater) {
			_makepath(fullname, NULL, NULL, Name(), TheaterClass::As_Reference(Scen->Theater).Suffix);
		} else if (IsNewTheater) {
			Theater_Naming_Convention(fullname, Scen->Theater);
		}

		void * shape = Load_Demand_Shape(fullname);
		if (shape == NULL) {
			IsArtMissing = true;
			ArtMissingTheater = Scen->Theater;
			return(NULL);
		}

		((void const *&)ImageData) = shape;
		((AnimTypeClass*)this)->Load_Image(Scen->Theater);
		((AnimTypeClass*)this)->Set_Middle_Frame();

		data = ImageData;
	}
	return(data);
}


/// <summary>
/// Frees the demand loaded artwork for this animation.
/// This routine is called when an animation has finished playing, so that a rarely used
/// animation does not hold onto its shape data for the rest of the mission. Only those
/// animations that asked to be freed after playing will give their artwork up.
/// </summary>
void AnimTypeClass::Free_Image(void)
{
	if (IsDemandLoad && ImageData != NULL && IsFreeAfterPlaying) {
		DebugString("Freeing loaded image for %s\n", Full_Name());
		Free_Demand_Loaded_Shape(ImageData);
	}
}
