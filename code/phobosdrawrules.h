/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Adapted from Phobos (https://github.com/Phobos-developers/Phobos), src/Ext/Techno/Hooks.Pips.cpp and
// src/Ext/TechnoType/Hooks.MatrixOp.cpp, GPL-3.0-only.
#pragma once

#include <algorithm>
#include <vector>

#include "simmath.h"


// The parts of the Phobos drawing keys that need nothing of the game.
namespace PhobosDrawRules
{
	// The order the kinds of Tiberium take in a row of pips: the list without its doubles and its unknown kinds, then the kinds
	// it leaves out. An empty list puts the kind after the first one, the gems, last.
	inline std::vector<int> Pip_Order(std::vector<int> const & wanted, int kinds)
	{
		std::vector<int> order;
		auto const add = [&](int kind) {
			if (kind >= 0 && kind < kinds && std::find(order.begin(), order.end(), kind) == order.end()) {
				order.push_back(kind);
			}
		};
		for (int kind : wanted.empty() ? std::vector<int>{0, 2, 3, 1} : wanted) {
			add(kind);
		}
		for (int kind = 0; kind < kinds; kind++) {
			add(kind);
		}
		return(order);
	}


	// The frames of a row of pips. Held is the number of pips each kind fills; a kind without a frame of its own shows frame 5
	// when it is the second kind and frame 2 otherwise.
	inline std::vector<int> Pip_Row(int count, std::vector<int> const & held, std::vector<int> const & wanted, std::vector<int> const & frames, int empty)
	{
		std::vector<int> row;
		for (int kind : Pip_Order(wanted, (int)held.size())) {
			int const frame = kind < (int)frames.size() ? frames[kind] : (kind == 1 ? 5 : 2);
			for (int pip = 0; pip < held[kind] && (int)row.size() < count; pip++) {
				row.push_back(frame);
			}
		}
		row.resize(std::max(count, 0), empty);
		return(row);
	}


	// The frame of a column of ammunition pips that stand in rows of wrap columns: the fullest row the column reaches, or the
	// first frame when it reaches none.
	inline int Wrapped_Ammo_Frame(int column, int wrap, int rows, int ammo, int first)
	{
		for (int row = rows - 1; row >= 0; row--) {
			if (row * wrap + column < ammo) {
				return(first + 1 + row);
			}
		}
		return(first);
	}


	// The 256-frame cycle of a disguise that blinks: whether the disguise shows, and how see-through it is (0, 25 or 50 percent).
	// Frame 64 of the cycle is the one the disguise was taken on.
	inline bool Is_Disguise_Shown(int cycle)
	{
		return(cycle >= 0x48 && cycle <= 0x77);
	}


	inline int Disguise_Shimmer(int cycle)
	{
		if ((cycle >= 0x40 && cycle < 0x44) || (cycle >= 0x4C && cycle < 0x50) || (cycle >= 0x70 && cycle < 0x74) || (cycle >= 0x7C && cycle < 0x80)) {
			return(25);
		}
		return((cycle >= 0x44 && cycle < 0x4C) || (cycle >= 0x74 && cycle < 0x7C) ? 50 : 0);
	}


	// The turret and the barrel a shot of a burst comes from, zero for the vehicle's own. Each turret fires its share of shots before
	// the next one, and the barrels of all turrets take turns.
	inline int Turret_Of_Shot(int shot, int shots_per_turret, int extra_turrets)
	{
		return(shots_per_turret > 0 ? (shot / shots_per_turret) % (extra_turrets + 1) : 0);
	}

	inline int Barrel_Of_Shot(int shot, int extra_turrets, int extra_barrels)
	{
		return(shot % ((extra_barrels + 1) * (extra_turrets + 1)));
	}


	constexpr double PI = 3.14159265358979323846;
	constexpr int LEAN_STEPS = 128;

	// The lean of a jumpjet in steps of a 128th of a circle, at most a quarter of it. A speed of 32 leans it forwards by an eighth of
	// a half circle, and sideways as far when it has a half circle left to turn.
	inline int Lean_Step(double eighths)
	{
		double const steps = std::clamp(eighths, -4.0, 4.0) * (LEAN_STEPS / 16);
		return((int)(steps < 0 ? steps - 0.5 : steps + 0.5));
	}

	inline int Forward_Lean(double speed, double accel)
	{
		return(Lean_Step((speed + accel) / 32.0));
	}

	inline int Sideways_Lean(double speed, double turn)
	{
		return(Lean_Step(speed * turn / (32768.0 * 32.0)));
	}


	// The scale of a shadow: the base scale to the power of the height as a share of the height that has it, but not below the least one.
	inline double Shadow_Scale(double base, double share, double least)
	{
		return(std::max(Sim_Pow(std::min(base, 1.0), share), least));
	}
}
