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
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>


/// <summary>
/// Numbers pointers from 1 in the order they are first asked for. A save writes these numbers in place of addresses.
/// The table keeps its memory from one save to the next.
/// </summary>
class PointerIDTable
{
	public:
		// Forgets every pointer and numbers from 1 again.
		void Restart(void)
		{
			// An unused slot carries serial 0, which no numbering has.
			if (++Serial == 0) {
				std::fill(Slots.begin(), Slots.end(), SlotType());
				Serial = 1;
			}
			Used = 0;
		}

		// The pointer must not be null.
		std::uint32_t ID_Of(void const * pointer)
		{
			SlotType & slot = Find(pointer);
			if (slot.Serial == Serial) {
				return(slot.ID);
			}

			std::uint32_t const id = ++Used;
			slot = {pointer, id, Serial};
			if ((std::size_t)Used * 2 > Slots.size()) {
				Grow();
			}
			return(id);
		}

	private:
		struct SlotType
		{
			void const * Pointer = nullptr;
			std::uint32_t ID = 0;
			std::uint32_t Serial = 0;
		};

		// The slot that holds the pointer, or the free one it would go in. At least half of the slots are free.
		SlotType & Find(void const * pointer)
		{
			std::size_t const mask = Slots.size() - 1;
			std::uint64_t const hash = (std::uint64_t)(std::uintptr_t)pointer * 0x9E3779B97F4A7C15ull;
			std::size_t index = (std::size_t)(hash >> 32) & mask;
			while (Slots[index].Serial == Serial && Slots[index].Pointer != pointer) {
				index = (index + 1) & mask;
			}
			return(Slots[index]);
		}

		void Grow(void)
		{
			std::vector<SlotType> const old = std::exchange(Slots, std::vector<SlotType>(Slots.size() * 2));
			for (SlotType const & slot : old) {
				if (slot.Serial == Serial) {
					Find(slot.Pointer) = slot;
				}
			}
		}

		// The size stays a power of two.
		std::vector<SlotType> Slots = std::vector<SlotType>(1 << 16);
		std::uint32_t Serial = 1;
		std::uint32_t Used = 0;
};
