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
#include <array>
#include <bit>
#include <cassert>
#include <concepts>
#include <cstdint>
#include <cstring>

class HouseClass;


constexpr int HOUSE_MAX = 64;

// Only a HouseClass converts, so a country's heap index cannot pass for a house's.
template<std::same_as<HouseClass> H>
int House_Slot(H const * house)
{
	assert(house != nullptr && house->HeapID >= 0 && house->HeapID < HOUSE_MAX);
	return(house->HeapID);
}


// A save of revision 189 holds the kill counts of the first twenty houses only.
constexpr int HOUSE_KILLS_REVISION = 189;
constexpr int HOUSE_KILLS_SAVED_BY_189 = 20;


// Saves or loads one count for each house a match can have, reading a save of revision 189 as well.
template<typename S>
void Serialize_House_Counts(S & stream, int (&counts)[HOUSE_MAX])
{
	if (stream.Is_Loading() && stream.Revision() == HOUSE_KILLS_REVISION) {
		stream.Serialize_Bytes(counts, HOUSE_KILLS_SAVED_BY_189 * sizeof(counts[0]));
		std::fill(counts + HOUSE_KILLS_SAVED_BY_189, counts + HOUSE_MAX, 0);
	} else {
		stream.Serialize(counts);
	}
}


/// <summary>
/// One bit per house.
/// </summary>
class HouseSet
{
	public:
		constexpr HouseSet(void) : Bits(0) {}

		// A NULL house is in no set.
		template<std::same_as<HouseClass> H>
		bool operator[](H const * house) const {return(house != nullptr && (Bits & Bit(house)) != 0);}

		template<std::same_as<HouseClass> H>
		void Set(H const * house) {Bits |= Bit(house);}

		template<std::same_as<HouseClass> H>
		void Clear(H const * house) {Bits &= ~Bit(house);}

		void Clear(void) {Bits = 0;}
		bool Any(void) const {return(Bits != 0);}

		// The set of every house there can be.
		static constexpr HouseSet All(void) {return(HouseSet(~std::uint64_t(0)));}
		// Whether every house of this set is in the other.
		bool Is_Within(HouseSet other) const {return((Bits & ~other.Bits) == 0);}

		HouseSet operator&(HouseSet other) const {return(HouseSet(Bits & other.Bits));}
		HouseSet operator|(HouseSet other) const {return(HouseSet(Bits | other.Bits));}
		HouseSet operator~(void) const {return(HouseSet(~Bits));}
		HouseSet & operator&=(HouseSet other) {Bits &= other.Bits; return(*this);}
		HouseSet & operator|=(HouseSet other) {Bits |= other.Bits; return(*this);}
		bool operator==(HouseSet other) const {return(Bits == other.Bits);}
		bool operator!=(HouseSet other) const {return(Bits != other.Bits);}

		// For debug output only.
		std::uint64_t Raw(void) const {return(Bits);}

		template<typename C>
		void Compute_CRC(C & crc) const
		{
			crc((int)(Bits & 0xFFFFFFFF));
			crc((int)(Bits >> 32));
		}

		template<typename S>
		void Serialize(S & stream)
		{
			stream.Serialize(Bits);
		}

	private:
		explicit constexpr HouseSet(std::uint64_t bits) : Bits(bits) {}

		template<std::same_as<HouseClass> H>
		static std::uint64_t Bit(H const * house) {return(std::uint64_t(1) << House_Slot(house));}

		std::uint64_t Bits;
};


/// <summary>
/// One bit per country, keyed by the country index modulo 32 as gamemd shifts it. Every house
/// of one country shares a bit, and a house with no country sets none.
/// </summary>
class CountrySet
{
	public:
		constexpr CountrySet(void) : Bits(0) {}

		// A NULL house is in no set.
		template<std::same_as<HouseClass> H>
		bool operator[](H const * house) const {return(house != nullptr && (Bits & Bit(house)) != 0);}

		template<std::same_as<HouseClass> H>
		void Set(H const * house) {Bits |= Bit(house);}

		template<std::same_as<HouseClass> H>
		void Clear(H const * house) {Bits &= ~Bit(house);}

		void Clear(void) {Bits = 0;}
		bool Any(void) const {return(Bits != 0);}

		CountrySet operator&(CountrySet other) const {return(CountrySet(Bits & other.Bits));}
		CountrySet operator|(CountrySet other) const {return(CountrySet(Bits | other.Bits));}
		CountrySet & operator&=(CountrySet other) {Bits &= other.Bits; return(*this);}
		CountrySet & operator|=(CountrySet other) {Bits |= other.Bits; return(*this);}
		bool operator==(CountrySet other) const {return(Bits == other.Bits);}
		bool operator!=(CountrySet other) const {return(Bits != other.Bits);}

		// For debug output only.
		std::uint32_t Raw(void) const {return(Bits);}

		template<typename C>
		void Compute_CRC(C & crc) const
		{
			crc((int)Bits);
		}

		template<typename S>
		void Serialize(S & stream)
		{
			stream.Serialize(Bits);
		}

	private:
		explicit constexpr CountrySet(std::uint32_t bits) : Bits(bits) {}

		// The country bit the house's own country maps to; zero for a house with no country.
		template<std::same_as<HouseClass> H>
		static std::uint32_t Bit(H const * house) {return(house != nullptr ? static_cast<std::uint32_t>(house->Own_Mask()) : 0);}

		std::uint32_t Bits;
};


/// <summary>
/// One value per house.
/// </summary>
template<typename T>
class HouseArray
{
	public:
		constexpr HouseArray(void) : Values{} {}

		template<std::same_as<HouseClass> H>
		T & operator[](H const * house) {return(Values[House_Slot(house)]);}

		template<std::same_as<HouseClass> H>
		T const & operator[](H const * house) const {return(Values[House_Slot(house)]);}

		void Fill(T const & value) {Values.fill(value);}

		// Whether the value of any house passes the test.
		template<typename P>
		bool Any_Of(P test) const {return(std::any_of(Values.begin(), Values.end(), test));}

		// Writes only the non-default slots, since most houses hold nothing in most cells.
		template<typename S>
		void Serialize(S & stream)
		{
			std::uint64_t present = stream.Is_Saving() ? Used_Slots() : 0;
			stream.Serialize(present);
			if (stream.Is_Loading()) {
				Values.fill(T{});
			}
			for (std::uint64_t left = present; left != 0; left &= left - 1) {
				stream.Serialize(Values[std::countr_zero(left)]);
			}
		}

	private:
		// The slots that hold something other than the default value, one bit each.
		std::uint64_t Used_Slots(void) const
		{
			// A save asks this for three arrays of every cell, so whole numbers are passed over eight bytes at a time.
			constexpr int STEP = std::integral<T> ? (int)(sizeof(std::uint64_t) / sizeof(T)) : 1;
			std::uint64_t used = 0;
			for (int first = 0; first < HOUSE_MAX; first += STEP) {
				if constexpr (STEP > 1) {
					std::uint64_t group;
					std::memcpy(&group, &Values[first], sizeof(group));
					if (group == 0) {
						continue;
					}
				}
				for (int slot = first; slot < first + STEP; slot++) {
					if (!(Values[slot] == T{})) {
						used |= std::uint64_t(1) << slot;
					}
				}
			}
			return(used);
		}

		std::array<T, HOUSE_MAX> Values;
};
