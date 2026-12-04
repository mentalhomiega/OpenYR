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

#include "bink/binkaudio.h"

#include "bink/binkfile.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace
{

// The critical band edges of libavcodec/wma_freqs.c.
const std::uint16_t WmaCriticalFreqs[25] = {
	  100,   200,  300,  400,  510,  630,   770,   920,
	 1080,  1270, 1480, 1720, 2000, 2320,  2700,  3150,
	 3700,  4400, 5300, 6400, 7700, 9500, 12000, 15500,
	24500,
};

const std::uint8_t RleLengthTab[16] = {
	2, 3, 4, 5, 6, 8, 9, 10, 11, 12, 13, 14, 15, 16, 32, 64
};


int Log2(unsigned value)
{
	int result = 0;
	while (value > 1) {
		value >>= 1;
		result++;
	}
	return(result);
}


float Get_Float(BinkBitReaderClass & gb)
{
	int power = (int)gb.Bits(5);
	float f = std::ldexp((float)gb.Bits(23), power - 23);
	if (gb.Bit()) {
		f = -f;
	}
	return(f);
}


float Int_To_Float(std::uint32_t bits)
{
	float value;
	std::memcpy(&value, &bits, sizeof(value));
	return(value);
}


// Rounds half up whatever rounding mode the FPU is in.
int Floor_Div(int value, int divisor)
{
	int quotient = value / divisor;
	if ((value % divisor) != 0 && (value < 0)) {
		quotient--;
	}
	return(quotient);
}


std::int16_t To_S16(float sample)
{
	double const value = std::floor((double)sample * 32768.0 + 0.5);
	return((std::int16_t)std::clamp(value, -32768.0, 32767.0));
}

}


bool BinkAudioDecoderClass::Open(BinkFileClass const & file, int track)
{
	File = &file;
	Track = track;
	if (track < 0 || track >= file.Audio_Track_Count()) {
		return(false);
	}
	BinkAudioTrackType const & info = file.Audio_Track(track);
	SampleRate = info.Rate;
	ChannelCount = info.Channels();
	UseDct = info.Uses_Dct();
	VersionB = file.Version() == 'b';
	if (SampleRate == 0) {
		return(false);
	}

	int sample_rate = (int)SampleRate;
	int frame_len_bits;
	if (sample_rate < 22050) {
		frame_len_bits = 9;
	} else if (sample_rate < 44100) {
		frame_len_bits = 10;
	} else {
		frame_len_bits = 11;
	}

	if (!UseDct) {
		// The samples of the RDFT variant come out already interleaved.
		sample_rate *= (int)ChannelCount;
		TransformChannels = 1;
		if (!VersionB) {
			frame_len_bits += Log2(ChannelCount);
		}
	} else {
		TransformChannels = (int)ChannelCount;
	}

	FrameLen = 1 << frame_len_bits;
	OverlapLen = FrameLen / 16;
	BlockSize = (FrameLen - OverlapLen) * std::min(MAX_CHANNELS, TransformChannels);
	int const sample_rate_half = (sample_rate + 1) / 2;
	if (!UseDct) {
		Root = (float)(2.0 / (std::sqrt((double)FrameLen) * 32768.0));
	} else {
		Root = (float)(FrameLen / (std::sqrt((double)FrameLen) * 32768.0));
	}
	for (int i = 0; i < 96; i++) {
		// The constant is 0.066399999/log10(M_E).
		QuantTable[i] = std::exp((float)i * 0.15289164787221953823f) * Root;
	}

	for (NumBands = 1; NumBands < 25; NumBands++) {
		if (sample_rate_half <= WmaCriticalFreqs[NumBands - 1]) {
			break;
		}
	}

	Bands[0] = 2;
	for (int i = 1; i < NumBands; i++) {
		Bands[i] = (WmaCriticalFreqs[i - 1] * FrameLen / sample_rate_half) & ~1;
	}
	Bands[NumBands] = FrameLen;

	if (!Transform.Init(FrameLen)) {
		return(false);
	}
	Coeffs.assign(FrameLen + 2, 0.0f);
	for (std::vector<std::int16_t> & out : Output) {
		out.assign(FrameLen, 0);
	}
	Rewind();
	return(true);
}


void BinkAudioDecoderClass::Rewind(void)
{
	NextFrame = 0;
	First = true;
}


// Decodes one block of up to two channels. Returns false when the packet ends before the block does.
bool BinkAudioDecoderClass::Decode_Block(BinkBitReaderClass & gb, int channels, int ch_offset)
{
	int ch, i, j, k;
	float q, quant[25];
	int width, coeff;
	float * coeffs = Coeffs.data();

	if (UseDct) {
		gb.Skip(2);
	}

	for (ch = 0; ch < channels; ch++) {
		if (VersionB) {
			if (gb.Bits_Left() < 64) {
				return(false);
			}
			coeffs[0] = Int_To_Float(gb.Bits(32)) * Root;
			coeffs[1] = Int_To_Float(gb.Bits(32)) * Root;
		} else {
			if (gb.Bits_Left() < 58) {
				return(false);
			}
			coeffs[0] = Get_Float(gb) * Root;
			coeffs[1] = Get_Float(gb) * Root;
		}

		if (gb.Bits_Left() < NumBands * 8) {
			return(false);
		}
		for (i = 0; i < NumBands; i++) {
			int value = (int)gb.Bits(8);
			quant[i] = QuantTable[std::min(value, 95)];
		}

		k = 0;
		q = quant[0];

		i = 2;
		while (i < FrameLen) {
			if (VersionB) {
				j = i + 16;
			} else {
				int v = (int)gb.Bit();
				if (v) {
					v = (int)gb.Bits(4);
					j = i + RleLengthTab[v] * 8;
				} else {
					j = i + 8;
				}
			}

			j = std::min(j, FrameLen);

			width = (int)gb.Bits(4);
			if (width == 0) {
				std::memset(coeffs + i, 0, (j - i) * sizeof(*coeffs));
				i = j;
				while ((int)Bands[k] < i) {
					q = quant[k++];
				}
			} else {
				while (i < j) {
					if ((int)Bands[k] == i) {
						q = quant[k++];
					}
					coeff = (int)gb.Bits(width);
					if (coeff) {
						int v = (int)gb.Bit();
						if (v) {
							coeffs[i] = -q * coeff;
						} else {
							coeffs[i] = q * coeff;
						}
					} else {
						coeffs[i] = 0.0f;
					}
					i++;
				}
			}
		}

		if (UseDct) {
			coeffs[0] /= 0.5;
			Transform.Inverse_Dct(coeffs);
		} else {
			Transform.Inverse_Rdft(coeffs);
		}
		std::int16_t * out = Output[ch + ch_offset].data();
		for (i = 0; i < FrameLen; i++) {
			out[i] = To_S16(coeffs[i]);
		}
	}

	for (ch = 0; ch < channels; ch++) {
		std::int16_t * out = Output[ch + ch_offset].data();
		std::int16_t * previous = Previous[ch + ch_offset];
		int count = OverlapLen * channels;
		if (!First) {
			// Each weighted sample is rounded down on its own, as BINKW32.DLL does.
			j = ch;
			for (i = 0; i < OverlapLen; i++, j += channels) {
				out[i] = (std::int16_t)(Floor_Div(previous[i] * (count - j), count) + Floor_Div(out[i] * j, count));
			}
		}
		std::memcpy(previous, &out[FrameLen - OverlapLen], OverlapLen * sizeof(*previous));
	}

	First = false;
	return(true);
}


bool BinkAudioDecoderClass::Decode_Next_Packet(std::vector<std::int16_t> & pcm)
{
	if (File == nullptr || NextFrame >= File->Frame_Count()) {
		return(false);
	}
	BinkPacketType const packet = File->Audio_Packet(NextFrame, Track);
	NextFrame++;
	if (packet.Size < 4) {
		return(true);
	}
	Packet.assign(packet.Data, packet.Data + packet.Size);
	Packet.resize(packet.Size + BINK_BIT_PADDING, 0);
	BinkBitReaderClass gb(Packet.data(), packet.Size);

	// The packet starts with the size of its decoded samples, which the blocks give anyway.
	gb.Skip(32);

	int const per_channel = BlockSize / std::min(MAX_CHANNELS, TransformChannels);
	while (gb.Bits_Left() > 0) {
		for (int offset = 0; offset < TransformChannels; offset += MAX_CHANNELS) {
			if (!Decode_Block(gb, std::min(MAX_CHANNELS, TransformChannels - offset), offset)) {
				return(true);
			}
			gb.Align_32();
		}

		if (TransformChannels == 1) {
			pcm.insert(pcm.end(), Output[0].begin(), Output[0].begin() + per_channel);
		} else {
			for (int i = 0; i < per_channel; i++) {
				for (int ch = 0; ch < TransformChannels; ch++) {
					pcm.push_back(Output[ch][i]);
				}
			}
		}
	}
	return(true);
}
