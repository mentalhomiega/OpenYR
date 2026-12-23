/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Reads back what littleendian.h writes, from bytes that may come from anybody.

#pragma once

#include "littleendian.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>


// Reads fields from a byte range, which must outlive it. A field that would run past the end, or that is longer than the
// limit, fails and reads nothing.
class ByteReaderClass
{
	public:

		explicit ByteReaderClass(std::vector<std::uint8_t> const & bytes, std::uint32_t field_limit = UINT32_MAX) : Bytes(bytes), FieldLimit(field_limit) {}

		bool At_End(void) const { return(Position >= Bytes.size()); }

		bool Get_U8(std::uint8_t & value)
		{
			std::uint8_t const * start = nullptr;
			if (!Get_Range(1, start)) {
				return(false);
			}
			value = *start;
			return(true);
		}

		bool Get_U32(std::uint32_t & value)
		{
			std::uint8_t const * start = nullptr;
			if (!Get_Range(4, start)) {
				return(false);
			}
			value = Read_U32_LE(start);
			return(true);
		}

		// Passes over a field of that length and gives its place.
		bool Get_Range(std::uint32_t length, std::uint8_t const * & start)
		{
			if (length > FieldLimit || Bytes.size() - Position < length) {
				return(false);
			}
			start = Bytes.data() + Position;
			Position += length;
			return(true);
		}

		// What Put_Text_LE wrote.
		bool Get_Text(std::string & text)
		{
			std::uint32_t length = 0;
			std::uint8_t const * start = nullptr;
			if (!Get_U32(length) || !Get_Range(length, start)) {
				return(false);
			}
			text.assign(start, start + length);
			return(true);
		}

	private:

		std::vector<std::uint8_t> const & Bytes;
		std::uint32_t FieldLimit;
		std::size_t Position = 0;
};
