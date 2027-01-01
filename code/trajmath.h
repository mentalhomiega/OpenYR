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

#include "point.h"

#include <vector>


/*
 * The arithmetic of the Phobos projectile trajectories, which depends on numbers only, so a test can run it on its
 * own. Distances are in leptons and speeds in leptons per frame.
 */
namespace TrajMath
{
	using Place = TPoint3D<int>;
	using Vector = TPoint3D<double>;
	using CellPoint = TPoint2D<int>;

	// Smaller than this counts as nothing.
	constexpr double TINY = 1e-10;

	// A number as an integer without its fraction. One out of range stops at the limit and a NaN is 0, so that every
	// processor gives the same result.
	int To_Int(double value);

	Vector To_Vector(Place const & place);
	Place To_Place(Vector const & vector);
	double Distance(Place const & one, Place const & other);
	double Flat_Length(double x, double y);
	// -1, 0 or 1.
	int Sign(double value);

	// The vector with the given length in the same direction; one without a length is left as it is.
	Vector With_Length(Vector const & vector, double length);

	// The cells of a rectangle that may stand at an angle, from its lowest, left, right and topmost corner.
	std::vector<CellPoint> Cells_In_Rectangle(CellPoint lowest, CellPoint left, CellPoint right, CellPoint top);

	// The cells within radius to either side of the way a projectile covers in the next frame.
	std::vector<CellPoint> Cells_Beside_Path(Place const & at, Vector const & velocity, int radius);

	// The frames a projectile at source needs to meet a target that moved from last to target in the last frame.
	// 0 when it cannot catch up.
	int Lead_Frames(Place const & source, Place const & target, Place const & last, double speed);

	// An OffsetCoord turned to the direction of fire: X forward, Y to the left side and Z up.
	Place Turned_Offset(Place const & offset, double angle);

	// How a burst is spread: shot number burst of count leaves turned by its share of degrees around the axis, whose X
	// points forward. Mirrored shots alternate between the two sides.
	struct BurstSpread
	{
		double Degrees = 0.0;
		bool IsMirrored = true;
		Place Axis = Place(0, 0, 1);
		int Burst = 0;
		int Count = 0;
	};
	Vector Spread_Burst(Vector const & velocity, BurstSpread const & spread, double angle, double degrees_per_half_turn = 180.0);

	// The share of the damage that is left at a distance from the firer: all of it within a cell, edge at the range and
	// beyond it.
	double Edge_Share(double edge, double distance, int range);

	// The damage after one more hit. Unless the ratio is 0, at least one point stays.
	int Damage_After_Hit(int damage, double ratio);

	// The direction straight up from the ground of a ramp; straight up for 0, level ground.
	Vector Slope_Normal(int ramp);

	// A velocity thrown back by a surface.
	Vector Bounced(Vector const & velocity, Vector const & normal, double kept);

	enum class ParabolaMode : int {SPEED, HEIGHT, ANGLE, SPEED_AND_HEIGHT, HEIGHT_AND_ANGLE, SPEED_AND_ANGLE};

	// What decides how a parabola starts. Speed is the level speed.
	struct ParabolaShot
	{
		ParabolaMode Mode = ParabolaMode::SPEED;
		double Speed = 100.0;
		int ThrowHeight = 600;
		double Degrees = 30.0;
		double Gravity = 6.0;

		// The velocity that carries a projectile from source to a target that stands still.
		Vector Velocity(Place const & source, Place const & target) const;

		// The velocity that meets a target that moved from last to now in the last frame. aim is the point to hit at the
		// target's present place, and is moved to the meeting point. False when there is no such shot.
		bool Meet(Place const & source, Place const & now, Place const & last, Place & aim, Vector & velocity) const;

		private:
			double Radians(bool needs_climb) const;
			double Rise(int source_height, int target_height) const;
			double Fixed_Angle_Speed(double flat, int climb, double radians) const;
			double Speed_Meet_Time(Place const & source, Place const & aim, Place const & step) const;
			double Height_Meet_Time(Place const & source, Place const & aim, Place const & step) const;
			double Angle_Meet_Time(Place const & source, Place const & aim, Place const & step, double radians) const;
	};

// The velocity that throws an arcing projectile the way from its start to its target under that gravity, as a weapon's
// own shot is thrown: a lobbed one higher and slower.
Vector Arcing_Throw(Vector const & way, double gravity, bool is_lobber);

// A velocity turned to its place in a fan of half a circle around the direction, which is in radians. The level speed stays.
Vector Fanned_Out(Vector const & velocity, double direction, int segments, int segment);

// The entry of a list with one picture for each direction that shows the velocity, the first one being north.
int Direction_Entry(double x, double y, int count);

}
