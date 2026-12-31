/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <map>
#include <optional>
#include <vector>

/*
 * A stream of bytes each way between two machines that reach each other only with datagrams, as players do through a CnCNet
 * tunnel. Lost, doubled and reordered datagrams do not show in the stream. It holds no socket and reads no clock: the owner
 * hands in what arrived and sends what Next_Packet gives.
 *
 * Both ends know a key, and a datagram without it is ignored. docs/REPLAYS.md describes the packets.
 */
class RelayLinkClass
{
	public:

		using Bytes = std::vector<std::uint8_t>;
		using Clock = std::chrono::steady_clock;

		// Bump when a packet changes.
		static constexpr std::uint8_t REVISION = 1;

		// The most bytes of the stream in one packet, and of a packet. The CnCNet server takes 1024 bytes with the 8 of its
		// envelope.
		static constexpr std::size_t SEGMENT_LIMIT = 960;
		static constexpr std::size_t DATA_HEADER = 17;
		static constexpr std::size_t PACKET_LIMIT = DATA_HEADER + SEGMENT_LIMIT;

		// The most segments on the way, and the most a receiver keeps that came before their turn.
		static constexpr std::uint32_t WINDOW_LIMIT = 128;

		// The most bytes that wait to be sent, and that wait to be read.
		static constexpr std::size_t OUTPUT_LIMIT = 256 * 1024;
		static constexpr std::size_t INPUT_LIMIT = 512 * 1024;

		// A link that says nothing else sends an answer this often, and more often until it hears the other side.
		static constexpr std::chrono::milliseconds KEEP_ALIVE{5000};
		static constexpr std::chrono::milliseconds GREETING{1000};
		static constexpr std::chrono::milliseconds SILENCE{20000};

		RelayLinkClass(std::uint64_t key, Clock::time_point now) : Key(key), LastHeard(now), LastSent(now - KEEP_ALIVE) {}

		// The bytes Write takes now.
		std::size_t Room(void) const { return(IsFinished || Output.size() >= OUTPUT_LIMIT ? 0 : OUTPUT_LIMIT - Output.size()); }

		void Write(std::uint8_t const * bytes, std::size_t length);

		// Nothing more will be written.
		void Finish(void) { IsFinished = true; }

		// The bytes that arrived in order since the last call.
		Bytes Read(void);

		// Whether the other side has finished and Read has given everything it wrote.
		bool At_End(void) const { return(HasLast && Input.empty()); }

		// Whether everything written, the end included, has arrived at the other side.
		bool Is_Delivered(void) const { return(IsLastSent && Flight.empty()); }

		// Whether nothing was heard for SILENCE.
		bool Is_Lost(Clock::time_point now) const { return(now - LastHeard > SILENCE); }

		// Whether the other side ever sent something.
		bool Has_Heard(void) const { return(HasHeard); }

		// Takes in a datagram. False when it is not one of this link's.
		bool Receive(std::uint8_t const * packet, std::size_t length, Clock::time_point now);

		// The next datagram to send now, or empty when none is due. most_data is the most bytes of the stream it may carry; with 0 only
		// an answer to what arrived goes out.
		Bytes Next_Packet(Clock::time_point now, std::size_t most_data);

		std::uint32_t Segments_Sent(void) const { return(SentCount); }
		std::uint32_t Segments_Repeated(void) const { return(RepeatedCount); }

	private:

		enum class KindType : std::uint8_t { DATA = 1, ACKNOWLEDGE = 2 };

		struct SegmentType
		{
			Bytes Data;
			bool IsLast = false;
			bool HasArrived = false;
			bool IsMissing = false;		// Later ones arrived, so it is sent again before its time.
			int Tries = 0;
			Clock::time_point SentAt;
		};

		Bytes Begin_Packet(KindType kind) const;
		Bytes Send_Segment(std::uint32_t number, SegmentType & segment, Clock::time_point now);
		Bytes Make_Acknowledgement(Clock::time_point now);
		void Take_Data(std::uint8_t const * packet, std::size_t length);
		void Take_Acknowledgement(std::uint8_t const * packet, Clock::time_point now);
		void Note_Round_Trip(Clock::duration sample);
		void Narrow(Clock::time_point now, double window);
		std::uint32_t In_Flight(void) const;

		std::uint64_t Key;
		Clock::time_point LastHeard;
		Clock::time_point LastSent;
		bool HasHeard = false;

		// Sending. Flight holds the segments from FirstFlight on that are not known to have arrived in a row.
		std::deque<std::uint8_t> Output;
		std::deque<SegmentType> Flight;
		std::uint32_t FirstFlight = 0;
		bool IsFinished = false;
		bool IsLastSent = false;
		std::uint32_t TheirRoom = WINDOW_LIMIT;

		// The segments that may be on the way: it doubles each round trip up to Threshold, then grows by one, and halves on a loss.
		double Window = 8;
		double Threshold = WINDOW_LIMIT;
		Clock::time_point Narrowed;
		std::optional<Clock::duration> RoundTrip;
		Clock::duration Variation{};
		Clock::duration Timeout = std::chrono::milliseconds(1000);

		// Receiving.
		struct ArrivedType
		{
			Bytes Data;
			bool IsLast = false;
		};
		std::map<std::uint32_t, ArrivedType> Early;
		Bytes Input;
		std::uint32_t NextExpected = 0;
		bool HasLast = false;
		bool OwesAnswer = false;

		std::uint32_t SentCount = 0;
		std::uint32_t RepeatedCount = 0;
};
