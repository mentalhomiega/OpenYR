/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "ftimer.h"
#include "timer.h"

#include <vector>

class AbstractClass;
class AnimTypeClass;
class HouseClass;
class SaveStreamClass;
class TechnoClass;
class WarheadTypeClass;

/*
 * The units a mind control firer holds (Yuri's Revenge's CaptureManagerClass). Each one
 * remembers the house it was taken from, which gets it back when the unit is freed.
 */
class CaptureManagerClass
{
	public:
		CaptureManagerClass(void) = default;
		CaptureManagerClass(TechnoClass * owner, int maxnodes, bool infinite);

		bool Can_Capture(TechnoClass const * target) const;
		// The warhead can name its own animation for the unit and keep its former allies from aiming at it for a while (Phobos).
		bool Capture_Unit(TechnoClass * target, WarheadTypeClass const * warhead = NULL);
		void Free_Unit(TechnoClass * unit, bool silent = false);
		void Free_All(void);
		void Hand_Over(TechnoClass & from, TechnoClass & to);
		void Handle_Overload(void);
		// Takes over the limits of other weapons, and lets go of the units taken last that are too many for them.
		void Set_Limit(int maxnodes, bool infinite);
		bool Is_Overloading(void) const;
		bool Cannot_Control_Any_More(void) const;
		int Controlled_Count(void) const {return((int)Nodes.size());}
		int Used_Slots(void) const;
		void Release_Out_Of_Range(void);
		bool Is_Link_Visible_To(HouseClass const * viewer) const;
		int Max_Nodes(void) const {return(MaxControlNodes);}
		bool Is_Overload_Pip_Lit(void) const {return(OverloadPipState > 0);}
		TechnoClass * Controlled(int index) const {return(Nodes[index].Unit);}
		HouseClass * Original_Owner_Of(TechnoClass const * unit) const;
		bool Set_Original_Owner(TechnoClass const * unit, HouseClass * house);
		bool Is_Link_Shown(int index) const;
		void Detach(AbstractClass const * target);
		void Serialize(SaveStreamClass & stream);

	private:
		void Decide_Unit_Fate(TechnoClass * unit) const;
		int Control_Size(TechnoClass const * unit) const;
		bool Releases_Victims(void) const;

		struct NodeType {
			TechnoClass * Unit = nullptr;
			HouseClass * OriginalOwner = nullptr;
			CDTimerClass<FrameTimerClass> LinkTimer;
			// The type of the animation shown over the unit.
			AnimTypeClass const * Ring = nullptr;

			void Serialize(SaveStreamClass & stream);
		};

		NodeType const * Find_Node(TechnoClass const * unit) const;

		TechnoClass * Owner = nullptr;
		std::vector<NodeType> Nodes;
		int MaxControlNodes = 0;
		bool IsInfinite = false;
		bool IsOverloadDeathSoundPlayed = false;
		int OverloadDamageDelay = 30;
		int OverloadPipState = 0;
};

void Attach_Control_Ring(TechnoClass * techno, AnimTypeClass const * type);
void Hand_Over_Mind_Control(TechnoClass & from, TechnoClass & to);
void Show_Mind_Control(TechnoClass & techno);
bool Can_Capture_Permanently(TechnoClass const * firer, TechnoClass const * target);
bool Capture_Permanently(TechnoClass * firer, TechnoClass * target, bool silent = false);
