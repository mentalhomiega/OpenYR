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

/* $Header: /CounterStrike/ANIM.CPP 1     3/03/97 10:24a Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Dune                                                         *
 *                                                                                             *
 *                    File Name : ANIM.CPP                                                     *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : June 3, 1991                                                 *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 *   AnimClass::AI -- This is the low level anim processor.                                    *
 *   AnimClass::AnimClass -- The constructor for animation objects.                            *
 *   AnimClass::Attach_To -- Attaches animation to object specified.                           *
 *   AnimClass::Sort_Above -- Sorts the animation above the target specified.                  *
 *   AnimClass::Center_Coord -- Determine center of animation.                                 *
 *   AnimClass::Detach -- Remove animation if attached to target.                              *
 *   AnimClass::Do_Atom_Damage -- Do atom bomb damage centered around the cell specified.      *
 *   AnimClass::Draw_It -- Draws the animation at the location specified.                      *
 *   AnimClass::In_Which_Layer -- Determines what render layer the anim should be in.          *
 *   AnimClass::Init -- Performs pre-scenario initialization.                                  *
 *   AnimClass::Mark -- Signals to map that redrawing is necessary.                            *
 *   AnimClass::Middle -- Processes any middle events.                                         *
 *   AnimClass::Occupy_List -- Determines the occupy list for the animation.                   *
 *   AnimClass::Overlap_List -- Determines the overlap list for the animation.                 *
 *   AnimClass::Render -- Draws an animation object.                                           *
 *   AnimClass::Sort_Y -- Returns with the sorting coordinate for the animation.               *
 *   AnimClass::Start -- Processes initial animation side effects.                             *
 *   AnimClass::delete -- Returns an anim object back to the free pool.                        *
 *   AnimClass::new -- Allocates an anim object from the pool.                                 *
 *   AnimClass::~AnimClass -- Destructor for anim objects.                                     *
 *   Anim_From_Name -- Given a name, this finds the corresponding anim type.                   *
 *   Shorten_Attached_Anims -- Reduces attached animation durations.                           *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "always.h"

#include "anim.h"
#include "autotest.h"
#include "computerai.h"
#include "dbgprint.h"
#include "custompalette.h"

#include "_bench.h"
#include "_convert.h"
#include "_map.h"
#include "_palette.h"
#include "_rtti.h"
#include "_rules.h"
#include "_surface.h"
#include "_tactica.h"
#include "animtype.h"
#include "armortypes.h"
#include "bench.h"
#include "building.h"
#include "bullet.h"
#include "weapon.h"
#include "ccrand.h"
#include "cell.h"
#include "combat.h"
#include "conquer.h"
#include "crc.h"
#include "dbgprint.h"
#include "draw.h"
#include "effectdepth.h"
#include "emissive.h"
#include "globals.h"
#include "goptions.h"
#include "house.h"
#include "incdec.h"
#include "inline.h"
#include "lightcon.h"
#include "logic.h"
#include "overlay.h"
#include "overtype.h"
#include "particle.h"
#include "partsys.h"
#include "playerdisplay.h"
#include "renderscene.h"
#include "ringglow.h"
#include "rules.h"
#include "savestream.h"
#include "scenario.h"
#include "scheme.h"
#include "session.h"
#include "shapeset.h"
#include "smudtype.h"
#include "sun.h"
#include "syncrechook.h"
#include "tactical.h"
#include "techno.h"
#include "tiberium.h"
#include "tracker.h"
#include "voc.h"
#include "zbuffer.h"

#include "bench.hh"
#include "houstype.h"
#include "infantry.h"
#include "infatype.h"
#include "side.h"
#include "simmath.h"
#include "typelookup.h"

#include <algorithm>
#include <cmath>
#include <intrin.h>
#include <string>
#include <unordered_map>


bool AnimClass::TraceNew = false;


namespace {

// What the alternative drawer of an animation was made from: the place of a scheme in ColorSchemes, or -1 for no drawer,
// and the palette file it is drawn through, if any.
struct DrawerSource
{
	int Scheme = -1;
	std::string Palette;
};

// The drawers the animations of a game being loaded had. Post_Load_Game looks them up, when the schemes are in place.
std::unordered_map<AnimClass const *, DrawerSource> LoadedDrawers;

}


/***********************************************************************************************
 * AnimClass::AnimClass -- The constructor for animation objects.                              *
 *                                                                                             *
 *    This routine is used as the constructor of animation objects. It initializes and adds    *
 *    the animation object to the display and logic systems.                                   *
 *                                                                                             *
 * INPUT:   animnum  -- The animation number to start.                                         *
 *                                                                                             *
 *          coord    -- The location of the animation.                                         *
 *                                                                                             *
 *          timedelay-- The delay before the animation starts.                                 *
 *                                                                                             *
 *          loop     -- The number of times to loop this animation.                            *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/31/1994 JLB : Created.                                                                 *
 *   08/03/1994 JLB : Added a delayed affect parameter.                                        *
 *=============================================================================================*/
AnimClass::AnimClass(AnimTypeClass const * type, Coord const & coord, int timedelay, int loop, ShapeFlags_Type flags, int zadjust) :
	BASECLASS(),
	StageClass(),
	Class((AnimTypeClass *)type),
	xObject(NULL),
	OwnerHouse(HOUSE_NONE),
	AlternativeDrawer(NULL),
	AlternativeBrightness(NORMAL_LIGHT),
	ZAdjust(zadjust != 0 ? zadjust : (type != NULL ? ((AnimTypeClass const *)type)->ZAdjust : 0)),
	YSortAdjust(0),
	FlamingGuyCoords(COORD_NONE),
	FlamingGuyRetries(0),
	IsBuildingAnim(false),
	IsReversed(false),
	Bounce(),
	Loops(1),
	IsBouncing(false),
	IsAttachedToCell(false),
	IsToDeleteOnOverpass(false),
	IsInert(false),
	IsFogged(false),
	IsFlamingGuyEnd(false),
	AttachedBullet(NULL),
	IsHeld(false),
	IsHeldByMany(false),
	HeldBy(NULL),
	IsToDelete(false),
	TimeToDie(false),
	IsBrandNew(true),
	IsInvisible(false),
	IsDisabled(false),
	IsPaused(false),
	IsUnderTemporal(false),
	IsPsychicHidden(type != NULL && type->IsPsiWarning),
	IsStatusEffect(false),
	Delay(timedelay),
	Accum(1),
	TranslucencyLevel(0),
	ShapeFlags(flags),
	StartSoundVoc(VOC_NONE)
{
	Create_ID();
	Sync_Record_Anim(*this, coord, (uintptr_t)_ReturnAddress());

	// An animation with no type dies at once, as in gamemd (0x421EA0), and never joins the animation list.
	if (Class == NULL) {
		BASECLASS::Delete_Me();
		return;
	}
	Anims.Add(this);
	IsActive = true;
	if (TraceNew) {
		DebugString("AUTOTEST animnew frame %d %s at %d,%d,%d delay %d\n", (int)Frame, Class->Name(), coord.X, coord.Y, coord.Z, timedelay);
	}

	YSortAdjust = Class->YSortAdjust;

	if (Class->Stages == -1) {
		Class->Stages = ((ShapeSet *)Class->Get_Image_Data())->Get_Count() / (Class->IsShadow ? 2 : 1);
	}
	if (Class->LoopEnd == -1) {
		Class->LoopEnd = Class->Stages;
	}
	int delay = Class->Delay;
	if (Class->RandomRateMin != 0 || Class->RandomRateMax != 0) {
		if (Class->RandomRateMin <= Class->RandomRateMax) {
			delay = Random_Pick(Class->RandomRateMin, Class->RandomRateMax);
		}
	}
	if (Class->IsNormalized) {
		Set_Rate(Options.Normalize_Delay(delay));
	} else {
		Set_Rate(delay);
	}

	Set_Stage(0);

	IsAttachedToCell = Class->Place.IsTheaterPalette.value_or(false);

	if (Class->Layer == LAYER_AIR || Class->Layer == LAYER_TOP) {
		Height = Rule->FlightLevel;
	} else {
		HeightAGL = 0;
	}

	if (Class->IsReverse) {
		IsReversed = true;
		// The first frame is the last one of the loop, as gamemd's AnimClass constructor (0x421EA0) sets it.
		Set_Stage(Class->LoopEnd - 1);
		Set_Step(-Fetch_Step());
	}

	if (!Class->IsBouncer && !Class->IsMeteor) {
		BASECLASS::Unlimbo(coord);
	} else {
		IsBouncing = true;
		if (Class->IsMeteor) {
			Vector3 velocity = Random_Meteor_Velocity(Class->MaxXYVel, Class->MinZVel);

			int time = 70 - abs(Scen->RandomNumber() % 20);
			int x = coord.X - time * velocity.X;
			int y = coord.Y - time * velocity.Y;
			int z = coord.Z - time * velocity.Z;
			Coord ucoord(x, y, z);
			BASECLASS::Unlimbo(ucoord);
			Bounce.Init(Center_Coord(), Class->Elasticity, 1.4f, 0.0, velocity, 0.0);
		} else {
			BASECLASS::Unlimbo(coord);
			Coord center = Center_Coord() + Coord(0, 0, 10);
			int r1 = Scen->RandomNumber, r2 = Scen->RandomNumber, r3 = Scen->RandomNumber;
			float x = (abs(r3) % int(Class->MaxXYVel * 2)) - Class->MaxXYVel;
			float y = (abs(r2) % int(Class->MaxXYVel * 2)) - Class->MaxXYVel;
			float z = (abs(r1) % int(Class->MaxZVel - Class->MinZVel + 1.0)) + Class->MinZVel;

			Vector3 velocity(x, y, z);
			Bounce.Init(center, Class->Elasticity, 1.4f, 0.0, velocity, 0.0);
		}
	}

	/*
	**	Drop zone smoke always reveals the map around itself.
	*/
	if (Class == Rule->FlareAnim) {
		for (int index = 0; index < Houses.Count(); index++) {
			if (Houses[index]->Is_Player_View()) {
				Map.Sight_From(coord, Rule->DropZoneRadius / CELL_LEPTON_W, Houses[index], false);
			}
		}
	}

	loop = std::max(loop, 1) * Class->Loops;
	Loops = loop;
	Loops = std::max<int>(Loops, 1);

	/*
	**	If the animation starts immediately, then play the associated sound effect now.
	*/
	if (!Delay) {
		Start();
	}

	// A piece in flight gets its system with its first update.
	if (Class != NULL && Class->AttachedSystem != NULL && !IsBouncing && IsActive) {
		Update_Attached_System();
	}
}


/// <summary>
/// Constructs a blank animation object.
/// This constructor serves the load system, which creates an empty animation through the
/// class table and then fills it in from the save game. The animation joins the master
/// animation list but has no type and is nowhere on the map.
/// </summary>
AnimClass::AnimClass(void) :
	BASECLASS(),
	Class(NULL),
	xObject(NULL),
	OwnerHouse(HOUSE_NONE),
	Loops(1),
	AttachedBullet(NULL),
	IsHeld(false),
	IsHeldByMany(false),
	HeldBy(NULL),
	IsToDelete(false),
	TimeToDie(false),
	IsBrandNew(true),
	IsInvisible(false),
	IsDisabled(false),
	IsPaused(false),
	IsUnderTemporal(false),
	IsPsychicHidden(false),
	IsStatusEffect(false),
	Delay(0),
	Accum(0),
	AlternativeDrawer(NULL),
	AlternativeBrightness(NORMAL_LIGHT),
	ZAdjust(0),
	YSortAdjust(0),
	IsBuildingAnim(false),
	IsReversed(false),
	IsBouncing(false),
	IsAttachedToCell(false),
	IsToDeleteOnOverpass(false),
	StartSoundVoc(VOC_NONE),
	FlamingGuyRetries(0),
	TranslucencyLevel(0),
	ShapeFlags(SHAPE_NORMAL),
	IsInert(false),
	IsFogged(false),
	IsFlamingGuyEnd(false)
{
	Anims.Add(this);
	IsActive = true;
}


/***********************************************************************************************
 * AnimClass::~AnimClass -- Destructor for anim objects.                                       *
 *                                                                                             *
 *    This destructor handles removing the animation object from the system. It might require  *
 *    informing any object this animation is attached to that it is no longer attached.        *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   11/29/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
AnimClass::~AnimClass(void)
{
	StartSoundHandle.End_Looping();
	Delete_Attached_System();
	Detach_This_From_All(this, true);
	if (GameActive) {

		/*
		**	If this anim is attached to another object
		**	then check to see if this is the last anim attached to it. If this
		**	is the case, then inform the object that it is no longer attached to
		**	an animation.
		*/
		if (xObject != NULL) {
			ObjectClass * to = xObject;

			// A unit or infantryman does not hear of a deleted anim through the anim pointer tracker, so it drops an AttachEffect anim here.
			if (to->Is_Techno()) {
				to->As_TechnoClass()->AttachedEffects.Detach(to->As_TechnoClass(), this);
			}

			/*
			**	Scan for any other animations that are attached to the object that
			**	this animation is attached to. If there are no others, then inform the
			**	attached object of this fact.
			*/
			int index;
			for (index = 0; index < Anims.Count(); index++) {
				if (Anims[index] != this && Anims[index]->xObject == xObject) break;
			}

			/*
			**	Tell the object that it is no longer being damaged.
			*/
			if (index == Anims.Count()) {
				to->Fire_Out();
				to->IsAnimAttached = false;
			}
			Set_Ref(this, xObject, NULL);
		}
		Limbo();
	}

	AbstractTypePtrTracker.Delete(this);

	if (Class != NULL) {
		Class->Free_Image();
	}

	Set_Ref(this, xObject, NULL);
	Set_Ref(this, Invoker, NULL);
	Class = 0;

	if (Fetch_ID() == -2) {
		MoveFlashes.Delete(this);
	} else {
		Anims.Delete(this);
	}
}


/***********************************************************************************************
 * Anim_From_Name -- Given a name, this finds the corresponding anim type.                     *
 *                                                                                             *
 *    This routine will convert the supplied ASCII name into the animation type that it        *
 *    represents.                                                                              *
 *                                                                                             *
 * INPUT:   name  -- Pointer to the ASCII name to convert.                                     *
 *                                                                                             *
 * OUTPUT:  Returns with the animation type that matches the name specified. If no match could *
 *          be found, then ANIM_NONE is returned.                                              *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/06/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
AnimType Anim_From_Name(char const * name)
{
	if (name == NULL) return(ANIM_NONE);

	if (strcmpi(name, "<none>") == 0 || strcmpi(name, "none") == 0) return(ANIM_NONE);

	for (AnimType anim = ANIM_FIRST; anim < AnimTypes.Count(); anim++) {
		if (stricmp(AnimTypes[anim]->IniName, name) == 0) {
			return(anim);
		}
	}
	return(ANIM_NONE);
}


/***********************************************************************************************
 * Shorten_Attached_Anims -- Reduces attached animation durations.                             *
 *                                                                                             *
 *    This routine is used to reduce the amount of time any attached animations will process.  *
 *    Typical use of this is when an object is on fire and the object should now be destroyed  *
 *    but the attached animations are to run until completion before destruction can follow.   *
 *    This routine will make the animation appear to run its course, but in as short of time   *
 *    as possible. The shortening effect is achieved by reducing the number of times the       *
 *    animation will loop.                                                                     *
 *                                                                                             *
 * INPUT:   obj   -- Pointer to the object that all attached animations will be processed.     *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/11/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
void Shorten_Attached_Anims(ObjectClass * obj)
{
	if (obj != NULL) {
		for (int index = 0; index < Anims.Count(); index++) {
			AnimClass * anim = Anims[index];

			if (anim->xObject == obj) {
				anim->Loops = 0;
			}
		}
	}
}


/// <summary>
/// Starts a single-loop animation of the named animation type at a coordinate.
/// </summary>
/// <param name="name">The rules name of the animation type.</param>
/// <param name="coord">Where the animation plays.</param>
/// <param name="timedelay">The frames to wait before the animation starts.</param>
/// <param name="zadjust">The height adjustment of the animation.</param>
/// <param name="flags">The shape flags the animation is drawn with.</param>
/// <returns>The new animation, or NULL when no animation type has that name. Nothing is created then.</returns>
AnimClass * Spawn_Named_Anim(char const * name, Coord const & coord, int timedelay, int zadjust, ShapeFlags_Type flags)
{
	AnimTypeClass const * type = Find_Type<AnimTypeClass>(AnimTypes, name);
	if (type == NULL) {
		return(NULL);
	}
	return(new AnimClass(type, coord, timedelay, 1, flags, zadjust));
}


/// <summary>
/// Starts a wake animation at a coordinate, with the default timing and flags.
/// </summary>
/// <param name="where">Where the wake plays.</param>
/// <param name="wake">The animation, or NULL for none.</param>
void Spawn_Wake(Coord const & where, AnimTypeClass const * wake)
{
	if (wake != NULL) {
		new AnimClass(wake, where);
	}
}


// The wake animation the rules name.
void Spawn_Wake(Coord const & where)
{
	Spawn_Wake(where, Rule->Wake);
}


/***********************************************************************************************
 * AnimClass::Sort_Y -- Returns with the sorting coordinate for the animation.                 *
 *                                                                                             *
 *    This routine is used by the sorting system. Animations that are located in the ground    *
 *    layer will be sorted by this the value returned from this function.                      *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the sort coordinate to use for this animation.                        *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/17/1994 JLB : Created.                                                                 *
 *   12/15/1994 JLB : Handles flat anims (infantry decay anims).                               *
 *=============================================================================================*/
int AnimClass::Sort_Y(void) const
{
	return(BASECLASS::Sort_Y() + YSortAdjust);
}


/***********************************************************************************************
 * AnimClass::Center_Coord -- Determine center of animation.                                   *
 *                                                                                             *
 *    This support function will return the "center" of the animation. The actual coordinate   *
 *    of the animation may be dependant on if the the animation is attached to an object.      *
 *    In such a case, it must factor in the object's location.                                 *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns the coordinate of the center of the animation. The coordinate is in real   *
 *          game coordinates -- taking into consideration if the animation is attached.        *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/19/1994 JLB : Created.                                                                 *
 *   02/02/1996 JLB : Coordinate based on visual center of object.                             *
 *=============================================================================================*/
Coord AnimClass::Center_Coord(void) const
{
	if (xObject != NULL) {
		Coord center = xObject->Center_Coord() + BASECLASS::Center_Coord();
		if (Class->Place.Attached.Value == AnimPlaceKeys::PLACE_GROUND) {
			center.Z = Map.Get_Height_GL(center);
		}
		return(center);
	}
	return(BASECLASS::Center_Coord());
}


Point2D AnimClass::Render_Blend_Offset(void) const
{
	return(xObject != NULL ? xObject->Render_Blend_Offset() : Point2D(0, 0));
}


/***********************************************************************************************
 * AnimClass::Render -- Draws an animation object.                                             *
 *                                                                                             *
 *    This is the working routine that renders the animation shape. It gets called once        *
 *    per animation per frame. It needs to be fast.                                            *
 *                                                                                             *
 * INPUT:   bool; Should the animation be rendered in spite of render flag?                    *
 *                                                                                             *
 * OUTPUT:  bool; Was the animation rendered?                                                  *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/31/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
bool AnimClass::Render(Rect & rect, bool forced, bool extras_only) const
{
	if (Delay) return(false);
	return(BASECLASS::Render(rect, forced, extras_only));
}


// Adds to the flags the translucency an animation of the type is drawn with at the stage and at the level its
// building fades it to. Returns false when the animation is fully see-through and is not drawn.
static bool Add_Translucency(AnimTypeClass const & type, int stage, int level, bool on_cloaked, ShapeFlags_Type & flags)
{
	if (type.TranslucencyDetailLevel > Options.DetailLevel) {
		return(true);
	}
	if (type.IsTranslucent) {
		if (level >= TRANSLUCENCY_HIDDEN) return(false);
		if (stage > type.Stages * 0.6) {
			flags = ShapeFlags_Type(flags|SHAPE_TRANSLUCENT75);
		} else if (stage > type.Stages * 0.4) {
			flags = ShapeFlags_Type(flags|SHAPE_TRANSLUCENT50);
		} else if (stage > type.Stages * 0.2) {
			flags = ShapeFlags_Type(flags|SHAPE_TRANSLUCENT25);
		}
	} else if (int const percent = AnimClass::Translucency_Percent(type, stage, on_cloaked); percent > 0) {
		if (level >= TRANSLUCENCY_HIDDEN) return(false);
		if (percent == 25) {
			flags = ShapeFlags_Type(flags|SHAPE_TRANSLUCENT25);
		} else if (percent == 50) {
			flags = ShapeFlags_Type(flags|SHAPE_TRANSLUCENT50);
		} else if (percent == 75) {
			flags = ShapeFlags_Type(flags|SHAPE_TRANSLUCENT75);
		}
	} else if (level != 0) {
		if (level > TRANSLUCENCY_HIDDEN) return(false);
		flags = ShapeFlags_Type(flags|(level > 5 ? SHAPE_TRANSLUCENT50 : SHAPE_TRANSLUCENT25));
	}
	return(true);
}


/***********************************************************************************************
 * AnimClass::Draw_It -- Draws the animation at the location specified.                        *
 *                                                                                             *
 *    This routine is used to render the animation object at the location specified. This is   *
 *    how the map imagery gets updated.                                                        *
 *                                                                                             *
 * INPUT:   x,y      -- The pixel coordinates to draw the animation at.                        *
 *                                                                                             *
 *          window   -- The to base the draw coordinates upon.                                 *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/24/1994 JLB : Created.                                                                 *
 *   05/19/1995 JLB : Added white translucent effect.                                          *
 *=============================================================================================*/
void AnimClass::Draw_It(Point2D const & drawn, Rect const & cliprect) const
{
	Point2D const point = drawn + DrawOffset + Offset_By_Keys();

	// Yuri's Revenge draws a RING1 animation as a glow on the ground and not as its shape when Direct3D is
	// usable (0x422CA0). The glow is queued here and drawn after the frame's other objects.
	if (Rule->IsRing1Glow && DepthBuffer != NULL && stricmp(Class->Name(), "RING1") == 0) {
		int const rate = Fetch_Rate();
		int const elapsed = rate * Fetch_Stage() - Fetch_Time_Left() + rate;
		Point2D const center = point + cliprect.Top_Left();
		int const depth = (unsigned short)(DepthBuffer->Get_Scroll() + DepthBuffer->Bounds.Y - center.Y) + ZAdjust + Class->YDrawOffset - TacticalMap->Z_Lepton_To_Pixel(Height) - 2;
		Ring_Glow_Add(center, elapsed, Class->Stages * rate, depth, cliprect);
		return;
	}

	unsigned const min_frame_rate = Detail_Min_Frame_Rate();
	if (!IsInvisible && !IsPsychicHidden && Is_Shown_To_View() && Class->DetailLevel <= Options.DetailLevel && (Class->DetailLevel <= 1 || LastFramesPerSecond >= min_frame_rate) && (!IsFogged || !Class->IsShouldFogRemove)) {
		BStart(BENCH_ANIMS);
		ShapeSet const * shapefile = (ShapeSet const *)Get_Image_Data();

		if (shapefile != NULL) {
			ShapeFlags_Type flags = ShapeFlags;
			int shapenum = Class->Start + Fetch_Stage();

			// A warped animation starts at half or three quarters translucent; the translucency below is added to that, as the bit flags combine (0x422CA0).
			if (IsUnderTemporal) {
				flags = ShapeFlags_Type(flags|(Class->IsDoubleThick ? SHAPE_TRANSLUCENT75 : SHAPE_TRANSLUCENT50));
			}

			/*
			**	If the translucent table hasn't been determined yet, then check to see if it
			**	should use the white or normal translucent tables.
			*/
			if (!Add_Translucency(*Class, Fetch_Stage(), TranslucencyLevel, Is_On_Cloaked(), flags)) {
				return;
			}

			if ((flags & SHAPE_DARKEN) == 0) {
				flags = ShapeFlags_Type(flags|SHAPE_ALPHA);
			}

			int height = HeightAGL;
			int brightness = Draw_Brightness();
			ConvertClass * convert = Draw_Converter();

			/*
			**	Draw the animation shape.
			*/
			if (IsBouncing && Class->Impact.IsFlightShadowDrawn) {
				Point2D drawpoint(point.X, point.Y + Class->YDrawOffset + TacticalMap->Z_Lepton_To_Pixel(height));
				Draw_Shape(*LogicalSurface, *convert, shapefile, shapenum, drawpoint, cliprect, ShapeFlags_Type(SHAPE_DARKEN|SHAPE_CENTER|SHAPE_WIN_REL|SHAPE_ZGRAD), NULL, Class->YDrawOffset - TacticalMap->Z_Lepton_To_Pixel(Height));
			}

			// The bounce pass above draws ordinary light; only the picture itself is emissive. The picture of an
			// AttachEffect animation, such as a bubble round a unit, is a status mark and not a lamp, so it glows
			// only when its type has an Emissive= key (Emissive_Strength).
			// A translucent picture keeps the share of its mask that its opacity lets through: 25 percent
			// translucency is three quarters opaque, as the blitter's opacity is.
			int const opacity = Shape_Opacity(flags);
			unsigned char const emissive_strength = Emissive_Is_Enabled() && (flags & SHAPE_DARKEN) == 0 ? Emissive_Strength() : (unsigned char)0;
			EmissiveDrawScope emissive_scope(Emissive_Scale_By_Opacity(emissive_strength, opacity));

			if (Class->IsTiled) {
				int frameheight = shapefile->Get_Rect(0).Height;
				Point2D origin = point;
				if (Class->Place.TileInterval > 0) {
					frameheight = Class->Place.TileInterval;
				}
				Point2D drawpoint = origin - Point2D(0, Class->Place.IsTiledFromCenter ? 0 : frameheight / 2);
				// An empty first frame gives a tile no height, so there is nothing to stack.
				bool done = frameheight <= 0;
				// Each tile is depth-tested and sits 50 pixels toward the camera, then a tile and a half farther for every tile up the screen (0x422CA0).
				int height_offset = ZAdjust + Class->YDrawOffset - TacticalMap->Z_Lepton_To_Pixel(Height) - 50;
				while (!done) {
					Draw_Shape(*LogicalSurface, Class->CustomPalette.empty() ? *AnimDrawer : *convert, shapefile, shapenum, Point2D(origin.X, drawpoint.Y + Class->YDrawOffset), TacticalRect, ShapeFlags_Type(flags|SHAPE_ZGRAD), NULL, height_offset, ZGRAD_90DEG, brightness);
					if (drawpoint.Y < 0) done = true;
					height_offset -= frameheight / 2 + frameheight;
					drawpoint.Y -= frameheight;
				}
			} else if (Class->IsFlat) {
				Draw_Shape(*LogicalSurface, *convert, shapefile, shapenum, Point2D(point.X, point.Y + Class->YDrawOffset), cliprect, ShapeFlags_Type(flags|SHAPE_ZGRAD), NULL, ZAdjust + Class->YDrawOffset - TacticalMap->Z_Lepton_To_Pixel(Height) - 3, ZGRAD_GROUND, brightness);
			} else {
				Draw_Shape(*LogicalSurface, *convert, shapefile, shapenum, Point2D(point.X, point.Y + Class->YDrawOffset), cliprect, ShapeFlags_Type(flags|SHAPE_ZGRAD), NULL, Draw_ZAdjust() + Class->YDrawOffset - TacticalMap->Z_Lepton_To_Pixel(Height) - 2, ZGRAD_90DEG, brightness);
			}

			// Yuri's Revenge draws the shadow of an upright animation after the picture, at the draw point
			// without the Y draw offset and without a depth test. Flat and tiled animations have none.
			if (Class->IsShadow && !Class->IsTiled && !Class->IsFlat) {
				EmissiveDrawScope shadow_scope(0);
				Draw_Shape(*LogicalSurface, *convert, shapefile, shapenum + shapefile->Get_Count() / 2, point, cliprect, ShapeFlags_Type((flags & ~SHAPE_TRANSLUCENT75)|SHAPE_DARKEN|SHAPE_CENTER|SHAPE_WIN_REL), NULL, -2 - TacticalMap->Z_Lepton_To_Pixel(Height), ZGRAD_GROUND, brightness);
			}

			if (Class->IsFlamingGuy && !IsFalling) {
				shapenum += shapefile->Get_Count() / 2;
				Draw_Shape(*LogicalSurface, *convert, shapefile, shapenum, Point2D(point.X, point.Y + Class->YDrawOffset), cliprect, ShapeFlags_Type(SHAPE_DARKEN|SHAPE_CENTER|SHAPE_WIN_REL|SHAPE_ZGRAD), NULL, ZAdjust + Class->YDrawOffset - TacticalMap->Z_Lepton_To_Pixel(Height) - 3, ZGRAD_GROUND, brightness);
			}
		}
		BEnd(BENCH_ANIMS);
	}
}


/// <summary>
/// Fetches the light this animation's picture is drawn at.
/// </summary>
int AnimClass::Draw_Brightness(void) const
{
	if (Class->IsUseNormalLight || (Class->IsAltPalette && !Class->Place.IsAltPaletteLit.value_or(true))) {
		return(NORMAL_LIGHT);
	}
	if (Class->IsVeins || IsAttachedToCell) {
		return(Map[Render_Coord().As_Cell()].TileBrightness);
	}
	if (AlternativeDrawer != NULL) {
		return(AlternativeBrightness);
	}
	return(Map[Render_Coord().As_Cell()].Brightness);
}


/// <summary>
/// Fetches the depth adjustment this animation's picture is drawn at: its own, or for an effect on a building the one
/// that keeps the building's body from hiding part of it (effectdepth.h).
/// The building's own animations, those of units and those put behind something on purpose keep their own.
/// </summary>
int AnimClass::Draw_ZAdjust(void) const
{
	bool const is_effect = !Class->IsFlat && !Class->IsTiled && !Class->IsFlamingGuy && !IsBuildingAnim && ZAdjust <= 0
		&& (xObject == NULL || xObject->RTTI == RTTI_BUILDING);
	ShapeSet const * const shape = is_effect ? (ShapeSet const *)Class->Get_Image_Data() : NULL;
	if (shape == NULL || stricmp(Class->Name(), "RING1") == 0) {
		return(ZAdjust);
	}
	// What the picture's height adds to the adjustment.
	int const lift = Class->YDrawOffset - TacticalMap->Z_Lepton_To_Pixel(Height) - 2;
	return(Effect_Depth_Offset(Render_Coord(), DrawOffset + Point2D(0, Class->YDrawOffset), *shape, Class->Start + Fetch_Stage(), ZAdjust + lift) - lift);
}


/// <summary>
/// Fills the render item with what the draws of this animation read.
/// The drawer of the animation's cell is made first if a cell animation's cell has none yet.
/// </summary>
void AnimClass::Fill_Render(AnimRenderItem & item) const
{
	item.Class = Class;
	item.Place = Render_Coord();
	item.AttachedTo = xObject;
	item.Height = Height;
	item.HeightAboveGround = IsBouncing ? (int)HeightAGL : 0;
	item.DrawOffset = DrawOffset + Offset_By_Keys();
	item.Stage = Fetch_Stage();
	item.Rate = Fetch_Rate();
	item.Elapsed = item.Rate * item.Stage - Fetch_Time_Left() + item.Rate;
	item.ShapeFlags = ShapeFlags;
	item.ZAdjust = Draw_ZAdjust();
	item.TranslucencyLevel = TranslucencyLevel;
	item.Drawer = Draw_Converter();
	item.Brightness = Draw_Brightness();
	item.EmissiveStrength = Emissive_Strength();
	item.IsDelayed = Delay != 0;
	item.IsInLimbo = IsInLimbo;
	item.IsOnCloaked = Is_On_Cloaked();
	item.IsHidden = IsInvisible || IsPsychicHidden || !Is_Shown_To_View() || (IsFogged && Class->IsShouldFogRemove);
	item.IsHeldByFog = !IsBuildingAnim && Class->IsShouldFogRemove && Map.Is_Fogged(Center_Coord());
	item.IsUnderTemporal = IsUnderTemporal;
	item.IsBouncing = IsBouncing;
	item.IsFalling = IsFalling;
}


/// <summary>
/// Renders an animation from its render item, as Render does from the animation.
/// </summary>
/// <param name="cliprect">The clipping rectangle to draw within. It is narrowed to the
/// tactical map before use.</param>
/// <param name="forced">Should the animation be drawn even if it did not ask for a
/// redraw?</param>
/// <returns>bool; Was the animation drawn?</returns>
bool AnimClass::Render_Item(AnimRenderItem const & item, Rect & cliprect, bool forced)
{
	if (item.IsDelayed || (MainWindow && !((forced || item.IsToDisplay) && !item.IsInLimbo))) {
		return(false);
	}

	Point2D point;
	if (!TacticalMap->Coord_To_Pixel(item.Place, point)) {
		return(false);
	}

	cliprect = Intersect(cliprect, TacticalRect);
	if (cliprect.X > TacticalRect.X) {
		point.X += TacticalRect.X - cliprect.X;
	}
	if (cliprect.Y > TacticalRect.Y) {
		point.Y += TacticalRect.Y - cliprect.Y;
	}
	if (item.AttachedTo != NULL) {
		point += item.AttachedTo->Render_Blend_Offset();
	}
	Draw_Item(item, point, cliprect);
	return(true);
}


/// <summary>
/// Draws an animation from its render item, as Draw_It does from the animation.
/// </summary>
/// <param name="drawn">The screen location to draw the animation at (centered).</param>
/// <param name="cliprect">The clipping rectangle to draw within.</param>
void AnimClass::Draw_Item(AnimRenderItem const & item, Point2D const & drawn, Rect const & cliprect)
{
	AnimTypeClass const & type = *item.Class;
	Point2D const point = drawn + item.DrawOffset;
	// How far toward the camera the picture's height puts it.
	int const lift = type.YDrawOffset - TacticalMap->Z_Lepton_To_Pixel(item.Height);

	if (Rule->IsRing1Glow && DepthBuffer != NULL && stricmp(type.Name(), "RING1") == 0) {
		Point2D const center = point + cliprect.Top_Left();
		int const depth = (unsigned short)(DepthBuffer->Get_Scroll() + DepthBuffer->Bounds.Y - center.Y) + item.ZAdjust + lift - 2;
		Ring_Glow_Add(center, item.Elapsed, type.Stages * item.Rate, depth, cliprect);
		return;
	}

	ShapeSet const * const shapefile = (ShapeSet const *)type.Get_Image_Data();
	bool const detailed_enough = type.DetailLevel <= Options.DetailLevel && (type.DetailLevel <= 1 || LastFramesPerSecond >= Detail_Min_Frame_Rate());
	if (item.IsHidden || !detailed_enough || shapefile == NULL) {
		return;
	}

	ShapeFlags_Type flags = item.ShapeFlags;
	if (item.IsUnderTemporal) {
		flags = ShapeFlags_Type(flags|(type.IsDoubleThick ? SHAPE_TRANSLUCENT75 : SHAPE_TRANSLUCENT50));
	}
	if (!Add_Translucency(type, item.Stage, item.TranslucencyLevel, item.IsOnCloaked, flags)) {
		return;
	}
	if ((flags & SHAPE_DARKEN) == 0) {
		flags = ShapeFlags_Type(flags|SHAPE_ALPHA);
	}

	ShapeFlags_Type const shadow_flags = ShapeFlags_Type(SHAPE_DARKEN|SHAPE_CENTER|SHAPE_WIN_REL|SHAPE_ZGRAD);
	Point2D const picture_point(point.X, point.Y + type.YDrawOffset);
	int const frame = type.Start + item.Stage;
	ConvertClass & drawer = *item.Drawer;

	BStart(BENCH_ANIMS);
	if (item.IsBouncing && type.Impact.IsFlightShadowDrawn) {
		Draw_Shape(*LogicalSurface, drawer, shapefile, frame, Point2D(point.X, picture_point.Y + TacticalMap->Z_Lepton_To_Pixel(item.HeightAboveGround)), cliprect, shadow_flags, NULL, lift);
	}

	// The picture is emissive by the share of its mask that its translucency lets through. The bounce pass above
	// and the shadow are not.
	unsigned char const strength = Emissive_Is_Enabled() && (flags & SHAPE_DARKEN) == 0 ? item.EmissiveStrength : (unsigned char)0;
	EmissiveDrawScope const emissive_scope(Emissive_Scale_By_Opacity(strength, Shape_Opacity(flags)));
	ShapeFlags_Type const picture_flags = ShapeFlags_Type(flags|SHAPE_ZGRAD);

	if (type.IsTiled) {
		// The tiles go up the screen from the draw point to its top, each a tile and a half farther from the camera.
		int const tile_height = type.Place.TileInterval > 0 ? type.Place.TileInterval : shapefile->Get_Rect(0).Height;
		int depth = item.ZAdjust + lift - 50;
		for (int y = point.Y - (type.Place.IsTiledFromCenter ? 0 : tile_height / 2); tile_height > 0; y -= tile_height) {
			Draw_Shape(*LogicalSurface, type.CustomPalette.empty() ? *AnimDrawer : drawer, shapefile, frame, Point2D(point.X, y + type.YDrawOffset), TacticalRect, picture_flags, NULL, depth, ZGRAD_90DEG, item.Brightness);
			if (y < 0) {
				break;
			}
			depth -= tile_height / 2 + tile_height;
		}
	} else if (type.IsFlat) {
		Draw_Shape(*LogicalSurface, drawer, shapefile, frame, picture_point, cliprect, picture_flags, NULL, item.ZAdjust + lift - 3, ZGRAD_GROUND, item.Brightness);
	} else {
		Draw_Shape(*LogicalSurface, drawer, shapefile, frame, picture_point, cliprect, picture_flags, NULL, item.ZAdjust + lift - 2, ZGRAD_90DEG, item.Brightness);
	}

	// The shadow of an upright animation is the second half of the shape file, drawn at the draw point without a depth test.
	int const shadow_frame = frame + shapefile->Get_Count() / 2;
	if (type.IsShadow && !type.IsTiled && !type.IsFlat) {
		EmissiveDrawScope const shadow_scope(0);
		Draw_Shape(*LogicalSurface, drawer, shapefile, shadow_frame, point, cliprect, ShapeFlags_Type((flags & ~SHAPE_TRANSLUCENT75)|SHAPE_DARKEN|SHAPE_CENTER|SHAPE_WIN_REL), NULL, -2 - TacticalMap->Z_Lepton_To_Pixel(item.Height), ZGRAD_GROUND, item.Brightness);
	}
	if (type.IsFlamingGuy && !item.IsFalling) {
		Draw_Shape(*LogicalSurface, drawer, shapefile, shadow_frame, picture_point, cliprect, shadow_flags, NULL, item.ZAdjust + lift - 3, ZGRAD_GROUND, item.Brightness);
	}
	BEnd(BENCH_ANIMS);
}


/***********************************************************************************************
 * AnimClass::Mark -- Signals to map that redrawing is necessary.                              *
 *                                                                                             *
 *    This routine is used by the animation logic system to inform the map that the cells      *
 *    under the animation must be rerendered.                                                  *
 *                                                                                             *
 * INPUT:                                                                                      *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/31/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
bool AnimClass::Mark(MarkType mark)
{
	if (BASECLASS::Mark(mark)) {
		return(true);
	}
	return(false);
}


/***********************************************************************************************
 * AnimClass::Occupy_List -- Determines the occupy list for the animation.                     *
 *                                                                                             *
 *    Animations always occupy only the cell that their center is located over. As such, this  *
 *    routine always returns a simple (center cell) occupation list.                           *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the occupation list for the animation.                                *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   03/19/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
Cell const * AnimClass::Occupy_List(bool) const
{
	static Cell _simple[] = {REFRESH_EOL};

	return(_simple);
}


/// <summary>
/// Handles a frame of bounce physics for the animation.
/// Meteors and other tumbling animations travel by this routine. When the animation
/// strikes the ground it spawns its impact animation, plays its impact sound, and damages
/// anything standing close enough to the point of impact.
/// </summary>
/// <returns>Returns with the state of the bounce: BOUNCE_IMPACT when the animation has just
/// struck the ground and BOUNCE_SETTLED when it has finished bouncing and deleted itself.</returns>
BounceResultType AnimClass::Bounce_AI(void)
{
	BounceClass & bounce = Bounce;
	BounceResultType bounce_result = bounce.AI();

	if (Class->IsMeteor) {
		bounce.Velocity.Z += bounce.Gravity;
	}

	switch (bounce_result) {
		case BOUNCE_IMPACT: {
			if (Class->BounceAnim != NULL) {
				new AnimClass(Class->BounceAnim, Center_Coord());
			}
			if ((unsigned char)Class->BounceSound != UCHAR_MAX) {
				Sound_Effect(Class->BounceSound, Center_Coord());
			}
			ObjectClass * optr = Map[bounce.Get_Bounce_Coord()].Cell_Occupier();
			while (optr != NULL) {
				Coord cdiff = bounce.Get_Bounce_Coord() - optr->Center_Coord();
				int rad = abs(cdiff.X) + abs(cdiff.Y);
				if (rad <= Class->DamageRadius) {
					int damage = (int)Class->Damage;
					optr->Take_Damage(damage, TacticalMap->Z_Lepton_To_Pixel(rad), Class->Warhead);
				}
				optr = optr->Next;
			}
			break;
		}
		case BOUNCE_SETTLED:
			Delete_Me();
			break;
	}

	PositionCoord = bounce.Get_Bounce_Coord();

	return(bounce_result);
}


/// <summary>
/// Tells whether the local player can see a psychic warning on a cell.
/// A warning is never shown to the owner's side, which is the owner and its allies. Otherwise
/// it is shown only while one of the local player's powered psychic detectors has the cell
/// within its radius, measured from the center of the detector to the center of the cell.
/// </summary>
/// <returns>Returns true when the local player sees the warning.</returns>
static bool Psychic_Warning_Seen(CellClass const & cell, HouseClass const * owner)
{
	HouseClass const * viewer = PlayerPtr;
	if (viewer == NULL || viewer->Is_Ally(owner)) {
		return(false);
	}

	Coord const target = cell.Center_Coord();
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass const * detector = Buildings[index];
		if (detector->House != viewer || detector->Class->PsychicDetectionRadius <= 0 || !detector->Is_Powered_On()) {
			continue;
		}

		Coord const center = detector->Center_Coord();
		double const dx = center.X - target.X;
		double const dy = center.Y - target.Y;
		double const dz = center.Z - target.Z;
		int const distance = (int)Sim_Sqrt(dx * dx + dy * dy + dz * dz);
		if (distance <= detector->Class->PsychicDetectionRadius * CELL_LEPTON_W) {
			return(true);
		}
	}
	return(false);
}


void AnimClass::Follow_Firer(WeaponTypeClass const & weapon, int which, int burst_index)
{
	FiringWeapon = &weapon;
	FiringSlot = which;
	FiringBurst = burst_index;
}


/// <summary>
/// Keeps a firing animation with Anim.Update at the mounting it started from, and gives it the entry of the weapon's
/// Anim list for the direction the firer faces by now.
/// </summary>
void AnimClass::Update_Firing_Anim(void)
{
	TechnoClass const * const firer = xObject != NULL ? xObject->As_TechnoClass() : NULL;
	if (firer == NULL) {
		return;
	}
	if (FiringWeapon->Anim_Picks_By_Facing()) {
		AnimTypeClass * const type = const_cast<AnimTypeClass *>(FiringWeapon->Anim[Shape_Facing_Index(firer->Fire_Direction(), FiringWeapon->Anim.Count())]);
		if (type != NULL && type != Class) {
			AUTOTEST_LOG("firing anim of %s turns from %s to %s\n", firer->TClass->Name(), Class->Name(), type->Name());
			Class = type;
		}
	}
	PositionCoord = firer->Mounting_Coord(FiringSlot, FiringBurst) - firer->Center_Coord();
}


/***********************************************************************************************
 * AnimClass::AI -- This is the low level anim processor.                                      *
 *                                                                                             *
 *    This routine is called once per frame per animation. It handles transition between       *
 *    animation frames and marks the map for redraw as necessary.                              *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   Speed is of upmost importance.                                                  *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/31/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
void AnimClass::AI(void)
{
	if (FiringWeapon != NULL) {
		Update_Firing_Anim();
	}

	// Re-aims the start sound on every update, and starts an endless loop again once it has ended, as gamemd's
	// AnimClass::Update (0x423AC0) does. An inert animation leaves its sound at the last place it was aimed.
	if (!IsInert && StartSoundVoc != VOC_NONE) {
		Follow_Sound(StartSoundVoc, Center_Coord(), &StartSoundHandle);
	}

	// Follows its object from layer to layer (Phobos).
	if (xObject != NULL && Class->Place.IsObjectLayer.value_or(false) && Layer != LAYER_NONE && Layer != In_Which_Layer()) {
		Map.Submit(this);
	}

	if (Class->IsPsiWarning) {
		HouseClass const * owner = Owner_House();
		IsPsychicHidden = !Psychic_Warning_Seen(Map[Center_Coord()], owner);
	}

	if (Class->IsHideIfNoOre) {
		IsInvisible = Map[Center_Coord()].Tiberium_Value() <= std::abs(Class->Place.OreThreshold);
	}

	if (Class->IsFlamingGuy) {
		Flaming_Guy_AI();
		BASECLASS::AI();
	}

	if (Class->MakeInfantry != -1 || Class->CreateUnit.Type != NULL) {
		Mark_Infantry_Spot(true);
	}

	if (IsBouncing) {
		if (Class->AttachedSystem != NULL && AttachedSystem == NULL) {
			Update_Attached_System();
		}
		BounceResultType bounce_result = Bounce_AI();
		if (bounce_result == BOUNCE_SETTLED || bounce_result == BOUNCE_IMPACT) {
			bool water = Map[(Coord const &)PositionCoord].Land_Type() == LAND_WATER;
			bool bridge = PositionCoord.Z >= Map.Get_Height_GL(PositionCoord) + BRIDGE_LEPTON_HEIGHT;

			if (Impact_By_Keys(water && !bridge)) {
				// Done as the type's own keys say.
			} else if (water && !bridge) {
				// Rules may leave Wake or SplashList empty; then nothing is shown.
				int const splashes = Rule->SplashList.Count();
				if (Class->IsMeteor) {
					if (splashes > 0 && Rule->SplashList[splashes - 1] != NULL) {
						new AnimClass(Rule->SplashList[splashes - 1], PositionCoord + Coord(0, 0, 3));
					}
				} else {
					Spawn_Wake(PositionCoord);
					if (splashes > 0 && Rule->SplashList[0] != NULL) {
						new AnimClass(Rule->SplashList[0], PositionCoord + Coord(0, 0, 3));
					}
				}
			} else {
				if (Class->ExpireAnim != NULL) {
					Vector3 bouncecoord = Bounce.MyCoord;
					new AnimClass(Class->ExpireAnim, Coord(bouncecoord.X, bouncecoord.Y, bouncecoord.Z), 0, 1, ShapeFlags_Type(SHAPE_CENTER|SHAPE_WIN_REL|SHAPE_ZGRAD), -30);
					Explosion_Damage(Bounce.Get_Bounce_Coord(), Class->Damage, NULL, Class->Warhead);
					Combat_Lighting(Bounce.Get_Bounce_Coord(), Class->Damage, Class->Warhead);
				}
				if (Class->ExpireSound != VOC_NONE) {
					Sound_Effect(Class->ExpireSound, Center_Coord());
				}
			}

			if (!water || bridge) {
				Coord coord = Bounce.Get_Bounce_Coord();
				if (Class->Spawns != NULL && Class->SpawnCount > 0) {
					int count = Random_Pick(0, Class->SpawnCount) + Random_Pick(0, Class->SpawnCount);
					for (int i = 0; i < count; i++) {
						new AnimClass(Class->Spawns, coord);
					}
				}

				if (Rule->CraterLevel > 0 && Class->IsMeteor && !bridge) {
					Map.Deform_Terrain(coord.As_Cell(), false);
					if (Rule->CraterLevel > 1) {
						for (int dir = FACING_FIRST; dir < FACING_COUNT; dir++) {
							if (dir % 2 != 0 || Rule->CraterLevel > 2) {
								Map.Deform_Terrain(Adjacent_Cell(Cell(coord), (FacingType)dir), false);
							}
						}
						if (Rule->CraterLevel > 3) {
							Map.Deform_Terrain(coord.As_Cell(), false);
						}
					}
				}

				Rect updaterect(0, 0, 0, 0);
				if (Class->IsTiberium && !bridge) {
					for (int x = -Class->TiberiumSpreadRadius; x <= Class->TiberiumSpreadRadius; x++) {
						for (int y = -Class->TiberiumSpreadRadius; y <= Class->TiberiumSpreadRadius; y++) {
							if (Gamemd_Length_2D(x, y) <= Class->TiberiumSpreadRadius) {
								CellClass * cellptr = &Map[Adjacent_Cell(Cell(coord), FacingType(x))];
								if (cellptr->Can_Tiberium_Germinate(NULL) && Class->TiberiumSpawnType != NULL) {
									new OverlayClass(OverlayTypes[Class->TiberiumSpawnType->HeapID + Random_Pick(0, 3)], cellptr->Fetch_CellID());
									cellptr->OverlayData = Random_Pick(0, 2);
									Rect overlayrect = cellptr->Overlay_Render_Rect();
									overlayrect.Y -= TacticalRect.Y;
									updaterect = Union(updaterect, overlayrect);
								}
							}
						}
					}
					TacticalMap->Register_Dirty_Area(updaterect);
				}
			}

			// Bounce_AI has already deleted a settled animation, so it is not deleted twice.
			if (bounce_result == BOUNCE_IMPACT) {
				Delete_Me();
			}
			return;
		}
	}

	if (IsActive && !IsToDelete) {
		if (Class->TrailerAnim != NULL && (Class->TrailerSeperation == 1 || (Frame % Class->TrailerSeperation == 0))) {
			AnimClass * const puff = new AnimClass(Class->TrailerAnim, Center_Coord(), 1);
			puff->Copy_Invoker(*this);
		}
	}

	/*
	**	Special case check to make sure that building on top of a smoke marker
	**	causes the smoke marker to vanish.
	*/
	if (Class == Rule->FlareAnim && Map[Center_Coord()].Cell_Building()) {
		IsToDelete = true;
	}

	/*
	**	Delete this animation and bail early if the animation is flagged to be deleted
	**	immediately.
	*/
	if (IsToDelete) {
		Delete_Me();
		return;
	}

	/*
	**	If this is a brand new animation, then don't process it the first logic pass
	**	since it might end up skipping the first animation frame before it has had a
	**	chance to draw it.
	*/
	if (IsBrandNew) {
		IsBrandNew = false;
		return;
	}

	if (Delay) {
		Delay--;
		if (!Delay) {
			Start();
		}
	} else if (IsActive) {
		if (Class->IsVeins) {
			Vein_Attack_AI();
		}

		if (Class->IsAnimatedTiberium) {
			OverlayType overlay = Map[Center_Coord() - Coord(CELL_LEPTON * 1.5, CELL_LEPTON * 1.5, 0)].Overlay;
			if (overlay == OVERLAY_NONE || OverlayTypes[overlay]->CellAnim != Class) {
				IsToDelete = true;
			}
		}

		if (Class->Stages == -1) {
			Class->Stages = ((ShapeSet const *)Class->Get_Image_Data())->Get_Count();
		}
		if (Class->LoopEnd == -1) {
			Class->LoopEnd = Class->Stages;
		}

		/*
		**	This is necessary because there is no recording of animations on the map
		**	and thus the animation cannot be intelligently flagged for redraw. Most
		**	animations move fast enough that they would need to be redrawn every
		**	game frame anyway so this isn't TOO bad.
		*/
		Mark(MARK_CHANGE);

		if (!IsDisabled && !IsPaused && StageClass::Graphic_Logic()) {
			int stage = Fetch_Stage();

			/*
			**	If this animation is attached to another object and it is a
			**	damaging kind of animation, then do the damage to the other
			**	object.
			*/
			// Damage.ApplyOncePerLoop deals the whole Damage once, on the frame that Damage.Delay names (Phobos).
			bool const is_first = stage == std::max(Class->DamageDelay - 1, 1);
			bool const is_once = Class->DamageKeys.IsOncePerLoop;
			if (Class->Damage > 0 && !IsBouncing && (is_once ? is_first : Class->DamageDelay <= 1 || stage % Class->DamageDelay == 0)) {
				if (is_once) {
					Accum = (int)(Class->Damage + 0.5) * (Is_Target_Terrain(xObject) ? 5 : 1);
				} else if (Is_Target_Terrain(xObject)) {
					Accum += Class->Damage * 5;
				} else {
					Accum += Class->Damage;
				}

				if (Accum >= 1 && !IsInert) {

					/*
					**	Administer the damage. If the object was destroyed by this anim,
					**	then the attached damaging anim is also destroyed.
					*/
					int damage = Accum;
					Accum -= damage;
					HouseClass * house = NULL;
					TechnoClass * const invoker = Take_Invoker_Damage(damage, is_first, house);
					AUTOTEST_LOG("animdamage %s stage %d damage %d at %d,%d\n", Class->Name(), stage, damage, Center_Coord().X, Center_Coord().Y);
					if (Class->Weapon != NULL && Class->Weapon->Bullet != NULL) {
						// A Weapon makes the animation's projectile detonate where it is with the animation's own damage (Ares), owned by the animation's house (Phobos).
						HouseClass * const owner = house != NULL ? house : Damage_House();
						BulletClass * const bullet = Create_Bullet(Class->Weapon->Bullet, &Map[Center_Coord().As_Cell()], NULL, damage, Class->Weapon->WarheadPtr, 0, Class->Weapon->IsBright);
						if (bullet != NULL) {
							bullet->Weapon = Class->Weapon;
							bullet->Set_Payback(invoker);
							bullet->CreditedHouse = owner;
							bullet->Detonate_Placed(Center_Coord());
							delete bullet;
						}
					} else {
						// Gamemd deals FlameDamage2, or C4Warhead for INVISO, with no attacker or house (AnimClass::AI, 0x424604), although
						// stock art gives METLARGE and the debris a Warhead. In Ares rules the type's Warhead deals it, credited to the
						// house of the animation, whom an AffectsAllies=no or AffectsOwner=no warhead spares.
						bool const ares = Are_Ares_Rules();
						WarheadTypeClass const * warhead = ares ? Class->Warhead : NULL;
						if (warhead == NULL) {
							warhead = strcmp(Class->IniName, "INVISO") == 0 ? Rule->C4Warhead : Rule->FlameDamage2;
						}
						Explosion_Damage(Center_Coord(), damage, invoker, warhead, true, house != NULL ? house : (ares ? Damage_House() : NULL), NULL, NULL, ares);
					}
					if (!IsActive) {
						return;
					}
				}
			}

			/*
			**	On the middle frame, perform any ground altering action. A bouncer or meteor is in
			**	flight and skips it here; with a Middle frame of 0 it acts at launch, from Start.
			*/
			if (Class->MiddleFrameIndex != 0 && Class->Start+stage == Class->MiddleFrameIndex && !IsBouncing) {
				Middle();
			}

			if (Class->IsPingPong) {
				if ((Loops <= 1 && (stage >= Class->Stages || stage == 0)) || (Loops > 1 && (stage >= Class->LoopEnd-Class->Start || stage == Class->Start))) {
					Set_Step(-Fetch_Step());
					return;
				}
			}

			/*
			**	Check to see if the last frame has been displayed. If so, then the
			**	animation either ends or loops.
			*/
			// The stage is relative to Class->Start, so a reversed animation ends at stage 0 (gamemd AnimClass::Update, 0x424752).
			// A forward shadow animation that plays once ends at LoopEnd, so frames past it never show (gamemd AnimClass::Update, 0x42470C to 0x42475A).
			bool const shadow_ends_at_loop_end = Loops <= 1 && Class->IsShadow && !Class->IsReverse && !IsReversed && stage >= Class->LoopEnd - Class->Start;
			if ((Loops <= 1 && stage >= Class->Stages) || (Loops > 1 && stage >= Class->LoopEnd-Class->Start) || shadow_ends_at_loop_end || (IsReversed && stage <= 0)) {

				/*
				**	Determine if this animation should loop another time. If so, then start the loop
				**	but if not, then proceed into the animation termination handler.
				*/
				if (Loops && Loops != UCHAR_MAX) Loops--;
				if (Loops) {
					if (IsReversed) {
						Set_Stage(Class->LoopEnd);
					} else {
						Set_Stage(Class->LoopStart-Class->Start);
					}
					if (Class->RandomLoopDelayMin != 0 || Class->RandomLoopDelayMax != 0) {
						Delay = Random_Pick(Class->RandomLoopDelayMin, Class->RandomLoopDelayMax);
					}
				} else {

					/*
					**	The animation should end now, but first check to see if
					**	it needs to chain into another animation. If so, then the
					**	animation isn't technically over. It metamorphoses into the
					**	new form.
					*/
					if (Class->ChainTo != NULL) {

						Class = (AnimTypeClass *)Class->ChainTo;

						if (Class->Stages == -1) {
							Class->Stages = ((ShapeSet const *)Class->Get_Image_Data())->Get_Count();
						}
						if (Class->LoopEnd == -1) {
							Class->LoopEnd = Class->Stages;
						}

						IsToDelete = false;
						Loops = Class->Loops;
						Accum = 0;
						int delay = Class->Delay;
						if (Class->RandomRateMin != 0 || Class->RandomRateMax != 0) {
							delay = Random_Pick(Class->RandomRateMin, Class->RandomRateMax);
						}
						if (Class->IsNormalized) {
							Set_Rate(Options.Normalize_Delay(delay));
						} else {
							Set_Rate(delay);
						}
						if (Class->Place.IsTheaterPalette.has_value()) {
							IsAttachedToCell = *Class->Place.IsTheaterPalette;
						}
						Set_Stage(Class->Start);
						Start();
						if (AttachedSystem != NULL || Class->AttachedSystem != NULL) {
							Update_Attached_System();
						}
					} else {
						if (Class->CreateUnit.Type != NULL) {
							Mark_Infantry_Spot(false);
							Create_Unit();
						}
						if (Class->MakeInfantry != -1) {
							Mark_Infantry_Spot(false);
							if (!Make_Infantry()) {
								Set_Stage(Fetch_Stage() - 1);
								return;
							}
						}
						TimeToDie = true;
						Delete_Me();
					}
				}
			}
		}
	}
}


/// <summary>
/// The color scheme of an animation with AltPalette. With Phobos rules it is the owner's. Without an
/// owner it is the one that AnimRemapDefaultColorScheme names, or the first.
/// </summary>
int AnimClass::Remap_Scheme(void) const
{
	if (Are_Phobos_Rules() && OwnerHouse >= 0 && OwnerHouse < Houses.Count()) {
		return(PhobosGeneralKeys::Scheme_Index(ColorSchemes[House_Display_Scheme(Houses[OwnerHouse])]->Name, false, 0));
	}
	return(PhobosGeneralKeys::Scheme_Index(Rule->PhobosGeneral.AnimRemapScheme.c_str(), false, 0));
}


/// <summary>
/// The converter this animation's picture draws through. A palette file named by the type's CustomPalette key
/// replaces the converter of every animation except a vein, one held by a cell and one that carries a house or Tiberium tint.
/// The animation of a structure takes the colours the structure is drawn with, on whichever palette it uses.
/// </summary>
ConvertClass * AnimClass::Draw_Converter(void) const
{
	if (Class->IsVeins) {
		return(ColorSchemes[House_Display_Scheme(PlayerPtr)]->Converter);
	}
	if (IsAttachedToCell) {
		CellClass * cellptr = &Map[Render_Coord().As_Cell()];
		if (cellptr->Drawer == NULL) {
			cellptr->Init_Drawer();
		}
		return(cellptr->Drawer);
	}
	if (AlternativeDrawer != NULL) {
		return(AlternativeDrawer);
	}
	if (HouseClass const * const owner = Remap_Owner()) {
		return(ColorSchemes[House_Display_Scheme(owner)]->Converter);
	}
	ConvertClass * drawer = Custom_Palette_Drawer(Class->CustomPalette);
	if (drawer == NULL) {
		// With AltPalette.ApplyLighting the colours are those of the owner (Phobos).
		HouseClass const * const painter = Class->IsAltPalette && Class->Place.IsAltPaletteLit.has_value() ? Owner_House() : NULL;
		drawer = Class->IsAltPalette ? ColorSchemes[painter != NULL ? House_Display_Scheme(painter) : Remap_Scheme()]->Converter : AnimDrawer;
	}
	if (IsBuildingAnim) {
		BuildingClass const * building = Map[Render_Coord().As_Cell()].Cell_Building();
		int red;
		int green;
		int blue;
		if (building != NULL && building->Effect_Tint(red, green, blue)) {
			if (Class->IsAltPalette && drawer == ColorSchemes[Remap_Scheme()]->Converter) {
				ConvertClass * tinted = ColorSchemes[Remap_Scheme()]->Designated_Converter(red, green, blue);
				return(tinted != NULL ? tinted : drawer);
			}
			return(Tinted_Drawer(drawer, red, green, blue));
		}
	}
	return(drawer);
}


/***********************************************************************************************
 * AnimClass::Attach_To -- Attaches animation to object specified.                             *
 *                                                                                             *
 *    An animation can be "attached" to an object. In such cases, the animation is rendered    *
 *    as an offset from the center of the object it is attached to. This allows affects such   *
 *    as fire or smoke to be consistently placed on the vehicle it is associated with.         *
 *                                                                                             *
 * INPUT:   obj   -- Pointer to the object to attach the animation to.                         *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/19/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
void AnimClass::Attach_To(ObjectClass * obj)
{
	/*
	**	If this anim is attached to another object
	**	then check to see if this is the last anim attached to it. If this
	**	is the case, then inform the object that it is no longer attached to
	**	an animation.
	*/
	if (xObject != NULL) {
		ObjectClass * to = xObject;

		bool down = IsDown;
		if (down) {
			Map.Remove(this);
		}

		/*
		**	Scan for any other animations that are attached to the object that
		**	this animation is attached to. If there are no others, then inform the
		**	attached object of this fact.
		*/
		int index;
		for (index = 0; index < Anims.Count(); index++) {
			if (Anims[index] != this && Anims[index]->xObject == xObject) break;
		}

		/*
		**	Tell the object that it is no longer being damaged.
		*/
		if (index == Anims.Count()) {
			to->Fire_Out();
			to->IsAnimAttached = false;
		}

		Coord center = Center_Coord();
		Set_Ref(this, xObject, NULL);

		PositionCoord = center;

		if (down) {
			Map.Submit(this);
		}
	}

	if (obj == NULL) return;
	assert(obj->IsActive);

	Coord center = Center_Coord();
	Map.Remove(this);
	obj->IsAnimAttached = true;
	Set_Ref(this, xObject, obj);
	obj->IsNamedByAnim = true;
	PositionCoord = Class->Place.Attached.Value == AnimPlaceKeys::PLACE_DEFAULT ? center - obj->Center_Coord() : Coord(0, 0, 0);
	Map.Submit(this);
}


/***********************************************************************************************
 * AnimClass::In_Which_Layer -- Determines what render layer the anim should be in.            *
 *                                                                                             *
 *    Use this routine to find out which display layer (ground or air) that the animation      *
 *    should be in. This information is used to place the animation into the correct display   *
 *    list.                                                                                    *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  Returns with the layer that the animation should exist in.                         *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/25/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
LayerType AnimClass::In_Which_Layer(void) const
{
	if (xObject != NULL) {
		if (Class != NULL && Class->Place.IsObjectLayer.has_value()) {
			return(*Class->Place.IsObjectLayer ? xObject->In_Which_Layer() : Class->Layer);
		}
		return(LAYER_GROUND);
	}
	if (Class != NULL) {
		return(Class->Layer);
	}
	return(LAYER_AIR);
}


/***********************************************************************************************
 * AnimClass::Start -- Processes initial animation side effects.                               *
 *                                                                                             *
 *    This routine is called when the animation first starts. Sometimes there are side effects *
 *    associated with this animation that must occur immediately. Typically, this is the       *
 *    sound effect assigned to this animation. If this animation is supposed to attach itself  *
 *    to any object at its location, then do so at this time as well.                          *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/30/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void AnimClass::Start(void)
{
	Mark(MARK_CHANGE);

	if (!IsInert && Class->Sound != VOC_NONE) {

		/*
		**	Play the sound effect for this animation. Each update after this re-aims it.
		*/
		StartSoundVoc = Class->Sound;
		Start_Placed_Sound(StartSoundVoc, Center_Coord(), &StartSoundHandle);
	} else {
		StartSoundHandle.Stop();
		StartSoundHandle.Clear();
		StartSoundVoc = VOC_NONE;
	}
	// DetachedReport plays where the animation starts and does not move with it (Phobos).
	if (!IsInert && Class->Impact.DetachedReport.Voc != VOC_NONE) {
		Sound_Effect((VocType)Class->Impact.DetachedReport.Voc, Center_Coord());
		AUTOTEST_LOG("detached report of %s\n", Class->Name());
	}

	/*
	**	A Middle frame of 0 is the first frame, so the middle event runs now. Otherwise Update
	**	runs it when the animation reaches that frame.
	*/
	if (Class->MiddleFrameIndex == 0) {
		Middle();
	}

	if (!IsInert && Class->IsTiberiumChainReaction) {
		CellClass *cptr = &Map[Center_Coord()];
		TiberiumType tib = cptr->Tiberium_Type_Here();

		if (tib != TIBERIUM_NONE) {
			TiberiumClass * tiberium = Tiberiums[tib];
			cptr->Reduce_Tiberium(cptr->OverlayData + 1);

			// The default Debris.Chance of 33 keeps the stock one-in-three test; another figure rolls the percentage (Ares).
			if (tiberium->Debris.Count() > 0
				&& (tiberium->DebrisChance == 33 ? (abs(Scen->RandomNumber) % 3) == 0 : Percent_Chance(tiberium->DebrisChance))) {
				AnimClass * debris = new AnimClass(tiberium->Debris[Random_Pick(0, tiberium->Debris.Count()-1)], Center_Coord() + Coord(0, 0, 10));
				AUTOTEST_LOG("chainreaction frame %d at %d,%d debris %s\n", Frame, cptr->CellID.X, cptr->CellID.Y, debris->Class->Name());
				debris->AlternativeDrawer = ColorSchemes[tiberium->Color]->Converter;
				debris->AlternativeBrightness = cptr->Brightness;
			}

			// The tiberium's own ExplosionDamage, else [CombatDamage] TiberiumExplosionDamage (Ares).
			int const damage = tiberium->ExplosionDamage >= 0 ? tiberium->ExplosionDamage : Rule->TiberiumExplosionDamage;
			WarheadTypeClass const * warhead = tiberium->ExplosionWarhead != NULL ? tiberium->ExplosionWarhead : Rule->C4Warhead;
			Explosion_Damage(PositionCoord, damage, NULL, warhead, false);

			cptr->Recalc_Attributes();
			Map.Update_Cell_Zone(cptr->CellID);
			Map.Update_Cell_Subzones(cptr->CellID);
		}
	}
}


/***********************************************************************************************
 * AnimClass::Middle -- Processes any middle events.                                           *
 *                                                                                             *
 *    This routine is called when the animation reaches its middle frame. Typically, this      *
 *    routine is used to cause scorches or craters to appear at a cosmetically pleasing        *
 *    moment.                                                                                  *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/30/1995 JLB : Created.                                                                 *
 *   10/17/1995 JLB : Ion camera added.                                                        *
 *=============================================================================================*/
void AnimClass::Middle(void)
{
	Cell cell = Center_Coord().As_Cell();
	CellClass * cellptr = &Map[cell];

	int width = 30;
	int height = 30;

	ShapeSet const * shapefile = (ShapeSet const *)Get_Image_Data();
	if (shapefile != NULL) {
		if (Class->MiddleFrameWidth == -1) {
			Class->MiddleFrameWidth = shapefile->Get_Rect(Class->MiddleFrameIndex).Width;
		}
		if (Class->MiddleFrameHeight == -1) {
			Class->MiddleFrameHeight = shapefile->Get_Rect(Class->MiddleFrameIndex).Height;
		}
		width = Class->MiddleFrameWidth;
		height = Class->MiddleFrameHeight;
	}

	// A particle outside GasSystem is never stepped, so it would never age or poison (gamemd spawns into its global system, AnimClass::Middle 0x424F00).
	if (Class->SpawnsParticle != PARTICLE_NONE && GasSystem != NULL) {
		// SpawnsParticle.Range* (Ares) scatter the particles that far from the centre in a random direction.
		bool const scattered = Class->SpawnsParticleRangeMinimum != 0.0 || Class->SpawnsParticleRangeMaximum != 0.0;
		for (int index = 0; index < Class->NumParticles; index++) {
			Coord where = Center_Coord();
			if (scattered) {
				double const cells = std::abs(Random_Double(Class->SpawnsParticleRangeMinimum, std::max(Class->SpawnsParticleRangeMinimum, Class->SpawnsParticleRangeMaximum)));
				where = Coord_Scatter(where, (int)(cells * CELL_LEPTON_W));
			}
			GasSystem->Spawn_Particle(ParticleTypes[Class->SpawnsParticle], where);
		}
	}

	if (HeightAGL < 30) {

		/*
		**	If this animation leaves scorch marks (e.g., napalm), then do so at this time.
		*/
		if (Class->IsScorcher && (!Class->IsCraterForming || Random_Double(0.0, 1.0) < 0.5)) {
			SmudgeTypeClass::Scorch_The_Ground(Center_Coord(), width, height);
		}

		/*
		**	Some animations leave a crater when they occur. Artillery is a good example.
		**	Craters always remove the Tiberium where they occur.
		*/
		else if (Class->IsCraterForming) {

			/*
			**	Craters reduce the level of Tiberium in the cell.
			*/
			if (Class->Impact.IsTiberiumDestroyed.value_or(Rule->AnimDefault.General.IsTiberiumDestroyed)) {
				cellptr->Reduce_Tiberium(6);
			}

			/*
			**	If there already is a crater in the cell, then just expand the
			**	crater.
			*/
			if (Class->IsForceBigCraters) {
				// The size is read only when the crater is not forced to be multiple-cell; 300 is the value gamemd passes.
				SmudgeTypeClass::Crater_The_Ground(Center_Coord(), 300, 300, true);
			} else {
				SmudgeTypeClass::Crater_The_Ground(Center_Coord(), width, height);
			}
		}
	}

	AnimClass * newanim;

	/*
	**	If this animation spawns side effects during its lifetime, then
	**	do so now. Usually, these side effects are in the form of other
	**	animations.
	*/
	// Yuri's Revenge lights no fire from these animations; AnimationFires=yes enables it.
	// So do the fire keys of Phobos.
	if (Class->Fires.Is_Set()) {
		Light_Fires();
	} else if (Rule->IsAnimationFires && Class->IsFlameThrower) {
		if (Rule->SmallFire != NULL) {
			new AnimClass(Rule->SmallFire, Map.Closest_Free_Spot(Coord_Scatter(Center_Coord(), CELL_LEPTON / 4), true), 0, Random_Pick(1, 2));
		}
		if (Percent_Chance(50)) {
			if (Rule->SmallFire != NULL) {
				new AnimClass(Rule->SmallFire, Map.Closest_Free_Spot(Coord_Scatter(Center_Coord(), 5 * CELL_LEPTON / 8), true), 0, Random_Pick(1, 2));
			}
		}
		if (Percent_Chance(50)) {
			if (Rule->LargeFire != NULL) {
				new AnimClass(Rule->LargeFire, Map.Closest_Free_Spot(Coord_Scatter(Center_Coord(), 7 * CELL_LEPTON / 16), true), 0, Random_Pick(1, 2));
			}
		}
	} else if (Rule->IsAnimationFires && Class->IsScorcher) {
		if (HeightAGL < 10) {
			LandType land = Map[(Coord const &)PositionCoord].Land_Type();
			if (land != LAND_WATER && land != LAND_BEACH && land != LAND_ICE && land != LAND_ROCK) {
				newanim = Rule->SmallFire != NULL ? new AnimClass(Rule->SmallFire, Center_Coord(), 0, Random_Pick(1, 2)) : NULL;
				if (newanim != NULL && xObject != NULL) {
					newanim->Attach_To(xObject);
				}
			}
		}
	}
}


/***********************************************************************************************
 * AnimClass::Detach -- Remove animation if attached to target.                                *
 *                                                                                             *
 *    This routine is called when the specified target is being removed from the game. If this *
 *    animation happens to be attached to this object, then the animation must be remove as    *
 *    well.                                                                                    *
 *                                                                                             *
 * INPUT:   target   -- The target that is about to be destroyed.                              *
 *                                                                                             *
 *          all      -- Is the target being destroyed RIGHT NOW? If not, then it will be       *
 *                      destroyed soon. In that case, the animation should continue to remain  *
 *                      attached for cosmetic reasons.                                         *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/30/1995 JLB : Created.                                                                 *
 *   07/02/1995 JLB : Detach is a precursor to animation destruction.                          *
 *=============================================================================================*/
void AnimClass::Detach(AbstractClass const * target, bool all)
{
	BASECLASS::Detach(target, all);
	if (AttachedSystem != NULL && (AbstractClass const *)AttachedSystem == target) {
		Set_Ref(this, AttachedSystem, NULL);
	}
	if (Invoker == target && all) {
		Set_Ref(this, Invoker, NULL);
	}
	if (xObject == target && target == CloakingObject && !Class->Visibility.IsDetachedOnCloak) {
		return;
	}
	if (xObject == target) {
		// An object about to leave the map or die keeps its AttachEffect pointers, which this deletion would leave dangling.
		if (target->Is_Techno()) {
			const_cast<TechnoClass *>(target->As_TechnoClass())->AttachedEffects.Detach(target->As_TechnoClass(), this);
		}
		Map.Remove(this);
		Set_Ref(this, xObject, NULL);
		IsToDelete = true;
		if (!ObjectTeardown::Is_Active()) {
			Mark(MARK_UP);
		}
	}
	if (AttachedBullet != NULL && (AbstractClass const *)AttachedBullet == target) {
		Map.Remove(this);
		Set_Ref(this, AttachedBullet, NULL);
		IsToDelete = true;
		if (!ObjectTeardown::Is_Active()) {
			Mark(MARK_UP);
		}
	}
	if (Class == target) {
		Class = NULL;
	}
}


/***********************************************************************************************
 * AnimClass::Do_Atom_Damage -- Do atom bomb damage centered around the cell specified.        *
 *                                                                                             *
 *    This routine will apply damage around the ground-zero cell specified.                    *
 *                                                                                             *
 * INPUT:   ownerhouse  -- The owner of this atom bomb.                                        *
 *                                                                                             *
 *          cell        -- The ground zero location to apply the atom bomb damage.             *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   07/06/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
void AnimClass::Do_Atom_Damage(HousesType ownerhouse, Cell const & cell)
{
	int radius;
	int rawdamage;
	if (Session.Type == GAME_NORMAL) {
		radius = 4;
		rawdamage = Rule->AtomDamage;
	} else {
		radius = 3;
		rawdamage = Rule->AtomDamage/5;
	}

	Wide_Area_Damage(cell, radius * CELL_LEPTON_W, rawdamage, NULL, Rule->NukeWarhead);
}


/// <summary>
/// Disables the animation so that it stops playing.
/// A disabled animation remains in the game and is still drawn, but it is frozen on
/// whatever stage it had reached.
/// </summary>
void AnimClass::Disable(void)
{
	IsDisabled = true;
}


/// <summary>
/// Enables the animation so that it plays again.
/// </summary>
void AnimClass::Enable(void)
{
	IsDisabled = false;
}


/// <summary>
/// Lists the members this animation carries.
/// </summary>
/// <param name="stream">The stream carrying the members.</param>
void AnimClass::Serialize(SaveStreamClass & stream)
{
	BASECLASS::Serialize(stream);
	StageClass::Serialize(stream);

	// A loaded animation counts as held by many: the pointers to it are restored without Held().
	if (stream.Is_Loading()) {
		IsHeld = true;
		IsHeldByMany = true;
		HeldBy = NULL;
	}

	stream.Serialize(Class);
	stream.Serialize(xObject);
	stream.Serialize(OwnerHouse);
	// AlternativeDrawer is a palette converter of the running session, so what it was made from is saved.
	if (stream.Revision() >= COMPUTER_AI_REVISION) {
		DrawerSource source;
		if (stream.Is_Saving()) {
			source.Scheme = Scheme_Drawer_Source(AlternativeDrawer, source.Palette);
		}
		stream.Serialize(source.Scheme);
		stream.Serialize(source.Palette);
		if (stream.Is_Loading()) {
			LoadedDrawers[this] = source;
		}
	}
	stream.Serialize(AlternativeBrightness);
	stream.Serialize(ZAdjust);
	if (stream.Revision() >= PHOBOS_KEYS_REVISION) {
		stream.Serialize(FiringWeapon);
		stream.Serialize(FiringSlot);
		stream.Serialize(FiringBurst);
	}
	stream.Serialize(YSortAdjust);
	stream.Serialize(FlamingGuyCoords);
	stream.Serialize(FlamingGuyRetries);
	stream.Serialize(IsBuildingAnim);
	stream.Serialize(IsReversed);
	stream.Serialize(Bounce);
	stream.Serialize(TranslucencyLevel);
	stream.Serialize(Delay);
	stream.Serialize(Accum);
	stream.Serialize(ShapeFlags);
	stream.Serialize(IsBouncing);
	stream.Serialize(Loops);
	stream.Serialize(IsAttachedToCell);
	stream.Serialize(IsToDeleteOnOverpass);
	stream.Serialize(IsInert);
	stream.Serialize(IsFogged);
	stream.Serialize(IsFlamingGuyEnd);
	stream.Serialize(IsToDelete);
	stream.Serialize(IsBrandNew);
	stream.Serialize(IsInvisible);
	stream.Serialize(IsDisabled);
	stream.Serialize(AttachedBullet);
	stream.Serialize(IsFromDeathUnit);
	stream.Serialize(DeathHasTurret);
	stream.Serialize(DeathFacing);
	stream.Serialize(DeathTurretFacing);
	if (stream.Revision() >= PHOBOS_KEYS_REVISION) {
		stream.Serialize(Invoker);
		stream.Serialize(InvokerHouse);
		stream.Serialize(IsTechnoTrailer);
		stream.Serialize(AttachedSystem);
		stream.Serialize(FirepowerMultiplier);
	}
}


/// <summary>
/// Restores what the animation record could not carry.
/// The alternative drawer is a converter of the running session, so it is cleared here.
/// Post_Load_Game sets it again once the whole game is in place.
/// </summary>
void AnimClass::Post_Load(void)
{
	BASECLASS::Post_Load();

	AlternativeDrawer = NULL;
}


/// <summary>
/// Adds the state of this animation to a running checksum.
/// The multiplayer code compares these checksums between machines so that it can tell
/// when two games have drifted out of sync.
/// </summary>
void AnimClass::Compute_CRC(CRCEngine & crc) const
{
	BASECLASS::Compute_CRC(crc);
	if (xObject != NULL) {
		crc(xObject->Fetch_ID());
	}
	crc(OwnerHouse);
	crc((int)AlternativeBrightness);
	crc(ZAdjust);
	crc(YSortAdjust);
	crc(Delay);
	crc(Accum);
	crc(ShapeFlags);
	crc(IsBouncing);
	crc(Loops);
	crc(IsAttachedToCell);
	crc(IsToDeleteOnOverpass);
	crc(IsToDelete);
	crc(IsBrandNew);
	crc(IsInvisible);
	crc(IsDisabled);
}


/// <summary>
/// Fetches the number of stages this animation runs through.
/// </summary>
/// <returns>Returns with the stage count declared by the animation's type class.</returns>
int AnimClass::Stage_Count(void) const
{
	return(Class->Stages);
}


/// <summary>
/// Fetches the type class this animation was created from.
/// </summary>
/// <returns>Returns with a pointer to the animation's type class.</returns>
ObjectTypeClass const * AnimClass::Class_Of(void) const
{
	return(Class);
}


/// <summary>
/// Removes the animation from the map.
/// Any claim the animation had on its cell is given up and it is pulled from the display
/// list, but the animation object itself survives.
/// </summary>
/// <returns>bool; Was the animation removed from the map?</returns>
bool AnimClass::Limbo(void)
{
	if (Class != NULL && Class->IsVeins) {
		Map[(Coord const &)PositionCoord].IsAnimAttached = false;
	}

	if (BASECLASS::Limbo()) {

		/*
		**	Remove the object from the appropriate display list.
		*/
		Map.Remove(this);
		return(true);
	}
	return(false);
}


/// <summary>
/// Handles the damage that an attacking vein animation deals out.
/// Anything standing in the veins that is not immune to them takes damage while this
/// animation plays. The animation marks itself for deletion once the veins or the victim
/// are no longer there.
/// </summary>
void AnimClass::Vein_Attack_AI(void)
{
	CellClass * cellptr = &Map[(Coord const &)PositionCoord];
	ObjectClass * optr = cellptr->Cell_Occupier();

	if (optr == NULL || optr->HeightAGL > 0 || cellptr->Overlay != OVERLAY_VEINS || cellptr->OverlayData < OVERLAYDATA_FIRST_SOLID_VEIN || cellptr->Ramp != 0) {
		IsToDelete = true;
	}

	if ((unsigned)Frame % 2 == 0) {
		while (optr != NULL) {
			ObjectClass * next = optr->Next;
			int damage = Rule->VeinDamage;
			TechnoClass * tech = Dynamic_Cast<TechnoClass *>(optr);
			if (tech != NULL && !tech->TClass->IsImmuneToVeins && !tech->Has_Ability(ABILITY_VEIN_PROOF) && tech->Strength > 0 && tech->IsActive && tech->HeightAGL <= 5) {
				tech->Take_Damage(damage, 0, Rule->VeinholeWarhead);
			}
			optr = next;
		}
	}
}


/// <summary>
/// Removes this animation from the game.
/// The animation is detached from whatever object it was riding before it goes away, so
/// that the object is not left pointing at an animation that no longer exists.
/// </summary>
void AnimClass::Delete_Me(void)
{
	Attach_To(NULL);

	// Attach_To(NULL) runs first, so the sound plays at the position the animation has once detached.
	if (!IsInert && Class->StopSound != VOC_NONE) {
		Sound_Effect(Class->StopSound, Center_Coord());
	}
	BASECLASS::Delete_Me();
}


/// <summary>
/// Removes this animation from the game without playing its StopSound.
/// The removal is otherwise the same as Delete_Me.
/// </summary>
void AnimClass::Delete_Me_Silently(void)
{
	Attach_To(NULL);
	BASECLASS::Delete_Me();
}


/// <summary>
/// Fetches the vertical position of the animation.
/// An animation attached to another object is carried at that object's height as well as
/// its own.
/// </summary>
/// <returns>Returns with the height of the animation, expressed in leptons.</returns>
int AnimClass::Get_Height(void) const
{
	int z = Get_Coord().Z;
	if (xObject != NULL) {
		z += xObject->Get_Coord().Z;
	}
	return(z);
}


/// <summary>
/// Handles the per frame logic for a burning victim animation.
/// This routine moves the animation along toward the water it is making for, keeps the
/// running frames pointed the way it is traveling, and switches it over to the death
/// sequence once it arrives or runs out of anywhere to go.
/// </summary>
/// <remarks>Only call this routine once per animation per game logic loop.</remarks>
void AnimClass::Flaming_Guy_AI(void)
{
	static const int _max_distance = 18;
	static const int _max_tries = 7;
	static const int _frame_divisor = 3;
	static const int _min_stage = 0;

	if (!IsFlamingGuyEnd) {
		Set_Rate(0);
	}

	if (FlamingGuyCoords != COORD_NONE && !IsFlamingGuyEnd) {
		Coord coord = PositionCoord;
		coord.Z = 0;
		Coord target = FlamingGuyCoords;
		target.Z = 0;
		if (coord.Gamemd_Distance_To(target) <= _max_distance) {
			if (!IsFalling) {
				Coord nextcoord = Next_Flaming_Guy_Coord();
				bool sink = Map[FlamingGuyCoords].Land_Type() == LAND_WATER && HeightAGL <= LEVEL_LEPTON_H;
				if (nextcoord != COORD_NONE && FlamingGuyRetries < _max_tries && !sink) {
					FlamingGuyRetries++;
					int z = PositionCoord.Z;
					Coord oldcoord = FlamingGuyCoords;
					if (z <= Map.Get_Height_GL(oldcoord) + 2 * LEVEL_LEPTON_H) {
						oldcoord.Z = Map.Get_Height_GL(oldcoord);
					} else {
						oldcoord.Z = Map.Get_Height_GL(oldcoord) + BRIDGE_LEPTON_HEIGHT;
					}
					PositionCoord = oldcoord;
					FlamingGuyCoords = nextcoord;
				} else {
					FlamingGuyCoords = COORD_NONE;
					IsFlamingGuyEnd = true;
					Set_Rate(1);
					Set_Stage(Class->RunningFrames * FACING_COUNT + 1);
					return;
				}
			}
		} else {
			int z = PositionCoord.Z;
			DirType direction = DirType().Direction(Center_Coord(), FlamingGuyCoords);
			Coord newcoord = Move_Coord(PositionCoord, direction, (float)_max_distance);
			if (z <= Map.Get_Height_GL(newcoord) + 2 * LEVEL_LEPTON_H) {
				newcoord.Z = Map.Get_Height_GL(newcoord);
			} else {
				newcoord.Z = Map.Get_Height_GL(newcoord) + BRIDGE_LEPTON_HEIGHT;
			}
			PositionCoord = newcoord;
		}

		if (!IsFalling) {
			Cell position = PositionCoord.As_Cell();
			if (PositionCoord.Z >= Map.Get_Height_GL(PositionCoord) + BRIDGE_LEPTON_HEIGHT) {
				if (!Map[Get_Coord()].IsUnderBridge && !Map[Adjacent_Cell(position, FACING_W)].IsUnderBridge && !Map[Adjacent_Cell(position, FACING_N)].IsUnderBridge) {
					IsFalling = true;
				}
			}
		}
	} else {
		if (!IsFalling) {
			if (!IsFlamingGuyEnd) {
				Coord nextcoord = Next_Flaming_Guy_Coord();
				if (nextcoord != COORD_NONE) {
					FlamingGuyCoords = nextcoord;
				} else {
					FlamingGuyCoords = COORD_NONE;
					IsFlamingGuyEnd = true;
					Set_Rate(1);
					Set_Stage(Class->RunningFrames * FACING_COUNT + 1);
				}
			}
		}
	}

	if (!IsFlamingGuyEnd) {
		int stage = _min_stage;
		if (FlamingGuyCoords != COORD_NONE) {
			stage = Class->RunningFrames * (Facing_Sub(-1, ::Direction(Center_Coord(), FlamingGuyCoords).As_Dir8()));
		}
		Set_Stage(stage + Frame / _frame_divisor % Class->RunningFrames);
		return;
	} else {
		int stage = ((ShapeSet const *)Get_Image_Data())->Get_Count() / 2 - 1;
		if (Fetch_Stage() >= stage) {
			Delete_Me();
		}
	}
}


/// <summary>
/// Fetches the next place for a burning victim to run to.
/// A man who has been set on fire heads for the nearest water in sight, and failing that
/// he takes any neighboring cell he can still get into.
/// </summary>
/// <returns>Returns with the coordinate to move to next, or COORD_NONE if the victim is
/// boxed in.</returns>
Coord AnimClass::Next_Flaming_Guy_Coord(void)
{
	bool any = false;

	Cell cell = PositionCoord.As_Cell();
	int mindist = 10000;
	Cell mincell = CELL_NONE;

	for (int x = cell.X - 5; x < cell.X + 5; x++) {
		any = true;
		for (int y = cell.Y - 5; y < cell.Y + 5; y++) {
			if (Map.In_Local_Radar(Cell(x, y))) {
				CellClass * cellptr = &Map[Cell(x, y)];
				if (cellptr->Land_Type() == LAND_WATER && !cellptr->IsUnderBridge && !cellptr->Adjacent_Cell(FACING_W).IsUnderBridge && !cellptr->Adjacent_Cell(FACING_N).IsUnderBridge) {
					int dist = cellptr->CellID != cell ? Point2D(x - cell.X, y - cell.Y).Gamemd_Length() : 0;
					if (x > cell.X || y > cell.Y) {
						dist -= 3;
					}
					if (dist < mindist) {
						mindist = dist;
						mincell = Cell(x, y);
					}
				}
			}
		}
	}

	if (any && mincell != CELL_NONE) {
		int dx = mincell.X - cell.X;
		int dy = mincell.Y - cell.Y;
		short ndy = 0;
		short ndx = 0;
		if (dx < 0) {
			ndx = -1;
		} else if (dx > 0) {
			ndx = 1;
		}
		if (dy < 0) {
			ndy = -1;
		} else if (dy > 0) {
			ndy = 1;
		}

		if (Is_Valid_Flaming_Guy_Cell(cell + Cell(ndx, ndy))) {
			return(Cell(cell.X + ndx, cell.Y + ndy));
		}

		if (Is_Valid_Flaming_Guy_Cell(cell + Cell(ndx, 0))) {
			return(Cell(cell.X + ndx, cell.Y).As_Coord());
		}

		if (Is_Valid_Flaming_Guy_Cell(cell + Cell(0, ndy))) {
			return(Cell(cell.X, cell.Y + ndy).As_Coord());
		}
	}

	if (CELL_NONE == Cell(0, 0)) {
		FacingType dir = Random_Pick(FACING_FIRST, FacingType(FACING_COUNT - 1));
		for (int i = 0; i < FACING_COUNT; i++) {
			Cell newcell = Adjacent_Cell(cell, FacingType((dir + i) % FACING_COUNT));
			if (Is_Valid_Flaming_Guy_Cell(newcell)) {
				return(newcell);
			}
		}
	}

	return(COORD_NONE);
}


/// <summary>
/// Can a burning victim run into the specified cell?
/// This routine is used while choosing the next step for a man who is on fire. Rock,
/// tunnels, walls and any cell already occupied by a building or vehicle turn him away.
/// </summary>
/// <returns>bool; May the animation move into this cell?</returns>
bool AnimClass::Is_Valid_Flaming_Guy_Cell(Cell const & cell)
{
	CellClass * cptr = &Map[cell];

	if (cptr->IsUnderBridge && Get_Coord().Z - LEVEL_LEPTON_H * cptr->Height > 2 * LEVEL_LEPTON_H) {
		if ((cptr->BridgeFlag.Occupy.Building || cptr->BridgeFlag.Occupy.Monolith || cptr->BridgeFlag.Occupy.Vehicle)) {
			return(false);
		}
	} else {

		if (cptr->Land_Type() == LAND_ROCK || cptr->Land_Type() == LAND_TUNNEL || cptr->Land_Type() == LAND_WALL) {
			return(false);
		}

		if (cptr->Overlay != OVERLAY_NONE && OverlayTypes[cptr->Overlay]->IsWall) {
			return(false);
		}
		if ((cptr->Flag.Occupy.Building || cptr->Flag.Occupy.Monolith || cptr->Flag.Occupy.Vehicle) || LEVEL_LEPTON_H * cptr->Height - Get_Coord().Z > 2 * LEVEL_LEPTON_H) {
			return(false);
		}
	}
	return(true);
}


/// <summary>
/// Restores what every animation's save record leaves out once a game is loaded: the alternative
/// drawer, and the start sound that each update re-aims. A save older than revision 191 does not say
/// which drawer it was, so there only tiberium and flaming guy animations get one, as in gamemd.
/// </summary>
/// <remarks>This routine tends to the entire animation list, so it need only be called
/// once per load.</remarks>
void AnimClass::Post_Load_Game(void)
{
	for (int i = 0; i < Anims.Count(); i++) {
		AnimClass * anim = Anims[i];
		// gamemd's AnimClass::Load (0x4252D6) clears the sound for good, so a loop goes silent there after a load.
		if (!anim->Delay) {
			anim->StartSoundVoc = anim->Class->Sound;
		}
		if (anim->Class->IsAnimatedTiberium) {
			CellClass * cptr = &Map[anim->Get_Coord()];
			TiberiumType tib = cptr->Tiberium_Type_Here();
			if (tib != TIBERIUM_NONE) {
				TiberiumClass * tptr = Tiberiums[tib];
				if (tptr != NULL) {
					anim->AlternativeDrawer = ColorSchemes[tptr->Color]->Converter;
				}
			}
		}
		if (anim->Class->IsFlamingGuy) {
			anim->AlternativeDrawer = ColorSchemes[House_Display_Scheme(PlayerPtr)]->Converter;
		}
	}

	for (int i = 0; i < Anims.Count(); i++) {
		auto const found = LoadedDrawers.find(Anims[i]);
		if (found == LoadedDrawers.end()) {
			continue;
		}
		ConvertClass * drawer = NULL;
		if (found->second.Scheme >= 0 && found->second.Scheme < ColorSchemes.Count()) {
			ColorScheme const & scheme = *ColorSchemes[found->second.Scheme];
			drawer = Palette_Scheme_Drawer(found->second.Palette, scheme);
			if (drawer == NULL) {
				drawer = scheme.Converter;
			}
		}
		Anims[i]->AlternativeDrawer = drawer;
	}
	Forget_Loaded_Drawers();
}


void AnimClass::Forget_Loaded_Drawers(void)
{
	LoadedDrawers.clear();
}


int AnimClass::Loaded_Drawer_Count(void)
{
	return((int)LoadedDrawers.size());
}


ClassID AnimClass::Class_ID(void) const
{
	return(ClassID_AnimClass);
}


/// <summary>
/// Fetches the RTTI identifier for this object.
/// The identifier lets the rest of the game recognize an animation without having to
/// perform a dynamic cast.
/// </summary>
RTTIType AnimClass::Fetch_RTTI(void) const
{
	return(RTTI_ANIM);
}


HouseClass * AnimClass::Owner_House(void) const
{
	return((OwnerHouse != HOUSE_NONE && OwnerHouse < Houses.Count()) ? Houses[OwnerHouse] : NULL);
}


HouseClass * AnimClass::Damage_House(void) const
{
	HouseClass * const owner = Owner_House();
	if (owner != NULL) {
		return(owner);
	}
	if (xObject != NULL) {
		return(xObject->Owner_HouseClass());
	}
	BuildingClass const * const building = Owning_Building();
	return(building != NULL ? building->House : NULL);
}


/// <summary>
/// The house that owns the soldier an animation type with MakeInfantry makes, as its MakeInfantryOwner says: the invoker (the
/// house passed as invoker), the killer, the victim, the Civilian, Special or Neutral house, or any house at random (Ares).
/// </summary>
/// <returns>Returns with the house, or HOUSE_NONE when the choice names no house the game has.</returns>
HousesType AnimClass::Make_Infantry_Owner(AnimTypeClass const * type, HouseClass const * invoker, HouseClass const * killer, HouseClass const * victim)
{
	return(Make_Owner_Of_Kind(type->MakeInfantryOwner, invoker, killer, victim));
}


/// <summary>
/// The house an owner kind of MakeInfantryOwner or CreateUnit.Owner names, for the three houses the caller knows. Civilian is
/// the Civilian side's house (Neutral in stock rules), as no stock house is named Civilian.
/// </summary>
HousesType AnimClass::Make_Owner_Of_Kind(int kind, HouseClass const * invoker, HouseClass const * killer, HouseClass const * victim)
{
	HouseClass const * chosen = invoker;
	auto named = [](char const * name) -> HouseClass const * {
		for (int index = 0; index < Houses.Count(); index++) {
			if (stricmp(Houses[index]->Class->Name(), name) == 0) {
				return(Houses[index]);
			}
		}
		return(NULL);
	};
	switch (kind) {
		case AnimTypeClass::MAKE_OWNER_KILLER:
			chosen = killer;
			break;
		case AnimTypeClass::MAKE_OWNER_VICTIM:
			chosen = victim;
			break;
		case AnimTypeClass::MAKE_OWNER_CIVILIAN:
			chosen = Civilian_House();
			break;
		case AnimTypeClass::MAKE_OWNER_SPECIAL:
			chosen = named("Special");
			break;
		case AnimTypeClass::MAKE_OWNER_NEUTRAL:
			chosen = named("Neutral");
			break;
		case AnimTypeClass::MAKE_OWNER_RANDOM:
			chosen = Houses.Count() > 0 ? Houses[Random_Pick(0, Houses.Count() - 1)] : NULL;
			break;
		default:
			break;
	}
	return(chosen != NULL ? (HousesType)chosen->HeapID : HOUSE_NONE);
}


/// <summary>
/// Turns a finished MakeInfantry animation into its AnimToInfantry infantryman, as the end of
/// AnimClass::AI (0x423BC0) does. The infantryman belongs to the animation's house, or to the
/// Civilian side's house when that house is gone or defeated. A computer house's new
/// infantryman hunts.
/// </summary>
/// <returns>False when the infantryman cannot be placed yet, so the animation should hold
/// its last frame and try again.</returns>
bool AnimClass::Make_Infantry(void)
{
	if (Class->MakeInfantry < 0 || Class->MakeInfantry >= Rule->AnimToInfantry.Count()) {
		return(true);
	}

	HouseClass * owner = Owner_House();
	if (owner == NULL || owner->IsDefeated) {
		owner = Civilian_House();
	}
	if (owner == NULL) {
		return(true);
	}

	InfantryClass * infantry = (InfantryClass *)Rule->AnimToInfantry[Class->MakeInfantry]->Create_One_Of(owner);
	if (infantry == NULL) {
		return(true);
	}
	if (!infantry->Unlimbo(Center_Coord(), DIR_SE)) {
		delete infantry;
		return(false);
	}
	if (!owner->Is_Human_Player()) {
		infantry->Assign_Mission(MISSION_HUNT);
	}
	return(true);
}


/// <summary>
/// Holds or releases the infantry spot at this animation's coordinate, as gamemd's
/// AnimClass::MarkAllOccupationBits and UnmarkAllOccupationBits do. Mark runs on every logic
/// frame while the animation has MakeInfantry. Unmark runs only when the animation ends, before
/// Make_Infantry places the infantryman there.
/// </summary>
/// <param name="mark">True to hold the spot, false to release it.</param>
void AnimClass::Mark_Infantry_Spot(bool mark)
{
	Coord coord = Center_Coord();
	int spot = CellClass::Spot_Index(coord);
	CellClass & cell = Map[coord];
	int bridge_height = Map.Get_Height_GL(coord) + BRIDGE_LEPTON_HEIGHT;

	// The owner index is left at HOUSE_NONE because gamemd's animation owner index is -1.
	if (mark) {
		if (bridge_height <= coord.Z && cell.IsUnderBridge) {
			cell.BridgeFlag.Composite |= (1 << spot);
			cell.BridgeInfType = HOUSE_NONE;
		} else {
			cell.Flag.Composite |= (1 << spot);
			cell.InfType = HOUSE_NONE;
		}
		return;
	}

	if (coord.Z < bridge_height) {
		cell.Flag.Composite &= ~(1 << spot);
		if (!(cell.Flag.Composite & 0x1C)) {
			cell.InfType = HOUSE_NONE;
		}
	} else {
		cell.BridgeFlag.Composite &= ~(1 << spot);
		if (!(cell.BridgeFlag.Composite & 0x1C)) {
			cell.BridgeInfType = HOUSE_NONE;
		}
	}
}


/// <summary>
/// Plays this animation from its last frame back to its first, as gamemd's AnimClass constructor
/// does when asked to reverse (0x421EA0). Call it right after creating the animation.
/// </summary>
void AnimClass::Play_Backward(void)
{
	if (IsReversed) {
		return;
	}
	IsReversed = true;
	Set_Stage(std::max(Class->LoopEnd - 1, 0));
	Set_Step(-std::abs(Fetch_Step()));
}
