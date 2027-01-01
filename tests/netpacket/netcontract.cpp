/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Exercises the network event contract without starting the engine or loading game data.

#include "netadmit.h"
#include "netpacket.h"
#include "netreader.h"
#include "netglobal.h"
#include "netsemantic.h"
#include "hsv.h"
#include "playercolor.h"
#include "autosave.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <random>
#include <span>
#include <string>
#include <utility>
#include <vector>


namespace {

using Bytes = std::vector<std::byte>;
using VariableDataType = decltype(std::declval<EventClass>().Data.Variable);
using NetworkReportType = decltype(std::declval<EventClass>().Data.NetworkReport);
using AbandonCountType = decltype(std::declval<EventClass>().Data.AbandonCount);

constexpr int Sender = 3;
constexpr int Frame = 120;
constexpr std::size_t DataOffset = offsetof(EventClass, Data);
constexpr std::size_t FrameOffset = offsetof(EventClass, Frame);
constexpr std::size_t EnvelopeSize = DataOffset + sizeof(std::declval<EventClass>().Data.FrameInfo);
constexpr std::size_t FrameDelayOffset = DataOffset + offsetof(decltype(std::declval<EventClass>().Data.FrameInfo), Delay);
constexpr std::size_t VariableSizeOffset = offsetof(VariableDataType, Size);
constexpr std::size_t MegaWhomSize = sizeof(std::declval<EventClass>().Data.MegaMission.Whom);

int Failures = 0;


void Check(bool condition, char const * what)
{
	std::printf("%-72s %s\n", what, condition ? "ok" : "FAILED");
	if (!condition) {
		Failures++;
	}
}


void Check_Error(
	NetPacket::DecodeResult const & result,
	NetPacket::DecodeError expected,
	char const * what)
{
	bool const matches = !result.Succeeded() && result.Failure.Code == expected && result.Events.empty();
	Check(matches, what);
	if (!matches) {
		std::printf("    got %s at %zu\n", NetPacket::Error_Name(result.Failure.Code), result.Failure.Offset);
	}
}


template<typename T>
void Append_Value(Bytes & bytes, T const & value)
{
	std::byte const * first = reinterpret_cast<std::byte const *>(&value);
	bytes.insert(bytes.end(), first, first + sizeof(value));
}


void Append_Bytes(Bytes & bytes, std::span<std::byte const> value)
{
	bytes.insert(bytes.end(), value.begin(), value.end());
}


template<typename T>
void Write_Value(Bytes & bytes, std::size_t offset, T const & value)
{
	std::memcpy(bytes.data() + offset, &value, sizeof(value));
}


Bytes Full_Event(std::uint8_t type, int sender = Sender, int frame = Frame)
{
	EventClass event;
	std::memset(&event, 0, sizeof(event));
	event.Type = type;
	event.Frame = frame;
	event.ID = sender;
	event.Data.FrameInfo.CRC = 0x12345678;
	event.Data.FrameInfo.CommandCount = 23;
	event.Data.FrameInfo.Delay = 4;

	Bytes bytes(sizeof(event));
	std::memcpy(bytes.data(), &event, sizeof(event));
	return(bytes);
}


Bytes Envelope(std::uint8_t type, int sender = Sender)
{
	Bytes bytes = Full_Event(type, sender);
	bytes.resize(EnvelopeSize);
	return(bytes);
}


Bytes Compressed_Packet(void)
{
	return(Envelope(EventClass::FRAMEINFO));
}


void Add_Compressed_Event(Bytes & packet, std::uint8_t type, std::span<std::byte const> data = {})
{
	packet.push_back(static_cast<std::byte>(type));
	Append_Bytes(packet, data);
}


void Test_Reader(void)
{
	Bytes bytes;
	std::uint16_t const first = 0x1234;
	std::uint32_t const second = 0x89ABCDEF;
	Append_Value(bytes, first);
	Append_Value(bytes, second);

	NetPacket::Reader reader(bytes);
	auto got_first = reader.Read_Value<std::uint16_t>();
	Check(got_first && *got_first == first, "reader copies a fixed-width value");
	Check(reader.Offset() == sizeof(first), "reader reports its consumed offset");

	std::size_t const before_failure = reader.Offset();
	Check(!reader.Take(bytes.size()), "reader refuses a span larger than the remainder");
	Check(reader.Offset() == before_failure, "a failed read does not advance the cursor");

	auto got_second = reader.Read_Value<std::uint32_t>();
	Check(got_second && *got_second == second, "reader resumes after a failed read");
	Check(reader.Empty(), "reader reports an exhausted packet");
	Check(reader.Take(0).has_value(), "reader can take an empty span at the end");
}


void Test_Event_Contract(void)
{
	Check(EventClass::LATENCYFUDGE == 35, "the last inherited event keeps numeric ID 35");
	Check(EventClass::NETWORK_REPORT == 36 && EventClass::ABANDON_COUNT == 37 && EventClass::DETONATE == 38 && EventClass::ALL_CHEER == 39, "the timing report, the multi-abandon, the bomb detonation and the all-cheer keep their inherited numbers");
	Check(EventClass::PLAN_ORDER == 40 && EventClass::PLAN_COMMIT == 41 && EventClass::BEACON_PLACE == 42 && EventClass::BEACON_DELETE == 43 && EventClass::BEACON_TEXT == 44 && EventClass::PLAN_LOOP == 45 && EventClass::CAMERA_MOVES == 46 && EventClass::AUTO_REPAIR == 47 && EventClass::LAST_EVENT == 48, "the planned orders, the beacon, the camera and the repair events append after the inherited events");
	Check(EventClass::EventLength[EventClass::BEACON_PLACE] == sizeof(xCoord), "BEACON_PLACE carries its location");
	Check(EventClass::EventLength[EventClass::BEACON_DELETE] == sizeof(int), "BEACON_DELETE carries its slot");
	Check(EventClass::EventLength[EventClass::BEACON_TEXT] == sizeof(unsigned int) && EventClass::Has_Variable_Payload(EventClass::BEACON_TEXT), "BEACON_TEXT carries a variable payload behind its size");
	Check(!EventClass::Has_Variable_Payload(EventClass::BEACON_PLACE) && !EventClass::Has_Variable_Payload(EventClass::BEACON_DELETE), "the fixed beacon events carry no variable payload");
	Check(std::strcmp(EventClass::EventNames[EventClass::BEACON_PLACE], "BEACON_PLACE") == 0 && std::strcmp(EventClass::EventNames[EventClass::BEACON_DELETE], "BEACON_DELETE") == 0 && std::strcmp(EventClass::EventNames[EventClass::BEACON_TEXT], "BEACON_TEXT") == 0, "the beacon events have diagnostic names");
	Check(EventClass::EventLength[EventClass::PLAN_ORDER] == EventClass::EventLength[EventClass::MEGAMISSION], "PLAN_ORDER carries the mega mission payload");
	Check(std::strcmp(EventClass::EventNames[EventClass::PLAN_ORDER], "PLAN_ORDER") == 0, "PLAN_ORDER has a diagnostic name");
	Check(EventClass::EventLength[EventClass::PLAN_COMMIT] == 0, "PLAN_COMMIT carries no payload");
	Check(std::strcmp(EventClass::EventNames[EventClass::PLAN_COMMIT], "PLAN_COMMIT") == 0, "PLAN_COMMIT has a diagnostic name");
	Check(EventClass::EventLength[EventClass::PLAN_LOOP] == EventClass::EventLength[EventClass::ARCHIVE] && std::strcmp(EventClass::EventNames[EventClass::PLAN_LOOP], "PLAN_LOOP") == 0, "PLAN_LOOP carries a unit and a place, as ARCHIVE does");
	Check(EventClass::EventLength[EventClass::NETWORK_REPORT] == sizeof(NetworkReportType) && sizeof(NetworkReportType) == 6, "NETWORK_REPORT uses its six-byte payload");
	Check(std::strcmp(EventClass::EventNames[EventClass::NETWORK_REPORT], "NETWORK_REPORT") == 0, "NETWORK_REPORT has a diagnostic name");
	Check(EventClass::EventLength[EventClass::ABANDON_COUNT] == sizeof(AbandonCountType) && sizeof(AbandonCountType) == 12, "ABANDON_COUNT uses its twelve-byte payload");
	Check(std::strcmp(EventClass::EventNames[EventClass::ABANDON_COUNT], "ABANDON_COUNT") == 0, "ABANDON_COUNT has a diagnostic name");
	Check(EventClass::EventLength[EventClass::DETONATE] == sizeof(TargetClass), "DETONATE carries only its target");
	Check(std::strcmp(EventClass::EventNames[EventClass::DETONATE], "DETONATE") == 0, "DETONATE has a diagnostic name");
	Check(EventClass::EventLength[EventClass::ALL_CHEER] == 0, "ALL_CHEER carries no payload");
	Check(std::strcmp(EventClass::EventNames[EventClass::ALL_CHEER], "ALL_CHEER") == 0, "ALL_CHEER has a diagnostic name");
	Check(EventClass::NETWORK_RTT_UNAVAILABLE == UINT16_MAX, "the unavailable RTT sentinel is uint16 max");
	Check(sizeof(EventClass) == 46 && EnvelopeSize == 17, "the report fits without changing full or envelope event layouts");
}


void Test_Envelope_Rules(void)
{
	Check_Error(
		NetPacket::Decode_Event_Packet({}, NetPacket::Encoding::COMPRESSED, Sender),
		NetPacket::DecodeError::EMPTY_PACKET,
		"an empty compressed packet is rejected");

	Bytes invalid_prefix{static_cast<std::byte>(EventClass::GAMESPEED)};
	Check_Error(
		NetPacket::Decode_Event_Packet(invalid_prefix, NetPacket::Encoding::COMPRESSED, Sender),
		NetPacket::DecodeError::INVALID_PREFIX,
		"a compressed packet must begin with FRAMEINFO or FRAMESYNC");

	Bytes unknown{static_cast<std::byte>(0xFF)};
	Check_Error(
		NetPacket::Decode_Event_Packet(unknown, NetPacket::Encoding::COMPRESSED, Sender),
		NetPacket::DecodeError::INVALID_EVENT_TYPE,
		"an unknown prefix type is rejected before table lookup");

	Bytes complete = Compressed_Packet();
	for (std::size_t size = 1; size < complete.size(); size++) {
		Bytes truncated(complete.begin(), complete.begin() + size);
		NetPacket::DecodeResult result = NetPacket::Decode_Event_Packet(truncated, NetPacket::Encoding::COMPRESSED, Sender);
		if (result.Failure.Code != NetPacket::DecodeError::TRUNCATED_ENVELOPE || !result.Events.empty()) {
			Check(false, "every incomplete compressed envelope is rejected transactionally");
			break;
		}
		if (size + 1 == complete.size()) {
			Check(true, "every incomplete compressed envelope is rejected transactionally");
		}
	}

	NetPacket::DecodeResult header = NetPacket::Decode_Event_Packet(complete, NetPacket::Encoding::COMPRESSED, Sender);
	Check(header.Succeeded() && header.Events.size() == 1, "a complete FRAMEINFO-only packet decodes");
	if (header.Succeeded() && header.Events.size() == 1) {
		Check(header.Events[0].Event.Type == EventClass::FRAMEINFO, "FRAMEINFO is retained for the execution queue");
		Check(header.Events[0].Event.ID == Sender && header.Events[0].Event.Frame == Frame,
			"FRAMEINFO carries the canonical sender and frame");
		Check(header.Events[0].Event.Data.FrameInfo.CRC == 0x12345678,
			"FRAMEINFO carries its complete data prefix");
	}

	Check_Error(
		NetPacket::Decode_Event_Packet(complete, NetPacket::Encoding::COMPRESSED, Sender + 1),
		NetPacket::DecodeError::SENDER_MISMATCH,
		"the envelope sender must match the demultiplexer sender");

	for (NetPacket::Encoding encoding : {NetPacket::Encoding::COMPRESSED, NetPacket::Encoding::UNCOMPRESSED}) {
		Bytes framesync = Envelope(EventClass::FRAMESYNC);
		NetPacket::DecodeResult result = NetPacket::Decode_Event_Packet(framesync, encoding, Sender);
		Check(result.Succeeded() && result.Events.empty() && result.HasEnvelope
			&& result.Envelope.Type == EventClass::FRAMESYNC,
			"a sole short FRAMESYNC is accepted, exposed, and not queued");

		framesync.push_back(std::byte{0});
		Check_Error(
			NetPacket::Decode_Event_Packet(framesync, encoding, Sender),
			NetPacket::DecodeError::FRAMESYNC_NOT_ALONE,
			"FRAMESYNC rejects every trailing byte");
	}

	Bytes nested = Compressed_Packet();
	Add_Compressed_Event(nested, EventClass::FRAMEINFO);
	Check_Error(
		NetPacket::Decode_Event_Packet(nested, NetPacket::Encoding::COMPRESSED, Sender),
		NetPacket::DecodeError::NESTED_ENVELOPE,
		"a compressed packet rejects a nested envelope");

	Bytes short_uncompressed = Envelope(EventClass::FRAMEINFO);
	Check_Error(
		NetPacket::Decode_Event_Packet(short_uncompressed, NetPacket::Encoding::UNCOMPRESSED, Sender),
		NetPacket::DecodeError::TRUNCATED_ENVELOPE,
		"an uncompressed FRAMEINFO must carry the complete full event");
}


void Test_Frame_Arithmetic(void)
{
	Bytes negative = Compressed_Packet();
	int const negative_frame = -1;
	Write_Value(negative, FrameOffset, negative_frame);
	Check_Error(NetPacket::Decode_Event_Packet(negative, NetPacket::Encoding::COMPRESSED, Sender),
		NetPacket::DecodeError::INVALID_FRAME_ARITHMETIC, "a negative FRAMEINFO frame is rejected transactionally");

	Bytes underflow = Compressed_Packet();
	int const early_frame = 3;
	std::uint8_t const excessive_delay = 4;
	Write_Value(underflow, FrameOffset, early_frame);
	Write_Value(underflow, FrameDelayOffset, excessive_delay);
	Check_Error(NetPacket::Decode_Event_Packet(underflow, NetPacket::Encoding::COMPRESSED, Sender),
		NetPacket::DecodeError::INVALID_FRAME_ARITHMETIC, "a FRAMEINFO delay larger than its frame is rejected");

	Bytes minimum = Envelope(EventClass::FRAMESYNC);
	int const minimum_frame = (std::numeric_limits<int>::min)();
	Write_Value(minimum, FrameOffset, minimum_frame);
	Check_Error(NetPacket::Decode_Event_Packet(minimum, NetPacket::Encoding::UNCOMPRESSED, Sender),
		NetPacket::DecodeError::INVALID_FRAME_ARITHMETIC, "the minimum signed FRAMESYNC frame cannot overflow subtraction");

	Check(NetPacket::Compute_Reported_Frame(4, 4) == 0, "a delay equal to its frame reports frame zero");
	Check(!NetPacket::Compute_Reported_Frame(3, 4), "checked sender-frame subtraction rejects underflow");
	Check(NetPacket::Compute_Reported_Frame(350, 0, 100, 250) == 350, "the maximum 250-frame sender lead is accepted");
	Check(!NetPacket::Compute_Reported_Frame(351, 0, 100, 250), "an excessive future sender frame is rejected");
	Check(NetPacket::Compute_Reported_Frame((std::numeric_limits<int>::max)(), 0,
		(std::numeric_limits<int>::max)(), 250).has_value(), "receiver lead arithmetic remains safe at the signed-frame limit");
}


// A peer sends every send_period frames, some packets with orders, over a link that delays, reorders and loses packets.
// Orders arrive in order, and a packet's count leaves out the orders of its own frame. No frame may run before every
// order for it is here.
struct MissingOrderRun
{
	bool Safe = true;
	int Waits = 0;        // ticks in which the next frame could not run
	int OldWaits = 0;     // the same for a game that stops for every missing order
};


MissingOrderRun Run_Missing_Orders(unsigned int seed, int max_ahead, int send_period, int delay, int jitter, unsigned int loss_percent)
{
	struct Packet {int Arrives; int Frame; std::uint16_t Count; int Orders;};
	constexpr int TICKS = 1200;

	std::minstd_rand random(seed);
	auto const chance = [&](unsigned int percent) {return(random() % 100 < percent);};
	auto const trip = [&] {return(delay + static_cast<int>(random() % static_cast<unsigned int>(2 * jitter + 1)) - jitter);};
	std::vector<Packet> packets;
	std::vector<int> order_frames;
	int in_order = 0;
	for (int frame = 0; frame < TICKS + max_ahead; frame += send_period) {
		// A full packet is followed by a second one for the same frame.
		int const parts = chance(20) ? 2 : 1;
		std::uint16_t const count = static_cast<std::uint16_t>(order_frames.size());
		for (int part = 0; part < parts; part++) {
			int const orders = chance(40) ? 1 + static_cast<int>(random() % 3) : 0;
			int arrives = frame + trip();
			bool lost = chance(loss_percent);
			order_frames.insert(order_frames.end(), static_cast<std::size_t>(orders), frame);
			if (orders > 0) {
				for (int copy = 1; lost; copy++) {
					arrives = frame + copy * 3 + trip();
					lost = chance(loss_percent);
				}
				in_order = arrives = std::max(arrives, in_order);
			} else if (lost) {
				continue;
			}
			packets.push_back(Packet{arrives, frame, count, orders});
		}
	}
	std::stable_sort(packets.begin(), packets.end(), [](Packet const & a, Packet const & b) {return(a.Arrives < b.Arrives);});

	MissingOrderRun result;
	for (bool old_rule : {false, true}) {
		NetSemantic::PeerProgress peer{0, 0, 0, 0};
		int game_frame = 0;
		int waits = 0;
		std::size_t next = 0;
		for (int tick = 0; tick < TICKS; tick++) {
			for (; next < packets.size() && packets[next].Arrives <= tick; next++) {
				Packet const & packet = packets[next];
				peer.LatestFrame = std::max(peer.LatestFrame, packet.Frame);
				peer.OrdersSent = NetSemantic::Total_Orders_Sent(peer.OrdersSent, packet.Count);
				peer.OrdersReceived += static_cast<std::uint32_t>(packet.Orders);
				peer.CompleteFrame = NetSemantic::Complete_Frame(peer, packet.Frame, packet.Count);
			}
			bool const runs = NetSemantic::Frame_Can_Run(game_frame, old_rule ? peer.LatestFrame : peer.CompleteFrame, max_ahead)
				&& (!old_rule || peer.OrdersReceived >= peer.OrdersSent);
			if (!runs) {
				waits++;
				continue;
			}
			// An order sent on frame F runs on frame F plus the look-ahead.
			if (peer.OrdersReceived < order_frames.size() && order_frames[peer.OrdersReceived] + max_ahead <= game_frame) {
				result.Safe = false;
			}
			game_frame++;
		}
		(old_rule ? result.OldWaits : result.Waits) = waits;
	}
	return(result);
}


void Test_Missing_Orders(void)
{
	bool safe = true;
	bool never_longer = true;
	int waits = 0;
	int old_waits = 0;
	for (unsigned int seed = 1; seed <= 2000; seed++) {
		int const send_period = 1 + static_cast<int>(seed % 10);
		int const max_ahead = send_period * (3 + static_cast<int>(seed / 10 % 4));
		MissingOrderRun const run = Run_Missing_Orders(seed, max_ahead, send_period, 6 + static_cast<int>(seed % 5), static_cast<int>(seed % 7), seed % 31);
		safe = safe && run.Safe;
		never_longer = never_longer && run.Waits <= run.OldWaits;
		waits += run.Waits;
		old_waits += run.OldWaits;
	}
	Check(safe, "missing orders: no frame runs before its orders are here, on 2000 links");
	Check(never_longer && waits < old_waits, "missing orders: the game never waits longer than when it stops at once");

	// The look-ahead of 15 frames covers a trip of 6 frames plus 5 of jitter, so nothing is due before it arrives.
	MissingOrderRun const jittery = Run_Missing_Orders(1, 15, 3, 6, 5, 0);
	Check(jittery.Waits == 0 && jittery.OldWaits > 0, "missing orders: reordered packets inside the look-ahead cost no wait");
}


void Test_Event_Semantics(void)
{
	Check(NetSemantic::Total_Orders_Sent(10, 12) == 12 && NetSemantic::Total_Orders_Sent(12, 12) == 12, "order count: a newer packet raises the total");
	Check(NetSemantic::Total_Orders_Sent(12, 10) == 12, "order count: an older packet does not lower the total");
	Check(NetSemantic::Total_Orders_Sent(65534, 3) == 65539, "order count: the total goes on when the 16-bit count starts again");
	Check(NetSemantic::Total_Orders_Sent(65539, 65534) == 65539, "order count: a late packet from before the wrap does not count again");
	Check(NetSemantic::Total_Orders_Sent(131070, 1) == 131073, "order count: the second wrap counts like the first");
	Check(NetSemantic::Complete_Frame({33, 27, 5, 5}, 30, 5) == 33, "missing orders: with every order here the latest frame is complete");
	Check(NetSemantic::Complete_Frame({33, 27, 6, 5}, 33, 6) == 27, "missing orders: a missing order keeps the last complete frame");
	Check(NetSemantic::Complete_Frame({33, 27, 6, 5}, 30, 5) == 30, "missing orders: a packet whose count is here completes its frame");
	Check(NetSemantic::Complete_Frame({33, 27, 65538, 65537}, 30, 65535) == 30, "missing orders: the 16-bit count can start again in between");
	Check(NetSemantic::Frame_Can_Run(41, 27, 15) && !NetSemantic::Frame_Can_Run(42, 27, 15), "missing orders: the game stops before the frame an order can run on");
	Test_Missing_Orders();
	Check(NetSemantic::Index_Is_Valid(0, 1), "index validation accepts the first collection entry");
	Check(!NetSemantic::Index_Is_Valid(-1, 1), "index validation rejects a negative entry");
	Check(!NetSemantic::Index_Is_Valid(1, 1), "index validation rejects the one-past entry");
	Check(NetSemantic::Subject_Owner_Is_Valid(3, 3), "a synchronized subject may be controlled by its owner");
	Check(!NetSemantic::Subject_Owner_Is_Valid(3, 4), "a synchronized subject rejects another player's identity");
	Check(NetSemantic::Is_Voted_Out(1, 2) && NetSemantic::Is_Voted_Out(2, 3) && !NetSemantic::Is_Voted_Out(1, 3), "a player is out when all the others vote for it");
	Check(!NetSemantic::Is_Voted_Out(0, 1) && !NetSemantic::Is_Voted_Out(1, 1), "the last player left cannot be voted out");
	Check(NetSemantic::Game_Speed_Is_Valid(0) && NetSemantic::Game_Speed_Is_Valid(6), "game-speed validation accepts both legal edges");
	Check(!NetSemantic::Game_Speed_Is_Valid(-1) && !NetSemantic::Game_Speed_Is_Valid(7), "game-speed validation rejects both outside edges");
	Check(NetSemantic::SPEED_SETTING_COUNT == 7, "the game controls offer seven game speeds, 0 to 6");
	Check(NetSemantic::Clamp_Game_Speed(0) == 0 && NetSemantic::Clamp_Game_Speed(3) == 3 && NetSemantic::Clamp_Game_Speed(6) == 6
		&& NetSemantic::Clamp_Game_Speed(7) == 7,
		"a settings-file game speed from 0 to 7 is kept, 7 included as gamemd allows");
	Check(NetSemantic::Clamp_Game_Speed(-1) == 0 && NetSemantic::Clamp_Game_Speed(-50) == 0
		&& NetSemantic::Clamp_Game_Speed(8) == 7 && NetSemantic::Clamp_Game_Speed(99) == 7,
		"a settings-file game speed outside 0 to 7 is held to the nearest end");
	Check(!NetSemantic::Game_Speed_Is_Valid(NetSemantic::Clamp_Game_Speed(99)),
		"a network order still refuses speed 7, which only the settings file allows");
	Check(NetSemantic::Latency_Fudge_Is_Valid(0) && NetSemantic::Latency_Fudge_Is_Valid(3), "latency-margin validation accepts both legal edges");
	Check(!NetSemantic::Latency_Fudge_Is_Valid(-1) && !NetSemantic::Latency_Fudge_Is_Valid(4), "latency-margin validation rejects both outside edges");
	Check(NetSemantic::Animation_Type_Is_Valid(-1, -1, 5) && NetSemantic::Animation_Type_Is_Valid(4, -1, 5),
		"animation validation accepts its sentinel and last entry");
	Check(!NetSemantic::Animation_Type_Is_Valid(5, -1, 5), "animation validation rejects its one-past entry");
	Check(NetSemantic::Animation_Owner_Is_Valid(-1, -1, 5) && NetSemantic::Animation_Owner_Is_Valid(4, -1, 5),
		"animation-owner validation accepts its sentinel and last entry");
	Check(!NetSemantic::Animation_Owner_Is_Valid(5, -1, 5), "animation-owner validation rejects its one-past entry");
	Check(NetSemantic::Mission_Is_Valid(-1, -1, 25) && NetSemantic::Mission_Is_Valid(24, -1, 25),
		"mission validation accepts its sentinel and last entry");
	Check(!NetSemantic::Mission_Is_Valid(25, -1, 25) && !NetSemantic::Mission_Is_Valid(-2, -1, 25),
		"mission validation rejects its one-past entry and other negatives");
	Check(NetSemantic::Timing_Authority_Is_Valid(2, 2), "the resolved master may send timing events");
	Check(!NetSemantic::Timing_Authority_Is_Valid(3, 2), "a guest may not send timing events");
	Check(NetSemantic::Response_Time_Is_Valid(2, 2, 0, false), "legacy response time accepts its minimum");
	Check(NetSemantic::Response_Time_Is_Valid(255, 2, 0, false), "legacy response time preserves its byte range");
	Check(NetSemantic::Response_Time_Is_Valid(6, 2, 3, true), "compressed response time accepts two aligned periods");
	Check(!NetSemantic::Response_Time_Is_Valid(3, 2, 3, true), "compressed response time rejects one period");
	Check(!NetSemantic::Response_Time_Is_Valid(7, 2, 3, true), "compressed response time rejects misalignment");
	Check(!NetSemantic::Response_Time_Is_Valid(255, 2, 3, true), "compressed response time enforces the scheduling cap");
	Check(NetSemantic::Timing_Values_Are_Valid(60, 9, 3), "timing values accept a balanced setting");
	Check(!NetSemantic::Timing_Values_Are_Valid(0, 9, 3), "timing values reject zero desired FPS");
	Check(!NetSemantic::Timing_Values_Are_Valid(60, 10, 3), "timing values reject an unaligned horizon");
	Check(!NetSemantic::Timing_Values_Are_Valid(60, 251, 10), "timing values reject a horizon above the cap");
}


Bytes Valid_Compressed_Event(std::uint8_t type)
{
	Bytes packet = Compressed_Packet();
	packet.push_back(static_cast<std::byte>(type));

	if (type == EventClass::MEGAMISSION) {
		packet.push_back(std::byte{1});
	} else if (EventClass::Has_Variable_Payload(type)) {
		std::uint32_t const size = 0;
		Append_Value(packet, size);
	}

	if (!EventClass::Has_Variable_Payload(type)) {
		packet.insert(packet.end(), EventClass::EventLength[type], std::byte{0});
	}
	return(packet);
}


void Test_Full_Compressed_Table(void)
{
	for (int index = 0; index < EventClass::LAST_EVENT; index++) {
		std::uint8_t const type = static_cast<std::uint8_t>(index);
		if (type == EventClass::FRAMEINFO || type == EventClass::FRAMESYNC) {
			continue;
		}

		Bytes packet = Valid_Compressed_Event(type);
		NetPacket::DecodeResult result = NetPacket::Decode_Event_Packet(packet, NetPacket::Encoding::COMPRESSED, Sender);

		char label[96];
		std::snprintf(label, sizeof(label), "compressed event %-18s decodes at its exact length", EventClass::EventNames[type]);
		Check(result.Succeeded() && result.Events.size() == 2 && result.Events[1].Event.Type == type, label);

		std::size_t const variable_bytes = type == EventClass::MEGAMISSION ? 1 : 0;
		std::size_t const required = EventClass::EventLength[type] + variable_bytes;
		if (required == 0) {
			continue;
		}

		packet.pop_back();
		NetPacket::DecodeError expected = NetPacket::DecodeError::TRUNCATED_EVENT;
		if (EventClass::Has_Variable_Payload(type)) {
			expected = NetPacket::DecodeError::TRUNCATED_VARIABLE_PAYLOAD;
		} else if (type == EventClass::MEGAMISSION) {
			expected = NetPacket::DecodeError::TRUNCATED_MEGAMISSION;
		}

		std::snprintf(label, sizeof(label), "compressed event %-18s rejects one byte short", EventClass::EventNames[type]);
		Check_Error(NetPacket::Decode_Event_Packet(packet, NetPacket::Encoding::COMPRESSED, Sender), expected, label);
	}

	Bytes response = Compressed_Packet();
	std::byte const delay{42};
	Add_Compressed_Event(response, EventClass::RESPONSE_TIME, std::span<std::byte const>(&delay, 1));
	NetPacket::DecodeResult decoded_response = NetPacket::Decode_Event_Packet(response, NetPacket::Encoding::COMPRESSED, Sender);
	Check(decoded_response.Succeeded() && decoded_response.Events.size() == 2
		&& decoded_response.Events[1].Event.Data.FrameInfo.Delay == 42,
		"RESPONSE_TIME materializes its byte at FrameInfo.Delay");

	Bytes report = Compressed_Packet();
	std::uint16_t const average = 17;
	std::uint16_t const worst = 240;
	std::uint16_t const stalled = 350;
	Bytes report_data;
	Append_Value(report_data, average);
	Append_Value(report_data, worst);
	Append_Value(report_data, stalled);
	Add_Compressed_Event(report, EventClass::NETWORK_REPORT, report_data);
	NetPacket::DecodeResult decoded_report = NetPacket::Decode_Event_Packet(report, NetPacket::Encoding::COMPRESSED, Sender);
	Check(decoded_report.Succeeded() && decoded_report.Events.size() == 2
		&& decoded_report.Events[1].Event.Data.NetworkReport.AverageProcessMilliseconds == average
		&& decoded_report.Events[1].Event.Data.NetworkReport.WorstRoundTripMilliseconds == worst
		&& decoded_report.Events[1].Event.Data.NetworkReport.StallMilliseconds == stalled,
		"NETWORK_REPORT preserves all three millisecond fields");
}


void Test_Mega_Mission(void)
{
	std::size_t const data_size = EventClass::EventLength[EventClass::MEGAMISSION];
	Bytes mission(data_size, std::byte{0});
	std::array<int, 2> const whom1{1, 101};
	std::array<int, 2> const whom2{2, 202};
	std::array<int, 2> const whom3{3, 303};
	std::memcpy(mission.data(), whom1.data(), sizeof(whom1));
	std::uint32_t const marker = 0xA1B2C3D4;
	std::memcpy(mission.data() + MegaWhomSize, &marker, sizeof(marker));

	Bytes packet = Compressed_Packet();
	packet.push_back(static_cast<std::byte>(EventClass::MEGAMISSION));
	packet.push_back(std::byte{3});
	Append_Bytes(packet, mission);
	Append_Value(packet, whom2);
	Append_Value(packet, whom3);

	NetPacket::DecodeResult result = NetPacket::Decode_Event_Packet(packet, NetPacket::Encoding::COMPRESSED, Sender);
	Check(result.Succeeded() && result.Events.size() == 4, "a three-unit MEGAMISSION expands to three events");
	if (result.Succeeded() && result.Events.size() == 4) {
		Check(std::memcmp(&result.Events[1].Event.Data.MegaMission.Whom, whom1.data(), sizeof(whom1)) == 0,
			"the first MEGAMISSION keeps its full record");
		Check(std::memcmp(&result.Events[2].Event.Data.MegaMission.Whom, whom2.data(), sizeof(whom2)) == 0,
			"the second MEGAMISSION substitutes its Whom field");
		Check(std::memcmp(&result.Events[3].Event.Data.MegaMission.Whom, whom3.data(), sizeof(whom3)) == 0,
			"the third MEGAMISSION substitutes its Whom field");
		Check(std::memcmp(
				reinterpret_cast<std::byte const *>(&result.Events[2].Event.Data.MegaMission) + MegaWhomSize,
				mission.data() + MegaWhomSize,
				mission.size() - MegaWhomSize) == 0,
			"repeated MEGAMISSION events inherit mission, target, and destination");
	}

	Bytes zero = Compressed_Packet();
	zero.push_back(static_cast<std::byte>(EventClass::MEGAMISSION));
	zero.push_back(std::byte{0});
	zero.insert(zero.end(), data_size, std::byte{0});
	Check_Error(
		NetPacket::Decode_Event_Packet(zero, NetPacket::Encoding::COMPRESSED, Sender),
		NetPacket::DecodeError::ZERO_MEGAMISSION_COUNT,
		"a zero MEGAMISSION count is rejected");

	packet.pop_back();
	Check_Error(
		NetPacket::Decode_Event_Packet(packet, NetPacket::Encoding::COMPRESSED, Sender),
		NetPacket::DecodeError::TRUNCATED_MEGAMISSION,
		"a truncated repeated MEGAMISSION rejects the whole packet");
}


void Check_Add_Player(NetPacket::DecodeResult const & result, char const * what)
{
	bool valid = result.Succeeded() && result.Events.size() == 2;
	if (valid) {
		NetPacket::DecodedEvent const & event = result.Events[1];
		valid = event.Event.Type == EventClass::ADDPLAYER
			&& event.Event.Data.Variable.Size == 3
			&& event.VariablePayload.size() == 3
			&& event.Event.Data.Variable.Pointer == event.VariablePayload.data()
			&& std::to_integer<int>(event.VariablePayload[0]) == 0x11
			&& std::to_integer<int>(event.VariablePayload[2]) == 0x33;
	}
	Check(valid, what);
}


void Test_Add_Player(void)
{
	Bytes payload{std::byte{0x11}, std::byte{0x22}, std::byte{0x33}};
	Bytes compressed = Compressed_Packet();
	compressed.push_back(static_cast<std::byte>(EventClass::ADDPLAYER));
	std::uint32_t const size = static_cast<std::uint32_t>(payload.size());
	Append_Value(compressed, size);
	Append_Bytes(compressed, payload);

	NetPacket::DecodeResult result = NetPacket::Decode_Event_Packet(compressed, NetPacket::Encoding::COMPRESSED, Sender);
	Check_Add_Player(result, "compressed ADDPLAYER owns and binds its variable data");

	NetPacket::DecodeResult copied = result;
	Check_Add_Player(copied, "copying a decoded packet rebinds ADDPLAYER to the copied bytes");
	Check(copied.Events.size() == 2 && result.Events.size() == 2
		&& copied.Events[1].Event.Data.Variable.Pointer != result.Events[1].Event.Data.Variable.Pointer,
		"copied ADDPLAYER data does not point into the original result");

	Bytes truncated = compressed;
	truncated.pop_back();
	Check_Error(
		NetPacket::Decode_Event_Packet(truncated, NetPacket::Encoding::COMPRESSED, Sender),
		NetPacket::DecodeError::TRUNCATED_VARIABLE_PAYLOAD,
		"compressed ADDPLAYER rejects a payload shorter than its declared size");

	Bytes transactional = Compressed_Packet();
	std::uint32_t const value = 7;
	Bytes value_data;
	Append_Value(value_data, value);
	Add_Compressed_Event(transactional, EventClass::GAMESPEED, value_data);
	transactional.push_back(static_cast<std::byte>(EventClass::ADDPLAYER));
	Append_Value(transactional, size);
	transactional.push_back(std::byte{0x11});
	Check_Error(
		NetPacket::Decode_Event_Packet(transactional, NetPacket::Encoding::COMPRESSED, Sender),
		NetPacket::DecodeError::TRUNCATED_VARIABLE_PAYLOAD,
		"a late ADDPLAYER error discards every previously decoded event");

	Bytes uncompressed = Full_Event(EventClass::FRAMEINFO);
	Bytes add = Full_Event(EventClass::ADDPLAYER);
	Write_Value(add, DataOffset + VariableSizeOffset, size);
	Append_Bytes(uncompressed, add);
	Append_Bytes(uncompressed, payload);
	Check_Add_Player(
		NetPacket::Decode_Event_Packet(uncompressed, NetPacket::Encoding::UNCOMPRESSED, Sender),
		"uncompressed ADDPLAYER owns and binds its variable data");

	uncompressed.pop_back();
	Check_Error(
		NetPacket::Decode_Event_Packet(uncompressed, NetPacket::Encoding::UNCOMPRESSED, Sender),
		NetPacket::DecodeError::TRUNCATED_VARIABLE_PAYLOAD,
		"uncompressed ADDPLAYER rejects a truncated owned payload");
}


/*
 * A BEACON_TEXT payload is its slot byte and then its text. It decodes and binds like ADDPLAYER data.
 */
void Test_Beacon_Text(void)
{
	Bytes payload{std::byte{0x02}, std::byte{'h'}, std::byte{'i'}};
	std::uint32_t const size = static_cast<std::uint32_t>(payload.size());

	Bytes compressed = Compressed_Packet();
	compressed.push_back(static_cast<std::byte>(EventClass::BEACON_TEXT));
	Append_Value(compressed, size);
	Append_Bytes(compressed, payload);

	NetPacket::DecodeResult result = NetPacket::Decode_Event_Packet(compressed, NetPacket::Encoding::COMPRESSED, Sender);
	bool valid = result.Succeeded() && result.Events.size() == 2;
	if (valid) {
		NetPacket::DecodedEvent const & event = result.Events[1];
		valid = event.Event.Type == EventClass::BEACON_TEXT
			&& event.Event.Data.Variable.Size == size
			&& event.VariablePayload.size() == size
			&& event.Event.Data.Variable.Pointer == event.VariablePayload.data()
			&& std::to_integer<int>(event.VariablePayload[0]) == 0x02
			&& std::to_integer<int>(event.VariablePayload[2]) == 'i';
	}
	Check(valid, "compressed BEACON_TEXT owns and binds its payload");

	Bytes truncated = compressed;
	truncated.pop_back();
	Check_Error(
		NetPacket::Decode_Event_Packet(truncated, NetPacket::Encoding::COMPRESSED, Sender),
		NetPacket::DecodeError::TRUNCATED_VARIABLE_PAYLOAD,
		"compressed BEACON_TEXT rejects a payload shorter than its declared size");

	Bytes uncompressed = Full_Event(EventClass::FRAMEINFO);
	Bytes text = Full_Event(EventClass::BEACON_TEXT);
	Write_Value(text, DataOffset + VariableSizeOffset, size);
	Append_Bytes(uncompressed, text);
	Append_Bytes(uncompressed, payload);
	NetPacket::DecodeResult uncompressed_result = NetPacket::Decode_Event_Packet(uncompressed, NetPacket::Encoding::UNCOMPRESSED, Sender);
	Check(uncompressed_result.Succeeded() && uncompressed_result.Events.size() == 2
		&& uncompressed_result.Events[1].Event.Type == EventClass::BEACON_TEXT
		&& uncompressed_result.Events[1].VariablePayload.size() == size,
		"uncompressed BEACON_TEXT owns and binds its payload");
}


void Test_Uncompressed(void)
{
	Bytes packet = Full_Event(EventClass::FRAMEINFO);
	Bytes speed = Full_Event(EventClass::GAMESPEED, Sender, Frame + 6);
	int const value = 5;
	Write_Value(speed, DataOffset, value);
	Append_Bytes(packet, speed);

	NetPacket::DecodeResult result = NetPacket::Decode_Event_Packet(packet, NetPacket::Encoding::UNCOMPRESSED, Sender);
	Check(result.Succeeded() && result.Events.size() == 2, "two complete uncompressed events decode transactionally");
	if (result.Succeeded() && result.Events.size() == 2) {
		Check(result.Events[1].Event.Frame == Frame + 6 && result.Events[1].Event.Data.General.Value == value,
			"an uncompressed event keeps its own common and data fields");
		Check(!result.Events[1].Event.IsExecuted, "received events are always materialized unexecuted");
	}

	Bytes wrong_sender = Full_Event(EventClass::FRAMEINFO);
	Append_Bytes(wrong_sender, Full_Event(EventClass::GAMESPEED, Sender + 1));
	Check_Error(
		NetPacket::Decode_Event_Packet(wrong_sender, NetPacket::Encoding::UNCOMPRESSED, Sender),
		NetPacket::DecodeError::SENDER_MISMATCH,
		"every uncompressed event is bound to the demultiplexer sender");

	Bytes nested = Full_Event(EventClass::FRAMEINFO);
	Append_Bytes(nested, Full_Event(EventClass::FRAMEINFO));
	Check_Error(
		NetPacket::Decode_Event_Packet(nested, NetPacket::Encoding::UNCOMPRESSED, Sender),
		NetPacket::DecodeError::NESTED_ENVELOPE,
		"an uncompressed packet rejects a nested envelope");

	Bytes unknown = Full_Event(EventClass::FRAMEINFO);
	Append_Bytes(unknown, Full_Event(0xFF));
	Check_Error(
		NetPacket::Decode_Event_Packet(unknown, NetPacket::Encoding::UNCOMPRESSED, Sender),
		NetPacket::DecodeError::INVALID_EVENT_TYPE,
		"an uncompressed unknown type is rejected before table lookup");

	Bytes trailing = packet;
	trailing.push_back(std::byte{0});
	Check_Error(
		NetPacket::Decode_Event_Packet(trailing, NetPacket::Encoding::UNCOMPRESSED, Sender),
		NetPacket::DecodeError::TRAILING_BYTES,
		"an uncompressed packet rejects a trailing partial record");
}


Bytes Datagram(Bytes const & payload)
{
	Bytes datagram;
	std::uint32_t const crc = NetAdmission::Calculate_Datagram_CRC(payload);
	Append_Value(datagram, crc);
	Append_Bytes(datagram, payload);
	return(datagram);
}


Bytes Connection_Packet(std::size_t header_size, std::uint8_t code, std::size_t payload_size)
{
	Bytes packet(header_size + payload_size, std::byte{0});
	std::uint16_t const magic = 0xCAFE;
	std::uint32_t const packet_id = 0x12345678;
	Write_Value(packet, 0, magic);
	Write_Value(packet, sizeof(magic), code);
	Write_Value(packet, sizeof(magic) + sizeof(code), packet_id);
	return(packet);
}


void Check_Admission_Error(NetAdmission::Error actual, NetAdmission::Error expected, char const * what)
{
	Check(actual == expected, what);
	if (actual != expected) {
		std::printf("    got %s\n", NetAdmission::Error_Name(actual));
	}
}


void Test_Datagram_Admission(void)
{
	for (std::size_t size = 0; size <= sizeof(std::uint32_t); size++) {
		Bytes short_datagram(size, std::byte{0});
		Check_Admission_Error(NetAdmission::Admit_Datagram(short_datagram).ErrorCode,
			NetAdmission::Error::DATAGRAM_TOO_SHORT,
			"every CRC-only or shorter datagram is rejected");
	}

	for (std::size_t payload_size : {1u, 2u, 3u, 4u, 5u, 767u, 768u}) {
		Bytes payload(payload_size, std::byte{0x5A});
		NetAdmission::DatagramResult const admission = NetAdmission::Admit_Datagram(Datagram(payload));
		Check(admission.Succeeded() && admission.Payload.size() == payload_size,
			"every legal datagram word/capacity boundary is accepted intact");
	}

	Bytes oversized_payload(NetAdmission::DATAGRAM_PAYLOAD_CAPACITY + 1, std::byte{0x33});
	Check_Admission_Error(NetAdmission::Admit_Datagram(Datagram(oversized_payload)).ErrorCode,
		NetAdmission::Error::DATAGRAM_TOO_LARGE,
		"a 769-byte transport payload is rejected rather than truncated");

	Bytes damaged = Datagram(Bytes{std::byte{1}, std::byte{2}, std::byte{3}});
	damaged.back() ^= std::byte{0x80};
	Check_Admission_Error(NetAdmission::Admit_Datagram(damaged).ErrorCode,
		NetAdmission::Error::BAD_CRC, "a damaged transport payload fails CRC admission");

	Bytes aligned = Datagram(Bytes{std::byte{9}, std::byte{8}, std::byte{7}, std::byte{6}});
	Bytes unaligned(1, std::byte{0});
	Append_Bytes(unaligned, aligned);
	NetAdmission::DatagramResult const admitted_unaligned = NetAdmission::Admit_Datagram(
		std::span<std::byte const>(unaligned).subspan(1));
	Check(admitted_unaligned.Succeeded() && admitted_unaligned.Payload.size() == 4,
		"an unaligned datagram is decoded with copied packed reads");
}


void Test_Connection_Admission(void)
{
	for (std::size_t size = 0; size < NetAdmission::PRIVATE_HEADER_SIZE; size++) {
		Bytes packet(size, std::byte{0});
		Check_Admission_Error(NetAdmission::Admit_Connection_Packet(
			packet, NetAdmission::PRIVATE_HEADER_SIZE, 64).ErrorCode,
			NetAdmission::Error::HEADER_TOO_SHORT,
			"every incomplete seven-byte private header is rejected");
	}
	for (std::size_t size = 0; size < NetAdmission::GLOBAL_HEADER_SIZE; size++) {
		Bytes packet(size, std::byte{0});
		Check_Admission_Error(NetAdmission::Admit_Connection_Packet(
			packet, NetAdmission::GLOBAL_HEADER_SIZE, 64).ErrorCode,
			NetAdmission::Error::HEADER_TOO_SHORT,
			"every incomplete nine-byte global header is rejected");
	}

	for (std::size_t header_size : {NetAdmission::PRIVATE_HEADER_SIZE, NetAdmission::GLOBAL_HEADER_SIZE}) {
		Bytes ack = Connection_Packet(header_size,
			static_cast<std::uint8_t>(NetAdmission::PacketCode::ACK), 0);
		NetAdmission::ConnectionResult admitted = NetAdmission::Admit_Connection_Packet(ack, header_size, ack.size());
		Check(admitted.Succeeded() && admitted.Magic == 0xCAFE
			&& admitted.PacketID == 0x12345678 && admitted.Payload.empty(),
			"an exact private/global ACK header is admitted and decoded");

		ack.push_back(std::byte{0});
		Check_Admission_Error(NetAdmission::Admit_Connection_Packet(ack, header_size, ack.size()).ErrorCode,
			NetAdmission::Error::INVALID_PACKET_LENGTH,
			"an ACK with application bytes is rejected");

		Bytes empty_data = Connection_Packet(header_size,
			static_cast<std::uint8_t>(NetAdmission::PacketCode::DATA_ACK), 0);
		Check_Admission_Error(NetAdmission::Admit_Connection_Packet(
			empty_data, header_size, empty_data.size()).ErrorCode,
			NetAdmission::Error::INVALID_PACKET_LENGTH,
			"a data header without application payload is rejected");

		Bytes data = Connection_Packet(header_size,
			static_cast<std::uint8_t>(NetAdmission::PacketCode::DATA_NOACK), 1);
		admitted = NetAdmission::Admit_Connection_Packet(data, header_size, data.size());
		Check(admitted.Succeeded() && admitted.Payload.size() == 1,
			"the minimum one-byte application payload is accepted");
		Check_Admission_Error(NetAdmission::Validate_Destination(admitted.Payload, 0),
			NetAdmission::Error::DESTINATION_TOO_SMALL,
			"a destination overflow is rejected before copying");
		Check_Admission_Error(NetAdmission::Validate_Destination(admitted.Payload, 1),
			NetAdmission::Error::NONE,
			"an exact-capacity destination accepts the payload");

		Check_Admission_Error(NetAdmission::Admit_Connection_Packet(
			data, header_size, data.size() - 1).ErrorCode,
			NetAdmission::Error::PACKET_TOO_LARGE,
			"a message above its connection capacity is rejected");
	}

	Bytes invalid_code = Connection_Packet(NetAdmission::PRIVATE_HEADER_SIZE,
		static_cast<std::uint8_t>(NetAdmission::PacketCode::COUNT), 1);
	Check_Admission_Error(NetAdmission::Admit_Connection_Packet(
		invalid_code, NetAdmission::PRIVATE_HEADER_SIZE, invalid_code.size()).ErrorCode,
		NetAdmission::Error::INVALID_PACKET_CODE,
		"a packet code outside DATA/ACK is rejected");

	Bytes aligned = Connection_Packet(NetAdmission::PRIVATE_HEADER_SIZE,
		static_cast<std::uint8_t>(NetAdmission::PacketCode::DATA_ACK), 1);
	Bytes unaligned(1, std::byte{0});
	Append_Bytes(unaligned, aligned);
	NetAdmission::ConnectionResult const admitted_unaligned = NetAdmission::Admit_Connection_Packet(
		std::span<std::byte const>(unaligned).subspan(1), NetAdmission::PRIVATE_HEADER_SIZE, aligned.size());
	Check(admitted_unaligned.Succeeded() && admitted_unaligned.PacketID == 0x12345678,
		"an unaligned reliable-message header is decoded with memcpy");
}


GlobalPacketType Global_Packet(NetCommandType command)
{
	GlobalPacketType packet = {};
	packet.Command = command;
	packet.Name[0] = '\0';
	packet.Message.Buf[0] = '\0';
	return(packet);
}


NetGlobal::ValidationContext Member_Context(void)
{
	NetGlobal::ValidationContext context;
	context.SenderIsMember = true;
	context.SenderPlayerID = 2;
	context.SenderPlayerColor = 3;
	context.ActivePlayers[2] = true;
	context.ActivePlayers[5] = true;
	return(context);
}


void Check_Global_Error(
	GlobalPacketType const & packet,
	std::size_t length,
	NetGlobal::ValidationContext const & context,
	NetGlobal::DecodeError expected,
	char const * what)
{
	NetGlobal::DecodeError const actual = NetGlobal::Validate_In_Game_Packet(packet, length, context);
	Check(actual == expected, what);
	if (actual != expected) {
		std::printf("    got %s\n", NetGlobal::Error_Name(actual));
	}
}


void Test_Global_Packets(void)
{
	constexpr std::size_t packet_size = sizeof(GlobalPacketType);
	NetGlobal::ValidationContext member = Member_Context();
	NetGlobal::ValidationContext outsider;
	GlobalPacketType packet = Global_Packet(NET_QUERY_GAME);
	GlobalPacketType poisoned;
	std::memset(&poisoned, 0xA5, sizeof(poisoned));
	NetGlobal::Initialize_Packet(poisoned, NET_PROPOSE_KICK);
	NetCommandType const initialized_command = NET_PROPOSE_KICK;
	std::byte const * initialized_bytes = reinterpret_cast<std::byte const *>(&poisoned);
	std::byte const * command_bytes = reinterpret_cast<std::byte const *>(&initialized_command);
	bool fully_initialized = true;
	for (std::size_t index = 0; index < sizeof(poisoned); index++) {
		std::byte const expected = index < sizeof(initialized_command)
			? command_bytes[index] : std::byte{0};
		fully_initialized = fully_initialized && initialized_bytes[index] == expected;
	}

	Check(fully_initialized,
		"global packet initialization overwrites poison across the current packet shape");

	std::array<NetGlobal::Endpoint, 3> endpoints{{{0x01020304, 1000}, {0x01020304, 2000}, {0x01020304, 0}}};
	NetGlobal::EndpointResolution resolution = NetGlobal::Resolve_Sender({0x01020304, 2000}, endpoints);
	Check(resolution.Error == NetGlobal::DecodeError::NONE && resolution.Match == NetGlobal::EndpointMatch::EXACT && resolution.RosterIndex == 1,
		"an exact IP and port selects the matching same-NAT player");
	resolution = NetGlobal::Resolve_Sender({0x01020304, 3000}, endpoints);
	Check(resolution.Error == NetGlobal::DecodeError::NONE && resolution.Match == NetGlobal::EndpointMatch::ZERO_PORT && resolution.RosterIndex == 2,
		"one zero-port roster entry provides the legacy same-IP fallback");
	std::array<NetGlobal::Endpoint, 2> duplicate_exact{{{0x01020304, 1000}, {0x01020304, 1000}}};
	Check(NetGlobal::Resolve_Sender({0x01020304, 1000}, duplicate_exact).Error == NetGlobal::DecodeError::AMBIGUOUS_SENDER,
		"duplicate exact endpoints are rejected as ambiguous");
	std::array<NetGlobal::Endpoint, 2> duplicate_wildcard{{{0x01020304, 0}, {0x01020304, 0}}};
	Check(NetGlobal::Resolve_Sender({0x01020304, 1000}, duplicate_wildcard).Error == NetGlobal::DecodeError::AMBIGUOUS_SENDER,
		"multiple zero-port candidates on one IP are rejected as ambiguous");
	Check(NetGlobal::Resolve_Sender({0x05060708, 1000}, endpoints).Error == NetGlobal::DecodeError::SENDER_NOT_MEMBER,
		"an unknown endpoint remains outside the session roster");
	Check_Global_Error(packet, NetGlobal::Required_Length(&packet, packet_size) - 1, outsider, NetGlobal::DecodeError::INVALID_LENGTH,
		"a global packet one byte short of its command's requirement is rejected before dispatch");
	Check_Global_Error(packet, packet_size + 1, outsider, NetGlobal::DecodeError::INVALID_LENGTH,
		"an oversized global packet is rejected before dispatch");
	Check_Global_Error(packet, packet_size, outsider, NetGlobal::DecodeError::NONE,
		"game discovery remains public during a match");

	packet = Global_Packet(NET_QUERY_PLAYER);
	Check_Global_Error(packet, packet_size, outsider, NetGlobal::DecodeError::NONE,
		"player discovery remains public during a match");
	std::memset(packet.Name, 'x', sizeof(packet.Name));
	Check_Global_Error(packet, packet_size, outsider, NetGlobal::DecodeError::UNTERMINATED_NAME,
		"player discovery requires a terminated game name");

	packet = Global_Packet(NET_ROOM_WORD);
	packet.Room.Word = 2;
	Check(NetGlobal::Send_Length(&packet, packet_size) == offsetof(GlobalPacketType, Room) + sizeof(GlobalPacketType::Room),
		"a word about a LAN room is sent as its header, the room and the word");
	Check_Global_Error(packet, packet_size, outsider, NetGlobal::DecodeError::NONE,
		"a word about a LAN room is heard from anybody during a match");
	for (int word : {0, 5, -1}) {
		packet.Room.Word = word;
		Check_Global_Error(packet, packet_size, outsider, NetGlobal::DecodeError::INVALID_ROOM_WORD,
			"an unknown word about a LAN room is rejected");
	}
	packet.Room.Word = 2;
	std::memset(packet.Name, 'x', sizeof(packet.Name));
	Check_Global_Error(packet, packet_size, outsider, NetGlobal::DecodeError::UNTERMINATED_NAME,
		"a word about a LAN room requires a terminated name");

	for (NetCommandType command : {
		NET_SIGN_OFF, NET_MESSAGE, NET_PROGRESS_REPORT, NET_READY_TO_GO, NET_PROPOSE_KICK, NET_MOVIE_SKIP}) {
		packet = Global_Packet(command);
		packet.Kick.KickeeID = 5;
		Check_Global_Error(packet, packet_size, outsider, NetGlobal::DecodeError::SENDER_NOT_MEMBER,
			"session-control commands reject a source outside Session.Players");
	}
	for (NetCommandType command : {NET_SIGN_OFF, NET_READY_TO_GO, NET_MOVIE_SKIP}) {
		packet = Global_Packet(command);
		Check_Global_Error(packet, packet_size, member, NetGlobal::DecodeError::NONE,
			"sign-off, ready and movie commands accept a matched session member");
	}

	packet = Global_Packet(static_cast<NetCommandType>(999));
	Check_Global_Error(packet, packet_size, member, NetGlobal::DecodeError::INVALID_COMMAND,
		"the in-game callback rejects commands outside its explicit allowlist");

	packet = Global_Packet(NET_MESSAGE);
	std::memset(packet.Name, 'n', sizeof(packet.Name));
	Check_Global_Error(packet, packet_size, member, NetGlobal::DecodeError::UNTERMINATED_NAME,
		"chat rejects an unterminated claimed name before ignoring it");
	packet = Global_Packet(NET_MESSAGE);
	std::memset(packet.Message.Buf, 'm', sizeof(packet.Message.Buf));
	Check_Global_Error(packet, packet_size, member, NetGlobal::DecodeError::UNTERMINATED_MESSAGE,
		"chat rejects an unterminated message body");
	packet = Global_Packet(NET_MESSAGE);
	packet.Message.Color = 999;
	Check_Global_Error(packet, packet_size, member, NetGlobal::DecodeError::NONE,
		"chat ignores the wire color in favor of the matched member's color");
	NetGlobal::ValidationContext bad_color = member;
	bad_color.SenderPlayerColor = MAX_MPLAYER_COLORS;
	Check_Global_Error(packet, packet_size, bad_color, NetGlobal::DecodeError::INVALID_COLOR,
		"chat refuses an invalid canonical session color");

	packet = Global_Packet(NET_PROGRESS_REPORT);
	packet.Progress.Percent = -1;
	Check_Global_Error(packet, packet_size, member, NetGlobal::DecodeError::INVALID_PROGRESS,
		"progress rejects a negative percentage");
	packet.Progress.Percent = 101;
	Check_Global_Error(packet, packet_size, member, NetGlobal::DecodeError::INVALID_PROGRESS,
		"progress rejects a percentage above 100");
	packet.Progress.Percent = 100;
	Check_Global_Error(packet, packet_size, member, NetGlobal::DecodeError::NONE,
		"progress preserves the legal 100-percent edge");

	packet = Global_Packet(NET_PROPOSE_KICK);
	packet.Kick.KickerID = UINT32_MAX;
	packet.Kick.KickeeID = 5;
	Check_Global_Error(packet, packet_size, member, NetGlobal::DecodeError::NONE,
		"kick validation ignores the claimed voter and uses the matched member");
	packet.Kick.KickeeID = 2;
	Check_Global_Error(packet, packet_size, member, NetGlobal::DecodeError::SELF_KICK,
		"a member cannot vote to kick itself");
	packet.Kick.KickeeID = 7;
	Check_Global_Error(packet, packet_size, member, NetGlobal::DecodeError::INVALID_KICK_PLAYER,
		"a kick target must be a current session member");

	Check(sizeof(GlobalPacketType) == 999, "the largest global packet fills the tunnel datagram limit");
	Check(offsetof(GlobalPacketType, PlayerInfo.Mods) == offsetof(GlobalPacketType, PlayerInfo.BuildNumber) + sizeof(unsigned int),
		"a join request carries its mods right after the build number");
	Check(offsetof(GlobalPacketType, Reject.Mods) == offsetof(GlobalPacketType, Reject.Why) + sizeof(int),
		"a refusal carries the host's mods right after the reason");

	NetGlobal::ValidationContext master = Member_Context();
	master.MasterPlayerID = 2;
	NetGlobal::ValidationContext guest = Member_Context();
	guest.MasterPlayerID = 5;

	for (NetCommandType command : {NET_HOST_ANNOUNCE, NET_DESYNC_HEARTBEAT, NET_DESYNC_CONTINUE, NET_LOAD_GAME}) {
		packet = Global_Packet(command);
		packet.LoadGame.Slot = 0;
		Check_Global_Error(packet, packet_size, outsider, NetGlobal::DecodeError::SENDER_NOT_MEMBER,
			"the out-of-sync and load commands reject a source outside Session.Players");
	}

	packet = Global_Packet(NET_HOST_ANNOUNCE);
	Check_Global_Error(packet, packet_size, guest, NetGlobal::DecodeError::NONE,
		"any member may announce itself; adoption is judged at dispatch");
	packet = Global_Packet(NET_DESYNC_HEARTBEAT);
	Check_Global_Error(packet, packet_size, guest, NetGlobal::DecodeError::NONE,
		"any member may send a heartbeat");
	Check_Global_Error(packet, offsetof(GlobalPacketType, Heartbeat), guest, NetGlobal::DecodeError::NONE,
		"a heartbeat from Beta 37.1, which names no saves, is accepted");
	packet.Heartbeat.SaveCount = 1;
	Check_Global_Error(packet, offsetof(GlobalPacketType, Heartbeat), guest, NetGlobal::DecodeError::INVALID_LENGTH,
		"a heartbeat that names saves must carry them");
	Check(NetGlobal::Send_Length(&packet, packet_size) == offsetof(GlobalPacketType, Heartbeat) + sizeof(packet.Heartbeat),
		"a heartbeat that names saves is sent with them");

	packet = Global_Packet(NET_DESYNC_CONTINUE);
	Check_Global_Error(packet, packet_size, guest, NetGlobal::DecodeError::SENDER_NOT_MASTER,
		"a continue decision from a member that is not master is refused");
	Check_Global_Error(packet, packet_size, member, NetGlobal::DecodeError::SENDER_NOT_MASTER,
		"a continue decision needs a known master");
	Check_Global_Error(packet, packet_size, master, NetGlobal::DecodeError::NONE,
		"a continue decision from the master passes");

	packet = Global_Packet(NET_LOAD_GAME);
	packet.LoadGame.Slot = 7;
	Check_Global_Error(packet, packet_size, guest, NetGlobal::DecodeError::SENDER_NOT_MASTER,
		"a load request from a member that is not master is refused");
	Check_Global_Error(packet, packet_size, master, NetGlobal::DecodeError::NONE,
		"a load request from the master naming a numbered save passes");
	packet.LoadGame.Slot = MULTIPLAYER_SAVE_SLOTS;
	Check_Global_Error(packet, packet_size, master, NetGlobal::DecodeError::INVALID_SAVE_SLOT,
		"a load request needs a slot the numbered saves can hold");

	packet = Global_Packet(NET_PEER_CHECK);
	Check_Global_Error(packet, packet_size, outsider, NetGlobal::DecodeError::SENDER_NOT_MEMBER,
		"a peer check from a source outside Session.Players is refused");
	Check_Global_Error(packet, packet_size, guest, NetGlobal::DecodeError::NONE,
		"any member may send a peer check");
	std::size_t const beta37_length = offsetof(GlobalPacketType, PeerCheck.Build);
	Check(beta37_length == offsetof(GlobalPacketType, PeerCheck.Switches) + sizeof(unsigned int),
		"the build follows what a Beta 37 peer check carries");
	Check_Global_Error(packet, beta37_length, guest, NetGlobal::DecodeError::NONE,
		"a peer check from Beta 37, which names no build, is accepted");
	std::strcpy(packet.PeerCheck.Build, "abc1234/x64/200;1;Beta 37.1");
	Check(NetGlobal::Required_Length(&packet, packet_size) == offsetof(GlobalPacketType, PeerCheck) + sizeof(packet.PeerCheck),
		"a peer check that names its build is sent in full");
	Check_Global_Error(packet, packet_size, guest, NetGlobal::DecodeError::NONE,
		"a peer check that names its build is accepted");
	std::memset(packet.PeerCheck.Mods, 'x', sizeof(packet.PeerCheck.Mods));
	Check_Global_Error(packet, packet_size, guest, NetGlobal::DecodeError::UNTERMINATED_MODS,
		"a peer check whose mod list has no terminator is refused");

	NetGlobal::RejectionCounters counters;
	NetGlobal::RejectionRecord first = counters.Record(NetGlobal::DecodeError::INVALID_LENGTH);
	NetGlobal::RejectionRecord second = counters.Record(NetGlobal::DecodeError::INVALID_LENGTH);
	NetGlobal::RejectionRecord third = counters.Record(NetGlobal::DecodeError::INVALID_LENGTH);
	NetGlobal::RejectionRecord fourth = counters.Record(NetGlobal::DecodeError::INVALID_LENGTH);
	Check(first.Count == 1 && first.ShouldLog, "the first global rejection is reported");
	Check(second.Count == 2 && second.ShouldLog, "the second global rejection is reported");
	Check(third.Count == 3 && !third.ShouldLog, "non-power-of-two global rejections stay quiet");
	Check(fourth.Count == 4 && fourth.ShouldLog, "power-of-two global rejections are reported");
	Check(counters.Count(NetGlobal::DecodeError::INVALID_LENGTH) == 4,
		"global rejection counters retain a stable per-error total");
	Check(counters.Record(NetGlobal::DecodeError::NONE).Count == 0,
		"successful packets do not enter rejection counters");
}


// A Global Channel datagram carries the CRC (4 bytes), the Global Channel header (9) and, in
// tunnel mode, the tunnel header (4) around the packet. The tunnel server reads at most 1016
// bytes of what the game sends (its 1024-byte buffer less the bridge's 8-byte envelope).
void Test_Global_Wire_Lengths(void)
{
	constexpr std::size_t DATAGRAM_LIMIT = 1016;
	constexpr std::size_t FRAMING = 4 + 9 + 4;
	constexpr std::size_t HEADER = 4 + 64 + 23;

	Check(sizeof(GlobalPacketType) + FRAMING <= DATAGRAM_LIMIT,
		"the largest Global Channel packet fits the tunnel datagram limit");

	GlobalPacketType packet;
	auto required = [&packet](NetCommandType command) {
		std::memset(&packet, 0, sizeof(packet));
		packet.Command = command;
		return(NetGlobal::Required_Length(&packet, sizeof(packet)));
	};

	Check(required(NET_QUERY_GAME) == HEADER, "a header-only command needs the command header");
	constexpr std::size_t PLAIN_GAME = offsetof(GlobalPacketType, GameInfo.Mods);
	Check(required(NET_ANSWER_GAME) == PLAIN_GAME, "a game that names no mods is announced as Beta 37.2 announces it");
	packet.Command = NET_ANSWER_GAME;
	std::strcpy(packet.GameInfo.Mods, "MentalOmega=0123abcd");
	Check(NetGlobal::Required_Length(&packet, sizeof(packet)) == PLAIN_GAME + MOD_SIGNATURE_MAX, "a game that names its mods is announced in full");
	Check(NetGlobal::Validate_Received_Packet(&packet, PLAIN_GAME) == NetGlobal::DecodeError::NONE,
		"a game announced by Beta 37.2 is accepted, whatever lies behind it");
	std::memset(packet.GameInfo.Mods, 'M', sizeof(packet.GameInfo.Mods));
	Check(NetGlobal::Validate_Received_Packet(&packet, sizeof(packet)) == NetGlobal::DecodeError::UNTERMINATED_MODS, "a game whose mods have no end is dropped");
	Check(required(NET_ANSWER_PLAYER) == offsetof(GlobalPacketType, PlayerInfo.CustomColor) + sizeof(unsigned int),
		"NET_ANSWER_PLAYER needs the player info arm up to the build, as Beta 37 sends it");
	Check(required(NET_QUERY_JOIN) == offsetof(GlobalPacketType, PlayerInfo.Build) && required(NET_REJECT_JOIN) == offsetof(GlobalPacketType, Reject.Build),
		"a join request and a refusal that name no build are as short as Beta 37 sends them");
	packet.Command = NET_QUERY_JOIN;
	std::strcpy(packet.PlayerInfo.Build, "abc1234/x64/200;1;Beta 37.1");
	Check(NetGlobal::Required_Length(&packet, sizeof(packet)) == HEADER + sizeof(GlobalPacketType::PlayerInfo),
		"a join request that names its build is sent in full");
	Check(NetGlobal::Validate_Received_Packet(&packet, offsetof(GlobalPacketType, PlayerInfo.Build)) == NetGlobal::DecodeError::NONE,
		"a join request from Beta 37 is accepted, whatever lies behind it");
	Check(required(NET_CHAT_ANNOUNCE) == HEADER + sizeof(GlobalPacketType::Chat),
		"NET_CHAT_ANNOUNCE needs its chat arm");
	Check(required(NET_MESSAGE) == HEADER + sizeof(GlobalPacketType::Message),
		"NET_MESSAGE needs the message arm");
	Check(required(NET_FILE_CHUNK) == sizeof(GlobalPacketType),
		"a file chunk keeps its whole buffer, since it has its own layout");

	// The options text runs through its terminator; the colour and name CRC follow it.
	std::memset(&packet, 0, sizeof(packet));
	packet.Command = NET_PUB_GAMEOPT;
	std::strcpy(packet.Options.Buf, "abc");
	std::size_t const short_options = HEADER + 4 + 8;
	Check(NetGlobal::Required_Length(&packet, sizeof(packet)) == short_options,
		"options need the text through its terminator and then the colour and CRC");
	Check(NetGlobal::Send_Length(&packet, sizeof(packet)) == short_options,
		"options are sent only as far as those fields");

	std::memset(packet.Options.Buf, 'x', sizeof(packet.Options.Buf));
	Check(NetGlobal::Send_Length(&packet, sizeof(packet)) == sizeof(packet),
		"options text with no terminator is sent whole");

	std::memset(&packet, 0, sizeof(packet));
	packet.Command = NET_PRIV_GAMEOPT;
	std::memset(packet.Options.Buf, 'x', MAX_GAMEOPT_LENGTH - 1);
	Check(NetGlobal::Send_Length(&packet, sizeof(packet)) == sizeof(packet),
		"options text of the largest size needs the whole packet");

	// A start carries the host's network choices only when it chose some; a start with none is the short packet.
	std::memset(&packet, 0, sizeof(packet));
	packet.Command = NET_GO;
	packet.ResponseTime.OneWay = 40;
	Check(NetGlobal::Send_Length(&packet, sizeof(packet)) == HEADER + sizeof(int),
		"a start with no network choices is the short packet");
	packet.ResponseTime.Options = 0x80000604u;
	Check(NetGlobal::Send_Length(&packet, sizeof(packet)) == HEADER + sizeof(int) + sizeof(unsigned int),
		"a start with network choices carries them");
	packet.ResponseTime.Options = 0;
	packet.ResponseTime.AutosaveFrames = 36000;
	Check(NetGlobal::Send_Length(&packet, sizeof(packet)) == HEADER + sizeof(GlobalPacketType::ResponseTime),
		"a start with timed saves carries their interval");
	packet.ResponseTime.AutosaveFrames = 0;
	packet.ResponseTime.RoomID = 77;
	Check(NetGlobal::Send_Length(&packet, sizeof(packet)) == HEADER + sizeof(GlobalPacketType::ResponseTime),
		"a start from a room carries its number");
	Check(NetGlobal::Required_Length(&packet, HEADER + sizeof(int)) == HEADER + sizeof(int),
		"a short start is not read past its end");

	// A caller that asks for less than the requirement keeps what it asked for.
	std::memset(&packet, 0, sizeof(packet));
	packet.Command = NET_QUERY_GAME;
	Check(NetGlobal::Send_Length(&packet, 455) == HEADER,
		"a header-only command is trimmed from the 455 bytes the older call sites passed");
	Check(NetGlobal::Send_Length(&packet, 40) == 40,
		"a buffer shorter than the requirement is sent as it is");

	// The in-game receiver accepts any length from the requirement up to the whole packet.
	NetGlobal::ValidationContext context;
	packet.Command = NET_MESSAGE;
	std::size_t const message = HEADER + sizeof(GlobalPacketType::Message);
	Check(NetGlobal::Validate_In_Game_Packet(packet, message - 1, context) == NetGlobal::DecodeError::INVALID_LENGTH,
		"an in-game message one byte short of its requirement is refused");
	Check(NetGlobal::Validate_In_Game_Packet(packet, message, context) != NetGlobal::DecodeError::INVALID_LENGTH,
		"an in-game message of exactly its requirement is accepted for length");
	Check(NetGlobal::Validate_In_Game_Packet(packet, sizeof(packet), context) != NetGlobal::DecodeError::INVALID_LENGTH,
		"an in-game message of the whole packet is accepted for length");
	Check(NetGlobal::Validate_In_Game_Packet(packet, sizeof(packet) + 1, context) == NetGlobal::DecodeError::INVALID_LENGTH,
		"an in-game packet longer than the struct is refused");
}

// Feeds truncated, unterminated and out-of-range Global Channel packets to the receive checks.
void Test_Received_Global_Packets(void)
{
	constexpr std::size_t HeaderSize = sizeof(NetCommandType) + sizeof(GlobalPacketType::Name) + sizeof(GlobalPacketType::Serial);
	constexpr std::size_t WholePacket = sizeof(GlobalPacketType);

	GlobalPacketType packet;
	NetGlobal::Initialize_Packet(packet, NET_QUERY_GAME);
	std::strcpy(packet.Name, "Alpha");
	Check(NetGlobal::Validate_Received_Packet(&packet, HeaderSize) == NetGlobal::DecodeError::NONE,
		"a query carrying exactly its header is accepted");
	Check(NetGlobal::Validate_Received_Packet(&packet, HeaderSize - 1) == NetGlobal::DecodeError::INVALID_LENGTH,
		"a query cut inside its header is refused");
	Check(NetGlobal::Validate_Received_Packet(&packet, 0) == NetGlobal::DecodeError::INVALID_LENGTH,
		"an empty packet is refused");

	packet.Command = NET_FILE_CHUNK;
	Check(NetGlobal::Validate_Received_Packet(&packet, sizeof(NetCommandType)) == NetGlobal::DecodeError::NONE,
		"a file chunk is left to the transfer checks");
	Check(NetGlobal::Validate_Received_Packet(&packet, sizeof(NetCommandType) - 1) == NetGlobal::DecodeError::INVALID_LENGTH,
		"a packet too short to name its command is refused");

	NetGlobal::Initialize_Packet(packet, NET_MESSAGE);
	std::memset(packet.Name, 'A', sizeof(packet.Name));
	Check(NetGlobal::Validate_Received_Packet(&packet, WholePacket) == NetGlobal::DecodeError::UNTERMINATED_NAME,
		"a name with no terminator inside its field is refused");

	NetGlobal::Initialize_Packet(packet, NET_MESSAGE);
	std::strcpy(packet.Name, "Alpha");
	std::memset(packet.Message.Buf, 'M', sizeof(packet.Message.Buf));
	Check(NetGlobal::Validate_Received_Packet(&packet, WholePacket) == NetGlobal::DecodeError::UNTERMINATED_MESSAGE,
		"a chat line with no terminator is refused");
	std::memset(packet.Message.Buf, 0, sizeof(packet.Message.Buf));
	std::strcpy(packet.Message.Buf, "hello");
	Check(NetGlobal::Validate_Received_Packet(&packet, WholePacket) == NetGlobal::DecodeError::NONE,
		"a terminated chat line is accepted");
	Check(NetGlobal::Validate_Received_Packet(&packet, HeaderSize + sizeof(GlobalPacketType::Message) - 1) == NetGlobal::DecodeError::INVALID_LENGTH,
		"a chat line one byte short of its requirement is refused");

	NetGlobal::Initialize_Packet(packet, NET_QUERY_JOIN);
	std::strcpy(packet.Name, "Alpha");
	packet.PlayerInfo.Color = MAX_MPLAYER_COLORS;
	Check(NetGlobal::Validate_Received_Packet(&packet, WholePacket) == NetGlobal::DecodeError::INVALID_COLOR,
		"a join color one past the last color is refused");
	packet.PlayerInfo.Color = -1;
	Check(NetGlobal::Validate_Received_Packet(&packet, WholePacket) == NetGlobal::DecodeError::INVALID_COLOR,
		"a negative join color is refused");
	packet.PlayerInfo.Color = MAX_MPLAYER_COLORS - 1;
	Check(NetGlobal::Validate_Received_Packet(&packet, WholePacket) == NetGlobal::DecodeError::NONE,
		"the last valid join color is accepted");
	packet.PlayerInfo.CustomColor = Player_Color_Pack(HSVClass(40, 180, 200));
	Check(NetGlobal::Validate_Received_Packet(&packet, WholePacket) == NetGlobal::DecodeError::NONE,
		"a join with a free color is accepted");
	packet.PlayerInfo.CustomColor = 0x00123456;
	Check(NetGlobal::Validate_Received_Packet(&packet, WholePacket) == NetGlobal::DecodeError::INVALID_COLOR,
		"a join free color without the custom flag is refused");
	packet.PlayerInfo.CustomColor = 0;

	NetGlobal::Initialize_Packet(packet, NET_CHAT_ANNOUNCE);
	std::strcpy(packet.Name, "Alpha");
	packet.Chat.Color = MAX_MPLAYER_COLORS;
	Check(NetGlobal::Validate_Received_Packet(&packet, WholePacket) == NetGlobal::DecodeError::INVALID_COLOR,
		"a chat announcement with an out-of-range color is refused");

	NetGlobal::Initialize_Packet(packet, NET_PUB_GAMEOPT);
	std::strcpy(packet.Name, "Alpha");
	std::memset(packet.Options.Buf, 'O', sizeof(packet.Options.Buf));
	Check(NetGlobal::Validate_Received_Packet(&packet, WholePacket) == NetGlobal::DecodeError::UNTERMINATED_OPTIONS,
		"an options text with no terminator in its 900 bytes is refused");
	std::memset(packet.Options.Buf, 0, sizeof(packet.Options.Buf));
	std::strcpy(packet.Options.Buf, "1,2,3");
	std::size_t const options_length = HeaderSize + std::strlen(packet.Options.Buf) + 1 + (sizeof(GlobalPacketType::Options) - MAX_GAMEOPT_LENGTH);
	Check(NetGlobal::Validate_Received_Packet(&packet, options_length) == NetGlobal::DecodeError::NONE,
		"an options packet trimmed to its text and tail is accepted");
	Check(NetGlobal::Validate_Received_Packet(&packet, options_length - 1) == NetGlobal::DecodeError::INVALID_LENGTH,
		"an options packet one byte short of its color and name CRC is refused");
	packet.Options.Color = 9;
	Check(NetGlobal::Validate_Received_Packet(&packet, WholePacket) == NetGlobal::DecodeError::INVALID_COLOR,
		"an options packet with an out-of-range color is refused");
}


// Checks the game options text the way DecodePubGameopt reads it, for a lobby of four house types.
void Test_Gameopt_Text(void)
{
	constexpr std::size_t Capacity = MAX_GAMEOPT_LENGTH;
	constexpr int HouseCount = 4;
	std::vector<char> buffer(Capacity, '\0');

	auto Check_Text = [&](std::string const & text, NetGlobal::DecodeError expected, char const * what) {
		std::fill(buffer.begin(), buffer.end(), '\0');
		std::memcpy(buffer.data(), text.data(), std::min(text.size(), Capacity - 1));
		NetGlobal::DecodeError const got = NetGlobal::Validate_Gameopt_Text(buffer.data(), Capacity, HouseCount);
		Check(got == expected, what);
		if (got != expected) {
			std::printf("    got %s\n", NetGlobal::Error_Name(got));
		}
	};

	std::string const valid = "1,2,3,0,0,1,0,1,0,1,0,7,6,2,1,0,0,6,1,0,Desc,0,1000,SCU01EA.MAP,ABCDEF:Alpha,1,2,-1,-1,";
	Check_Text(valid, NetGlobal::DecodeError::NONE, "a complete options text with one seat is accepted");
	Check_Text("1,2,3,0,0,1,0,1,0,1,0,7,7,2,1,0,0,6,1,0,Desc,0,1000,SCU01EA.MAP,ABCDEF:Alpha,1,2,-1,-1,",
		NetGlobal::DecodeError::INVALID_GAMEOPT, "a game speed above six is refused");
	Check_Text("1,2,3,0,0,1,0,1,0,1,0,7,6,2,1,0,0,7,1,0,Desc,0,1000,SCU01EA.MAP,ABCDEF:Alpha,1,2,-1,-1,",
		NetGlobal::DecodeError::INVALID_GAMEOPT, "the repeated game speed is checked too");
	Check_Text("1,2,3,0,0,1,0,1,0,1,0,7,6,2,3,0,0,6,1,0,Desc,0,1000,SCU01EA.MAP,ABCDEF:Alpha,1,2,-1,-1,",
		NetGlobal::DecodeError::INVALID_GAMEOPT, "a difficulty past the last one is refused");
	Check_Text("1,2,3,0,0,1,0,1,0,1,0,7,6,17,1,0,0,6,1,0,Desc,0,1000,SCU01EA.MAP,ABCDEF:Alpha,1,2,-1,-1,",
		NetGlobal::DecodeError::INVALID_GAMEOPT, "more AI players than the seats are refused");
	Check_Text("1,2,3,0,0,1,0,1,0,1,0,7,6,2,1,0,0,6,1,0,Desc,0,1000,SCU01EA.MAP,ABCDEF:Alpha,4,2,-1,-1,",
		NetGlobal::DecodeError::INVALID_HOUSE, "a seat with a house past the last house type is refused");
	Check_Text("1,2,3,0,0,1,0,1,0,1,0,7,6,2,1,0,0,6,1,0,Desc,0,1000,SCU01EA.MAP,ABCDEF:Alpha,-1,2,-1,-1,",
		NetGlobal::DecodeError::INVALID_HOUSE, "a seat with a negative house is refused");
	Check_Text("1,2,3,0,0,1,0,1,0,1,0,7,6,2,1,0,0,6,1,0,Desc,0,1000,SCU01EA.MAP,ABCDEF:Alpha,1,8,-1,-1,",
		NetGlobal::DecodeError::INVALID_COLOR, "a seat with a color past the last color is refused");
	Check_Text("1,2,3,0,0,1,0,1,0,1,0,7,6,2,1,0,0,6,1,0,Desc,0,1000," + std::string(260, 'N') + ",ABCDEF:Alpha,1,2,-1,-1,",
		NetGlobal::DecodeError::INVALID_GAMEOPT, "a scenario name longer than the scenario buffer is refused");
	Check_Text("1,2,3,0,0,1,0,1,0,1,0,7,6,2,1,0,0,6,1,0,Desc,0,1000,SCU01EA.MAP," + std::string(34, 'D') + ":Alpha,1,2,-1,-1,",
		NetGlobal::DecodeError::INVALID_GAMEOPT, "a digest longer than its field is refused");
	Check_Text("1,2,3,0,0,1,0,1,0,1,0,7,6,2,1,0,0,6,1,0,Desc,0,1000,SCU01EA.MAP,ABCDEF:Alpha,1,2x4D82C9,-1,-1,",
		NetGlobal::DecodeError::NONE, "a seat with a free color is accepted");
	Check_Text("1,2,3,0,0,1,0,1,0,1,0,7,6,2,1,0,0,6,1,0,Desc,0,1000,SCU01EA.MAP,ABCDEF:Alpha,1,2x4D82C9Z,-1,-1,",
		NetGlobal::DecodeError::INVALID_COLOR, "a free color with trailing text is refused");
	Check_Text("1,2,3,0,0,1,0,1,0,1,0,7,6,2,1,0,0,6,1,0,Desc,0,1000,SCU01EA.MAP,ABCDEF:Alpha,1,8x4D82C9,-1,-1,",
		NetGlobal::DecodeError::INVALID_COLOR, "a free color on a seat past the last color is refused");
	Check_Text("1,2,3,0,0,1,0,1,0,1,0,7,6,2,1,0,0,6,2,0,Desc,0,1000,SCU01EA.MAP,ABCDEF:Alpha,1,2,-1,-1,",
		NetGlobal::DecodeError::INVALID_GAMEOPT, "a superweapon switch that is neither on nor off is refused");
	Check_Text("1,2,3,0,0,1,0,1,0,1,0,7,6,2,1,0,0,6,1,0,Desc,0,1000,SCU01EA.MAP,ABCDEF:Alpha,1,2,3,15,",
		NetGlobal::DecodeError::NONE, "a seat with the last team and start is accepted");
	Check_Text("1,2,3,0,0,1,0,1,0,1,0,7,6,2,1,0,0,6,1,0,Desc,0,1000,SCU01EA.MAP,ABCDEF:Alpha,1,2,4,-1,",
		NetGlobal::DecodeError::INVALID_GAMEOPT, "a seat with a team past the last one is refused");
	Check_Text("1,2,3,0,0,1,0,1,0,1,0,7,6,2,1,0,0,6,1,0,Desc,0,1000,SCU01EA.MAP,ABCDEF:Alpha,1,2,-1,16,",
		NetGlobal::DecodeError::INVALID_GAMEOPT, "a seat with a start past the last one is refused");
	Check_Text("A1", NetGlobal::DecodeError::NONE, "an accept status is passed to its own handler");
	auto const switches = [](char const * text) {
		std::pair<bool, ComputerAIChoiceType> read{false, ComputerAIType::IMPROVED};
		int seats = 0;
		NetGlobal::Read_Room_Switch_Text(text, read.first, read.second, seats);
		return(read);
	};
	std::string const improved = NetGlobal::Room_Switch_Text(true, ComputerAIType::IMPROVED, 0);
	Check(NetGlobal::Room_Switch_Text(true, ComputerAIType::CLASSIC, 0) == "S1" && NetGlobal::Room_Switch_Text(false, ComputerAIType::CLASSIC, 0) == "S0",
		"a room with the Classic Computer AI sends the text it always has");
	Check(improved == "S1,1" && std::atol(&improved[1]) == 1, "an older build reads the spectator switch in front of the Computer AI");
	Check_Text(improved.c_str(), NetGlobal::DecodeError::NONE, "the switches with a Computer AI are understood");
	Check(switches(improved.c_str()) == std::pair(true, ComputerAIChoiceType(ComputerAIType::IMPROVED)) && switches("S0,1") == std::pair(false, ComputerAIChoiceType(ComputerAIType::IMPROVED)),
		"both switches reach the guests");
	Check(switches("S1") == std::pair(true, ComputerAIChoiceType(ComputerAIType::CLASSIC)) && switches("S1,7,x") == std::pair(true, ComputerAIChoiceType(ComputerAIType::CLASSIC)),
		"a host that does not say, or names a later Computer AI, gives Classic");
		ComputerAIChoiceType mixed;
	mixed.Seats[1] = static_cast<int>(ComputerAIType::IMPROVED);
	std::string const seats = NetGlobal::Room_Switch_Text(false, mixed, 0);
	Check(seats == "S0,0/-1/1" && std::atol(&seats[1]) == 0 && switches(seats.c_str()) == std::pair(false, mixed),
		"a Computer AI for one seat reaches the guests, and an older build still reads the spectator switch");
	Check(switches("S1,1/0.4/9").second.Describe() == "Improved, computer 1 Classic, computer 2 Classic",
		"what a later build says about a seat is skipped, and a Computer AI it names plays Classic");
	ComputerAIChoiceType styled(ComputerAIType::ADVANCED);
	styled.Set_Style(1, PLAY_STYLE_RANDOM);
	std::string const styles = NetGlobal::Room_Switch_Text(true, styled, 0);
	Check(styles == "S1,2/-1/-1:-1" && switches(styles.c_str()) == std::pair(true, styled), "a playing style reaches the guests behind the seat's Computer AI");
	Check_Text(styles.c_str(), NetGlobal::DecodeError::NONE, "and the text with it is understood");
	auto const added_seats = [](std::string const & text) {
		bool spectators = false;
		ComputerAIChoiceType ai;
		int seats = -1;
		NetGlobal::Read_Room_Switch_Text(text.c_str(), spectators, ai, seats);
		return(std::pair(ai, seats));
	};
	Check(NetGlobal::Room_Switch_Text(true, ComputerAIType::CLASSIC, 3) == "S1,0,3" && added_seats("S1,0,3") == std::pair(ComputerAIChoiceType(), 3)
		&& added_seats(NetGlobal::Room_Switch_Text(false, mixed, 2)) == std::pair(mixed, 2), "the seats the host added past the map's starts reach the guests");
	Check(added_seats("S1").second == 0 && added_seats("S1,1").second == 0 && added_seats("S1,1,-4").second == 0 && added_seats("S1,1,99").second == MAX_MATCH_HOUSES,
		"a host that does not say added none, and a number out of range is brought into it");
Check_Text("C", NetGlobal::DecodeError::NONE, "computer players at the default are understood");
	Check_Text("C23331-----", NetGlobal::DecodeError::NONE, "and so are chosen ones");
	Check_Text("C24331", NetGlobal::DecodeError::INVALID_HOUSE, "a computer player with a country past the last house type is refused");
	Check_Text("C2b33", NetGlobal::DecodeError::INVALID_GAMEOPT, "a seat cut short is refused");
	Check_Text("C9----", NetGlobal::DecodeError::INVALID_GAMEOPT, "and so is a difficulty that does not exist");

	Check_Text("W0", NetGlobal::DecodeError::NONE, "a host without late spectators is understood");
	Check_Text(NetGlobal::Late_Spectator_Text({true, false, 180}), NetGlobal::DecodeError::NONE, "and so is one with them");
	for (char const * text : {"W", "W1", "W1,", "W2", "W1,-5", "W1,3601", "W1,99999999999999999999", "W1,5x", "W0,5", "W1, 5", "W1,3601,1", "W1,,1"}) {
		Check_Text(text, NetGlobal::DecodeError::INVALID_GAMEOPT, text);
	}
	auto const read = [](std::string const & text) {
		NetGlobal::LateSpectators choice{true, true, -1};
		Check(NetGlobal::Read_Late_Spectator_Text(text.c_str(), choice), text.c_str());
		return(choice);
	};
	NetGlobal::LateSpectators const limited{true, false, 3600};
	NetGlobal::LateSpectators const unlimited{true, true, 180};
	Check(read(NetGlobal::Late_Spectator_Text(limited)) == limited, "the host's delay reaches the guests");
	Check(read(NetGlobal::Late_Spectator_Text(unlimited)) == unlimited, "and so does the lifted limit");
	Check(read(NetGlobal::Late_Spectator_Text({false, true, 90})) == NetGlobal::LateSpectators(), "and so does his no");
	Check(NetGlobal::Late_Spectator_Text(limited) == "W1,3600", "without a lifted limit the text is as it was before there was one");
	Check(read("W1,180,0") == NetGlobal::LateSpectators{true, false, 180} && read("W1,180,1,5,x") == unlimited && !read("W1,180,12").Unlimited,
		"what a later build adds is skipped");
	Check_Text("RAlpha,Beta", NetGlobal::DecodeError::NONE, "the players who are not back from the match are accepted");
	Check_Text("P0123abcd,Alpha,1,2,-1,-1,", NetGlobal::DecodeError::NONE, "the players that found no room in the options text are accepted");
	Check_Text("P0123abcd,Alpha,4,2,-1,-1,", NetGlobal::DecodeError::INVALID_HOUSE, "and their countries are checked");
	Check_Text("P0123abcd,Alpha,1,99,-1,-1,", NetGlobal::DecodeError::INVALID_COLOR, "and their colors");
	Check_Text("P", NetGlobal::DecodeError::INVALID_GAMEOPT, "a list of players without its tag is refused");
	Check_Text(valid + "+0123abcd", NetGlobal::DecodeError::NONE, "an options text may end with the tag of a longer list of players");
	Check_Text("1,2,3", NetGlobal::DecodeError::NONE, "a text that stops early is accepted, as the decoder reads missing fields as absent");

	std::fill(buffer.begin(), buffer.end(), 'x');
	Check(NetGlobal::Validate_Gameopt_Text(buffer.data(), Capacity, HouseCount) == NetGlobal::DecodeError::UNTERMINATED_OPTIONS,
		"an options text with no terminator in its buffer is refused");
}


// A guest takes only the file that the room's options describe.
void Test_Expected_File(void)
{
	NetGlobal::ExpectedFile const map = NetGlobal::Expected_Map("mymap.yrm", 5000, "fd/ldLFz+0=");
	Check(map.Fits_Offer("mymap.yrm", 5000) && map.Fits_Digest("fd/ldLFz+0="), "the map of the room is taken");
	Check(map.Fits_Offer("MYMAP.YRM", 5000), "the case of its name does not matter, as on the disk");
	Check(!map.Fits_Offer("other.yrm", 5000), "a map of another name is refused");
	Check(!map.Fits_Offer("mymap.yrm", 5001) && !map.Fits_Offer("mymap.yrm", 4999), "a map of another length is refused");
	Check(!map.Fits_Digest("fd/ldLFz+0") && !map.Fits_Digest("No Digest"), "a map of another digest is refused");
	Check(!NetGlobal::Expected_Map("mymap.yrm", 0, "").Fits_Offer("mymap.yrm", 1), "a room that gives no length gets no map");

	NetGlobal::ExpectedFile const loose = NetGlobal::Expected_Map("MODMAP.MAP", 5000, "");
	Check(loose.Fits_Digest("No Digest") && loose.Fits_Digest("fd/ldLFz+0=") && !loose.Fits_Offer("MODMAP.MAP", 4000),
		"a mod's map, which the host gives no digest for, is taken on its name and length");
	Check(NetGlobal::Expected_Map("mymap.yrm", 5000, "No Digest").Fits_Digest("No Digest"), "a map without a digest agrees with itself");

	NetGlobal::ExpectedFile const random = NetGlobal::Expected_Map("RandMap.Sed", 700, "0123ABCD");
	Check(random.Fits_Offer("RandMap.Sed", 700) && random.Fits_Digest("No Digest") && !random.Fits_Offer("RandMap.Sed", 701),
		"the digest of a random map is not one of its file");

	NetGlobal::ExpectedFile const preview = NetGlobal::Expected_Preview();
	Check(preview.Fits_Offer("Preview.bin", 1) && preview.Fits_Offer("Preview.bin", 9000) && !preview.Fits_Offer("mymap.yrm", 9000),
		"a picture is taken at any length, and no map in its place");

	Check(NetGlobal::Is_Lobby_Scratch_File("randmap.sed") && NetGlobal::Is_Lobby_Scratch_File("PREVIEW.BIN")
		&& !NetGlobal::Is_Lobby_Scratch_File("MYSEED.SED") && !NetGlobal::Is_Lobby_Scratch_File("mymap.yrm"),
		"only the lobby's own two files are written over");
}


// Feeds the host-chosen file name, the preview, the roster limit and the sender rules a table of bad inputs.
void Test_Lobby_Input_Limits(void)
{
	char const * const refused[] = {
		"RA2MD.INI", "RA2.INI", "GAME.EXE", "A.DLL", "MAP", ".MAP", "CON.MAP", "nul.mpr", "COM1.YRM", "LPT9.MAP",
		"AUX.BIN", "SCU01EA.MAP.", "SCU01EA.INI", "..", "A.MAP\\B", "A/B.MAP", "A:B.MAP", "A B*.MAP", "", "TOOLONGNAME.MAP",
	};
	for (char const * const name : refused) {
		Check(!NetGlobal::Is_Transfer_File_Name(name), name);
	}
	Test_Expected_File();

	char const * const allowed[] = {"SCU01EA.MAP", "scu01ea.mpr", "TEST.YRM", "A.mmx", "RandMap.Sed", "Preview.bin", "COM10.MAP", "CONSOLE.MAP"};
	for (char const * const name : allowed) {
		Check(NetGlobal::Is_Transfer_File_Name(name), name);
	}
	Check(NetGlobal::Map_Can_Be_Sent("MYMAP.YRM", false) && NetGlobal::Map_Can_Be_Sent("RandMap.Sed", true), "a host can send a map of its own and the random map");
	Check(!NetGlobal::Map_Can_Be_Sent("(4) Long Map Name.map", false) && !NetGlobal::Map_Can_Be_Sent("XMP29U2.MAP", true),
		"a host cannot send a map with a long name or a map that comes with the game");

	GlobalPacketType offer;
	NetGlobal::Initialize_Packet(offer, NET_FILE_INFO);
	offer.ScenarioInfo.FileLength = 1000;
	std::strcpy(offer.ScenarioInfo.ShortFileName, "RA2MD.INI");
	char name[13] = {};
	std::uint32_t length = 0;
	Check(NetGlobal::Validate_File_Info(&offer, sizeof(offer), name, sizeof(name), length) == NetGlobal::DecodeError::INVALID_FILE_INFO,
		"a file offer naming a settings file is refused");

	// The preview file: a size, then data.
	int decompressed = 0;
	std::vector<unsigned char> file(64, 1);
	auto Set_Size = [&](std::int32_t value) { std::memcpy(file.data(), &value, sizeof(value)); };
	Set_Size(100);
	Check(NetGlobal::Validate_Preview_File(file.data(), file.size(), decompressed) == NetGlobal::DecodeError::NONE && decompressed == 100,
		"a preview file with a sane size is accepted");
	std::int32_t const bad_sizes[] = {0, -1, std::numeric_limits<std::int32_t>::min(), NetGlobal::MAX_PREVIEW_BYTES + 1, std::numeric_limits<std::int32_t>::max()};
	for (std::int32_t const bad : bad_sizes) {
		Set_Size(bad);
		Check(NetGlobal::Validate_Preview_File(file.data(), file.size(), decompressed) == NetGlobal::DecodeError::INVALID_PREVIEW,
			"a preview file announcing an unusable size is refused");
	}
	Set_Size(100);
	for (std::size_t length_try : {std::size_t(0), std::size_t(1), std::size_t(3), std::size_t(4)}) {
		Check(NetGlobal::Validate_Preview_File(file.data(), length_try, decompressed) == NetGlobal::DecodeError::INVALID_PREVIEW,
			"a preview file too short for its size and data is refused");
	}
	Check(NetGlobal::Validate_Preview_File(NULL, 10, decompressed) == NetGlobal::DecodeError::INVALID_PREVIEW, "a missing preview file is refused");

	// The decompressed image: width, height, palette count, palette, indexes.
	auto Image = [](std::int32_t width, std::int32_t height, std::int32_t colors, std::size_t pixel_bytes, unsigned char index) {
		std::vector<unsigned char> image(12 + std::max<std::int32_t>(colors, 0) * 2 + pixel_bytes, index);
		std::memcpy(image.data(), &width, 4);
		std::memcpy(image.data() + 4, &height, 4);
		std::memcpy(image.data() + 8, &colors, 4);
		return(image);
	};
	std::vector<unsigned char> const good = Image(4, 3, 64, 12, 5);
	Check(NetGlobal::Validate_Preview_Image(good.data(), good.size()) == NetGlobal::DecodeError::NONE, "a well-formed preview image is accepted");
	Check(NetGlobal::Validate_Preview_Image(good.data(), good.size() - 1) == NetGlobal::DecodeError::INVALID_PREVIEW,
		"a preview image one pixel short is refused");
	Check(NetGlobal::Validate_Preview_Image(good.data(), 11) == NetGlobal::DecodeError::INVALID_PREVIEW, "a preview image without its fixed header is refused");
	Check(NetGlobal::Validate_Preview_Image(good.data(), 12 + 64) == NetGlobal::DecodeError::INVALID_PREVIEW, "a preview image that ends inside its palette is refused");
	std::vector<unsigned char> const bad_images[] = {
		Image(0, 3, 64, 0, 0), Image(4, 0, 64, 0, 0), Image(-4, 3, 64, 12, 0), Image(4, -3, 64, 12, 0),
		Image(4, 3, 0, 12, 0), Image(4, 3, -1, 12, 0), Image(4, 3, 257, 12, 0),
		Image(NetGlobal::MAX_PREVIEW_SIDE + 1, 1, 64, NetGlobal::MAX_PREVIEW_SIDE + 1, 0),
		Image(std::numeric_limits<std::int32_t>::max(), std::numeric_limits<std::int32_t>::max(), 64, 12, 0),
		Image(4, 3, 64, 12, 64),
		Image(4, 3, 64, 12, 255),
	};
	for (std::vector<unsigned char> const & image : bad_images) {
		Check(NetGlobal::Validate_Preview_Image(image.data(), image.size()) == NetGlobal::DecodeError::INVALID_PREVIEW,
			"a malformed preview image is refused");
	}

	// The roster.
	Check(NetGlobal::Roster_Has_Room(0, 8) && NetGlobal::Roster_Has_Room(7, 8) && NetGlobal::Roster_Has_Room(MAX_NETWORK_PLAYERS - 1, MAX_NETWORK_PLAYERS), "a roster below the limit takes a player");
	Check(!NetGlobal::Roster_Has_Room(MAX_NETWORK_PLAYERS, 8), "a full roster of the most players takes no more");
	Check(!NetGlobal::Roster_Has_Room(MAX_NETWORK_PLAYERS, 1000), "a map that offers more seats than MAX_NETWORK_PLAYERS does not widen the roster");
	Check(!NetGlobal::Roster_Has_Room(2, 2) && NetGlobal::Roster_Has_Room(1, 2), "the roster stops at the seats the map offers");
	Check(!NetGlobal::Roster_Has_Room(-1, 8) && !NetGlobal::Roster_Has_Room(0, 0) && !NetGlobal::Roster_Has_Room(0, -5), "a negative count or no seats takes no player");

	// Host options: the three numbers a host sends first.
	constexpr std::size_t Capacity = MAX_GAMEOPT_LENGTH;
	auto Options_Error = [&](std::string const & text) {
		std::vector<char> buffer(Capacity, '\0');
		std::memcpy(buffer.data(), text.data(), std::min(text.size(), Capacity - 1));
		return(NetGlobal::Validate_Gameopt_Text(buffer.data(), Capacity, 4));
	};
	char const * const bad_options[] = {
		"-1,2,3", "101,2,3", "99999999999,2,3", "1,-1,3", "1,11,3", "1,2,-5", "1,2,100000001", "1,2,99999999999999999999",
	};
	for (char const * const text : bad_options) {
		Check(Options_Error(text) == NetGlobal::DecodeError::INVALID_GAMEOPT, text);
	}
	Check(Options_Error("10,10,10000") == NetGlobal::DecodeError::NONE, "stock unit count, tech level and credits are accepted");
	Check(Options_Error("100,10,100000000") == NetGlobal::DecodeError::NONE, "the largest unit count, tech level and credits are accepted");

	// Who may speak in the lobby.
	auto Allowed = [](NetCommandType command, bool we_host, bool is_host, bool is_member, bool accept_only = false) {
		NetGlobal::LobbySender sender;
		sender.WeAreHost = we_host;
		sender.IsHost = is_host;
		sender.IsMember = is_member;
		sender.AcceptOnly = accept_only;
		return(NetGlobal::Lobby_Sender_Allowed(command, sender));
	};
	NetCommandType const host_commands[] = {NET_CONFIRM_JOIN, NET_GO, NET_LOADGAME, NET_PREVIEW_MODE, NET_REJECT_JOIN};
	for (NetCommandType const command : host_commands) {
		Check(Allowed(command, false, true, true), "a guest obeys the host's address");
		Check(!Allowed(command, false, false, true), "a guest ignores a host command from another address, member or not");
		Check(!Allowed(command, true, true, true), "a host ignores host commands");
	}
	Check(Allowed(NET_PUB_GAMEOPT, false, true, true), "a guest takes full options from the host");
	Check(!Allowed(NET_PUB_GAMEOPT, false, false, true), "a guest ignores full options from a player who is not the host");
	Check(!Allowed(NET_PUB_GAMEOPT, false, true, false), "a guest ignores options from an address that does not match a roster name");
	Check(!Allowed(NET_PUB_GAMEOPT, true, false, true), "a host ignores full options from a guest");
	Check(Allowed(NET_PUB_GAMEOPT, true, false, true, true) && Allowed(NET_PUB_GAMEOPT, false, false, true, true), "an accept status is taken from any roster player");
	Check(!Allowed(NET_PUB_GAMEOPT, true, false, false, true), "an accept status from a stranger is ignored");
	Check(Allowed(NET_PRIV_GAMEOPT, true, false, true) && !Allowed(NET_PRIV_GAMEOPT, true, false, false) && !Allowed(NET_PRIV_GAMEOPT, false, true, true),
		"private options reach only a host, from the address of the player named");
	Check(Allowed(NET_QUERY_JOIN, true, false, false) && !Allowed(NET_QUERY_JOIN, false, false, false), "only a host takes a request to join");
	Check(Allowed(NET_REQ_PREVIEW, true, false, true) && !Allowed(NET_REQ_PREVIEW, true, false, false) && !Allowed(NET_REQ_PREVIEW, false, true, true),
		"only a host sends the preview, and only to a player in the room");
	Check(Allowed(NET_CHAT_ANNOUNCE, false, false, false), "other lobby commands are not gated");
	NetGlobal::LobbySender talker;
	Check(NetGlobal::Lobby_Sender_Allowed(NET_MESSAGE, talker), "outside a room everybody's chat is shown");
	talker.InRoom = true;
	Check(!NetGlobal::Lobby_Sender_Allowed(NET_MESSAGE, talker), "a room does not show the chat of a machine that is not in it");
	talker.IsMember = true;
	Check(NetGlobal::Lobby_Sender_Allowed(NET_MESSAGE, talker), "a room shows the chat of its players");
}


// Checks the file offer and the chunks a client accepts from its host.
void Test_File_Transfer_Packets(void)
{
	GlobalPacketType offer;
	NetGlobal::Initialize_Packet(offer, NET_FILE_INFO);
	std::strcpy(offer.ScenarioInfo.ShortFileName, "SCU01EA.MAP");
	offer.ScenarioInfo.FileLength = 1000;

	char name[13] = {};
	std::uint32_t length = 0;
	Check(NetGlobal::Validate_File_Info(&offer, sizeof(offer), name, sizeof(name), length) == NetGlobal::DecodeError::NONE
		&& std::strcmp(name, "SCU01EA.MAP") == 0 && length == 1000,
		"a file offer with a short name is accepted and its name copied");

	char const * const unsafe[] = {"..\\SCU01EA.MAP", "../SCU01EA.MAP", "C:SCU01EA", "..", ".", "", "CON\x01"};
	for (char const * const candidate : unsafe) {
		std::strcpy(offer.ScenarioInfo.ShortFileName, candidate);
		Check(NetGlobal::Validate_File_Info(&offer, sizeof(offer), name, sizeof(name), length) == NetGlobal::DecodeError::INVALID_FILE_INFO,
			"a file offer naming a path, a device or nothing is refused");
	}

	std::memset(offer.ScenarioInfo.ShortFileName, 'A', sizeof(offer.ScenarioInfo.ShortFileName));
	Check(NetGlobal::Validate_File_Info(&offer, sizeof(offer), name, sizeof(name), length) == NetGlobal::DecodeError::INVALID_FILE_INFO,
		"a file name with no terminator in its 13 bytes is refused");

	std::strcpy(offer.ScenarioInfo.ShortFileName, "SCU01EA.MAP");
	offer.ScenarioInfo.FileLength = 0;
	Check(NetGlobal::Validate_File_Info(&offer, sizeof(offer), name, sizeof(name), length) == NetGlobal::DecodeError::INVALID_FILE_INFO,
		"an empty file offer is refused");
	offer.ScenarioInfo.FileLength = NetGlobal::MAX_TRANSFER_FILE_LENGTH + 1;
	Check(NetGlobal::Validate_File_Info(&offer, sizeof(offer), name, sizeof(name), length) == NetGlobal::DecodeError::INVALID_FILE_INFO,
		"a file offer above the transfer limit is refused");
	offer.ScenarioInfo.FileLength = NetGlobal::MAX_TRANSFER_FILE_LENGTH;
	Check(NetGlobal::Validate_File_Info(&offer, sizeof(offer), name, sizeof(name), length) == NetGlobal::DecodeError::NONE,
		"a file offer at the transfer limit is accepted");
	std::size_t const ShortOffer = sizeof(NetCommandType) + sizeof(GlobalPacketType::Name) + sizeof(GlobalPacketType::Serial)
		+ sizeof(offer.ScenarioInfo) - 1;
	Check(NetGlobal::Validate_File_Info(&offer, ShortOffer, name, sizeof(name), length) == NetGlobal::DecodeError::INVALID_LENGTH,
		"a file offer one byte short of its scenario block is refused");
	Check(NetGlobal::Validate_File_Info(&offer, sizeof(offer), name, 12, length) == NetGlobal::DecodeError::INVALID_FILE_INFO,
		"a caller buffer too small for the name is refused");

	// A 500-byte file is three chunks: 192, 192 and 116 bytes.
	RemoteFileTransferType chunk = {};
	chunk.Command = NET_FILE_CHUNK;
	constexpr std::uint32_t Small = 500;
	constexpr std::size_t ChunkHeader = offsetof(RemoteFileTransferType, RawData);

	chunk.BlockNumber = 0;
	chunk.BlockLength = 192;
	Check(NetGlobal::Validate_File_Chunk(&chunk, sizeof(chunk), Small) == NetGlobal::DecodeError::NONE,
		"the first full chunk of a 500-byte file is accepted");
	chunk.BlockNumber = 2;
	chunk.BlockLength = 116;
	Check(NetGlobal::Validate_File_Chunk(&chunk, sizeof(chunk), Small) == NetGlobal::DecodeError::NONE,
		"the remainder chunk of a 500-byte file is accepted");
	chunk.BlockLength = 192;
	Check(NetGlobal::Validate_File_Chunk(&chunk, sizeof(chunk), Small) == NetGlobal::DecodeError::INVALID_FILE_CHUNK,
		"a last chunk longer than the remainder is refused");
	chunk.BlockNumber = 3;
	chunk.BlockLength = 116;
	Check(NetGlobal::Validate_File_Chunk(&chunk, sizeof(chunk), Small) == NetGlobal::DecodeError::INVALID_FILE_CHUNK,
		"a chunk index past the last block is refused");
	chunk.BlockNumber = 0xFFFF;
	chunk.BlockLength = 192;
	Check(NetGlobal::Validate_File_Chunk(&chunk, sizeof(chunk), Small) == NetGlobal::DecodeError::INVALID_FILE_CHUNK,
		"the largest chunk index is refused for a small file");
	chunk.BlockNumber = 0;
	chunk.BlockLength = 0;
	Check(NetGlobal::Validate_File_Chunk(&chunk, sizeof(chunk), Small) == NetGlobal::DecodeError::INVALID_FILE_CHUNK,
		"an empty chunk is refused");
	chunk.BlockLength = 0xFFFF;
	Check(NetGlobal::Validate_File_Chunk(&chunk, sizeof(chunk), Small) == NetGlobal::DecodeError::INVALID_FILE_CHUNK,
		"a chunk longer than the chunk size is refused");

	chunk.BlockLength = 192;
	Check(NetGlobal::Validate_File_Chunk(&chunk, ChunkHeader + 100, Small) == NetGlobal::DecodeError::INVALID_LENGTH,
		"a chunk whose bytes are cut short is refused");
	Check(NetGlobal::Validate_File_Chunk(&chunk, ChunkHeader - 1, Small) == NetGlobal::DecodeError::INVALID_LENGTH,
		"a chunk cut inside its header is refused");
	Check(NetGlobal::Validate_File_Chunk(&chunk, sizeof(chunk), 0) == NetGlobal::DecodeError::INVALID_FILE_CHUNK,
		"a chunk for an empty file is refused");
	Check(NetGlobal::Validate_File_Chunk(&chunk, sizeof(chunk), NetGlobal::MAX_TRANSFER_FILE_LENGTH + 1) == NetGlobal::DecodeError::INVALID_FILE_CHUNK,
		"a chunk for a file above the transfer limit is refused");

	chunk.BlockNumber = 65535;
	chunk.BlockLength = 192;
	Check(NetGlobal::Validate_File_Chunk(&chunk, sizeof(chunk), NetGlobal::MAX_TRANSFER_FILE_LENGTH) == NetGlobal::DecodeError::NONE,
		"the last chunk index of the largest allowed file is accepted");
}

}	// namespace


int main(void)
{
	Test_Reader();
	Test_Event_Contract();
	Test_Envelope_Rules();
	Test_Frame_Arithmetic();
	Test_Event_Semantics();
	Test_Full_Compressed_Table();
	Test_Mega_Mission();
	Test_Add_Player();
	Test_Beacon_Text();
	Test_Uncompressed();
	Test_Datagram_Admission();
	Test_Connection_Admission();
	Test_Global_Packets();
	Test_Global_Wire_Lengths();
	Test_Received_Global_Packets();
	Test_Gameopt_Text();
	Test_File_Transfer_Packets();
	Test_Lobby_Input_Limits();

	std::printf("\n%s\n", Failures == 0 ? "All checks passed." : "Some checks FAILED.");
	return(Failures == 0 ? 0 : 1);
}
