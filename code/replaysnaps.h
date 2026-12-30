/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "savefile.h"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <future>
#include <memory>
#include <new>
#include <utility>
#include <vector>

/*
 * The states of the match a playing replay can go back to, each as a saved game in memory. Beside is what the playback needs
 * and a saved game does not hold. Another thread packs a state, so the game waits only while the state is collected.
 */
template<class Beside>
class ReplaySnapshotsClass
{
	public:

		// The fewest frames between two snapshots, the most snapshots a recording gets, and the memory their packed states take.
		static constexpr int LEAST_SPACING = 2700;
		static constexpr int MOST_SNAPSHOTS = 40;
		static constexpr std::size_t MEMORY_LIMIT = 256u * 1024u * 1024u;

		struct SnapshotType
		{
			int Frame = 0;
			Beside Extra;
			std::shared_future<std::vector<unsigned char>> Image;	// Empty when the state could not be packed.
		};

		explicit ReplaySnapshotsClass(std::size_t memory_limit = MEMORY_LIMIT) : MemoryLimit(memory_limit) {}

		// Forgets every snapshot and spaces the next ones for a recording of that many frames.
		void Begin(int frames)
		{
			Snapshots.clear();
			Spacing = std::max(LEAST_SPACING, frames / MOST_SNAPSHOTS + 1);
		}

		// Whether the state at the beginning of that frame is wanted: no snapshot is less than a spacing before it or on it.
		bool Is_Due(int frame) const
		{
			SnapshotType const * const last = Newest_At(frame);
			return(last == nullptr || frame - last->Frame >= Spacing);
		}

		void Add(int frame, SaveFileClass && state, Beside extra)
		{
			Add_Unfinished(frame, [state = std::move(state)]() mutable {return(std::move(state));}, std::move(extra));
		}

		// Adds a state that finish makes on the thread that packs it.
		template<class Finish>
		void Add_Unfinished(int frame, Finish finish, Beside extra)
		{
			while (Snapshots.size() > 1 && Bytes() > MemoryLimit) {
				Thin();
			}
			auto pack = [finish = std::move(finish)]() mutable {
				std::vector<unsigned char> image;
				try {
					SaveFileClass const state = finish();
					if (state.Pack(image) != SaveFileClass::RESULT_OK) {
						image.clear();
					}
				} catch (std::bad_alloc const &) {
					image.clear();
				}
				return(image);
			};
			auto const after = std::upper_bound(Snapshots.begin(), Snapshots.end(), frame, [](int at, SnapshotType const & each) {return(at < each.Frame);});
			Snapshots.insert(after, SnapshotType{frame, std::move(extra), std::async(std::launch::async, std::move(pack)).share()});
		}

		// The last snapshot on that frame or before it, or nullptr.
		SnapshotType const * Newest_At(int frame) const
		{
			auto const after = std::upper_bound(Snapshots.begin(), Snapshots.end(), frame, [](int at, SnapshotType const & each) {return(at < each.Frame);});
			return(after == Snapshots.begin() ? nullptr : &*std::prev(after));
		}

		// Forgets the snapshots from that frame on.
		void Drop_From(int frame)
		{
			std::erase_if(Snapshots, [frame](SnapshotType const & each) {return(each.Frame >= frame);});
		}

		std::size_t Count(void) const {return(Snapshots.size());}
		int Frames_Between(void) const {return(Spacing);}

		// The memory of the states that are packed by now.
		std::size_t Bytes(void) const
		{
			std::size_t bytes = 0;
			for (SnapshotType const & each : Snapshots) {
				if (each.Image.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
					bytes += each.Image.get().size();
				}
			}
			return(bytes);
		}

	private:

		// Forgets every second snapshot, but not the first, and takes the next ones twice as far apart.
		void Thin(void)
		{
			std::size_t place = 0;
			std::erase_if(Snapshots, [&place](SnapshotType const &) {return(place++ % 2 != 0);});
			Spacing *= 2;
		}

		std::vector<SnapshotType> Snapshots;	// In the order of their frames.
		std::size_t MemoryLimit;
		int Spacing = LEAST_SPACING;
};
