/*
 * Bink demuxer
 * Copyright (c) 2008-2010 Peter Ross (pross@xvid.org)
 * Copyright (c) 2009 Daniel Verkamp (daniel@drv.nu)
 *
 * This file is part of FFmpeg.
 *
 * SPDX-License-Identifier: LGPL-2.1-or-later
 * Modified by OpenTS contributors, 2026: the header and frame index reading of FFmpeg n7.1
 * (libavformat/bink.c) as a C++ class over a movie held in memory.
 *
 * FFmpeg is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * FFmpeg is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with FFmpeg; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA
 */

// A Bink 1 movie (.BIK) held in memory: its header, audio tracks and frame index.

#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>


enum BinkAudioFlags : unsigned {
	BINK_AUDIO_16BITS = 0x4000,
	BINK_AUDIO_STEREO = 0x2000,
	BINK_AUDIO_USEDCT = 0x1000,
};


struct BinkAudioTrackType
{
	unsigned Rate = 0;
	unsigned Flags = 0;
	unsigned Id = 0;

	unsigned Channels(void) const { return((Flags & BINK_AUDIO_STEREO) ? 2 : 1); }
	bool Uses_Dct(void) const { return((Flags & BINK_AUDIO_USEDCT) != 0); }
};


struct BinkPacketType
{
	std::uint8_t const * Data = nullptr;
	std::size_t Size = 0;
};


class BinkFileClass
{
	public:
		// Reads the header and frame index of data, which the object then owns. Returns false, with the
		// reason in Error(), for anything that is not a Bink 1 movie or whose index points outside the data.
		bool Open(std::vector<std::uint8_t> data);

		std::string const & Error(void) const { return(ErrorText); }

		// The revision letter after "BIK", such as 'i'.
		char Version(void) const { return(Revision); }
		unsigned Video_Flags(void) const { return(VideoFlags); }
		int Width(void) const { return(FrameWidth); }
		int Height(void) const { return(FrameHeight); }
		int Frame_Count(void) const { return((int)Index.size()); }
		unsigned Rate_Numerator(void) const { return(RateNumerator); }
		unsigned Rate_Denominator(void) const { return(RateDenominator); }

		int Audio_Track_Count(void) const { return((int)Tracks.size()); }
		BinkAudioTrackType const & Audio_Track(int track) const { return(Tracks[track]); }

		bool Is_Key_Frame(int frame) const { return(Index[frame].Key); }

		// The parts of a frame's packet. A track's packet is empty when the frame carries no sound for it.
		BinkPacketType Video_Packet(int frame) const;
		BinkPacketType Audio_Packet(int frame, int track) const;

	private:
		bool Fail(char const * text);

		struct FrameEntry {
			std::size_t Offset;
			std::size_t Size;
			bool Key;
		};

		std::vector<std::uint8_t> Data;
		std::vector<FrameEntry> Index;
		std::vector<BinkAudioTrackType> Tracks;
		std::string ErrorText;
		char Revision = 0;
		unsigned VideoFlags = 0;
		int FrameWidth = 0;
		int FrameHeight = 0;
		unsigned RateNumerator = 0;
		unsigned RateDenominator = 0;
};
