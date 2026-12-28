/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "packetlog.h"

#include "connect.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <limits>
#include <vector>


bool Debug_PacketLog = false;	// true = record packet, frame and wait times in network matches


namespace {

constexpr std::uint64_t FLUSH_INTERVAL = 1000000;
constexpr std::size_t FLUSH_RECORDS = 4096;


std::uint64_t Now(void)
{
	return(static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(
		std::chrono::steady_clock::now().time_since_epoch()).count()));
}


std::uint32_t Clamp_Interval(std::uint64_t start, std::uint64_t finish)
{
	return(static_cast<std::uint32_t>(std::min<std::uint64_t>(
		finish > start ? finish - start : 0, std::numeric_limits<std::uint32_t>::max())));
}


std::uint8_t Player_Number(int player)
{
	return(player >= 0 && player < PACKET_LOG_NOBODY ? static_cast<std::uint8_t>(player) : PACKET_LOG_NOBODY);
}


class PacketLogFileClass
{
	public:
		PacketLogFileClass(void) = default;
		~PacketLogFileClass(void) {Close();}
		PacketLogFileClass(PacketLogFileClass const &) = delete;
		PacketLogFileClass & operator=(PacketLogFileClass const &) = delete;

		bool Open(char const * path, int local_player, unsigned int match_seed, int frame);
		void Close(void);
		bool Is_Open(void) const {return(File != nullptr);}
		void Add(PacketLogRecord const & record);
		void Add_Packet(PacketLogKind kind, int peer, void const * packet, int length, std::uint64_t time, std::uint32_t value);

		int Frame = 0;
		std::uint64_t LastSocketRead = 0;
		std::uint64_t SocketReadGap = 0;
		std::uint64_t Waited = 0;

	private:
		bool Write(void);

		std::FILE * File = nullptr;
		std::vector<PacketLogRecord> Records;
		std::uint64_t LastFlush = 0;
};


bool PacketLogFileClass::Open(char const * path, int local_player, unsigned int match_seed, int frame)
{
	Close();

	File = std::fopen(path, "wb");
	if (File == nullptr) {
		return(false);
	}

	std::uint64_t const time = Now();
	PacketLogHeader header{};
	std::memcpy(header.Magic, "OYRPKTLG", sizeof(header.Magic));
	header.Version = PACKET_LOG_VERSION;
	header.RecordSize = sizeof(PacketLogRecord);
	header.LocalPlayer = Player_Number(local_player);
	header.MatchSeed = match_seed;
	header.StartTime = time;
	if (std::fwrite(&header, sizeof(header), 1, File) != 1) {
		Close();
		return(false);
	}

	Records.reserve(FLUSH_RECORDS + 1);
	Frame = frame;
	LastFlush = time;
	LastSocketRead = time;
	SocketReadGap = 0;
	Waited = 0;
	return(true);
}


bool PacketLogFileClass::Write(void)
{
	bool const written = Records.empty()
		|| std::fwrite(Records.data(), sizeof(PacketLogRecord), Records.size(), File) == Records.size();
	Records.clear();
	return(std::fflush(File) == 0 && written);
}


void PacketLogFileClass::Close(void)
{
	if (File != nullptr) {
		Write();
		std::fclose(File);
		File = nullptr;
	}
}


void PacketLogFileClass::Add(PacketLogRecord const & record)
{
	Records.push_back(record);

	std::uint64_t const start = Now();
	if (Records.size() < FLUSH_RECORDS && start - LastFlush < FLUSH_INTERVAL) {
		return;
	}
	LastFlush = start;

	// A full disk ends the record here, so the file never holds a gap that looks like lost packets.
	if (!Write()) {
		std::fclose(File);
		File = nullptr;
		return;
	}

	PacketLogRecord flush{};
	flush.Time = start;
	flush.Kind = PacketLogKind::FLUSH;
	flush.Peer = PACKET_LOG_NOBODY;
	flush.OrderPeer = PACKET_LOG_NOBODY;
	flush.Frame = Frame;
	flush.Value = Clamp_Interval(start, Now());
	Records.push_back(flush);
}


void PacketLogFileClass::Add_Packet(PacketLogKind kind, int peer, void const * packet, int length, std::uint64_t time, std::uint32_t value)
{
	if (packet == nullptr || length < static_cast<int>(sizeof(CommHeaderType))) {
		return;
	}

	CommHeaderType header;
	std::memcpy(&header, packet, sizeof(header));

	PacketLogRecord record{};
	record.Time = time;
	record.Kind = kind;
	record.Peer = Player_Number(peer);
	record.OrderPeer = PACKET_LOG_NOBODY;
	record.Code = header.Code;
	record.PacketID = header.PacketID;
	record.Frame = Frame;
	record.Value = value;
	Add(record);
}


PacketLogFileClass LogFile;

}	// namespace


/// <summary>
/// Starts a new record in the file at path, after closing the one that was open. Returns false, with
/// no record open, when the file cannot be created or written.
/// </summary>
bool Packet_Log_Open(char const * path, int local_player, unsigned int match_seed, int frame)
{
	return(LogFile.Open(path, local_player, match_seed, frame));
}


/// <summary>Writes what is still held in memory and ends the record. Does nothing when none is open.</summary>
void Packet_Log_Close(void)
{
	LogFile.Close();
}


/// <summary>Tells whether a record is open. A failed write ends the record.</summary>
bool Packet_Log_Is_Open(void)
{
	return(LogFile.Is_Open());
}


/// <summary>Records the start of a game frame. Packets recorded after it carry its number.</summary>
void Packet_Log_Frame(int frame, unsigned int max_ahead, unsigned int send_period, unsigned int frame_rate)
{
	if (!LogFile.Is_Open()) {
		return;
	}

	LogFile.Frame = frame;

	PacketLogRecord record{};
	record.Time = Now();
	record.Kind = PacketLogKind::FRAME;
	record.Peer = PACKET_LOG_NOBODY;
	record.OrderPeer = PACKET_LOG_NOBODY;
	record.PacketID = max_ahead;
	record.Frame = frame;
	record.Value = (std::min(send_period, 0xFFFFu) << 16) | std::min(frame_rate, 0xFFFFu);
	LogFile.Add(record);
}


/// <summary>
/// Notes that the game is about to read the socket. Packets recorded until the next call carry the time
/// since the previous one, which is the longest they can have lain unread.
/// </summary>
void Packet_Log_Socket_Read(void)
{
	if (!LogFile.Is_Open()) {
		return;
	}

	std::uint64_t const time = Now();
	LogFile.SocketReadGap = time - LogFile.LastSocketRead;
	LogFile.LastSocketRead = time;
}


/// <summary>Records a packet handed to the socket for one player. A resend is recorded again under the same number.</summary>
void Packet_Log_Send(int peer, void const * packet, int length)
{
	if (LogFile.Is_Open()) {
		LogFile.Add_Packet(PacketLogKind::SEND, peer, packet, length, Now(), static_cast<std::uint32_t>(std::max(length, 0)));
	}
}


/// <summary>Records a packet read from the socket, before the connection drops one it already has.</summary>
void Packet_Log_Receive(int peer, void const * packet, int length)
{
	if (LogFile.Is_Open()) {
		LogFile.Add_Packet(PacketLogKind::RECEIVE, peer, packet, length, Now(), Clamp_Interval(0, LogFile.SocketReadGap));
	}
}


/// <summary>Records how long one part of a slow frame took.</summary>
void Packet_Log_Part(int part, unsigned int microseconds, int frame)
{
	if (!LogFile.Is_Open()) {
		return;
	}

	PacketLogRecord record{};
	record.Time = Now();
	record.Kind = PacketLogKind::PART;
	record.Peer = PACKET_LOG_NOBODY;
	record.OrderPeer = PACKET_LOG_NOBODY;
	record.Code = static_cast<std::uint8_t>(part);
	record.Frame = frame;
	record.Value = microseconds;
	LogFile.Add(record);
}


/// <summary>Names a part, so that a reader needs no list of them. A parent of -1 means none; a name is cut to 12 characters.</summary>
void Packet_Log_Part_Name(int part, int parent, int group, bool is_shared, char const * name)
{
	if (!LogFile.Is_Open()) {
		return;
	}

	char text[12] = {};
	std::memcpy(text, name, std::min(std::strlen(name), sizeof(text)));

	PacketLogRecord record{};
	record.Time = Now();
	record.Kind = PacketLogKind::PART_NAME;
	record.Peer = static_cast<std::uint8_t>(group | (is_shared ? 0x80 : 0));
	record.OrderPeer = Player_Number(parent);
	record.Code = static_cast<std::uint8_t>(part);
	std::memcpy(&record.PacketID, text, 4);
	std::memcpy(&record.Frame, text + 4, 4);
	std::memcpy(&record.Value, text + 8, 4);
	LogFile.Add(record);
}


std::uint64_t Packet_Log_Take_Wait(void)
{
	std::uint64_t const waited = LogFile.Waited;
	LogFile.Waited = 0;
	return(waited);
}


PacketLogWaitClass::PacketLogWaitClass(void)
{
	if (LogFile.Is_Open()) {
		Start = Now();
		LastPass = Start;
	}
}


/// <summary>Notes a pass that could not advance, and who held it up (-1 for nobody).</summary>
void PacketLogWaitClass::Blocked(int frame_peer, int order_peer)
{
	if (Start == 0) {
		return;
	}

	std::uint64_t const time = Now();
	LongestPass = std::max(LongestPass, time - LastPass);
	LastPass = time;
	FramePeer = Player_Number(frame_peer);
	OrderPeer = Player_Number(order_peer);
	WasBlocked = true;
}


/// <summary>Records the wait, if any pass was blocked, as ending now.</summary>
void PacketLogWaitClass::Finish(void)
{
	if (!WasBlocked || !LogFile.Is_Open()) {
		return;
	}

	std::uint64_t const time = Now();
	PacketLogRecord record{};
	record.Time = Start;
	record.Kind = PacketLogKind::WAIT;
	record.Peer = FramePeer;
	record.OrderPeer = OrderPeer;
	record.PacketID = Clamp_Interval(Start, time);
	record.Frame = LogFile.Frame;
	record.Value = Clamp_Interval(0, std::max(LongestPass, time - LastPass));
	LogFile.Waited += time - Start;
	LogFile.Add(record);
}
