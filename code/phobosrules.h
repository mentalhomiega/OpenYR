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
#include <cctype>
#include <climits>
#include <cmath>
#include <cstddef>
#include <span>
#include <string_view>
#include <vector>

#include "strutil.h"


/*
 * Decisions behind the Phobos keys that depend on numbers and flags only, apart from the objects involved, so a test
 * can run them on their own. Each key does nothing unless a mod sets it.
 */
namespace PhobosRules
{
	// The frames after this many shots of a burst under Burst.Delays: the entry for that shot, or the last entry for a
	// shot beyond the list, and 0 before the first shot. -1 keeps the stock delay, for an empty list or a negative entry.
	inline int Burst_Delay(int const * delays, int count, int shots_fired)
	{
		if (delays == nullptr || count <= 0) {
			return(-1);
		}
		if (shots_fired < 1) {
			return(0);
		}
		int const index = (shots_fired < count ? shots_fired : count) - 1;
		return(delays[index] < 0 ? -1 : delays[index]);
	}

	// A switch read as 1 or 0 when a type sets it and -1 when it does not, with the value that applies when it is unset.
	constexpr bool Set_Or(int value, bool fallback)
	{
		return(value < 0 ? fallback : value != 0);
	}

	// Whether a mind controller with max slots, used of them filled, may take a unit that fills size slots: the unit
	// fits, or the controller lets go of its oldest units for it and size is within max. An infinite one always may.
	constexpr bool Capture_Allowed(int used, int size, int max, bool infinite, bool releases)
	{
		return(infinite || used + size <= max || (releases && size <= max));
	}

	// The entry of a per-item list for the item at index: the entry in that place, the last entry for a place beyond
	// the list, or fallback when the list is empty.
	template<typename T>
	T List_Entry(std::span<T const> list, size_t index, T fallback)
	{
		if (list.empty()) {
			return(fallback);
		}
		return(list[index < list.size() ? index : list.size() - 1]);
	}

	// The sum of the weights above 0.
	inline int Weight_Sum(std::span<int const> weights)
	{
		int sum = 0;
		for (int weight : weights) {
			if (weight > 0) {
				sum += weight;
			}
		}
		return(sum);
	}

	// How many frames a structure's turret animation has for each of the 32 facings in each state, one block after the
	// other in this order, and the game frames each one shows.
	struct TurretFramesType
	{
		int Idle = 1;
		int LowPowerIdle = 0;
		int Firing = 0;
		int LowPowerFiring = 0;
		int IdleRate = 1;
		int FiringRate = 1;

		bool Is_Default(void) const {return(Idle == 1 && LowPowerIdle == 0 && Firing == 0 && LowPowerFiring == 0);}
	};

	// Where such an animation stands. The firing frames run once from Start_Firing.
	struct TurretAnimType
	{
		int IdleFrame = 0;
		int FiringFrame = -1;
		int Tick = 0;

		void Start_Firing(TurretFramesType const & frames, bool low_power)
		{
			if (FiringFrame == -1 && (low_power ? frames.LowPowerFiring : frames.Firing) > 0) {
				FiringFrame = 0;
				Tick = 0;
			}
		}

		// The frame to show for the facing's place in the artwork. With advance the animation then moves on by one game frame.
		int Frame(TurretFramesType const & frames, int facing, bool low_power, bool advance)
		{
			int const firing = low_power ? frames.LowPowerFiring : frames.Firing;
			bool const fires = FiringFrame != -1 && firing > 0;
			int per_facing = frames.Idle;
			int base = 0;
			if (fires) {
				per_facing = firing;
				base = 32 * (frames.Idle + frames.LowPowerIdle + (low_power ? frames.Firing : 0));
			} else if (low_power && frames.LowPowerIdle > 0) {
				per_facing = frames.LowPowerIdle;
				base = 32 * frames.Idle;
			}

			int & running = fires ? FiringFrame : IdleFrame;
			if (!fires && running >= per_facing) {
				running = 0;
			}
			int const shown = base + facing * per_facing + (fires || per_facing > 1 ? running : 0);
			if (advance && (fires || per_facing > 1) && ++Tick >= (fires ? frames.FiringRate : frames.IdleRate)) {
				Tick = 0;
				if (++running >= per_facing) {
					running = fires ? -1 : 0;
					IdleFrame = fires ? 0 : IdleFrame;
				}
			}
			return(shown);
		}
	};

	// The strength an engineer leaves a structure with: the lesser of what the structure's and the engineer's
	// EngineerRepairAmount allow. 0 repairs it whole, above zero adds points and below zero adds a percentage.
	inline int Engineer_Repaired(int strength, int full, int by_structure, int by_engineer)
	{
		auto repaired = [strength, full](int amount) {
			if (amount == 0) {
				return(full);
			}
			double const wanted = amount > 0 ? (double)strength + amount : full * ((double)strength / full - amount / 100.0) + 0.5;
			return(wanted >= full ? full : (int)wanted);
		};
		int const first = repaired(by_structure);
		int const second = repaired(by_engineer);
		return(first < second ? first : second);
	}

	// What a power plant at this health, from 0 to 1, makes under PowerPlant.DamageFactor.
	inline int Damaged_Output(int power, double factor, double health)
	{
		if (factor == 1.0) {
			return((int)(power * health));
		}
		if (factor == 0.0) {
			return(power);
		}
		int const left = (int)(power * (1.0 - factor + factor * health));
		return(left > 0 ? left : 0);
	}

	// The entry a throw from 0 to 1 picks out of a weight list, or -1 past the list's end or without weights.
	inline int Dice_Index(std::span<int const> weights, double dice)
	{
		float sum = 0.0f;
		for (int const weight : weights) {
			sum += static_cast<float>(weight);
		}
		if (sum <= 0.0f) {
			return(-1);
		}
		float reached = 0.0f;
		for (size_t index = 0; index < weights.size(); index++) {
			reached += static_cast<float>(weights[index]);
			if (dice < reached / sum) {
				return((int)index);
			}
		}
		return(-1);
	}

	// The entries of a list of count that a superweapon's rolls pick (SWTypeExt::WeightedRollsHandler). Without chances
	// there is one sure roll. One throw decides both whether a roll happens and what it picks, and a roll past the last
	// weight list uses that list. throw_dice returns a number from 0 to 1 and is called once for each roll.
	template<typename Dice>
	std::vector<int> Weighted_Rolls(std::span<double const> chances, std::span<std::vector<int> const> weights, size_t count, Dice && throw_dice)
	{
		std::vector<int> picked;
		if (weights.empty()) {
			return(picked);
		}
		size_t const rolls = chances.empty() ? 1 : chances.size();
		for (size_t roll = 0; roll < rolls; roll++) {
			double const dice = throw_dice();
			if (!chances.empty() && dice > chances[roll]) {
				continue;
			}
			int const index = Dice_Index(weights[roll < weights.size() ? roll : weights.size() - 1], dice);
			if (index >= 0 && (size_t)index < count) {
				picked.push_back(index);
			}
		}
		return(picked);
	}

	// The place a weighted pick lands on for a draw from 0 to Weight_Sum less 1, or -1 when no weight is above 0 or the
	// draw is out of range.
	inline int Weighted_Index(std::span<int const> weights, int draw)
	{
		for (size_t index = 0; index < weights.size(); index++) {
			if (weights[index] <= 0) {
				continue;
			}
			if (draw < weights[index]) {
				return(draw < 0 ? -1 : (int)index);
			}
			draw -= weights[index];
		}
		return(-1);
	}

	// The kinds of target a Phobos affected-target list names (CanTarget and its kin).
	enum AffectedTarget : unsigned {
		TARGET_NONE = 0x00,
		TARGET_LAND = 0x01,
		TARGET_WATER = 0x02,
		TARGET_EMPTY = 0x04,
		TARGET_INFANTRY = 0x08,
		TARGET_UNITS = 0x10,
		TARGET_BUILDINGS = 0x20,
		TARGET_AIRCRAFT = 0x40,
		TARGET_CELLS = TARGET_LAND | TARGET_WATER,
		TARGET_CONTENTS = TARGET_EMPTY | TARGET_INFANTRY | TARGET_UNITS | TARGET_BUILDINGS | TARGET_AIRCRAFT,
		TARGET_ALL = 0xFF
	};

	// The houses a Phobos affected-house list names, as seen from the house that acts.
	enum AffectedHouse : unsigned {
		HOUSE_NONE = 0x0,
		HOUSE_OWNER = 0x1,
		HOUSE_ALLIES = 0x2,
		HOUSE_ENEMIES = 0x4,
		HOUSE_NEUTRAL = 0x8,
		HOUSE_ALL = 0xF
	};

	struct FlagName {
		char const * Name;
		unsigned Value;
	};

	inline constexpr FlagName TARGET_NAMES[] = {
		{"land", TARGET_LAND}, {"water", TARGET_WATER}, {"empty", TARGET_EMPTY}, {"infantry", TARGET_INFANTRY},
		{"units", TARGET_UNITS}, {"buildings", TARGET_BUILDINGS}, {"aircraft", TARGET_AIRCRAFT},
		{"all", TARGET_ALL}, {"none", TARGET_NONE}
	};

	inline constexpr FlagName RANK_NAMES[] = {
		{"all", 7}, {"none", 0}, {"rookie", 1}, {"veteran", 2}, {"elite", 4}
	};

	inline constexpr FlagName HOUSE_NAMES[] = {
		{"owner", HOUSE_OWNER}, {"self", HOUSE_OWNER}, {"allies", HOUSE_ALLIES}, {"ally", HOUSE_ALLIES},
		{"enemies", HOUSE_ENEMIES}, {"enemy", HOUSE_ENEMIES}, {"neutral", HOUSE_NEUTRAL},
		{"team", HOUSE_OWNER | HOUSE_ALLIES}, {"others", HOUSE_ALLIES | HOUSE_ENEMIES},
		{"all", HOUSE_ALL}, {"none", HOUSE_NONE}
	};

	// The flags a comma-separated list of names sets, the names matched without regard to case. A name the table
	// lacks adds nothing and clears ok; an empty item is skipped.
	inline unsigned Parse_Flags(std::string_view text, std::span<FlagName const> names, bool & ok)
	{
		unsigned flags = 0;
		ok = true;
		while (!text.empty()) {
			size_t const comma = text.find(',');
			std::string_view item = text.substr(0, comma);
			text = comma == std::string_view::npos ? std::string_view() : text.substr(comma + 1);
			while (!item.empty() && std::isspace((unsigned char)item.front())) {
				item.remove_prefix(1);
			}
			while (!item.empty() && std::isspace((unsigned char)item.back())) {
				item.remove_suffix(1);
			}
			if (item.empty()) {
				continue;
			}
			bool matched = false;
			for (FlagName const & entry : names) {
				if (Equals_No_Case(item, entry.Name)) {
					flags |= entry.Value;
					matched = true;
					break;
				}
			}
			if (!matched) {
				ok = false;
			}
		}
		return(flags);
	}

	// The value of the one name text holds, matched without regard to case and around spaces, or fallback with ok
	// cleared when the table lacks it.
	inline unsigned Parse_Choice(std::string_view text, std::span<FlagName const> names, unsigned fallback, bool & ok)
	{
		while (!text.empty() && std::isspace((unsigned char)text.front())) {
			text.remove_prefix(1);
		}
		while (!text.empty() && std::isspace((unsigned char)text.back())) {
			text.remove_suffix(1);
		}
		for (FlagName const & entry : names) {
			if (Equals_No_Case(text, entry.Name)) {
				ok = true;
				return(entry.Value);
			}
		}
		ok = false;
		return(fallback);
	}

	// Whether an affected-target list allows a cell. An empty cell needs empty when explicit_empty is set. Land or
	// water in the list limits the cell to that kind; a list with neither allows any cell it allows at all.
	inline bool Cell_Allowed(unsigned allowed, bool has_techno, bool water, bool explicit_empty)
	{
		if (allowed == TARGET_ALL) {
			return(true);
		}
		if (explicit_empty && !has_techno && (allowed & TARGET_EMPTY) == 0) {
			return(false);
		}
		if ((allowed & TARGET_CELLS) != 0) {
			return((allowed & (water ? TARGET_WATER : TARGET_LAND)) != 0);
		}
		return(allowed != TARGET_NONE);
	}

	// The kinds of object Techno_Allowed tells apart.
	enum TargetKind {
		KIND_INFANTRY,
		KIND_UNIT,
		KIND_AIRCRAFT,
		KIND_BUILDING
	};

	// Whether an affected-target list allows an object of this kind. An aircraft counts as a unit unless
	// aircraft_separately is set.
	inline bool Techno_Allowed(unsigned allowed, TargetKind kind, bool aircraft_separately)
	{
		if (allowed == TARGET_ALL) {
			return(true);
		}
		switch (kind) {
			case KIND_INFANTRY:
				return((allowed & TARGET_INFANTRY) != 0);
			case KIND_UNIT:
				return((allowed & TARGET_UNITS) != 0);
			case KIND_AIRCRAFT:
				return((allowed & (aircraft_separately ? TARGET_AIRCRAFT : TARGET_UNITS)) != 0);
			case KIND_BUILDING:
				return((allowed & TARGET_BUILDINGS) != 0);
		}
		return(false);
	}

	// Whether an affected-house list allows a target house. neutral allows a MultiplayPassive house whatever else it
	// is; otherwise the target is the owner, an ally or an enemy, in that order.
	inline bool House_Allowed(unsigned flags, bool same_house, bool target_neutral, bool allied)
	{
		if (flags == HOUSE_ALL) {
			return(true);
		}
		if (same_house) {
			return((flags & HOUSE_OWNER) != 0);
		}
		if (target_neutral && (flags & HOUSE_NEUTRAL) != 0) {
			return(true);
		}
		if (allied) {
			return((flags & HOUSE_ALLIES) != 0);
		}
		return((flags & HOUSE_ENEMIES) != 0);
	}

	// AutoDeath.PlayerPowerState: none, low (or consumer) and full (or normal).
	enum PowerState : int {
		POWER_STATE_NONE,
		POWER_STATE_LOW,
		POWER_STATE_FULL
	};

	// Where an AreaFire weapon strikes (AreaFire.Target): the firer's cell, the firer itself, or a random cell in range.
	enum AreaFireTarget : unsigned {
		AREA_FIRE_BASE,
		AREA_FIRE_SELF,
		AREA_FIRE_RANDOM
	};

	// How a new number joins the one that is running, and the names of the ways. None keeps the way of the rules.
	enum StackingType : unsigned {
		STACKING_NONE,
		STACKING_OVERRIDE,
		STACKING_SET_IF_ZERO,
		STACKING_MIN,
		STACKING_MAX,
		STACKING_ADD,
		STACKING_SUBTRACT,
		STACKING_MULTIPLY,
		STACKING_DIVIDE,
	};

	inline constexpr FlagName STACKING_NAMES[] = {
		{"override", STACKING_OVERRIDE}, {"setifzero", STACKING_SET_IF_ZERO}, {"min", STACKING_MIN}, {"max", STACKING_MAX},
		{"add", STACKING_ADD}, {"subtract", STACKING_SUBTRACT}, {"multiply", STACKING_MULTIPLY}, {"divide", STACKING_DIVIDE}
	};

	inline int Stacked(int running, int added, unsigned mode)
	{
		switch (mode) {
			case STACKING_SET_IF_ZERO: return(running == 0 ? added : running);
			case STACKING_MIN: return(std::min(running, added));
			case STACKING_MAX: return(std::max(running, added));
			case STACKING_ADD: return((int)std::clamp<long long>((long long)running + added, INT_MIN, INT_MAX));
			case STACKING_SUBTRACT: return((int)std::clamp<long long>((long long)running - added, INT_MIN, INT_MAX));
			case STACKING_MULTIPLY: return((int)std::clamp<long long>((long long)running * added, INT_MIN, INT_MAX));
			case STACKING_DIVIDE: return(added != 0 ? (int)((long long)running / added) : running);
			default: return(added);
		}
	}

	inline constexpr FlagName AREA_FIRE_TARGET_NAMES[] = {
		{"base", AREA_FIRE_BASE}, {"self", AREA_FIRE_SELF}, {"random", AREA_FIRE_RANDOM}
	};

	inline constexpr FlagName POWER_STATE_NAMES[] = {
		{"none", POWER_STATE_NONE}, {"low", POWER_STATE_LOW}, {"consumer", POWER_STATE_LOW},
		{"full", POWER_STATE_FULL}, {"normal", POWER_STATE_FULL}
	};

	// Whether the owner's power kills under AutoDeath.PlayerPowerState.
	inline bool Power_State_Kills(int state, bool low_power)
	{
		return((state == POWER_STATE_LOW && low_power) || (state == POWER_STATE_FULL && !low_power));
	}

	// Whether the owner's money kills under AutoDeath.PlayerMoney.Max and .Min, a negative limit being unset: at or below
	// Max alone, at or above Min alone, and inside the range, ends included, with both.
	inline bool Money_Kills(int money, int maximum, int minimum)
	{
		if (maximum < 0 && minimum < 0) {
			return(false);
		}
		return((maximum < 0 || money <= maximum) && (minimum < 0 || money >= minimum));
	}

	// Whether AutoDeath.TechnosExist kills, given how many of the listed types exist: any one of them with any, or
	// all of them without. An empty list never kills.
	inline bool Exist_Kills(int existing, int listed, bool any)
	{
		return(listed > 0 && (any ? existing > 0 : existing == listed));
	}

	// Whether AutoDeath.TechnosDontExist kills: any one of the listed types missing with any, or all of them missing
	// without. An empty list never kills.
	inline bool Dont_Exist_Kills(int existing, int listed, bool any)
	{
		return(listed > 0 && (any ? existing < listed : existing == 0));
	}

	// Whether AutoDeath.OnOwnerChange kills on a change between these kinds of owner. With both directions on, any
	// change does; with one, only a change of control in that direction does.
	inline bool Owner_Change_Kills(bool human_to_computer, bool computer_to_human, bool was_human, bool is_human)
	{
		if (human_to_computer && computer_to_human) {
			return(true);
		}
		if (human_to_computer) {
			return(was_human && !is_human);
		}
		if (computer_to_human) {
			return(!was_human && is_human);
		}
		return(false);
	}

	// How a laser trail is drawn (DrawType): as a laser, an electric bolt or a radiation beam.
	enum LaserTrailDraw : unsigned {
		LASER_TRAIL_LASER,
		LASER_TRAIL_EBOLT,
		LASER_TRAIL_RADBEAM
	};

	inline constexpr FlagName LASER_TRAIL_DRAW_NAMES[] = {
		{"laser", LASER_TRAIL_LASER}, {"ebolt", LASER_TRAIL_EBOLT}, {"radbeam", LASER_TRAIL_RADBEAM}
	};

	// Whether a laser trail has moved far enough from the end of its last segment to lay the next one: further than
	// segment_length in a straight line.
	inline bool Trail_Segment_Due(int dx, int dy, int dz, int segment_length)
	{
		long long const length = segment_length;
		return((long long)dx * dx + (long long)dy * dy + (long long)dz * dz > length * length);
	}

	// Whether a due segment is drawn: always, or under IgnoreVertical only when it moved more than 16 leptons across
	// the ground along one of the map axes.
	inline bool Trail_Segment_Drawn(int dx, int dy, bool ignore_vertical)
	{
		return(!ignore_vertical || dx > 16 || dx < -16 || dy > 16 || dy < -16);
	}

	// Whether a projectile at a squared distance from an interceptor is in its guard range: no further than guard and no
	// nearer than minimum, both in leptons.
	inline bool In_Guard_Range(long long distance_squared, int guard, int minimum)
	{
		return(distance_squared <= (long long)guard * guard && distance_squared >= (long long)minimum * minimum);
	}

	// The strength a projectile with an Armor keeps after an interceptor's hit: less the hit's damage times the
	// warhead's Verses against that armor, with the fraction dropped, and never below 0.
	inline int Intercepted_Strength(int strength, int damage, double versus)
	{
		int const left = strength - (int)((double)damage * versus);
		return(left < 0 ? 0 : left);
	}

	// Whether a critical hit roll from 0 to 1 lands against the chance.
	inline bool Crit_Roll_Lands(double chance, double roll)
	{
		return(roll <= chance);
	}

	// A critical hit chance after the firer's VeteranCritChance, which applies with the CRITCHANCE ability and counts
	// as 0 when negative.
	inline double Crit_Chance_For_Firer(double chance, bool has_ability, double multiplier)
	{
		return(has_ability ? chance * (multiplier > 0.0 ? multiplier : 0.0) : chance);
	}

	// Crit.ExtraDamage, times the firepower multiplier with the fraction dropped when ApplyFirepowerMult is on.
	inline int Crit_Damage(int damage, bool apply_firepower, double firepower)
	{
		return(apply_firepower ? (int)(damage * firepower) : damage);
	}

	// The value times the factor, held inside the range of an int, with its fraction dropped.
	inline int Saturating_Multiply(int value, double factor)
	{
		double const product = (double)value * factor;
		if (product >= (double)INT_MAX) {
			return(INT_MAX);
		}
		if (product <= (double)INT_MIN) {
			return(INT_MIN);
		}
		return((int)product);
	}

	// Whether a health ratio is inside a Phobos health threshold: above minimum (or at it with no health left) and at
	// most maximum.
	inline bool Health_In_Threshold(double ratio, double minimum, double maximum)
	{
		return((ratio > 0.0 ? ratio > minimum : ratio >= minimum) && ratio <= maximum);
	}

	// The shorter way around between two directions of 65536 steps.
	constexpr int Turn_Between(int first, int second)
	{
		int const turn = (first - second) & 0xFFFF;
		return(turn > 0x8000 ? 0x10000 - turn : turn);
	}

	// The part of a weapon's ROF that belongs to the shots of a burst that were fired.
	constexpr int Burst_Part_Delay(int shots, int burst, int rof, double multiplier)
	{
		return((int)((double)shots / burst * rof * multiplier));
	}

	// A type of a BuildLimitGroup: how many a house has and has ordered, each times the factor of the type, and whether it is the
	// type whose limit this is.
	struct BuildGroupMember {
		int Owned;
		int Queued;
		bool IsSelf;
	};

	// Removed is how many orders for the type leave the queue, or -1 for all of them.
	// TiberiumEater: the credits for the ore, to the nearest whole one.
	inline int Eaten_Ore_Value(int amount, int credit_value, double multiplier, int purifiers, double purifier_bonus)
	{
		double const value = amount * credit_value * (multiplier * (1.0 + purifiers * purifier_bonus));
		return((int)(value < 0.0 ? value - 0.5 : value + 0.5));
	}

	struct BuildGroupResult {
		bool IsReached = false;
		int Removed = 0;
	};

	// BuildLimitGroup.ExtraLimit: raises every limit for each of the count, which the maximum caps when it is above zero.
	inline void Raise_Build_Limits(std::vector<int> & limits, int count, int maximum_count, int step, int maximum)
	{
		if (step <= 0) {
			return;
		}
		if (maximum_count > 0) {
			count = std::min(count, maximum_count);
		}
		for (int & limit : limits) {
			limit += count * step;
			if (maximum > 0) {
				limit = std::min(limit, maximum);
			}
		}
	}

	// A group with one limit for its sum, or with one limit for each member in turn.
	inline BuildGroupResult Build_Group(std::span<BuildGroupMember const> members, std::span<int const> limits, int factor, bool any_match, bool queue_match)
	{
		BuildGroupResult result;
		int const room = 1 - factor;
		int const divisor = std::max(factor, 1);
		if (limits.size() == 1) {
			int over = -limits[0];
			int queued = 0;
			bool has_self = false;
			for (BuildGroupMember const & member : members) {
				over += member.Owned;
				queued += member.Queued;
				has_self = has_self || member.IsSelf;
			}
			if (over + queued >= room) {
				result.IsReached = true;
				if (has_self) {
					result.Removed = std::max((over + queued + factor - 1) / divisor, 0);
				} else if (over >= room || queue_match) {
					result.Removed = -1;
				}
			}
			return(result);
		}

		bool all_reached = true;
		bool all_owned = true;
		for (size_t index = 0; index < std::min(members.size(), limits.size()); index++) {
			BuildGroupMember const & member = members[index];
			int const over = member.Owned - limits[index];
			int const needed = member.IsSelf ? room : 0;
			if (over + member.Queued < needed) {
				all_reached = false;
				continue;
			}
			if (any_match) {
				result.IsReached = true;
				if (over >= needed || queue_match) {
					result.Removed = member.IsSelf ? std::max((over + member.Queued + factor - 1) / divisor, 0) : -1;
				}
				return(result);
			}
			all_owned = all_owned && over >= needed;
		}
		result.IsReached = all_reached;
		result.Removed = all_reached && (all_owned || queue_match) ? -1 : 0;
		return(result);
	}

	// Takes one of two things, and the other one when that one does not exist.
	template<class T>
	constexpr T * Either_Of(T * first, T * second, bool takes_first)
	{
		T * const wanted = takes_first ? first : second;
		return(wanted != nullptr ? wanted : (takes_first ? second : first));
	}

	// Whether a count of ammunition is within Ammo.AutoConvertMinimumAmount and MaximumAmount; below zero is no limit.
	constexpr bool Ammo_In_Limits(int ammo, int minimum, int maximum)
	{
		return((minimum < 0 || ammo >= minimum) && (maximum < 0 || ammo <= maximum));
	}

	// The conditions an attached effect ends on (DiscardOn).
	enum EffectDiscard : unsigned {
		DISCARD_ENTRY = 0x1,
		DISCARD_MOVE = 0x2,
		DISCARD_STATIONARY = 0x4,
		DISCARD_DRAIN = 0x8,
		DISCARD_INRANGE = 0x10,
		DISCARD_OUTOFRANGE = 0x20,
		DISCARD_FIRING = 0x40,
		DISCARD_RECEIVEDDAMAGE = 0x80,
		DISCARD_SELLING = 0x100,
		DISCARD_UNDEPLOYING = 0x200,
		DISCARD_HARVESTING = 0x400,
		DISCARD_INVOKERDIE = 0x800,
		DISCARD_AMMO = 0x1000,
		DISCARD_HEALTH = 0x2000,
		DISCARD_MISSION = 0x4000,
		DISCARD_LANDTYPE = 0x8000,
		DISCARD_SEQUENCE = 0x10000,
		DISCARD_OWNERCHANGE = 0x20000
	};

	inline constexpr FlagName DISCARD_NAMES[] = {
		{"none", 0}, {"entry", DISCARD_ENTRY}, {"move", DISCARD_MOVE}, {"stationary", DISCARD_STATIONARY},
		{"drain", DISCARD_DRAIN}, {"inrange", DISCARD_INRANGE}, {"outofrange", DISCARD_OUTOFRANGE},
		{"firing", DISCARD_FIRING}, {"receiveddamage", DISCARD_RECEIVEDDAMAGE}, {"selling", DISCARD_SELLING},
		{"undeploying", DISCARD_UNDEPLOYING}, {"harvesting", DISCARD_HARVESTING}, {"invokerdie", DISCARD_INVOKERDIE},
		{"ammo", DISCARD_AMMO}, {"health", DISCARD_HEALTH}, {"mission", DISCARD_MISSION},
		{"landtype", DISCARD_LANDTYPE}, {"sequence", DISCARD_SEQUENCE}, {"ownerchange", DISCARD_OWNERCHANGE}
	};

	// Whether DiscardOn=sequence ends an effect on an infantryman doing current, last having been its sequence when
	// the effect was last tested: with DiscardOn.Sequences.Immediate when current is listed, and otherwise when the
	// sequence has just changed from a listed one.
	inline bool Sequence_Discards(std::span<int const> sequences, bool immediate, int last, int current)
	{
		auto const listed = [sequences](int sequence) {
			for (int entry : sequences) {
				if (entry == sequence) {
					return(true);
				}
			}
			return(false);
		};
		return(immediate ? listed(current) : (last != current && listed(last)));
	}

	// Whether DiscardOn=inrange or outofrange ends an effect at that distance from the object's target. A range of -1
	// stands for no weapon, which only outofrange meets.
	inline bool Range_Discards(bool in_range, bool out_of_range, int distance, int range)
	{
		return((in_range && distance <= range) || (out_of_range && distance >= range));
	}

	// When an attached effect's ExpireWeapon goes off (ExpireWeapon.TriggerOn).
	enum ExpireTrigger : unsigned {
		EXPIRE_ON_EXPIRE = 0x1,
		EXPIRE_ON_REMOVE = 0x2,
		EXPIRE_ON_DEATH = 0x4,
		EXPIRE_ON_DISCARD = 0x8,
		EXPIRE_ON_ALL = 0xF
	};

	inline constexpr FlagName EXPIRE_TRIGGER_NAMES[] = {
		{"none", 0}, {"expire", EXPIRE_ON_EXPIRE}, {"remove", EXPIRE_ON_REMOVE}, {"death", EXPIRE_ON_DEATH},
		{"discard", EXPIRE_ON_DISCARD}, {"all", EXPIRE_ON_ALL}
	};

	// What an attached effect's animation does while the object is off line or warped (Animation.OfflineAction and
	// Animation.TemporalAction).
	enum EffectAnimAction : unsigned {
		EFFECT_ANIM_NONE,
		EFFECT_ANIM_HIDES,
		EFFECT_ANIM_TEMPORAL,
		EFFECT_ANIM_PAUSED,
		EFFECT_ANIM_PAUSED_TEMPORAL
	};

	inline constexpr FlagName EFFECT_ANIM_ACTION_NAMES[] = {
		{"none", EFFECT_ANIM_NONE}, {"hides", EFFECT_ANIM_HIDES}, {"temporal", EFFECT_ANIM_TEMPORAL},
		{"paused", EFFECT_ANIM_PAUSED}, {"pausedtemporal", EFFECT_ANIM_PAUSED_TEMPORAL}
	};

	// An attached effect's duration after Duration.ApplyFirepowerMult and Duration.ApplyArmorMultOnTarget: a positive
	// duration is multiplied by the firepower and then divided by the armor, each with the fraction dropped and never
	// below 0. A negative or zero duration, and an armor multiplier of 0 or less, leave it alone.
	inline int Effect_Duration(int duration, bool apply_firepower, double firepower, bool apply_armor, double armor)
	{
		if (apply_firepower && duration > 0) {
			int const scaled = Saturating_Multiply(duration, firepower);
			duration = scaled < 0 ? 0 : scaled;
		}
		if (apply_armor && duration > 0 && armor > 0.0) {
			int const scaled = Saturating_Multiply(duration, 1.0 / armor);
			duration = scaled < 0 ? 0 : scaled;
		}
		return(duration);
	}

	// What attaching a cumulative effect does when the object has count instances of its type, source_count of them
	// from the same source: add one more, or, at Cumulative.MaxCount or AttachEffect.CumulativeSourceMaxCount, refresh
	// the shortest one or all of them. A negative maximum is no limit.
	enum EffectAttachChoice {
		EFFECT_ATTACH_ADD,
		EFFECT_ATTACH_REFRESH_ONE,
		EFFECT_ATTACH_REFRESH_ALL
	};

	inline EffectAttachChoice Cumulative_Choice(int count, int max_count, int source_count, int source_max, bool refresh_all)
	{
		if ((max_count >= 0 && count >= max_count) || (source_max >= 0 && source_count >= source_max)) {
			return(refresh_all ? EFFECT_ATTACH_REFRESH_ALL : EFFECT_ATTACH_REFRESH_ONE);
		}
		return(EFFECT_ATTACH_ADD);
	}

	// Whether attaching an effect again restarts an instance with remaining frames left: when the new duration is at
	// least that long, or always with AttachEffect.ReplaceLongerDuration. An endless instance (-1) is always restarted.
	inline bool Refresh_Restarts(int duration, int remaining, bool replace_longer)
	{
		return(replace_longer || duration >= remaining);
	}

	// Whether a cumulative effect type with count active instances counts for a weapon's AttachEffect.Required* or
	// Disallowed* test: at least one, and within the type's entries of the MinCounts and MaxCounts lists, the last
	// entry serving the types past the end. An empty list sets no bound.
	inline bool Effect_Count_Matches(int count, std::span<int const> minimums, std::span<int const> maximums, size_t index)
	{
		return(count > 0 && (minimums.empty() || count >= List_Entry<int>(minimums, index, 0))
			&& (maximums.empty() || count <= List_Entry<int>(maximums, index, 0)));
	}

	// The weapon a ForceWeapon.InRange list picks at that distance: the first entry whose decision range reaches it, or
	// -1 when none does or the first that does is -1, which keeps the usual weapon.
	inline int Force_In_Range_Choice(std::span<int const> weapons, std::span<int const> ranges, int distance)
	{
		for (size_t index = 0; index < weapons.size() && index < ranges.size(); index++) {
			if (distance <= ranges[index]) {
				return(weapons[index] >= 0 ? weapons[index] : -1);
			}
		}
		return(-1);
	}

	// The frames a PassengerDeletion transport takes to erase a passenger: its cost times the multiplier, capped by a cap
	// of 0 or more, with use_cost, and otherwise the rate, times a size above 1 with size_multiply.
	inline int Passenger_Deletion_Time(bool use_cost, int cost, double cost_multiplier, int cap, int rate, bool size_multiply, int size)
	{
		if (use_cost) {
			int const time = (int)(cost * cost_multiplier);
			return(cap >= 0 && cap < time ? cap : time);
		}
		return(size_multiply && size > 1 ? rate * size : rate);
	}

	// Whether ammo is inside the DiscardOn.Ammo bounds, a negative bound being unset.
	inline bool Ammo_In_Bounds(int ammo, int minimum, int maximum)
	{
		return((minimum < 0 || ammo >= minimum) && (maximum < 0 || ammo <= maximum));
	}

	// A weapon range after attached effect WeaponRange.Multiplier values, applied in turn with the fraction dropped,
	// and the sum of WeaponRange.ExtraRange in cells of 256 leptons; never below 0.
	inline int Effect_Weapon_Range(int range, std::span<double const> multipliers, double extra_cells)
	{
		for (double multiplier : multipliers) {
			range = Saturating_Multiply(range, multiplier > 0.0 ? multiplier : 0.0);
		}
		range += (int)(extra_cells * 256.0);
		return(range < 0 ? 0 : range);
	}

	// The strength a shield's SelfHealing or Respawn value stands for: none for 0, that share of the full strength,
	// rounded to the nearest point, for a value from -1 to 1, and otherwise the value with its fraction dropped.
	inline int Shield_Amount(double value, int strength)
	{
		if (value == 0.0) {
			return(0);
		}
		if (value >= -1.0 && value <= 1.0) {
			return((int)std::lround((double)strength * value));
		}
		return((int)value);
	}

	/*
	 * A countdown in game frames that can be paused, with the behaviour of the frame timers the Phobos shield keys are
	 * described with. Resume continues a paused timer only; a stopped timer stays stopped.
	 */
	struct FrameTimer
	{
		// The frame the countdown last started or resumed on, -1 while it is stopped and -2 while it is paused.
		int StartFrame = -1;
		// The frames it had left at StartFrame, or while paused.
		int Duration = 0;

		void Start(int now, int frames) {StartFrame = now; Duration = frames;}
		void Stop(void) {StartFrame = -1; Duration = 0;}
		void Pause(int now)
		{
			if (Is_Ticking()) {
				Duration = Time_Left(now);
				StartFrame = -2;
			}
		}
		void Resume(int now)
		{
			if (StartFrame == -2) {
				StartFrame = now;
			}
		}

		bool Is_Ticking(void) const {return(StartFrame >= 0);}
		int Time_Left(int now) const
		{
			if (!Is_Ticking()) {
				return(Duration);
			}
			int const passed = now - StartFrame;
			return(passed >= Duration ? 0 : Duration - passed);
		}
		bool Completed(int now) const {return(Is_Ticking() && Time_Left(now) <= 0);}
		bool In_Progress(int now) const {return(Is_Ticking() && Time_Left(now) > 0);}
		bool Has_Started(void) const {return(Is_Ticking() || Duration > 0);}

		template<class STREAM>
		void Serialize(STREAM & stream)
		{
			stream.Serialize(StartFrame);
			stream.Serialize(Duration);
		}
	};

	// What one hit does to an active shield.
	struct ShieldHit
	{
		// The damage the hit carries before any armor; negative for healing.
		int Damage = 0;
		// The damage after the shield armor and the distance from the blast, before AbsorbPercent; 0 when the warhead
		// does not affect the object's house.
		int ArmorDamage = 0;
		double AbsorbPercent = 1.0;
		// The share of Damage passed to the object whatever the shield does; 0 when the warhead does not affect the house.
		double PassPercent = 0.0;
		// ReceivedDamage.Minimum and .Maximum with their warhead multipliers applied.
		int Minimum = INT_MIN;
		int Maximum = INT_MAX;
		int Strength = 0;
		int MaxStrength = 0;
		bool IsAbsorbOverDamage = false;
		// The armor multiplier ArmorDamage was divided by (1 without ApplyArmorMult), and the warhead's Verses against
		// the shield armor and against the object's own armor.
		double ArmorMultiplier = 1.0;
		double ShieldVersus = 1.0;
		double TechnoVersus = 1.0;
	};

	struct ShieldHitResult
	{
		// The damage the object takes after the shield, before its own armor.
		int Passed = 0;
		// The shield's strength after the hit.
		int Strength = 0;
		// The damage the shield took after the clamp, negative when it was healed.
		int Taken = 0;
		bool IsBroken = false;
	};

	/// <summary>
	/// Splits a hit between an active shield and the object behind it. The shield takes ArmorDamage times AbsorbPercent,
	/// held between Minimum and Maximum, and the object takes PassPercent of Damage. A hit that empties the shield
	/// breaks it and, unless IsAbsorbOverDamage, also passes on what the unclamped shield damage had left over, turned
	/// back into damage before armor. Healing restores a damaged shield and passes nothing on; a full shield passes the
	/// healing on to the object unless the object's armor turns it into damage.
	/// </summary>
	inline ShieldHitResult Shield_Take_Hit(ShieldHit const & hit)
	{
		ShieldHitResult result;
		result.Strength = hit.Strength;

		int const absorbed = (int)((double)hit.ArmorDamage * hit.AbsorbPercent);
		int const passed = (int)((double)hit.Damage * hit.PassPercent);
		int taken = absorbed < hit.Minimum ? hit.Minimum : absorbed;
		taken = taken > hit.Maximum ? hit.Maximum : taken;
		result.Taken = taken;

		if (taken > 0) {
			if (taken >= hit.Strength) {
				result.Strength = 0;
				result.IsBroken = true;
				int leftover = 0;
				if (!hit.IsAbsorbOverDamage && hit.ShieldVersus != 0.0) {
					leftover = (int)((double)(absorbed - hit.Strength) * hit.ArmorMultiplier / hit.ShieldVersus);
					leftover = leftover < 0 ? 0 : leftover;
				}
				result.Passed = leftover + passed;
			} else {
				result.Strength = hit.Strength - taken;
				result.Passed = passed;
			}
		} else if (taken < 0) {
			if (hit.Strength >= hit.MaxStrength) {
				result.Passed = (double)hit.Damage * hit.TechnoVersus > 0.0 ? 0 : hit.Damage;
			} else {
				int const healed = hit.Strength - taken;
				result.Strength = healed > hit.MaxStrength ? hit.MaxStrength : healed;
				result.Passed = 0;
			}
		} else {
			result.Passed = passed;
		}
		return(result);
	}

	// The pips.shp frames a shield bar uses at green, yellow and red condition; -1 leaves a frame to the next source.
	struct PipFrames
	{
		int Green = -1;
		int Yellow = -1;
		int Red = -1;

		template<class STREAM>
		void Serialize(STREAM & stream)
		{
			stream.Serialize(Green);
			stream.Serialize(Yellow);
			stream.Serialize(Red);
		}
	};

	// How full a shield is: 0 while its strength is above the yellow share of its maximum, 1 while above the red share,
	// and 2 otherwise.
	inline int Shield_Condition(int strength, int max_strength, double yellow, double red)
	{
		if ((double)strength > yellow * (double)max_strength) {
			return(0);
		}
		return((double)strength > red * (double)max_strength ? 1 : 2);
	}

	// The pips.shp frame for a shield at a condition. The type's frames apply when it sets the green one and the global
	// ones otherwise; an unset yellow or red frame takes the green one, and the built-in frame serves when none is set.
	inline int Shield_Pip_Frame(PipFrames const & type, PipFrames const & global, int condition, int builtin)
	{
		PipFrames const & frames = type.Green != -1 ? type : global;
		if (condition == 0 && frames.Green != -1) {
			return(frames.Green);
		}
		if (condition <= 1 && (frames.Yellow != -1 || frames.Green != -1)) {
			return(frames.Yellow == -1 ? frames.Green : frames.Yellow);
		}
		if (frames.Red != -1 || frames.Green != -1) {
			return(frames.Red == -1 ? frames.Green : frames.Red);
		}
		return(builtin);
	}

	// How many of length pips a shield fills: none while it is down, otherwise its share of the length rounded to the
	// nearest pip, at least 1.
	inline int Shield_Pip_Count(bool active, int strength, int max_strength, int length)
	{
		if (!active || max_strength <= 0 || length <= 0) {
			return(0);
		}
		int const count = (int)std::lround((double)strength / (double)max_strength * (double)length);
		return(count < 1 ? 1 : (count > length ? length : count));
	}

	// The frame of the shield bar's frame sheet: the fourth for infantry and the third for other objects, or the second
	// and the first when the sheet has no more than two frames.
	inline int Shield_Border_Frame(int frame_count, bool infantry)
	{
		return((frame_count > 2 ? 2 : 0) + (infantry ? 1 : 0));
	}

	// The entry a condition picks from a green, yellow and red list: red falls back to yellow and yellow to green. A
	// list entry equals none when it is unset.
	template<class T>
	inline T Condition_Entry(T green, T yellow, T red, int condition, T none)
	{
		if (condition >= 2 && red != none) {
			return(red);
		}
		if (condition >= 1 && yellow != none) {
			return(yellow);
		}
		return(green);
	}

	// The strength a shield keeps when its object changes to a type with another shield strength: the same share of the
	// new maximum, rounded to the nearest point. A shield that is down stays down.
	inline int Shield_Transfer_Strength(int strength, int old_max, int new_max)
	{
		if (strength <= 0 || old_max <= 0) {
			return(0);
		}
		return((int)std::lround((double)strength * (double)new_max / (double)old_max));
	}

	// The frames a running respawn or self-healing timer has left once the rate that paces it changes: the same share of
	// the new rate. A timer paced by no rate keeps its time.
	inline int Rescale_Frames(int left, int from_rate, int to_rate)
	{
		return(from_rate > 0 ? (int)((double)left * (double)to_rate / (double)from_rate) : left);
	}

	// A tint colour and brightness change an object is drawn with. The colour channels are 8-bit palette amounts cut to
	// the 5, 6 and 5 bits the palette keeps; the intensity is in thousandths of the normal object lighting.
	struct TintAmount
	{
		int Red = 0;
		int Green = 0;
		int Blue = 0;
		int Intensity = 0;

		bool Is_Empty(void) const {return(Red == 0 && Green == 0 && Blue == 0 && Intensity == 0);}
	};

	inline TintAmount Tint_Of(int red, int green, int blue, double intensity)
	{
		TintAmount tint;
		tint.Red = (red < 0 ? 0 : (red > 255 ? 255 : red)) & 0xF8;
		tint.Green = (green < 0 ? 0 : (green > 255 ? 255 : green)) & 0xFC;
		tint.Blue = (blue < 0 ? 0 : (blue > 255 ? 255 : blue)) & 0xF8;
		tint.Intensity = (int)(intensity * 1000.0);
		return(tint);
	}

	// The Tint.* keys of a shield type or an attached effect type: the colour and intensity an object is drawn with, and
	// the houses whose players see them.
	struct TintRules
	{
		bool IsColorSet = false;
		int Red = 0;
		int Green = 0;
		int Blue = 0;
		double Intensity = 0.0;
		unsigned Houses = HOUSE_ALL;

		bool Is_Set(void) const {return(IsColorSet || Intensity != 0.0);}
		// Sets the colour from a Tint.Color list of red, green and blue; a shorter list leaves it as it was.
		void Set_Color(int const * values, size_t count)
		{
			if (count >= 3) {
				IsColorSet = true;
				Red = values[0];
				Green = values[1];
				Blue = values[2];
			}
		}
		TintAmount Amount(void) const {return(Tint_Of(Red, Green, Blue, Intensity));}

		template<class STREAM>
		void Serialize(STREAM & stream)
		{
			stream.Serialize(IsColorSet);
			stream.Serialize(Red);
			stream.Serialize(Green);
			stream.Serialize(Blue);
			stream.Serialize(Intensity);
			stream.Serialize(Houses);
		}
	};

	// Adds a tint to a total: the colours combine bit by bit, as palette colours do, and the intensities add.
	inline void Tint_Combine(TintAmount & total, TintAmount const & added)
	{
		total.Red |= added.Red;
		total.Green |= added.Green;
		total.Blue |= added.Blue;
		total.Intensity += added.Intensity;
	}

	// The brightness an object is drawn with after its tint intensity, kept between 0 and twice the normal lighting.
	inline int Tinted_Brightness(int brightness, int intensity)
	{
		int const result = brightness + intensity;
		return(result < 0 ? 0 : (result > 2000 ? 2000 : result));
	}

	// The index in a CumulativeAnimations list for a number of active instances: the list steps on at every
	// count_increment instances, and its last entry serves beyond its end. The list must not be empty.
	inline size_t Cumulative_Anim_Index(int count, int count_increment, size_t list_size)
	{
		int const step = count_increment < 1 ? 1 : count_increment;
		size_t const index = count < 1 ? 0 : (size_t)((count - 1) / step);
		return(index >= list_size ? list_size - 1 : index);
	}

	// A keyframe of an animation: the share of the animation at which its value starts to hold.
	struct KeyframeStart
	{
		double Share;
		int Value;
	};

	// The value of keyframes at a share of the animation, or 0 before the first. Linear moves evenly to the value of the next.
	inline int Keyframe_Value(std::span<KeyframeStart const> frames, double share, bool linear)
	{
		KeyframeStart const * from = nullptr;
		KeyframeStart const * to = nullptr;
		for (KeyframeStart const & frame : frames) {
			if (frame.Share <= share) {
				if (from == nullptr || frame.Share > from->Share) from = &frame;
			} else if (to == nullptr || frame.Share < to->Share) {
				to = &frame;
			}
		}
		if (from == nullptr) {
			return(0);
		}
		if (!linear || to == nullptr) {
			return(from->Value);
		}
		return((int)(from->Value + (to->Value - from->Value) * ((share - from->Share) / (to->Share - from->Share))));
	}
}
