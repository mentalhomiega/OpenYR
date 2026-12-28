/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <cstdint>


// Records when a network match's packets, frames and waits happen. scripts/packet_waits.py reads the
// file, so a change to these layouts needs a new PACKET_LOG_VERSION and a matching change there.
constexpr std::uint32_t PACKET_LOG_VERSION = 1;

enum class PacketLogKind : std::uint8_t
{
	FRAME = 1,		// a game frame began: PacketID = look-ahead, Value = send period << 16 | frame rate
	SEND = 2,		// a packet went to Peer: Code and PacketID from its header, Value = its bytes
	RECEIVE = 3,	// a packet from Peer was read: Value = microseconds since the socket was last read
	WAIT = 4,		// the game waited, from Time for PacketID microseconds: Value = its longest pass
	FLUSH = 5,		// the file was written: Value = microseconds the write took
	PART = 6,		// a part of a slow frame: Code = the part, Value = its microseconds in that frame
	PART_NAME = 7	// names a part: Code = the part, OrderPeer = the part it belongs to, Peer = its group, with bit 7
					// set for a part that several others share; PacketID, Frame and Value hold up to 12 characters
};

// Peer and OrderPeer are player numbers. A WAIT names the player whose frame held the game up in Peer and
// the player whose orders were missing in OrderPeer, as they stood on the last pass.
constexpr std::uint8_t PACKET_LOG_NOBODY = 0xFF;

struct PacketLogRecord
{
	std::uint64_t Time;			// microseconds on this machine's steady clock
	PacketLogKind Kind;
	std::uint8_t Peer;
	std::uint8_t OrderPeer;
	std::uint8_t Code;
	std::uint32_t PacketID;
	std::int32_t Frame;
	std::uint32_t Value;
};
static_assert(sizeof(PacketLogRecord) == 24);

struct PacketLogHeader
{
	char Magic[8];
	std::uint32_t Version;
	std::uint32_t RecordSize;
	std::uint32_t LocalPlayer;
	std::uint32_t MatchSeed;
	std::uint64_t StartTime;	// microseconds on this machine's steady clock
};
static_assert(sizeof(PacketLogHeader) == 32);

extern bool Debug_PacketLog;

bool Packet_Log_Open(char const * path, int local_player, unsigned int match_seed, int frame);
void Packet_Log_Close(void);
bool Packet_Log_Is_Open(void);

void Packet_Log_Frame(int frame, unsigned int max_ahead, unsigned int send_period, unsigned int frame_rate);
void Packet_Log_Socket_Read(void);
void Packet_Log_Send(int peer, void const * packet, int length);
void Packet_Log_Receive(int peer, void const * packet, int length);
void Packet_Log_Part(int part, unsigned int microseconds, int frame);
void Packet_Log_Part_Name(int part, int parent, int group, bool is_shared, char const * name);

// Microseconds spent waiting for the other players since the last call.
std::uint64_t Packet_Log_Take_Wait(void);

// Times one wait for the other players. Nothing is recorded for a wait that Blocked never saw.
class PacketLogWaitClass
{
	public:
		PacketLogWaitClass(void);
		void Blocked(int frame_peer, int order_peer);
		void Finish(void);

	private:
		std::uint64_t Start = 0;
		std::uint64_t LastPass = 0;
		std::uint64_t LongestPass = 0;
		std::uint8_t FramePeer = PACKET_LOG_NOBODY;
		std::uint8_t OrderPeer = PACKET_LOG_NOBODY;
		bool WasBlocked = false;
};
