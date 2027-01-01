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

/* $Header: /CounterStrike/ANIM.H 1     3/03/97 10:24a Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : ANIM.H                                                       *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : May 30, 1994                                                 *
 *                                                                                             *
 *                  Last Update : May 30, 1994   [JLB]                                         *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#pragma once

#include "animtype.h"
#include "audio/audiohandle.h"
#include "bounce.h"
#include "coord.h"
#include "object.h"
#include "stage.h"

#include "draw.hh"
#include "layer.hh"

class BuildingClass;
class BulletClass;
class ConvertClass;
class WeaponTypeClass;
class ParticleSystemClass;
struct AnimRenderItem;


/**********************************************************************************************
**	This is the class that controls the shape animation objects. Shape animation objects are
**	displayed over the top of the game map. Typically, they are used for explosion and fire
**	effects.
*/
class AnimClass : public ObjectClass, public StageClass
{
		typedef ObjectClass BASECLASS;

	public:

		/*
		**	This points to the type of animation object this is.
		*/
		AnimTypeClass * Class;

		AnimClass(AnimTypeClass const * type, Coord const & coord, int timedelay=0, int loop=1, ShapeFlags_Type flags=ShapeFlags_Type(SHAPE_WIN_REL|SHAPE_CENTER), int zadjust = 0);
		AnimClass(void);
		virtual ~AnimClass(void) override;
		bool Make_Infantry(void);
		void Mark_Infantry_Spot(bool mark);

		virtual ClassID Class_ID(void) const override;

		virtual void Serialize(SaveStreamClass & stream) override;
		virtual void Post_Load(void) override;

		/*---------------------------------------------------------------------
		**	Member function prototypes.
		*/
		static void Post_Load_Game(void);

		// The drawers noted while a saved game loads belong to that load alone, so each load starts and fails with none.
		static void Forget_Loaded_Drawers(void);
		static bool TraceNew;	// each new animation writes an `animnew` line (autotest `animtrace`)
		static int Loaded_Drawer_Count(void);

		void Attach_To(ObjectClass *obj);

		/*
		 * Whether an AttachEffect shows this animation on an object. Such an animation marks a status, so
		 * its picture is emissive only when its type has an Emissive= key. The effect sets it each frame
		 * it keeps the animation, so it is kept out of saves and the checksum.
		 */
		bool IsStatusEffect;

		// The strength this animation's picture takes in the emissive mask before any translucency scales it.
		ConvertClass * Draw_Converter(void) const;
		int Remap_Scheme(void) const;
		HouseClass const * Remap_Owner(void) const;
		int Draw_ZAdjust(void) const;

		// The light the picture is drawn at: that of its cell, or of the building or unit that gave it a drawer.
		int Draw_Brightness(void) const;

		// A pixel offset from where the animation would be drawn. An attached effect sets it each frame it keeps the animation,
		// so it is kept out of saves and the checksum.
		Point2D DrawOffset{0, 0};

		unsigned char Emissive_Strength(void) const { return(IsStatusEffect && !Class->IsEmissiveKeyed ? (unsigned char)0 : Class->EmissiveStrength); }
		// The object and the house that made the animation (Phobos), for the keys that ask for them. They are noted only while a key does.
		TechnoClass * Invoker = NULL;
		HousesType InvokerHouse = HOUSE_NONE;
		bool IsTechnoTrailer = false;	// a puff that an aircraft leaves behind
		void Set_Invoker(TechnoClass * techno, HouseClass const * house = NULL);
		void Copy_Invoker(AnimClass const & from);
		HouseClass * Invoker_House(void) const;

		// The structure whose animation this is, or NULL.
		BuildingClass * Owning_Building(void) const;

		// Gives the damage of the animation to its invoker for Damage.DealtByInvoker (Phobos), with the firepower taken in the first round.
		TechnoClass * Take_Invoker_Damage(int & damage, bool is_first, HouseClass * & house);
		double FirepowerMultiplier = 1.0;

		// Ends the flight of a bouncing piece by the keys of its type (Phobos). Returns false when it has none of them.
		bool Impact_By_Keys(bool is_wet);

		// Lights the fires of a Flamer or Scorch animation by the fire keys of its type (Phobos).
		void Light_Fires(void);
		void Light_Fires(int count, TypeList<AnimTypeClass const *> const & fires, AnimTypeClass const * fallback, std::vector<double> const & chances,
			std::vector<double> const & distances, std::pair<double, int> first, std::pair<double, int> rest);

		// The pixels that the draw offset keys of the type move the picture by (Phobos).
		Point2D Offset_By_Keys(void) const;

		// Does HideIfNoOre hide the animation now?
		bool Is_Hidden_By_Type(void) const {return(IsInvisible);}

		// The particle system of the type's AttachedSystem key, which goes with the animation (Phobos).
		ParticleSystemClass * AttachedSystem = NULL;
		void Update_Attached_System(void);
		void Delete_Attached_System(void);

		// Does the person at the screen see the animation, by its type's VisibleTo and RestrictVisibilityIfCloaked (Phobos)?
		bool Is_Shown_To_View(void) const;

		// The translucency of the type's picture at a stage, and whether the animation is on a cloaked object that changes it (Phobos).
		static int Translucency_Percent(AnimTypeClass const & type, int stage, bool on_cloaked);
		bool Is_On_Cloaked(void) const;

		// The object that leaves its attached animations behind as it cloaks, while it does. Those with DetachOnCloak=no stay (Phobos).
		static TechnoClass const * CloakingObject;

		void Play_Backward(void);
		void Make_Invisible(void) {IsInvisible = true;};
		void Make_Visible(void) {IsInvisible = false;};
		static void Do_Atom_Damage(HousesType ownerhouse, Cell const & cell);

		virtual RTTIType Fetch_RTTI(void) const override;
		virtual void Compute_CRC(CRCEngine &) const override;
		virtual bool Limbo(void) override;
		virtual void Delete_Me(void) override;
		void Delete_Me_Silently(void);
		virtual int Get_Height(void) const override;

		virtual bool Mark(MarkType mark=MARK_CHANGE) override;
		virtual bool Render(Rect & rect, bool forced, bool extras_only = false) const override;
		virtual Coord Center_Coord(void) const override;
		virtual int Sort_Y(void) const override;
		virtual LayerType In_Which_Layer(void) const override;
		virtual ObjectTypeClass const * Class_Of(void) const override;
		virtual Cell const * Occupy_List(bool = false) const override;
		virtual void Draw_It(Point2D const & point, Rect const & cliprect) const override;
		// An attached animation moves with the blended place of the object it is attached to.
		virtual Point2D Render_Blend_Offset(void) const override;

		/*
		 * The draws from a render item (renderscene.h). They are static so that they read the
		 * item and its type, never an animation.
		 */
		void Fill_Render(AnimRenderItem & item) const;
		// An animation on the map changes its picture on most game frames, and its place, light, fog and tint come
		// from the object it is attached to, its cell and its building.
		bool Needs_Render_Fill(void) const {return(IsRenderChanged || !IsInLimbo);}
		static bool Render_Item(AnimRenderItem const & item, Rect & cliprect, bool forced);
		static void Draw_Item(AnimRenderItem const & item, Point2D const & point, Rect const & cliprect);
		virtual void AI(void) override;
		virtual void Detach(AbstractClass const * target, bool all) override;

		void Attach_To_Cell(int zadjust)
		{
			IsAttachedToCell = Class->Place.IsTheaterPalette.value_or(true);
			ZAdjust = zadjust;
			IsToDeleteOnOverpass = true;
		}

		void Disable(void);
		void Enable(void);
		bool Is_Disabled(void) const {return IsDisabled;}
		void Set_Paused(bool on) {IsPaused = on;}
		void Set_Under_Temporal(bool on) {IsUnderTemporal = on;}
		bool Is_Paused(void) const {return(IsPaused);}
		bool Is_Under_Temporal(void) const {return(IsUnderTemporal);}

		void Vein_Attack_AI(void);
		void Flaming_Guy_AI(void);

		Coord Next_Flaming_Guy_Coord(void);
		bool Is_Valid_Flaming_Guy_Cell(Cell const & cell);

		virtual BounceResultType Bounce_AI(void);
		virtual int Stage_Count(void) const;

		/*
		**	If this animation is attached to an object, then this points to that object. An
		**	animation that is attached will follow that object as it moves. This is important
		**	for animations such as flames and smoke.
		*/
		ObjectClass * xObject;

		/*
		**	If this animation has an owner, then it will be recorded here. An owner
		**	is used when damage is caused by this animation during the middle of its
		**	animation.
		*/
		HousesType OwnerHouse;

		// The house OwnerHouse names, or null for an animation with no owner.
		HouseClass * Owner_House(void) const;

		// The house the animation's damage counts as coming from: its owner, else the owner of the object it is attached to or
		// of the structure it belongs to (Ares, Phobos). Null when there is none.
		HouseClass * Damage_House(void) const;

		// The house the MakeInfantry soldier of an animation type belongs to under its MakeInfantryOwner setting (Ares); the invoker's house stands when the type names no other.
		static HousesType Make_Infantry_Owner(AnimTypeClass const * type, HouseClass const * invoker, HouseClass const * killer, HouseClass const * victim);
		static HousesType Make_Owner_Of_Kind(int kind, HouseClass const * invoker, HouseClass const * killer, HouseClass const * victim);

		// CreateUnit (Phobos): the object this animation turns into when it ends. The death facings are those of the vehicle whose
		// destruction started it, for CreateUnit.InheritFacings and CreateUnit.InheritTurretFacings.
		void Create_Unit(void);
		bool IsFromDeathUnit = false;
		bool DeathHasTurret = false;
		int DeathFacing = 0;
		int DeathTurretFacing = 0;

		/*
		 * If this animation is to be drawn through a palette other than the standard animation
		 * drawer, then this points to that converter. Tiberium debris and burning victims are
		 * tinted this way. A save holds what it was made from, and loading makes it again.
		 */
		ConvertClass * AlternativeDrawer;

		/*
		 * This is the lighting level used when the animation has an AlternativeDrawer, where
		 * 1000 is normal brightness. A type flagged IsUseNormalLight ignores it entirely.
		 */
		unsigned AlternativeBrightness;

		/*
		 * This value biases the depth the animation's shape is written at, expressed in pixels
		 * of height. It lets the animation sort in front of or behind whatever it overlaps.
		 */
		int ZAdjust;

		// Anim.Update (Phobos): the firing animation of this weapon follows the mounting and the facing of the object it is attached to.
		WeaponTypeClass const * FiringWeapon = nullptr;
		int FiringSlot = 0;
		int FiringBurst = 0;
		void Follow_Firer(WeaponTypeClass const & weapon, int which, int burst_index);
		void Update_Firing_Anim(void);

		/*
		 * This value is added to the animation's Y sorting position, biasing where it falls in
		 * its layer's draw order. It comes from the type, unless a building supplies its own.
		 */
		int YSortAdjust;

		/*
		 * If this is a burning victim animation, then this is the coordinate he is currently
		 * running toward -- the nearest water in sight, or failing that any neighboring cell
		 * he can still get into. If COORD_NONE, then he has nowhere left to run.
		 */
		Coord FlamingGuyCoords;

		/*
		 * This is the number of cells a burning victim has run through so far. He is allowed
		 * only so many before he gives up and collapses, so he cannot run about forever.
		 */
		int FlamingGuyRetries;

		/*
		 * If this animation is one of the animations a building owns, then this flag will be
		 * true. The building hides it when fogged, so the tactical map leaves it alone.
		 */
		bool IsBuildingAnim;

		/*
		**	This is set for the moment an animation that has played to its end is removed (gamemd's
		**	AnimClass TimeToDie, set by AnimClass::Update 0x423AC0 before its UnInit). A building that
		**	loses one of its slot animations restarts the follow-on animation only for one that ended
		**	this way, as BuildingClass::AnimExpired (0x451B40) does. The removal runs at once, so the
		**	flag is neither saved nor part of the checksum.
		*/
		bool TimeToDie;

		// The animation plays its frames from last to first, as a Reverse=yes type does or as Play_Backward asks.
		bool IsReversed;

		/*
		 * This is the physics state of an animation that travels under its own momentum -- a
		 * meteor or a bouncing piece of debris. It moves the animation until it has settled.
		 */
		BounceClass Bounce;

		/*
		 * This is how transparently the animation is drawn (0 - 15), where zero is opaque and
		 * 15 means it is not drawn at all. A building fading in or out of a cloaking field
		 * passes its own level down to each of its animations so that they fade along with it.
		 */
		char TranslucencyLevel;

		/*
		**	Is this animation in a temporary suspended state?  If so, then it won't
		**	be rendered until this value is zero. The flag will be set to false
		**	after the first countdown timer reaches 0.
		*/
		int Delay;

		/*
		**	If this is an animation that damages whatever it is attached to, then this
		**	value holds the accumulation of fractional damage points. When the accumulated
		**	fractions reach 256, then one damage point is applied to the attached object.
		*/
		double Accum;

		/*
		 * These are the shape drawing flags this animation was created with: how its artwork
		 * is positioned and blended. The type's translucency is added to a copy each frame.
		 */
		ShapeFlags_Type ShapeFlags;

		/*
		 * If this animation travels under its own momentum -- a meteor or a piece of bouncing
		 * debris -- then this flag will be true. It is never placed on the map: its Bounce
		 * member carries it along, and it deletes itself once the bouncing has settled.
		 */
		bool IsBouncing;

		/*
		**	This counter tells how many more times the animation should loop before it
		**	terminates.
		*/
		unsigned char Loops;

	protected:
		void Middle(void);
		void Start(void);

	public:
		/*
		 * If this animation belongs to the terrain tile it stands on rather than to an object,
		 * then this flag will be true. It draws through the cell's own drawer and lighting.
		 */
		bool IsAttachedToCell;

		/*
		 * If this animation is to be thrown away the next time the map cleans itself up after
		 * being built, then this flag will be true. The animations a terrain tile spawns are
		 * marked so, to keep a rebuilt map from accumulating copies of them.
		 */
		bool IsToDeleteOnOverpass;

		/*
		 * If this animation is to cause no harm as it plays, then this flag will be true. An
		 * inert animation makes no sound, applies no damage to whatever it is attached to, and
		 * will not set off a tiberium chain reaction -- it is purely decoration.
		 */
		bool IsInert;

		/*
		 * Is this animation hidden under the fog of war? It is copied from the building the
		 * animation belongs to as that building passes into and out of fog, and an animation
		 * whose type is flagged IsShouldFogRemove stops being drawn while it is set.
		 */
		bool IsFogged;

		/*
		 * Has the burning victim stopped running? It is set once he reaches the water he was
		 * making for, exhausts his allowance of cells, or runs out of anywhere to go. From
		 * that point he plays out his death sequence and is deleted when it finishes.
		 */
		bool IsFlamingGuyEnd;

		/*
		 * The launched missile this psychic warning belongs to, or NULL. The warning is removed
		 * when that bullet is removed. While this is NULL, the warning follows its type's schedule.
		 */
		BulletClass * AttachedBullet;

		// IsHeld is true once a building, a bullet or a super weapon has stored a pointer to this
		// animation, HeldBy is the last object that did, and IsHeldByMany is true once two different
		// objects have. Detach_This_From_All visits no holder for an animation that is not held and
		// only HeldBy for one with a single holder, so every store of an animation pointer in those
		// classes goes through Held(). The marks are never cleared, and HeldBy may outlive its object.
		bool IsHeld;
		bool IsHeldByMany;
		AbstractClass const * HeldBy;

		static AnimClass * Held(AnimClass * anim, AbstractClass const * holder)
		{
			if (anim != NULL) {
				if (anim->IsHeld && anim->HeldBy != holder) {
					anim->IsHeldByMany = true;
				}
				anim->IsHeld = true;
				anim->HeldBy = holder;
			}
			return(anim);
		}

	private:
		/*
		**	Delete this animation at the next opportunity. This is flagged when the
		**	animation is to be prematurely ended as a result of some outside event.
		*/
		bool IsToDelete;

		/*
		**	If the animation has just been created, then don't do any animation
		**	processing until it has been through the render loop at least once.
		*/
		bool IsBrandNew;

		/*
		**	If this animation is invisible, then this flag will be true. An invisible
		**	animation is one that is created for the sole purpose of keeping all
		**	machines synchronized. It will not be displayed.
		*/
		bool IsInvisible;

		/*
		 * If this animation has been temporarily frozen, then this flag will be true. A
		 * disabled animation is still drawn, but it no longer advances through its stages --
		 * this is how a building holds its powered animations still while it has no power.
		 */
		bool IsDisabled;

		/*
		 * This is set while a temporal beam holds the building that owns this animation. A paused
		 * animation is still drawn, but it stops advancing and dealing damage until the beam lets go.
		 */
		bool IsPaused;

		/*
		 * This is set on the animations of a building held by a temporal beam, which draws them half
		 * see-through so they fade with the building's body. Neither flag is saved: the owning
		 * building sets both on every frame from its own temporal state.
		 */
		bool IsUnderTemporal;

		/*
		 * Whether this psychic warning is hidden from the local player. The result depends on the
		 * local player, so it is recomputed each frame and kept out of saves and the checksum.
		 */
		bool IsPsychicHidden;

		/*
		 * The start sound this animation is playing, or null. Starting again re-aims a live sound
		 * instead of playing a second copy, and the handle ends a loop when the animation is deleted.
		 * It is not saved, so a loaded animation holds a null handle.
		 */
		AudioHandle StartSoundHandle;

		// The sound type Start played, or VOC_NONE when it played none. Each update re-aims that sound. Not saved: Post_Load_Game takes it from the type.
		VocType StartSoundVoc;
};

void Shorten_Attached_Anims(ObjectClass * obj);
AnimType Anim_From_Name(char const * name);
AnimClass * Spawn_Named_Anim(char const * name, Coord const & coord, int timedelay = 0, int zadjust = 0, ShapeFlags_Type flags = ShapeFlags_Type(SHAPE_WIN_REL|SHAPE_CENTER));
void Spawn_Wake(Coord const & where);
void Spawn_Wake(Coord const & where, AnimTypeClass const * wake);
