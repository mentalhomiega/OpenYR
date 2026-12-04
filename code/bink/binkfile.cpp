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

#include "bink/binkfile.h"

#include <utility>

namespace
{

constexpr unsigned BINK_MAX_AUDIO_TRACKS = 256;
constexpr unsigned BINK_MAX_WIDTH = 7680;
constexpr unsigned BINK_MAX_HEIGHT = 4800;
constexpr unsigned BINK_MAX_FRAMES = 1000000;


std::uint32_t Read_U32(std::vector<std::uint8_t> const & data, std::size_t offset)
{
	return((std::uint32_t)data[offset] | ((std::uint32_t)data[offset + 1] << 8) | ((std::uint32_t)data[offset + 2] << 16) | ((std::uint32_t)data[offset + 3] << 24));
}


std::uint16_t Read_U16(std::vector<std::uint8_t> const & data, std::size_t offset)
{
	return((std::uint16_t)(data[offset] | (data[offset + 1] << 8)));
}

}


bool BinkFileClass::Fail(char const * text)
{
	ErrorText = text;
	Index.clear();
	Tracks.clear();
	return(false);
}


bool BinkFileClass::Open(std::vector<std::uint8_t> data)
{
	Data = std::move(data);
	Index.clear();
	Tracks.clear();
	ErrorText.clear();

	std::size_t const size = Data.size();
	if (size < 44) {
		return(Fail("too short for a Bink header"));
	}
	if (Data[0] != 'B' || Data[1] != 'I' || Data[2] != 'K') {
		return(Fail("not a Bink 1 movie"));
	}
	Revision = (char)Data[3];
	if (Revision != 'b' && (Revision < 'f' || Revision > 'k')) {
		return(Fail("unknown Bink revision"));
	}

	std::uint64_t const file_size = (std::uint64_t)Read_U32(Data, 4) + 8;
	std::uint32_t const frames = Read_U32(Data, 8);
	if (frames == 0 || frames > BINK_MAX_FRAMES) {
		return(Fail("bad frame count"));
	}
	FrameWidth = (int)Read_U32(Data, 20);
	FrameHeight = (int)Read_U32(Data, 24);
	if (FrameWidth <= 0 || FrameWidth > (int)BINK_MAX_WIDTH || FrameHeight <= 0 || FrameHeight > (int)BINK_MAX_HEIGHT) {
		return(Fail("bad frame size"));
	}
	RateNumerator = Read_U32(Data, 28);
	RateDenominator = Read_U32(Data, 32);
	if (RateNumerator == 0 || RateDenominator == 0) {
		return(Fail("bad frame rate"));
	}
	VideoFlags = Read_U32(Data, 36);
	std::uint32_t const track_count = Read_U32(Data, 40);
	if (track_count > BINK_MAX_AUDIO_TRACKS) {
		return(Fail("too many audio tracks"));
	}

	std::size_t offset = 44;
	if (Revision == 'k') {
		offset += 4;
	}
	if (offset + (std::size_t)track_count * 12 + (std::size_t)frames * 4 > size) {
		return(Fail("header longer than the file"));
	}
	offset += (std::size_t)track_count * 4;
	Tracks.resize(track_count);
	for (BinkAudioTrackType & track : Tracks) {
		track.Rate = Read_U16(Data, offset);
		track.Flags = Read_U16(Data, offset + 2);
		offset += 4;
	}
	for (BinkAudioTrackType & track : Tracks) {
		track.Id = Read_U32(Data, offset);
		offset += 4;
	}

	// The last frame ends where the header says the file ends, which may be short of the data held.
	std::uint64_t const end = file_size < size ? file_size : size;
	std::uint32_t next = Read_U32(Data, offset);
	offset += 4;
	bool next_key = true;
	Index.reserve(frames);
	for (std::uint32_t i = 0; i < frames; i++) {
		std::uint64_t const position = next & ~1u;
		bool const key = next_key;
		std::uint64_t following;
		if (i == frames - 1) {
			following = end;
			next_key = false;
		} else {
			next = Read_U32(Data, offset);
			offset += 4;
			next_key = (next & 1) != 0;
			following = next & ~1u;
		}
		if (following <= position || following > size) {
			return(Fail("bad frame index"));
		}
		Index.push_back(FrameEntry{(std::size_t)position, (std::size_t)(following - position), key});
	}
	return(true);
}


BinkPacketType BinkFileClass::Audio_Packet(int frame, int track) const
{
	FrameEntry const & entry = Index[frame];
	std::size_t offset = entry.Offset;
	std::size_t remaining = entry.Size;
	for (int i = 0; i < (int)Tracks.size(); i++) {
		if (remaining < 4) {
			return {};
		}
		std::uint32_t const length = Read_U32(Data, offset);
		if (length > remaining - 4) {
			return {};
		}
		if (i == track) {
			if (length < 4) {
				return {};
			}
			return {Data.data() + offset + 4, length};
		}
		offset += 4 + length;
		remaining -= 4 + length;
	}
	return {};
}


BinkPacketType BinkFileClass::Video_Packet(int frame) const
{
	FrameEntry const & entry = Index[frame];
	std::size_t offset = entry.Offset;
	std::size_t remaining = entry.Size;
	for (std::size_t i = 0; i < Tracks.size(); i++) {
		if (remaining < 4) {
			return {};
		}
		std::uint32_t const length = Read_U32(Data, offset);
		if (length > remaining - 4) {
			return {};
		}
		offset += 4 + length;
		remaining -= 4 + length;
	}
	return {Data.data() + offset, remaining};
}
