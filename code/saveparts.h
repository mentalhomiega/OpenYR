/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "helperthreads.h"
#include "pointerids.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <new>
#include <utility>
#include <vector>


/// <summary>
/// One part of a save, collected apart from the others. Its pointers are numbered from 1 for this part alone, and it notes
/// where those numbers lie in its bytes, so that they can give way to the numbers of the whole save.
/// </summary>
class SavePartClass
{
	public:
		// The number of the pointer in this part, which the caller writes at that offset. The table numbers this part alone.
		std::uint32_t Number(PointerIDTable & table, void const * pointer, std::size_t offset)
		{
			std::uint32_t const id = table.ID_Of(pointer);
			if (id > Pointers.size()) {
				Pointers.push_back(pointer);
			}
			Places.push_back((std::uint32_t)offset);
			return(id);
		}

		// Appends the bytes to the save, with each pointer under its number in the whole save.
		void Append_To(std::vector<unsigned char> & content, PointerIDTable & table) const
		{
			std::vector<std::uint32_t> ids;
			ids.reserve(Pointers.size());
			for (void const * pointer : Pointers) {
				ids.push_back(table.ID_Of(pointer));
			}

			std::size_t const start = content.size();
			content.insert(content.end(), Bytes.begin(), Bytes.end());
			for (std::uint32_t place : Places) {
				unsigned char * const at = content.data() + start + place;
				std::uint32_t id;
				std::memcpy(&id, at, sizeof(id));
				std::memcpy(at, &ids[id - 1], sizeof(id));
			}
		}

		std::vector<unsigned char> Bytes;

	private:
		std::vector<void const *> Pointers;		// In the order of their numbers.
		std::vector<std::uint32_t> Places;
};


/// <summary>
/// A save collected in parts by several threads while the game waits. Join lays the parts behind each other in the order they
/// were added and makes the bytes that one pass over them would have made. It reads nothing of the game.
/// </summary>
class SavePartsClass
{
	public:
		// Collects the part. The table is for SavePartClass::Number. False when the part could not be collected.
		typedef std::function<bool(SavePartClass & part, PointerIDTable & table)> Collector;
		typedef std::chrono::steady_clock Clock;

		void Add(Collector collect)
		{
			Collectors.push_back(std::move(collect));
			Parts.emplace_back();
		}

		// Collects the parts that are left, on this thread and that many others, and begins none after that time but at least one.
		// The game may do other things between two calls as long as it changes nothing that the parts hold. False when a part
		// failed, now or before.
		bool Collect(int helpers, Clock::time_point until = Clock::time_point::max())
		{
			if (Is_Collected()) {
				return(IsWhole);
			}
			std::atomic<std::size_t> next = Collected;
			std::atomic<bool> whole = IsWhole;

			HelperThreadsClass::Shared().Run(helpers, [&]() {
				try {
					PointerIDTable table;
					for (std::size_t index = next++; index < Parts.size(); index = next++) {
						table.Restart();
						if (whole && !Collectors[index](Parts[index], table)) {
							whole = false;
						}
						if (until != Clock::time_point::max() && Clock::now() >= until) {
							break;
						}
					}
				} catch (std::bad_alloc const &) {
					whole = false;
				}
			});
			Collected = std::min(next.load(), Parts.size());
			IsWhole = whole;
			if (Is_Collected()) {
				Collectors.clear();
			}
			return(IsWhole);
		}

		bool Is_Collected(void) const {return(!IsWhole || Collected >= Parts.size());}

		// The bytes of one part, by its place among those added. Join leaves none.
		std::size_t Size_Of(std::size_t index) const {return(Parts[index].Bytes.size());}

		std::size_t Size(void) const
		{
			std::size_t size = 0;
			for (SavePartClass const & part : Parts) {
				size += part.Bytes.size();
			}
			return(size);
		}

		// Appends the whole save to the content and lets go of the parts.
		void Join(std::vector<unsigned char> & content)
		{
			content.reserve(content.size() + Size());
			PointerIDTable table;
			for (SavePartClass & part : Parts) {
				part.Append_To(content, table);
				part = SavePartClass();
			}
			Parts.clear();
			Collected = 0;
		}

	private:
		std::vector<Collector> Collectors;
		std::vector<SavePartClass> Parts;
		std::size_t Collected = 0;				// The parts before this one are collected.
		bool IsWhole = true;
};
