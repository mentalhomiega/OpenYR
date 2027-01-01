/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Holds trajmath.h to what the Phobos documentation says of the projectile trajectories: where a shot at a moving
// target meets it, how a burst spreads, which cells lie beside a flight and how damage fades.
//
// Needs no game data.

#include "always.h"

#include "trajmath.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include <set>
#include <utility>

using namespace TrajMath;

namespace {

int Failures = 0;
int Checked = 0;


void Check(bool passed, char const * what)
{
	Checked++;
	if (!passed) {
		Failures++;
		std::printf("FAILED: %s\n", what);
	}
}


bool Near(double one, double other, double margin = 0.001)
{
	return(std::abs(one - other) <= margin);
}


// Lets a projectile fall frame by frame, as the game does, and returns how far from the target's path it comes at most
// close to the ground of the target.
double Closest(ParabolaShot const & shot, Vector place, Vector velocity, Vector target, Vector step)
{
	double closest = 1e9;
	for (int frame = 0; frame < 2000; frame++) {
		velocity.Z -= shot.Gravity;
		place += velocity;
		target += step;
		closest = std::min(closest, Vector(place - target).Length());
	}
	return(closest);
}


void Test_Numbers(void)
{
	Check(To_Int(2.9) == 2 && To_Int(-2.9) == -2, "a fraction is cut off");
	Check(To_Int(std::numeric_limits<double>::quiet_NaN()) == 0, "a NaN is 0");
	Check(To_Int(1e300) > 0 && To_Int(-1e300) < 0, "a number out of range stops at the limit");
	Check(Near(Distance(Place(0, 0, 0), Place(40000, 30000, 0)), 50000), "a long distance does not overflow");
	Check(With_Length(Vector(0, 0, 0), 10).Length() == 0, "no direction, no length");
}


void Test_Cells(void)
{
	auto const line = Cells_Beside_Path(Place(128, 128, 0), Vector(768, 0, 0), 64);
	std::set<std::pair<int, int>> cells;
	for (CellPoint const & cell : line) {
		cells.insert({cell.X, cell.Y});
	}
	Check(cells == std::set<std::pair<int, int>>{{0, 0}, {1, 0}, {2, 0}, {3, 0}}, "a narrow way covers the cells on it");

	// The corners are whole cells, so a wide area at an angle may leave out a cell at its far end, as in Phobos.
	bool complete = true;
	bool bounded = true;
	for (int degrees = 0; degrees < 360; degrees += 7) {
		for (int radius : {0, 100, 300, 700}) {
			double const angle = degrees * 3.14159265358979 / 180;
			Vector const velocity(std::cos(angle) * 900, std::sin(angle) * 900, 50);
			Place const at(20 * 256 + 77, 20 * 256 + 191, 0);
			std::set<std::pair<int, int>> beside;
			for (CellPoint const & cell : Cells_Beside_Path(at, velocity, radius)) {
				beside.insert({cell.X, cell.Y});
				bounded = bounded && std::hypot(cell.X - 20.0, cell.Y - 20.0) <= (900 + radius) / 256.0 + 3;
			}
			complete = complete && beside.contains({at.X / 256, at.Y / 256});
		}
	}
	Check(complete, "the cells beside a way hold the one it starts in");
	Check(bounded, "no cell far from the way is listed");
	Check(!Cells_Beside_Path(Place(5000, 5000, 900), Vector(0, 0, -100), 300).empty(), "a way straight down has cells");
}


void Test_Lead(void)
{
	Check(Lead_Frames(Place(0, 0, 0), Place(1000, 0, 0), Place(1000, 0, 0), 100) == 0, "a target that stands still needs no lead");
	// The target crosses at 30 leptons a frame, 1000 away: the projectile needs 1000 / sqrt(100^2 - 30^2) = 10.48 frames.
	int const across = Lead_Frames(Place(0, 0, 0), Place(1000, 0, 0), Place(1000, -30, 0), 100);
	Check(across == 11, "the lead at a crossing target");
	// It comes closer by 20 leptons a frame.
	Check(Lead_Frames(Place(0, 0, 0), Place(1000, 0, 0), Place(1020, 0, 0), 100) == 1000 / 120 + 1, "the lead at a target that comes closer");
}


void Test_Burst(void)
{
	BurstSpread spread;
	spread.Degrees = 60;
	spread.IsMirrored = false;
	spread.Count = 3;
	Vector const ahead(100, 0, 0);
	spread.Burst = 1;
	Check(Near(Spread_Burst(ahead, spread, 0).Y, 0), "the middle shot of three flies straight on");
	spread.Burst = 0;
	Vector const first = Spread_Burst(ahead, spread, 0);
	spread.Burst = 2;
	Vector const last = Spread_Burst(ahead, spread, 0);
	Check(Near(first.X, 86.6025) && Near(std::abs(first.Y), 50) && Near(first.Y, -last.Y), "the outer shots of three fly 30 degrees apart from it");

	spread.IsMirrored = true;
	spread.Count = 2;
	spread.Burst = 0;
	Vector const left = Spread_Burst(ahead, spread, 0);
	spread.Burst = 1;
	Vector const right = Spread_Burst(ahead, spread, 0);
	Check(Near(left.Y, -right.Y) && Near(std::abs(left.Y), 50), "mirrored shots go to either side");
	spread.Count = 1;
	Check(Near(Spread_Burst(ahead, spread, 0).X, 100), "a single shot is not turned");

	Place const offset = Turned_Offset(Place(100, 20, 5), 3.14159265358979 / 2);
	Check(std::abs(offset.Y - 100) <= 1 && std::abs(offset.X - 20) <= 1 && offset.Z == 5, "an offset turns with the direction of fire");
}


void Test_Damage(void)
{
	Check(Near(Edge_Share(0.5, 200, 2560), 1.0), "the first cell costs nothing");
	Check(Near(Edge_Share(0.5, 2560, 2560), 0.5) && Near(Edge_Share(0.5, 9000, 2560), 0.5), "the edge and beyond leave the share of the edge");
	Check(Near(Edge_Share(0.5, 1408, 2560), 0.75), "half the way costs half");
	Check(Damage_After_Hit(100, 0.5) == 50 && Damage_After_Hit(1, 0.5) == 1 && Damage_After_Hit(-1, 0.5) == -1, "one point stays");
	Check(Damage_After_Hit(100, 0.0) == 0 && Damage_After_Hit(7, 1.0) == 7, "a ratio of 0 leaves nothing and 1 everything");
}


void Test_Slopes(void)
{
	bool unit = true;
	for (int ramp = 0; ramp <= 20; ramp++) {
		unit = unit && Near(Slope_Normal(ramp).Length(), 1.0, 0.0001);
	}
	Check(unit, "the normal of every ramp has a length of 1");
	Vector const thrown = Bounced(Vector(50, 0, -40), Slope_Normal(0), 0.5);
	Check(Near(thrown.X, 25) && Near(thrown.Z, 20), "level ground turns the fall around");
}


void Test_Parabolas(void)
{
	Place const source(1000, 1000, 200);
	for (Place const & target : {Place(3500, 2200, 200), Place(3500, 2200, 616), Place(300, 1000, 0)}) {
		for (ParabolaMode mode : {ParabolaMode::SPEED, ParabolaMode::HEIGHT, ParabolaMode::ANGLE}) {
			ParabolaShot shot;
			shot.Mode = mode;
			shot.Degrees = 45;
			Vector const velocity = shot.Velocity(source, target);
			Check(Closest(shot, To_Vector(source), velocity, To_Vector(target), Vector(0, 0, 0)) < 2 * velocity.Length(), "a parabola that aims at the target comes down there");
			if (mode == ParabolaMode::SPEED) {
				Check(Near(Flat_Length(velocity.X, velocity.Y), 100), "Speed keeps the level speed");
			}
			if (mode == ParabolaMode::HEIGHT) {
				double const climb = velocity.Z - shot.Gravity / 2;
				double const top = climb * climb / (2 * shot.Gravity);
				Check(Near(top, 600 + std::max(target.Z - source.Z, 0), 0.01), "Height climbs ThrowHeight above the higher end");
			}
			if (mode == ParabolaMode::ANGLE) {
				Check(Near(velocity.Z - shot.Gravity / 2, Flat_Length(velocity.X, velocity.Y)), "Angle leaves at the launch angle");
			}

			if (mode == ParabolaMode::ANGLE && target.Z > source.Z) {
				// The search for the meeting point does not settle here, and the shot goes to the present place.
				continue;
			}
			Place const last(target.X - 20, target.Y + 12, target.Z);
			Place aim = target;
			Vector meeting(0, 0, 0);
			bool const meets = shot.Meet(source, target, last, aim, meeting);
			Check(meets, "a slow target can be met");
			Check(Closest(shot, To_Vector(source), meeting, To_Vector(target), Vector(20, -12, 0)) < 2 * meeting.Length(), "a parabola with a lead meets the moving target");
		}
	}

	ParabolaShot shot;
	shot.Mode = ParabolaMode::ANGLE;
	shot.Degrees = 10;
	Vector const none = shot.Velocity(Place(0, 0, 0), Place(1000, 0, 900));
	Check(none.X == 0 && none.Y == 0, "a flat throw cannot reach a target high above");

	Place aim(1000, 0, 0);
	Vector velocity(0, 0, 0);
	shot.Mode = ParabolaMode::SPEED;
	Check(!shot.Meet(Place(0, 0, 0), Place(1000, 0, 0), Place(800, 0, 0), aim, velocity) && aim == Place(1000, 0, 0), "a target that outruns the projectile is not met");
}



// The shots that leave without a muzzle.
void Test_Loose_Shots(void)
{
	double const gravity = 6;
	for (bool lobber : {false, true}) {
		for (Vector const & way : {Vector(2000, 0, 0), Vector(-900, 1200, 300), Vector(800, 600, -400), Vector(100, 0, 900)}) {
			Vector const velocity = Arcing_Throw(way, gravity, lobber);
			double const frames = Flat_Length(way.X, way.Y) / Flat_Length(velocity.X, velocity.Y);
			Check(Near(velocity.X * frames, way.X) && Near(velocity.Y * frames, way.Y), "an arcing throw goes toward its target");
			Check(Near(velocity.Z * frames - gravity * frames * frames / 2, way.Z, 0.01), "an arcing throw comes down on its target");
		}
	}
	Vector const up = Arcing_Throw(Vector(0, 0, 500), gravity, false);
	Check(up.X == 0 && up.Y == 0, "a throw straight up has no level speed");

	Vector const ahead = Fanned_Out(Vector(0, 100, -7), 0.0, 4, 2);
	Check(Near(ahead.X, 100) && Near(ahead.Y, 0) && ahead.Z == -7, "the middle of the fan is its direction");
	Vector const side = Fanned_Out(Vector(0, 100, -7), 0.0, 4, 0);
	Check(Near(side.X, 0) && Near(side.Y, 100), "the fan starts a quarter turn to one side");
	Vector const still = Fanned_Out(Vector(0, 0, -7), 0.0, 4, 0);
	Check(still.X == 0 && still.Y == 0 && still.Z == -7, "a fall straight down has no fan");

	for (int count : {8, 16, 32}) {
		for (double angle = -3.1; angle < 3.2; angle += 0.1) {
			int const entry = Direction_Entry(std::cos(angle), std::sin(angle), count);
			Check(entry >= 0 && entry < count, "every direction has an entry");
		}
	}
	Check(Direction_Entry(1, 0, 8) != Direction_Entry(0, 1, 8), "two directions have two entries");
}

}


int main(void)
{
	Test_Numbers();
	Test_Cells();
	Test_Lead();
	Test_Burst();
	Test_Damage();
	Test_Slopes();
	Test_Parabolas();
	Test_Loose_Shots();
	std::printf("%d checks, %d failures\n", Checked, Failures);
	return(Failures == 0 ? 0 : 1);
}
