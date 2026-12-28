/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "connect.h"
#include "packetlog.h"
#include "testscratch.h"

#include <chrono>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <thread>
#include <vector>


namespace {

int Failures = 0;


void Check(bool condition, char const * what)
{
	std::printf("%s%s\n", condition ? "ok      " : "FAILED  ", what);
	if (!condition) {
		Failures++;
	}
}


struct LogContents
{
	PacketLogHeader Header{};
	std::vector<PacketLogRecord> Records;
	bool IsWhole = false;
};


LogContents Read_Log(std::filesystem::path const & path)
{
	std::ifstream file(path, std::ios::binary);
	std::vector<char> const bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

	LogContents contents;
	if (bytes.size() < sizeof(PacketLogHeader)) {
		return(contents);
	}
	std::memcpy(&contents.Header, bytes.data(), sizeof(contents.Header));

	std::size_t const body = bytes.size() - sizeof(PacketLogHeader);
	contents.IsWhole = body % sizeof(PacketLogRecord) == 0;
	contents.Records.resize(body / sizeof(PacketLogRecord));
	if (!contents.Records.empty()) {
		std::memcpy(contents.Records.data(), bytes.data() + sizeof(PacketLogHeader), contents.Records.size() * sizeof(PacketLogRecord));
	}
	return(contents);
}


std::vector<char> Make_Packet(unsigned char code, unsigned int number, std::size_t payload)
{
	CommHeaderType header;
	header.MagicNumber = 0x1234;
	header.Code = code;
	header.PacketID = number;
	std::vector<char> packet(sizeof(header) + payload);
	std::memcpy(packet.data(), &header, sizeof(header));
	return(packet);
}


void Test_Closed_Log(void)
{
	std::vector<char> const packet = Make_Packet(1, 5, 10);
	Packet_Log_Frame(1, 9, 3, 60);
	Packet_Log_Socket_Read();
	Packet_Log_Send(1, packet.data(), static_cast<int>(packet.size()));
	PacketLogWaitClass wait;
	wait.Blocked(1, -1);
	wait.Finish();
	Check(!Packet_Log_Is_Open(), "recording with no file open does nothing");
	Check(!Packet_Log_Open((TestScratch::File("missing") / "none" / "log.bin").string().c_str(), 0, 0, 0) && !Packet_Log_Is_Open(),
		"a file that cannot be made leaves no record open");
}


void Test_Records(std::filesystem::path const & path)
{
	Check(Packet_Log_Open(path.string().c_str(), 2, 77, 0), "a record opens");

	std::vector<char> const order = Make_Packet(0, 41, 20);
	std::vector<char> const frame_info = Make_Packet(1, 0xFFFFFFFE, 13);
	Packet_Log_Frame(12, 9, 3, 60);
	Packet_Log_Send(5, order.data(), static_cast<int>(order.size()));
	Packet_Log_Socket_Read();
	std::this_thread::sleep_for(std::chrono::milliseconds(20));
	Packet_Log_Socket_Read();
	Packet_Log_Receive(3, frame_info.data(), static_cast<int>(frame_info.size()));
	Packet_Log_Receive(3, frame_info.data(), static_cast<int>(sizeof(CommHeaderType)) - 1);

	PacketLogWaitClass passed;
	passed.Finish();

	PacketLogWaitClass wait;
	wait.Blocked(3, -1);
	std::this_thread::sleep_for(std::chrono::milliseconds(20));
	wait.Blocked(-1, 5);
	wait.Finish();
	Packet_Log_Close();
	Check(!Packet_Log_Is_Open(), "closing ends the record");

	LogContents const log = Read_Log(path);
	Check(log.IsWhole && std::memcmp(log.Header.Magic, "OYRPKTLG", 8) == 0 && log.Header.Version == PACKET_LOG_VERSION
		&& log.Header.RecordSize == 24 && log.Header.LocalPlayer == 2 && log.Header.MatchSeed == 77, "the header names the player and the match");
	Check(log.Records.size() == 4, "a short packet and a wait that never blocked leave no record");
	if (log.Records.size() != 4) {
		return;
	}

	PacketLogRecord const & frame = log.Records[0];
	Check(frame.Kind == PacketLogKind::FRAME && frame.Frame == 12 && frame.PacketID == 9 && frame.Value == ((3u << 16) | 60u),
		"a frame holds its number and timing");
	PacketLogRecord const & sent = log.Records[1];
	Check(sent.Kind == PacketLogKind::SEND && sent.Peer == 5 && sent.Code == 0 && sent.PacketID == 41 && sent.Frame == 12
		&& sent.Value == order.size() && sent.Time >= frame.Time, "a sent packet holds its number, frame and size");
	PacketLogRecord const & read = log.Records[2];
	Check(read.Kind == PacketLogKind::RECEIVE && read.Peer == 3 && read.Code == 1 && read.PacketID == 0xFFFFFFFE && read.Value >= 15000,
		"a packet that was read holds how long the socket went unread");
	PacketLogRecord const & waited = log.Records[3];
	Check(waited.Kind == PacketLogKind::WAIT && waited.Frame == 12 && waited.PacketID >= 15000 && waited.Value >= 15000 && waited.Value <= waited.PacketID
		&& waited.Peer == PACKET_LOG_NOBODY && waited.OrderPeer == 5, "a wait holds its length and who ended it");
}


void Test_Slow_Frame_Parts(std::filesystem::path const & path)
{
	Packet_Log_Part(1, 1000, 5);
	Packet_Log_Part_Name(1, -1, 0, false, "closed");

	Packet_Log_Open(path.string().c_str(), 0, 0, 0);
	Packet_Log_Part_Name(3, 1, 2, true, "pathfind");
	Packet_Log_Part_Name(4, -1, 0, false, "gpumapshadowed");
	Packet_Log_Part(3, 41500, 77);
	PacketLogWaitClass wait;
	wait.Blocked(3, -1);
	std::this_thread::sleep_for(std::chrono::milliseconds(20));
	wait.Finish();
	std::uint64_t const waited = Packet_Log_Take_Wait();
	Check(waited >= 15000 && Packet_Log_Take_Wait() == 0, "the time waited is handed over once");
	Packet_Log_Close();

	LogContents const log = Read_Log(path);
	Check(log.IsWhole && log.Records.size() == 4, "parts are recorded only while the file is open");
	if (log.Records.size() != 4) {
		return;
	}
	PacketLogRecord const & named = log.Records[0];
	Check(named.Kind == PacketLogKind::PART_NAME && named.Code == 3 && named.OrderPeer == 1 && named.Peer == (2 | 0x80)
		&& std::memcmp(&named.PacketID, "path", 4) == 0 && std::memcmp(&named.Frame, "find", 4) == 0 && named.Value == 0, "a part's name holds what it belongs to");
	PacketLogRecord const & cut = log.Records[1];
	Check(cut.OrderPeer == PACKET_LOG_NOBODY && cut.Peer == 0 && std::memcmp(&cut.Value, "adow", 4) == 0, "a long name is cut to 12 characters");
	PacketLogRecord const & part = log.Records[2];
	Check(part.Kind == PacketLogKind::PART && part.Code == 3 && part.Frame == 77 && part.Value == 41500, "a part holds its frame and time");
}


void Test_Long_Match(std::filesystem::path const & path)
{
	constexpr int PACKETS = 200000;
	std::vector<char> const packet = Make_Packet(1, 0, 13);

	Packet_Log_Open(path.string().c_str(), 0, 0, 0);
	auto const start = std::chrono::steady_clock::now();
	for (int index = 0; index < PACKETS; index++) {
		Packet_Log_Send(1, packet.data(), static_cast<int>(packet.size()));
	}
	auto const elapsed = std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - start).count();
	Packet_Log_Close();
	std::printf("        %.0f ns a record\n", elapsed / PACKETS);

	LogContents const log = Read_Log(path);
	int sends = 0;
	int flushes = 0;
	for (PacketLogRecord const & record : log.Records) {
		sends += record.Kind == PacketLogKind::SEND;
		flushes += record.Kind == PacketLogKind::FLUSH;
	}
	Check(log.IsWhole && sends == PACKETS && flushes > 0, "every record reaches the file across many writes");
}

}	// namespace


int main(void)
{
	std::filesystem::path const folder = TestScratch::Folder("packetlog");
	Test_Closed_Log();
	Test_Records(folder / "records.bin");
	Test_Slow_Frame_Parts(folder / "parts.bin");
	Test_Long_Match(folder / "long.bin");

	std::error_code error;
	std::filesystem::remove_all(folder, error);
	std::printf(Failures == 0 ? "packetlog: all checks passed\n" : "packetlog: %d checks failed\n", Failures);
	return(Failures == 0 ? 0 : 1);
}
