/*
 * Bink Audio decoder
 * Copyright (c) 2007-2011 Peter Ross (pross@xvid.org)
 * Copyright (c) 2009 Daniel Verkamp (daniel@drv.nu)
 *
 * This file is part of FFmpeg.
 *
 * SPDX-License-Identifier: LGPL-2.1-or-later
 * Modified by OpenTS contributors, 2026: FFmpeg's Bink audio decoder (libavcodec/binkaudio.c of n7.1,
 * with the transforms of n4.4) as a C++ class that reads the packets of one track of a movie in memory.
 * Blocks are rounded to 16 bits before they overlap, and the overlap is mixed in 16 bits, as the
 * BINKW32.DLL of Red Alert 2 does.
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

// Decodes one audio track of a Bink 1 movie to interleaved 16-bit samples, a frame's packet at a time.

#pragma once

#include "bink/binkbits.h"
#include "bink/binkfft.h"

#include <cstdint>
#include <vector>

class BinkFileClass;


class BinkAudioDecoderClass
{
	public:
		// The file must outlive the decoder. Returns false for a track this decoder cannot play.
		bool Open(BinkFileClass const & file, int track);

		unsigned Rate(void) const { return(SampleRate); }
		unsigned Channels(void) const { return(ChannelCount); }

		// Appends the samples of the next frame's packet to pcm, interleaved. Returns false once every
		// frame has been read. A frame without sound for the track, or a damaged packet, adds nothing.
		bool Decode_Next_Packet(std::vector<std::int16_t> & pcm);

		// Starts again at the first frame.
		void Rewind(void);

	private:
		static constexpr int MAX_CHANNELS = 2;
		static constexpr int MAX_DCT_CHANNELS = 6;
		static constexpr int BLOCK_MAX_SIZE = MAX_CHANNELS << 11;

		bool Decode_Block(BinkBitReaderClass & gb, int channels, int ch_offset);

		BinkFileClass const * File = nullptr;
		int Track = 0;
		int NextFrame = 0;
		unsigned SampleRate = 0;
		unsigned ChannelCount = 0;
		bool UseDct = false;
		bool VersionB = false;
		bool First = true;
		int TransformChannels = 0;
		int FrameLen = 0;
		int OverlapLen = 0;
		int BlockSize = 0;
		int NumBands = 0;
		float Root = 0;
		unsigned Bands[26] = {};
		std::int16_t Previous[MAX_DCT_CHANNELS][BLOCK_MAX_SIZE / 16] = {};
		float QuantTable[96] = {};
		BinkTransformClass Transform;
		std::vector<float> Coeffs;
		std::vector<std::int16_t> Output[MAX_DCT_CHANNELS];
		std::vector<std::uint8_t> Packet;
};
