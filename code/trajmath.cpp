/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.

#include "always.h"

#include "trajmath.h"

#include "simmath.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>


namespace {

constexpr double PI = 3.14159265358979323846;
constexpr int CELL = 256;
constexpr int INT_LIMIT = 1 << 30;


// Follows one side of a rectangle cell by cell.
struct EdgeWalk
{
	EdgeWalk(TrajMath::CellPoint from, TrajMath::CellPoint to) :
		Unit(TrajMath::Sign(to.X - from.X), TrajMath::Sign(to.Y - from.Y)),
		Pace(std::abs(to.X - from.X), std::abs(to.Y - from.Y)),
		Balance((Pace.Y - Pace.X) / 2.0)
	{
	}

	void Step_X(TrajMath::CellPoint & cell)
	{
		Balance += Pace.Y;
		cell.X += Unit.X;
	}

	void Step_Y(TrajMath::CellPoint & cell)
	{
		Balance -= Pace.X;
		cell.Y += Unit.Y;
	}

	TrajMath::CellPoint Unit;
	TrajMath::CellPoint Pace;
	double Balance;
};


// The left or right border of a rectangle, from its lowest corner past the middle one to the topmost.
struct Border
{
	Border(TrajMath::CellPoint lowest, TrajMath::CellPoint middle, TrajMath::CellPoint top) :
		At(lowest), Middle(middle), Top(top), Lower(lowest, middle), Upper(middle, top)
	{
	}

	bool Is_Done(void) const {return(At == Top);}

	// Goes on to the next row, adding the cells it crosses in this one.
	void Advance(std::vector<TrajMath::CellPoint> & cells, TrajMath::CellPoint const & opposite)
	{
		while (!Is_Done()) {
			if (!IsPastMiddle) {
				if (Lower.Balance > 0) {
					Lower.Step_Y(At);
					if (At != Middle) {
						cells.push_back(At);
						return;
					}
					IsPastMiddle = true;
				} else {
					Lower.Step_X(At);
					if (At == Middle) {
						IsPastMiddle = true;
						IsRowDue = true;
					}
				}
			} else if (Upper.Balance >= 0) {
				if (!IsRowDue) {
					IsWaiting = true;
					return;
				}
				IsRowDue = false;
				Upper.Step_Y(At);
			} else {
				Upper.Step_X(At);
			}
			// The two borders may meet; the cell is listed once.
			if (At != opposite) {
				cells.push_back(At);
			}
		}
	}

	// Takes the step up that waited for the row to be filled.
	void Finish_Row(std::vector<TrajMath::CellPoint> & cells)
	{
		if (IsWaiting) {
			IsWaiting = false;
			Upper.Step_Y(At);
			cells.push_back(At);
		}
	}

	TrajMath::CellPoint At;
	TrajMath::CellPoint Middle;
	TrajMath::CellPoint Top;
	EdgeWalk Lower;
	EdgeWalk Upper;
	bool IsPastMiddle = false;
	bool IsRowDue = false;
	bool IsWaiting = false;
};


TrajMath::CellPoint Cell_Of(double x, double y)
{
	return(TrajMath::CellPoint(TrajMath::To_Int(x) / CELL, TrajMath::To_Int(y) / CELL));
}


// Solves difference(time) = 0 from a first guess. -1 when it does not settle.
template<class F>
double Newton_Time(double time, F const & difference)
{
	constexpr double DELTA = 1e-5;
	for (int round = 0; round < 10; round++) {
		double const value = difference(time);
		double const slope = (difference(time + DELTA) - value) / DELTA;
		if (std::abs(slope) < TrajMath::TINY) {
			return(time);
		}
		double const step = value / slope;
		time -= step;
		if (std::abs(step) < 1.0) {
			return(time);
		}
	}
	return(-1.0);
}


TrajMath::Place Moved(TrajMath::Place const & place, TrajMath::Place const & step, double frames)
{
	return(place + TrajMath::To_Place(TrajMath::To_Vector(step) * frames));
}

}


int TrajMath::To_Int(double value)
{
	if (std::isnan(value)) {
		return(0);
	}
	return((int)std::clamp(value, (double)-INT_LIMIT, (double)INT_LIMIT));
}


TrajMath::Vector TrajMath::To_Vector(Place const & place)
{
	return(Vector(place.X, place.Y, place.Z));
}


TrajMath::Place TrajMath::To_Place(Vector const & vector)
{
	return(Place(To_Int(vector.X), To_Int(vector.Y), To_Int(vector.Z)));
}


double TrajMath::Distance(Place const & one, Place const & other)
{
	return((To_Vector(one) - To_Vector(other)).Length());
}


double TrajMath::Flat_Length(double x, double y)
{
	return(Sim_Sqrt(x * x + y * y));
}


int TrajMath::Sign(double value)
{
	return((value > 0) - (value < 0));
}


TrajMath::Vector TrajMath::With_Length(Vector const & vector, double length)
{
	double const present = vector.Length();
	return(present > TINY ? Vector(vector * (length / present)) : vector);
}


std::vector<TrajMath::CellPoint> TrajMath::Cells_In_Rectangle(CellPoint lowest, CellPoint left, CellPoint right, CellPoint top)
{
	std::vector<CellPoint> cells;
	cells.reserve((std::abs(top.Y - lowest.Y) + 1) * (std::abs(right.X - left.X) + 1));
	cells.push_back(lowest);

	if (lowest == left || lowest == right) {
		// Without a width it is a line.
		CellPoint at = lowest;
		EdgeWalk line(lowest, top);
		while (at != top) {
			if (line.Balance > 0) {
				line.Step_Y(at);
			} else if (line.Balance < 0) {
				line.Step_X(at);
			} else {
				// It crosses a corner, so both cells beside the corner count.
				cells.push_back(CellPoint(at.X + line.Unit.X, at.Y));
				cells.push_back(CellPoint(at.X, at.Y + line.Unit.Y));
				line.Step_X(at);
				line.Step_Y(at);
			}
			cells.push_back(at);
		}
		return(cells);
	}

	Border left_border(lowest, left, top);
	Border right_border(lowest, right, top);
	while (!left_border.Is_Done() || !right_border.Is_Done()) {
		left_border.Advance(cells, right_border.At);
		right_border.Advance(cells, left_border.At);
		for (int x = left_border.At.X + 1; x < right_border.At.X; x++) {
			cells.push_back(CellPoint(x, left_border.At.Y));
		}
		left_border.Finish_Row(cells);
		right_border.Finish_Row(cells);
	}
	return(cells);
}


std::vector<TrajMath::CellPoint> TrajMath::Cells_Beside_Path(Place const & at, Vector const & velocity, int radius)
{
	int const walk_x = To_Int(velocity.X);
	int const walk_y = To_Int(velocity.Y);
	double const walk = Flat_Length(walk_x, walk_y);
	// A projectile that moves straight up or down has no side; it looks along the map's X axis.
	double const side_x = walk > TINY ? walk_y * (radius / walk) : radius;
	double const side_y = walk > TINY ? -walk_x * (radius / walk) : 0.0;

	CellPoint const here = Cell_Of(at.X, at.Y);
	CellPoint const next = Cell_Of(at.X + walk_x, at.Y + walk_y);
	CellPoint const one = Cell_Of(at.X + To_Int(side_x), at.Y + To_Int(side_y));
	CellPoint const other = Cell_Of(at.X - To_Int(side_x), at.Y - To_Int(side_y));
	CellPoint const corners[4] = {one, next + (one - here), next + (other - here), other};

	int lowest = 0;
	for (int index = 1; index < 4; index++) {
		if (corners[lowest].Y > corners[index].Y) {
			lowest = index;
		}
	}
	return(Cells_In_Rectangle(corners[lowest], corners[(lowest + 3) % 4], corners[(lowest + 1) % 4], corners[(lowest + 2) % 4]));
}


int TrajMath::Lead_Frames(Place const & source, Place const & target, Place const & last, double speed)
{
	if (target == last) {
		return(0);
	}
	Vector const step = To_Vector(target) - To_Vector(last);
	Vector const from_target = To_Vector(source) - To_Vector(target);
	Vector const from_last = To_Vector(source) - To_Vector(last);

	// The distance is taken apart into a part along the target's course and one across it.
	double const distance_squared = from_target.Dot_Product(from_target);
	double const step_squared = step.Dot_Product(step);
	double const step_length = Sim_Sqrt(step_squared);
	Vector const cross = from_last.Cross_Product(from_target);
	double const across_squared = cross.Dot_Product(cross) / step_squared;
	double const along_squared = std::max(distance_squared - across_squared, 0.0);
	double const along = Sim_Sqrt(along_squared);

	double const speed_squared = speed * speed;
	double const base = speed_squared - step_squared;
	double const square = base * across_squared + speed_squared * along_squared;
	if (square <= TINY) {
		return(0);
	}

	double const minus = -(along * step_length);
	if (std::abs(base) < TINY) {
		return(along > TINY ? To_Int(distance_squared / (2 * along * step_length)) + 1 : 0);
	}

	int const first = To_Int((minus - Sim_Sqrt(square)) / base);
	int const second = To_Int((minus + Sim_Sqrt(square)) / base);
	int frames = 0;
	if (first > 0 && second > 0) {
		frames = std::min(first, second);
	} else if (first > 0) {
		frames = first;
	} else if (second > 0) {
		frames = second;
	}
	return(frames + (distance_squared < from_last.Dot_Product(from_last) ? 1 : 2));
}


TrajMath::Place TrajMath::Turned_Offset(Place const & offset, double angle)
{
	return(Place(To_Int(offset.X * Sim_Cos(angle) + offset.Y * Sim_Sin(angle)),
		To_Int(offset.X * Sim_Sin(angle) - offset.Y * Sim_Cos(angle)), offset.Z));
}


TrajMath::Vector TrajMath::Spread_Burst(Vector const & velocity, BurstSpread const & spread, double angle, double degrees_per_half_turn)
{
	if (std::abs(spread.Degrees) <= TINY || spread.Count <= 1) {
		return(velocity);
	}
	Vector axis(spread.Axis.X * Sim_Cos(angle) + spread.Axis.Y * Sim_Sin(angle),
		spread.Axis.X * Sim_Sin(angle) - spread.Axis.Y * Sim_Cos(angle), spread.Axis.Z);
	double const length = axis.Length();
	if (length * length <= TINY) {
		return(velocity);
	}
	axis *= 1 / length;

	int place = spread.Burst;
	if (spread.IsMirrored) {
		if (spread.Burst % 2 == 1) {
			axis *= -1.0;
		}
		place = spread.Burst / 2;
	}
	double const turn = PI * (spread.Degrees * (place / (spread.Count - 1.0) - 0.5)) / degrees_per_half_turn;
	double const cosine = Sim_Cos(turn);
	return(velocity * cosine + axis * ((1 - cosine) * velocity.Dot_Product(axis)) + axis.Cross_Product(velocity) * Sim_Sin(turn));
}


double TrajMath::Edge_Share(double edge, double distance, int range)
{
	if (range < To_Int(distance)) {
		return(edge);
	}
	if (distance <= CELL || range <= CELL) {
		return(1.0);
	}
	return(1.0 + (edge - 1.0) * ((distance - CELL) / (double)(range - CELL)));
}


int TrajMath::Damage_After_Hit(int damage, double ratio)
{
	if (ratio == 1.0) {
		return(damage);
	}
	int const left = To_Int(damage * ratio);
	return(left == 0 && ratio != 0.0 ? Sign(damage) : left);
}


TrajMath::Vector TrajMath::Slope_Normal(int ramp)
{
	struct Tilt {double Flat; double Up;};
	// A level is 104 leptons high: a ramp along a side, one with a raised or lowered corner, and a steep one.
	static constexpr Tilt SIDE = {0.3763770469559380854890894443664, 0.9264665771223091335116047861327};
	static constexpr Tilt CORNER = {0.3522530794922131411764879370407, 0.8670845033654477321267395373309};
	static constexpr Tilt STEEP = {0.5333964609104418418483761938761, 0.6564879518897745745826168540013};

	if (ramp < 1 || ramp > 16) {
		return(Vector(0.0, 0.0, 1.0));
	}
	Tilt const & tilt = ramp <= 4 ? SIDE : ramp <= 12 ? CORNER : STEEP;
	double const flat = tilt.Flat;
	int const turn = (ramp - 1) % 4;
	if (ramp <= 4) {
		static constexpr int SIDE_X[4] = {-1, 0, 1, 0};
		static constexpr int SIDE_Y[4] = {0, -1, 0, 1};
		return(Vector(SIDE_X[turn] * flat, SIDE_Y[turn] * flat, tilt.Up));
	}
	static constexpr int CORNER_X[4] = {-1, 1, 1, -1};
	static constexpr int CORNER_Y[4] = {-1, -1, 1, 1};
	return(Vector(CORNER_X[turn] * flat, CORNER_Y[turn] * flat, tilt.Up));
}


TrajMath::Vector TrajMath::Bounced(Vector const & velocity, Vector const & normal, double kept)
{
	return((velocity - normal * (velocity.Dot_Product(normal) * 2)) * kept);
}


// The launch angle. An angle that cannot be thrown at gives 30 degrees.
double TrajMath::ParabolaShot::Radians(bool needs_climb) const
{
	double const radians = Degrees * PI / 180.0;
	return(radians >= PI / 2 || radians <= (needs_climb ? TINY : -PI / 2) ? PI / 6 : radians);
}


// How far above its start the projectile climbs: ThrowHeight above the higher one of start and target.
double TrajMath::ParabolaShot::Rise(int source_height, int target_height) const
{
	return(ThrowHeight + std::max(target_height - source_height, 0));
}


TrajMath::Vector TrajMath::ParabolaShot::Velocity(Place const & source, Place const & target) const
{
	Place const way = target - source;
	double const flat = Flat_Length(way.X, way.Y);
	double const rise = Rise(source.Z, target.Z);
	double flat_speed = Speed;
	double climb = 0.0;

	switch (Mode) {
		case ParabolaMode::HEIGHT: {
			climb = Sim_Sqrt(2 * Gravity * rise);
			double const time = Sim_Sqrt(2 * rise / Gravity) + Sim_Sqrt(2 * (rise - way.Z) / Gravity);
			flat_speed = flat / time;
			break;
		}
		case ParabolaMode::ANGLE: {
			double const radians = Degrees * PI / 180.0;
			double const speed = Fixed_Angle_Speed(flat, way.Z, radians);
			if (speed < 0.0) {
				// No throw at this angle reaches the target: the projectile drops where it is.
				return(Vector(0.0, 0.0, Gravity / 2));
			}
			climb = speed * Sim_Sin(radians);
			flat_speed = speed * Sim_Cos(radians);
			break;
		}
		case ParabolaMode::SPEED_AND_HEIGHT:
			climb = Sim_Sqrt(2 * Gravity * rise);
			break;
		case ParabolaMode::HEIGHT_AND_ANGLE:
			climb = Sim_Sqrt(2 * Gravity * rise);
			flat_speed = climb / Sim_Tan(Radians(true));
			break;
		case ParabolaMode::SPEED_AND_ANGLE:
			climb = Speed * Sim_Tan(Radians(false));
			break;
		case ParabolaMode::SPEED:
			climb = way.Z * (flat > TINY ? Speed / flat : 1.0) + Gravity * flat / (2 * Speed);
			break;
	}

	// Half a frame's gravity is added because the first frame already takes a whole one.
	double const share = flat > TINY ? flat_speed / flat : 0.0;
	return(Vector(way.X * share, way.Y * share, climb + Gravity / 2));
}


bool TrajMath::ParabolaShot::Meet(Place const & source, Place const & now, Place const & last, Place & aim, Vector & velocity) const
{
	Place const step = now - last;
	double time = -1.0;
	switch (Mode) {
		case ParabolaMode::HEIGHT:
		case ParabolaMode::HEIGHT_AND_ANGLE:
			time = Height_Meet_Time(source, aim, step);
			break;
		case ParabolaMode::ANGLE:
			time = Angle_Meet_Time(source, aim, step, Radians(false));
			break;
		default:
			time = Speed_Meet_Time(source, aim, step);
			break;
	}
	if (!(time > TINY)) {
		return(false);
	}
	Place const meeting = Moved(aim, step, time);
	if (meeting == source) {
		return(false);
	}

	Place const way = meeting - source;
	double const flat = Flat_Length(way.X, way.Y);
	double const rise = Rise(source.Z, meeting.Z);
	double flat_speed = Speed;
	double climb = 0.0;
	switch (Mode) {
		case ParabolaMode::HEIGHT:
			climb = Sim_Sqrt(2 * Gravity * rise);
			flat_speed = flat / time;
			break;
		case ParabolaMode::ANGLE:
			flat_speed = flat / time;
			climb = flat_speed * Sim_Tan(Radians(false));
			break;
		case ParabolaMode::SPEED_AND_HEIGHT:
			climb = Sim_Sqrt(2 * Gravity * rise);
			break;
		case ParabolaMode::HEIGHT_AND_ANGLE:
			climb = Sim_Sqrt(2 * Gravity * rise);
			flat_speed = (climb + Gravity / 2) / Sim_Tan(Radians(true));
			break;
		case ParabolaMode::SPEED_AND_ANGLE:
			climb = Speed * Sim_Tan(Radians(false));
			break;
		case ParabolaMode::SPEED:
			climb = way.Z * (flat > TINY ? Speed / flat : 1.0) + Gravity * flat / (2 * Speed);
			break;
	}
	double const share = flat > TINY ? flat_speed / flat : 0.0;
	velocity = Vector(way.X * share, way.Y * share, climb + Gravity / 2);
	aim = meeting;
	return(true);
}


// The speed along the launch angle that lands a projectile flat leptons away and climb leptons higher; -1 for none.
double TrajMath::ParabolaShot::Fixed_Angle_Speed(double flat, int climb, double radians) const
{
	constexpr double SMALL = 1e-6;
	double const cosine = Sim_Cos(radians);
	if (Gravity <= SMALL || std::abs(cosine) < SMALL) {
		return(-1.0);
	}
	double const above = flat * Sim_Tan(radians) - climb;
	if (above <= SMALL) {
		return(-1.0);
	}
	double const squared = (Gravity * flat * flat) / (2.0 * cosine * cosine * above);
	return(squared > 0.0 && std::isfinite(squared) ? Sim_Sqrt(squared) : -1.0);
}


// The time at which a projectile of constant level speed is over the moving target.
double TrajMath::ParabolaShot::Speed_Meet_Time(Place const & source, Place const & aim, Place const & step) const
{
	double const way_x = aim.X - source.X;
	double const way_y = aim.Y - source.Y;
	double const divisor = ((double)step.X * step.X + (double)step.Y * step.Y - Speed * Speed) * 2;
	double const factor = 2 * (step.X * way_x + step.Y * way_y);
	double const delta = factor * factor - 2 * divisor * (way_x * way_x + way_y * way_y);
	if (delta < TINY || std::abs(divisor) < TINY) {
		return(-1.0);
	}
	double const first = (-factor + Sim_Sqrt(delta)) / divisor;
	double const second = (-factor - Sim_Sqrt(delta)) / divisor;
	if (first > TINY && second > TINY) {
		return(std::min(first, second));
	}
	return(second > TINY ? second : first > TINY ? first : -1.0);
}


double TrajMath::ParabolaShot::Height_Meet_Time(Place const & source, Place const & aim, Place const & step) const
{
	return(Newton_Time(ThrowHeight * 4 / Gravity, [&](double time) {
		int const height = To_Int(step.Z * time) + aim.Z;
		double const rise = Rise(source.Z, height);
		return(Sim_Sqrt(rise * 2 / Gravity) + Sim_Sqrt((rise + source.Z - height) * 2 / Gravity) - time);
	}));
}


double TrajMath::ParabolaShot::Angle_Meet_Time(Place const & source, Place const & aim, Place const & step, double radians) const
{
	return(Newton_Time(512 * Sim_Sin(radians) / Gravity, [&](double time) {
		Place const way = Moved(aim, step, time) - source;
		double const climb = Flat_Length(way.X, way.Y) / time * Sim_Tan(radians);
		double const up = climb / Gravity;
		double const fall = 0.5 * climb * up - way.Z;
		return(up + Sim_Sqrt(2 * fall / Gravity) - time);
	}));
}


TrajMath::Vector TrajMath::Arcing_Throw(Vector const & way, double gravity, bool is_lobber)
{
	double const distance = Flat_Length(way.X, way.Y);
	// A target higher up than it is far away takes the high arc too.
	bool const is_high = is_lobber || To_Int(distance) < way.Z;
	double const share = is_high ? 0.45 : (way.Z > 0.0 ? 0.68 : 1.0);
	double const speed = share * Sim_Sqrt(std::max(distance * gravity * 1.2, 0.0));
	if (distance < TINY || speed < TINY) {
		return(Vector(0.0, 0.0, speed));
	}
	double const frames = distance / speed;
	return(Vector(way.X / frames, way.Y / frames, way.Z / frames + gravity * frames / 2));
}


TrajMath::Vector TrajMath::Fanned_Out(Vector const & velocity, double direction, int segments, int segment)
{
	double const speed = Flat_Length(velocity.X, velocity.Y);
	if (segments <= 0 || speed <= 0.0) {
		return(velocity);
	}
	double const angle = direction + PI / 2 - PI / segments * segment;
	return(Vector(Sim_Cos(angle) * speed, Sim_Sin(angle) * speed, velocity.Z));
}


int TrajMath::Direction_Entry(double x, double y, int count)
{
	double const turns = Sim_Atan2(y, x) / (2 * PI) + 1.5;
	return(To_Int(turns * count - count / 8 + 0.5) % count);
}
