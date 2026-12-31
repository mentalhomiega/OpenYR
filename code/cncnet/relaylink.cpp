/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "cncnet/relaylink.h"

#include <algorithm>
#include <utility>


namespace {

// Every packet: two letters, the revision, its kind and the key.
constexpr std::uint8_t MARK[2] = {'O', 'W'};
constexpr std::size_t KEY_AT = 4;
constexpr std::size_t BODY_AT = 12;

// An acknowledgement: the next segment wanted, the segments there is room for, and a bit for each of the WINDOW_LIMIT after the
// next one that is here already.
constexpr std::size_t ROOM_AT = BODY_AT + 4;
constexpr std::size_t MAP_AT = ROOM_AT + 2;
constexpr std::size_t MAP_BYTES = RelayLinkClass::WINDOW_LIMIT / 8;
constexpr std::size_t ACKNOWLEDGE_LENGTH = MAP_AT + MAP_BYTES;

constexpr std::chrono::milliseconds SHORTEST_TIMEOUT{200};
constexpr std::chrono::milliseconds LONGEST_TIMEOUT{3000};

// A segment counts as missing once this many after it have arrived, since datagrams overtake each other.
constexpr std::uint32_t OVERTAKEN = 3;

constexpr double NARROWEST = 4;


template<class T>
void Put_Number(RelayLinkClass::Bytes & out, T value)
{
	for (std::size_t index = 0; index < sizeof(T); index++) {
		out.push_back(static_cast<std::uint8_t>(value >> (index * 8)));
	}
}


template<class T>
T Get_Number(std::uint8_t const * from)
{
	T value = 0;
	for (std::size_t index = 0; index < sizeof(T); index++) {
		value |= static_cast<T>(static_cast<T>(from[index]) << (index * 8));
	}
	return(value);
}

}


void RelayLinkClass::Write(std::uint8_t const * bytes, std::size_t length)
{
	Output.insert(Output.end(), bytes, bytes + std::min(length, Room()));
}


RelayLinkClass::Bytes RelayLinkClass::Read(void)
{
	// The other side may have stopped for want of room here.
	OwesAnswer = OwesAnswer || Input.size() >= INPUT_LIMIT / 2;
	return(std::exchange(Input, Bytes()));
}


bool RelayLinkClass::Receive(std::uint8_t const * packet, std::size_t length, Clock::time_point now)
{
	if (length < BODY_AT || packet[0] != MARK[0] || packet[1] != MARK[1] || packet[2] != REVISION || Get_Number<std::uint64_t>(packet + KEY_AT) != Key) {
		return(false);
	}
	KindType const kind = static_cast<KindType>(packet[3]);
	if (kind == KindType::DATA && length >= DATA_HEADER && length <= PACKET_LIMIT) {
		Take_Data(packet, length);
	} else if (kind == KindType::ACKNOWLEDGE && length == ACKNOWLEDGE_LENGTH) {
		Take_Acknowledgement(packet, now);
	} else {
		return(false);
	}
	LastHeard = now;
	HasHeard = true;
	return(true);
}


void RelayLinkClass::Take_Data(std::uint8_t const * packet, std::size_t length)
{
	// A segment that came before is answered too, since the answer to it may have been lost.
	OwesAnswer = true;
	std::uint32_t const ahead = Get_Number<std::uint32_t>(packet + BODY_AT) - NextExpected;
	if (HasLast || ahead > WINDOW_LIMIT || Input.size() >= INPUT_LIMIT) {
		return;
	}
	Early.try_emplace(NextExpected + ahead, ArrivedType{Bytes(packet + DATA_HEADER, packet + length), packet[DATA_HEADER - 1] != 0});

	for (auto next = Early.find(NextExpected); next != Early.end() && !HasLast; next = Early.find(NextExpected)) {
		Input.insert(Input.end(), next->second.Data.begin(), next->second.Data.end());
		HasLast = next->second.IsLast;
		Early.erase(next);
		NextExpected++;
	}
}


void RelayLinkClass::Take_Acknowledgement(std::uint8_t const * packet, Clock::time_point now)
{
	std::uint32_t const next = Get_Number<std::uint32_t>(packet + BODY_AT);
	std::uint32_t const passed = next - FirstFlight;
	if (passed > Flight.size()) {
		return;		// An old one that was overtaken, or one that makes no sense.
	}
	TheirRoom = Get_Number<std::uint16_t>(packet + ROOM_AT);

	std::uint32_t arrived = 0;
	std::optional<Clock::duration> sample;
	auto const arrive = [&](SegmentType & segment) {
		if (!segment.HasArrived) {
			segment.HasArrived = true;
			arrived++;
			// Which of two tries an answer is for cannot be told.
			if (segment.Tries == 1) {
				sample = now - segment.SentAt;
			}
		}
	};

	std::uint32_t highest = passed;
	for (std::uint32_t index = 0; index < passed; index++) {
		arrive(Flight[index]);
	}
	for (std::uint32_t bit = 0; bit < WINDOW_LIMIT; bit++) {
		std::uint32_t const index = passed + 1 + bit;
		if (index < Flight.size() && (packet[MAP_AT + bit / 8] >> (bit % 8) & 1) != 0) {
			arrive(Flight[index]);
			highest = index;
		}
	}
	if (sample) {
		Note_Round_Trip(*sample);
	}
	for (std::uint32_t count = 0; count < arrived; count++) {
		Window = std::min<double>(WINDOW_LIMIT, Window + (Window < Threshold ? 1.0 : 1.0 / Window));
	}

	for (std::uint32_t index = passed; index + OVERTAKEN <= highest; index++) {
		SegmentType & segment = Flight[index];
		// One sent again has a round trip to arrive before it counts as missing once more.
		if (!segment.HasArrived && !segment.IsMissing && (segment.Tries == 1 || now - segment.SentAt > RoundTrip.value_or(Timeout))) {
			segment.IsMissing = true;
			Narrow(now, Window / 2);
		}
	}

	for (std::uint32_t index = 0; index < passed; index++) {
		Flight.pop_front();
	}
	FirstFlight = next;
}


void RelayLinkClass::Note_Round_Trip(Clock::duration sample)
{
	if (!RoundTrip) {
		RoundTrip = sample;
		Variation = sample / 2;
	} else {
		Clock::duration const apart = sample > *RoundTrip ? sample - *RoundTrip : *RoundTrip - sample;
		Variation = (Variation * 3 + apart) / 4;
		RoundTrip = (*RoundTrip * 7 + sample) / 8;
	}
	Timeout = std::clamp<Clock::duration>(*RoundTrip + Variation * 4, SHORTEST_TIMEOUT, LONGEST_TIMEOUT);
}


// The losses of one round trip are one sign of a full line, not several.
void RelayLinkClass::Narrow(Clock::time_point now, double window)
{
	if (now - Narrowed > RoundTrip.value_or(Timeout)) {
		Narrowed = now;
		Window = std::max(NARROWEST, window);
		Threshold = Window;
	}
}


std::uint32_t RelayLinkClass::In_Flight(void) const
{
	return(static_cast<std::uint32_t>(std::count_if(Flight.begin(), Flight.end(), [](SegmentType const & segment) {
		return(!segment.HasArrived && !segment.IsMissing);
	})));
}


RelayLinkClass::Bytes RelayLinkClass::Next_Packet(Clock::time_point now, std::size_t most_data)
{
	if (OwesAnswer) {
		return(Make_Acknowledgement(now));
	}

	for (std::uint32_t index = 0; index < Flight.size(); index++) {
		SegmentType & segment = Flight[index];
		if (segment.HasArrived || segment.Data.size() > most_data) {
			continue;
		}
		bool const is_late = !segment.IsMissing && now - segment.SentAt >= Timeout;
		if (is_late) {
			Narrow(now, NARROWEST);
			Timeout = std::min<Clock::duration>(Timeout * 2, LONGEST_TIMEOUT);
		}
		if (is_late || segment.IsMissing) {
			RepeatedCount++;
			return(Send_Segment(FirstFlight + index, segment, now));
		}
	}

	std::uint32_t const window = std::min({static_cast<std::uint32_t>(Window), WINDOW_LIMIT, TheirRoom});
	bool const has_more = !Output.empty() || (IsFinished && !IsLastSent);
	std::size_t const length = std::min(Output.size(), SEGMENT_LIMIT);
	// With no room at the other side one segment asks again and again until there is some.
	if (has_more && length <= most_data && Flight.size() < WINDOW_LIMIT && (In_Flight() < window || Flight.empty())) {
		SegmentType segment;
		segment.Data.assign(Output.begin(), Output.begin() + static_cast<std::ptrdiff_t>(length));
		Output.erase(Output.begin(), Output.begin() + static_cast<std::ptrdiff_t>(length));
		segment.IsLast = IsFinished && Output.empty();
		IsLastSent = segment.IsLast;
		Flight.push_back(std::move(segment));
		SentCount++;
		return(Send_Segment(FirstFlight + static_cast<std::uint32_t>(Flight.size()) - 1, Flight.back(), now));
	}

	return(now - LastSent >= (HasHeard ? KEEP_ALIVE : GREETING) ? Make_Acknowledgement(now) : Bytes());
}


RelayLinkClass::Bytes RelayLinkClass::Begin_Packet(KindType kind) const
{
	Bytes packet;
	packet.reserve(PACKET_LIMIT);
	packet.insert(packet.end(), {MARK[0], MARK[1], REVISION, static_cast<std::uint8_t>(kind)});
	Put_Number(packet, Key);
	return(packet);
}


RelayLinkClass::Bytes RelayLinkClass::Send_Segment(std::uint32_t number, SegmentType & segment, Clock::time_point now)
{
	segment.IsMissing = false;
	segment.Tries++;
	segment.SentAt = now;
	LastSent = now;
	Bytes packet = Begin_Packet(KindType::DATA);
	Put_Number(packet, number);
	packet.push_back(segment.IsLast ? 1 : 0);
	packet.insert(packet.end(), segment.Data.begin(), segment.Data.end());
	return(packet);
}


RelayLinkClass::Bytes RelayLinkClass::Make_Acknowledgement(Clock::time_point now)
{
	OwesAnswer = false;
	LastSent = now;
	std::size_t const room = Input.size() >= INPUT_LIMIT ? 0 : (INPUT_LIMIT - Input.size()) / SEGMENT_LIMIT;
	Bytes packet = Begin_Packet(KindType::ACKNOWLEDGE);
	Put_Number(packet, NextExpected);
	Put_Number(packet, static_cast<std::uint16_t>(std::min<std::size_t>(room, WINDOW_LIMIT)));
	packet.resize(ACKNOWLEDGE_LENGTH);
	for (auto const & [number, arrived] : Early) {
		std::uint32_t const bit = number - NextExpected - 1;
		if (bit < WINDOW_LIMIT) {
			packet[MAP_AT + bit / 8] |= static_cast<std::uint8_t>(1u << (bit % 8));
		}
	}
	return(packet);
}
