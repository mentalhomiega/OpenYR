/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "classids.h"
#include "coord.h"
#include "iloco.h"
#include "persist.h"
#include "rtti.hh"

#include <memory>
#include <type_traits>
#include <typeinfo>

class FootClass;
class SaveStreamClass;
struct IPiggyback;

// The class identifier of a locomotor reached through its locomotion interface, or
// all zero when it is not one of ours.
ClassID Locomotion_Class_ID(ILocomotion * locomotion);

// The locomotor as T when its exact type is T, otherwise nullptr. For a final locomotor class this is
// dynamic_cast without the walk up the class hierarchy.
template <class T>
inline T * Locomotor_As(ILocomotion * locomotion)
{
	static_assert(std::is_final_v<std::remove_const_t<T>>, "a locomotor with subclasses is not found by its exact type");
	T * exact = (locomotion != nullptr && typeid(*locomotion) == typeid(T)) ? static_cast<T *>(locomotion) : nullptr;
	RTTI_CROSSCHECK(exact == dynamic_cast<T *>(locomotion));
	return(exact);
}

// A new, unlinked locomotor of the registered class, or nothing when the identifier
// names no locomotor.
std::unique_ptr<ILocomotion> Create_Locomotor(ClassID const & classid);

// The locomotor whose record is next in the stream, or nothing when the record names
// something that is not one, which fails the stream.
std::unique_ptr<ILocomotion> Load_Locomotor(SaveStreamClass & stream);


// The locomotor a piggybacking locomotor carries. The slot holds at most one. It saves as a
// flag, followed by the locomotor when the flag is set.
class PiggybackSlot
{
	public:
		bool Begin(std::unique_ptr<ILocomotion> & carried)
		{
			if (carried == nullptr || Carried != nullptr) {
				return(false);
			}
			Carried = std::move(carried);
			return(true);
		}

		std::unique_ptr<ILocomotion> End(void) {return(std::move(Carried));}
		bool Has_Locomotor(void) const {return(Carried != nullptr);}
		void Serialize(SaveStreamClass & stream);

	private:
		std::unique_ptr<ILocomotion> Carried;
};


class LocomotionClass : public IPersistent, public ILocomotion
{
	public:
		LocomotionClass(void);
		virtual ~LocomotionClass(void);

		// The piggyback side of this locomotor, or null when it cannot carry one. A class that adds
		// IPiggyback overrides this to return itself.
		virtual IPiggyback * As_Piggyback(void) {return(nullptr);}

		virtual bool Load(SaveStreamClass & stream) override;
		virtual bool Save(SaveStreamClass & stream, bool cleardirty) override;

		virtual void Link_To_Object(void *object) override;
		virtual bool Is_Moving(void) override;
		virtual Coord Destination(void) override;
		virtual Coord Head_To_Coord(void) override;
		virtual MoveType Can_Enter_Cell(Cell cell) override;
		virtual bool Is_To_Have_Shadow(void) override;
		virtual Matrix3D Draw_Matrix(int *key) override {return(Build_Draw_Matrix(key, true));}
		virtual Matrix3D Shadow_Matrix(int *key) override {return(Build_Shadow_Matrix(key, true));}

		/*
		 * Update a voxel cache key exactly as Draw_Matrix and Shadow_Matrix do, without building the
		 * matrix. A caller that finds its image in the cache never needs the matrix.
		 */
		void Draw_Key(int *key) {Build_Draw_Matrix(key, false);}
		void Shadow_Key(int *key) {Build_Shadow_Matrix(key, false);}
		virtual Point2D Draw_Point(void) override;
		virtual Point2D Shadow_Point(void) override;
		virtual VisualType Visual_Character(bool flag) override;
		virtual int Z_Adjust(void) override;
		virtual ZGradientType Z_Gradient(void) override;
		virtual bool Process(void) override;
		virtual void Move_To(Coord to) override;
		virtual void Stop_Moving(void) override;
		virtual void Do_Turn(DirType coord) override;
		virtual void Unlimbo(void) override;
		virtual void Tilt_Pitch_AI(void) override;
		virtual bool Power_On(void) override;
		virtual bool Power_Off(void) override;
		virtual bool Is_Powered(void) override;
		virtual bool Is_Ion_Sensitive(void) override;
		virtual bool Push(DirType dir) override;
		virtual bool Shove(DirType dir) override;
		virtual void Force_Track(int track, Coord coord) override;
		virtual void Force_Immediate_Destination(Coord coord) override;
		virtual void Force_New_Slope(int ramp) override;
		virtual bool Is_Moving_Now(void) override {return(Is_Moving());}
		virtual int Apparent_Speed(void) override;
		virtual int Drawing_Code(void) override;
		virtual FireErrorType Can_Fire(void) override;
		virtual int Get_Status() override {return(0);}
		virtual void Acquire_Hunter_Seeker_Target(void) override {}
		virtual bool Is_Surfacing() override {return(false);}
		virtual void Mark_All_Occupation_Bits(int mark) override {}
		virtual bool Is_Moving_Here(Coord to) override {return(false);}
		virtual bool Will_Jump_Tracks(void) override {return(false);}
		virtual bool Is_Really_Moving_Now(void) override {return(Is_Moving_Now());}
		virtual void Stop_Movement_Animation(void) override {}
		virtual bool Drop_Step(void) override {return(false);}
		virtual void Lock(void) override {}
		virtual void Unlock(void) override {}
		virtual int Get_Track_Number(void) override {return(-1);}
		virtual int Get_Track_Index(void) override {return(-1);}
		virtual int Get_Speed_Accum(void) override {return(-1);}


		/*
		 * Lists this locomotor's members for the save game. An implementation serializes
		 * its base class first and then names every member it owns in the order the header
		 * declares them, so that the same description serves saving and loading.
		 */
		virtual void Serialize(SaveStreamClass & stream);

		/*
		 * Restores whatever the record could not carry. Load_Object calls this once the
		 * record has been checked, so a locomotor never takes its place while its record
		 * is still in doubt.
		 */
		virtual void Post_Load(void);

	protected:

		/*
		 * Draw_Matrix and Shadow_Matrix share these. They fold the pose into the key and, only when
		 * matrix is true, build the matrix; with it false they return an identity matrix.
		 */
		virtual Matrix3D Build_Draw_Matrix(int *key, bool matrix);

		virtual Matrix3D Build_Shadow_Matrix(int *key, bool matrix);

		/*
		 * These carry the record a class describes through Serialize. A class calls these
		 * from its Load and Save; the record is the swizzle identity followed by whatever
		 * members the class names.
		 */
		bool Save_Members(SaveStreamClass & stream, bool cleardirty);
		bool Load_Members(SaveStreamClass & stream);

	protected:
		/*
		 * Pointer to the object this locomotor carries about. It is attached as the object
		 * is created, and every service the locomotor offers is performed through it.
		 */
		FootClass *LinkedTo;

		/*
		 * If this locomotor is able to move its object under its own means, then this flag
		 * will be true. It is cleared when an EM pulse or a loss of base power is to strand
		 * the object where it stands.
		 */
		bool IsPowered;

		/*
		 * If this locomotor has changed since it was last written out, then this flag will
		 * be true. It starts out set and is only cleared by a save that asks for it, so the
		 * persistence machinery never assumes a locomotor is already safely on disk.
		 */
		bool Dirty;
};
