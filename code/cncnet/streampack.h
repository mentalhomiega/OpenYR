/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

// A stream of bytes deflated piece by piece: each piece can be unpacked as soon as it is there, and shrinks with what came before.

class StreamPackerClass
{
	public:
		StreamPackerClass(void);
		~StreamPackerClass(void);

		// Appends the packed form of the bytes. False when there is no memory for it.
		bool Pack(std::uint8_t const * bytes, std::size_t length, std::vector<std::uint8_t> & packed);

	private:
		struct StateType;
		std::unique_ptr<StateType> State;
};


class StreamUnpackerClass
{
	public:
		StreamUnpackerClass(void);
		~StreamUnpackerClass(void);

		// Appends what the packed bytes hold. False when they are damaged, or hold more than most_added bytes.
		bool Unpack(std::uint8_t const * packed, std::size_t length, std::vector<std::uint8_t> & bytes, std::size_t most_added);

	private:
		struct StateType;
		std::unique_ptr<StateType> State;
};
