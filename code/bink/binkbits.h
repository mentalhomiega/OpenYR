/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The bit reader and Huffman tables of the Bink decoders. Bink stores its bits least significant first.

#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>


// Bytes of zeros a buffer handed to BinkBitReaderClass must carry after its data.
constexpr std::size_t BINK_BIT_PADDING = 16;


// Reads bits least significant first. A read past the end gives zero bits; the position stops 8 bits past
// the end, so Bits_Left() goes no lower than -8.
class BinkBitReaderClass
{
	public:
		BinkBitReaderClass(void) = default;

		// data must be followed by BINK_BIT_PADDING readable bytes.
		BinkBitReaderClass(std::uint8_t const * data, std::size_t bytes) { Reset(data, bytes); }

		void Reset(std::uint8_t const * data, std::size_t bytes)
		{
			Data = data;
			SizeBits = (std::int64_t)bytes * 8;
			Position = 0;
		}

		// Up to 32 bits.
		unsigned Peek(int count) const
		{
			if (count <= 0) {
				return(0);
			}
			std::uint64_t word;
			std::memcpy(&word, Data + (Position >> 3), sizeof(word));
			word >>= (Position & 7);
			return((unsigned)(word & ((std::uint64_t(1) << count) - 1)));
		}

		unsigned Bits(int count)
		{
			unsigned const value = Peek(count);
			Skip(count);
			return(value);
		}

		unsigned Bit(void) { return(Bits(1)); }

		void Skip(std::int64_t count)
		{
			Position += count;
			if (Position > SizeBits + 8) {
				Position = SizeBits + 8;
			}
		}

		void Align_32(void)
		{
			int const extra = (int)(Position & 31);
			if (extra != 0) {
				Skip(32 - extra);
			}
		}

		std::int64_t Bits_Read(void) const { return(Position); }
		std::int64_t Bits_Left(void) const { return(SizeBits - Position); }

	private:
		std::uint8_t const * Data = nullptr;
		std::int64_t SizeBits = 0;
		std::int64_t Position = 0;
};


// A prefix code given as least-significant-first code words and their lengths, decoded with one table lookup.
class BinkVlcClass
{
	public:
		void Build(std::uint8_t const * codes, std::uint8_t const * lengths, int count)
		{
			MaxBits = 0;
			for (int i = 0; i < count; i++) {
				if (lengths[i] > MaxBits) {
					MaxBits = lengths[i];
				}
			}
			Table.assign(std::size_t(1) << MaxBits, Entry{0, 0});
			for (int i = 0; i < count; i++) {
				int const length = lengths[i];
				for (unsigned index = codes[i]; index < Table.size(); index += 1u << length) {
					Table[index] = Entry{(std::uint8_t)i, (std::uint8_t)length};
				}
			}
		}

		// The index of the code word at the reader's position. A bit pattern that is no code word reads as
		// symbol 0 and takes no bits.
		int Read(BinkBitReaderClass & bits) const
		{
			Entry const entry = Table[bits.Peek(MaxBits)];
			bits.Skip(entry.Length);
			return(entry.Symbol);
		}

	private:
		struct Entry {
			std::uint8_t Symbol;
			std::uint8_t Length;
		};

		std::vector<Entry> Table;
		int MaxBits = 0;
};
