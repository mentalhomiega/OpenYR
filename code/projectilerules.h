/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>


/*
 * Projectile decisions that depend on numbers only, apart from the objects involved, so a test can run
 * them on their own.
 */
namespace ProjectileRules
{
	// The range an inaccurate arcing shell draws its scatter from, in leptons (Ares BallisticScatter.Min and .Max). A key
	// the projectile does not set is negative. A shell fired along the ground path (not a flak shell, or an invisible one)
	// scatters from half to all of the global value unless it says otherwise, and one of the other path from none to all of
	// it. A Max below the lower bound is raised to it.
	inline std::pair<int, int> Ballistic_Scatter_Bounds(int global, int minimum, int maximum, bool ground_path)
	{
		int const low = minimum >= 0 ? minimum : (ground_path ? global / 2 : 0);
		int const high = maximum >= 0 ? maximum : global;
		return(std::pair<int, int>(low, high < low ? low : high));
	}

	// The height, in leptons, up to which a building stops a SubjectToBuildings projectile (Ares SolidHeight): SolidHeight cells
	// of 256 leptons, the building's whole height when it is negative, and none when it is 0.
	inline int Solid_Height(int solid_height, int building_height_levels, int level_leptons)
	{
		return(solid_height < 0 ? building_height_levels * level_leptons : solid_height * 256);
	}

	// Whether a projectile this high above the ground is stopped by a building with this solid height.
	inline bool Building_Stops(int solid_leptons, int projectile_height)
	{
		return(solid_leptons > 0 && projectile_height < solid_leptons);
	}

	// The frame of a Rotates=yes projectile's image to draw (Ares AnimLength): AnimLength frames follow each other for each of the
	// 32 facings, and the animation steps once every AnimRate game frames. A length of 1 is the stock frame per facing, and an
	// AnimRate of 0 holds the first frame of the facing.
	inline int Rotating_Frame(int facing, int anim_length, int anim_rate, int game_frame)
	{
		if (anim_length <= 1) {
			return(facing);
		}
		int const step = anim_rate > 0 ? game_frame / anim_rate : 0;
		return(facing * anim_length + step % anim_length);
	}

	// The cells an Airburst projectile without AirburstSpread targets with its AirburstWeapon, in the order the stock game
	// does: the eight neighbours of the cell it burst over from north clockwise, then that cell.
	inline std::vector<std::pair<int, int>> Airburst_Stock_Offsets()
	{
		return(std::vector<std::pair<int, int>>{{0, -1}, {1, -1}, {1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, -1}, {0, 0}});
	}

	// The places, in a list of count cells, that Airburst.UseCluster picks evenly for cluster bomblets: the first and the
	// last and evenly between, rounded to the nearest, with a place repeated when there are more bomblets than cells.
	inline std::vector<int> Airburst_Even_Picks(int count, int cluster)
	{
		std::vector<int> picks;
		for (int index = 0; count > 0 && index < cluster; index++) {
			picks.push_back(cluster == 1 ? 0 : (int)std::lround((count - 1.0) / (cluster - 1.0) * index));
		}
		return(picks);
	}

	// The offsets sorted from the centre cell outwards by distance; offsets at the same distance keep their order.
	inline std::vector<std::pair<int, int>> Centre_Out(std::vector<std::pair<int, int>> offsets)
	{
		std::stable_sort(offsets.begin(), offsets.end(), [](std::pair<int, int> const & a, std::pair<int, int> const & b) {
			return(a.first * a.first + a.second * a.second < b.first * b.first + b.second * b.second);
		});
		return(offsets);
	}

	// The cell offsets an Airburst projectile with this AirburstSpread targets with its AirburstWeapon (Ares): every cell
	// whose centre is within the spread, in cells, of the cell at the centre of the burst. A spread under 1 targets the
	// centre cell alone.
	inline std::vector<std::pair<int, int>> Airburst_Offsets(double spread)
	{
		std::vector<std::pair<int, int>> offsets;
		int const reach = spread > 0.0 ? (int)spread + 1 : 0;
		for (int y = -reach; y <= reach; y++) {
			for (int x = -reach; x <= reach; x++) {
				if ((double)(x * x + y * y) <= spread * spread + 1e-9 || (x == 0 && y == 0)) {
					offsets.push_back(std::pair<int, int>(x, y));
				}
			}
		}
		return(offsets);
	}
}
