/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "cncnet/streampack.h"

#include <miniz/miniz.h>

#include <algorithm>


namespace {

constexpr std::size_t PIECE = 16 * 1024;

}


struct StreamPackerClass::StateType
{
	mz_stream Stream{};
	bool IsReady = false;
};


StreamPackerClass::StreamPackerClass(void) :
	State(std::make_unique<StateType>())
{
	State->IsReady = mz_deflateInit(&State->Stream, MZ_DEFAULT_COMPRESSION) == MZ_OK;
}


StreamPackerClass::~StreamPackerClass(void)
{
	if (State->IsReady) {
		mz_deflateEnd(&State->Stream);
	}
}


bool StreamPackerClass::Pack(std::uint8_t const * bytes, std::size_t length, std::vector<std::uint8_t> & packed)
{
	if (!State->IsReady) {
		return(false);
	}
	mz_stream & stream = State->Stream;
	stream.next_in = bytes;
	stream.avail_in = static_cast<unsigned int>(length);
	std::uint8_t out[PIECE];
	do {
		stream.next_out = out;
		stream.avail_out = sizeof(out);
		int const result = mz_deflate(&stream, MZ_SYNC_FLUSH);
		if (result != MZ_OK && result != MZ_BUF_ERROR) {
			return(false);
		}
		packed.insert(packed.end(), out, out + (sizeof(out) - stream.avail_out));
	} while (stream.avail_out == 0 || stream.avail_in > 0);
	return(true);
}


struct StreamUnpackerClass::StateType
{
	mz_stream Stream{};
	bool IsReady = false;
};


StreamUnpackerClass::StreamUnpackerClass(void) :
	State(std::make_unique<StateType>())
{
	State->IsReady = mz_inflateInit(&State->Stream) == MZ_OK;
}


StreamUnpackerClass::~StreamUnpackerClass(void)
{
	if (State->IsReady) {
		mz_inflateEnd(&State->Stream);
	}
}


bool StreamUnpackerClass::Unpack(std::uint8_t const * packed, std::size_t length, std::vector<std::uint8_t> & bytes, std::size_t most_added)
{
	if (!State->IsReady) {
		return(false);
	}
	std::size_t const limit = bytes.size() + most_added;
	mz_stream & stream = State->Stream;
	stream.next_in = packed;
	stream.avail_in = static_cast<unsigned int>(length);
	std::uint8_t out[PIECE];
	do {
		stream.next_out = out;
		stream.avail_out = sizeof(out);
		int const result = mz_inflate(&stream, MZ_SYNC_FLUSH);
		if (result != MZ_OK && result != MZ_BUF_ERROR) {
			return(false);
		}
		std::size_t const made = sizeof(out) - stream.avail_out;
		if (bytes.size() + made > limit) {
			return(false);
		}
		bytes.insert(bytes.end(), out, out + made);
	} while (stream.avail_out == 0 || stream.avail_in > 0);
	return(true);
}
