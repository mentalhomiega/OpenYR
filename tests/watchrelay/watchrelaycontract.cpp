/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Pins how a late spectator's connection crosses a CnCNet tunnel: the stream over datagrams that get lost, doubled and
// reordered, the packing, the messages of the chat network, and the whole way from a match to a spectator on this machine.

#include "cncnet/cncnetnative.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <map>
#include <queue>
#include <random>
#include <string>
#include <thread>
#include <vector>

#include "cncnet/relaylink.h"
#include "cncnet/streampack.h"
#include "cncnet/watchrelay.h"
#include "cncnet/watchrequest.h"
#include "littleendian.h"
#include "watchstream.h"

namespace {

using namespace std::chrono_literals;
using Bytes = RelayLinkClass::Bytes;
using Clock = RelayLinkClass::Clock;

constexpr std::uint32_t LOOPBACK = 0x0100007F;
constexpr std::uint64_t KEY = 0x0123456789ABCDEF;
int Failures = 0;


void Check(bool condition, char const * what)
{
	std::printf("%-88s %s\n", what, condition ? "ok" : "FAILED");

	if (!condition) {
		Failures++;
	}
}


template<class Condition>
bool Wait_For(Condition condition, std::chrono::milliseconds limit = 10s)
{
	auto const deadline = Clock::now() + limit;
	while (!condition()) {
		if (Clock::now() >= deadline) {
			return(false);
		}
		std::this_thread::sleep_for(5ms);
	}
	return(true);
}


// Bytes that do not pack well, the same for the same seed.
Bytes Noise(std::size_t length, unsigned seed)
{
	std::mt19937 random(seed);
	Bytes bytes(length);
	for (std::uint8_t & byte : bytes) {
		byte = static_cast<std::uint8_t>(random());
	}
	return(bytes);
}


struct RoadType
{
	int LossPercent = 0;
	int DoublePercent = 0;
	int Latency = 40;
	int Jitter = 0;
};


// Two links and the road between them, on a clock of its own.
struct PairType
{
	RoadType Road;
	std::mt19937 Random{7};
	Clock::time_point Now{std::chrono::hours(1)};
	RelayLinkClass Left{KEY, Now};
	RelayLinkClass Right{KEY, Now};
	std::multimap<Clock::time_point, std::pair<RelayLinkClass *, Bytes>> UnderWay;
	std::size_t Largest = 0;

	void Carry(RelayLinkClass & from, RelayLinkClass & to)
	{
		for (Bytes packet = from.Next_Packet(Now, RelayLinkClass::SEGMENT_LIMIT); !packet.empty(); packet = from.Next_Packet(Now, RelayLinkClass::SEGMENT_LIMIT)) {
			Largest = std::max(Largest, packet.size());
			int const copies = static_cast<int>(Random() % 100) < Road.LossPercent ? 0 : static_cast<int>(Random() % 100) < Road.DoublePercent ? 2 : 1;
			for (int copy = 0; copy < copies; copy++) {
				int const jitter = Road.Jitter > 0 ? static_cast<int>(Random() % static_cast<unsigned>(Road.Jitter)) : 0;
				UnderWay.emplace(Now + std::chrono::milliseconds(Road.Latency + jitter), std::make_pair(&to, packet));
			}
		}
	}

	void Step(void)
	{
		Now += 5ms;
		while (!UnderWay.empty() && UnderWay.begin()->first <= Now) {
			auto const & [to, packet] = UnderWay.begin()->second;
			to->Receive(packet.data(), packet.size(), Now);
			UnderWay.erase(UnderWay.begin());
		}
		Carry(Left, Right);
		Carry(Right, Left);
	}

	// Sends the bytes from the left to the right and the end after them. Returns the seconds it took, or -1 when they did not
	// arrive as they were within that time.
	double Send(Bytes const & bytes, std::chrono::seconds limit)
	{
		Clock::time_point const begin = Now;
		std::size_t written = 0;
		Bytes arrived;
		while (!Right.At_End() || !Left.Is_Delivered()) {
			std::size_t const count = std::min(Left.Room(), bytes.size() - written);
			Left.Write(bytes.data() + written, count);
			written += count;
			if (written == bytes.size()) {
				Left.Finish();
			}
			Step();
			Bytes const more = Right.Read();
			arrived.insert(arrived.end(), more.begin(), more.end());
			if (Now - begin > limit) {
				return(-1);
			}
		}
		return(arrived == bytes ? std::chrono::duration<double>(Now - begin).count() : -1);
	}
};


void Check_Link(void)
{
	Bytes const bytes = Noise(1000000, 1);

	PairType good;
	double const clean = good.Send(bytes, 60s);
	std::printf("   1,000,000 bytes: %.1f s on a good road\n", clean);
	Check(clean > 0 && clean < 10, "a stream crosses a good road quickly");
	Check(good.Left.Segments_Repeated() == 0, "and nothing is sent twice there");
	Check(good.Largest <= RelayLinkClass::PACKET_LIMIT && RelayLinkClass::PACKET_LIMIT + 8 <= 1024, "no datagram is larger than the tunnel takes");

	PairType bad;
	bad.Road = {5, 5, 60, 80};
	double const rough = bad.Send(bytes, 240s);
	std::printf("   %.1f s with 5%% lost, 5%% doubled and 80 ms of jitter, %u of %u segments repeated\n", rough, bad.Left.Segments_Repeated(), bad.Left.Segments_Sent());
	Check(rough > 0, "a stream survives lost, doubled and reordered datagrams");

	PairType awful;
	awful.Road = {30, 0, 100, 50};
	Check(awful.Send(Noise(100000, 2), 240s) > 0, "and a road that loses a third");

	PairType empty;
	Check(empty.Send(Bytes(), 10s) > 0, "a stream may end without a byte");

	PairType cut;
	cut.Road.LossPercent = 100;
	cut.Left.Write(bytes.data(), 5000);
	for (int step = 0; step < 21 * 200; step++) {
		cut.Step();
	}
	Check(cut.Left.Is_Lost(cut.Now), "a link that hears nothing is lost");
	Check(cut.Left.Segments_Sent() < 100, "and has not flooded the road");

	PairType quiet;
	for (int step = 0; step < 60 * 200; step++) {
		quiet.Step();
	}
	Check(!quiet.Left.Is_Lost(quiet.Now) && !quiet.Right.Is_Lost(quiet.Now), "a link with nothing to say stays up");
}


void Check_Hostile_Packets(void)
{
	Clock::time_point const now{std::chrono::hours(1)};
	RelayLinkClass link(KEY, now);
	RelayLinkClass sender(KEY, now);
	RelayLinkClass stranger(KEY + 1, now);
	Bytes const text{'a', 'b', 'c'};
	sender.Write(text.data(), text.size());
	stranger.Write(text.data(), text.size());
	Bytes const good = sender.Next_Packet(now, RelayLinkClass::SEGMENT_LIMIT);
	Bytes const foreign = stranger.Next_Packet(now, RelayLinkClass::SEGMENT_LIMIT);
	Check(!link.Receive(foreign.data(), foreign.size(), now) && !link.Has_Heard(), "a datagram with another key is ignored");

	bool cut_ignored = true;
	for (std::size_t length = 0; length < RelayLinkClass::DATA_HEADER; length++) {
		cut_ignored = !link.Receive(good.data(), std::min(length, good.size()), now) && cut_ignored;
	}
	Check(cut_ignored, "a datagram cut in its header is ignored");

	// Every kind of nonsense behind the right key, from somebody who was let in. The numbers are often near those that make sense.
	constexpr std::size_t KIND_AT = 3;
	constexpr std::size_t BODY_AT = 12;
	std::mt19937 random(3);
	int taken = 0;
	std::size_t most_read = 0;
	Clock::time_point later = now;
	for (int life = 0; life < 200; life++) {
		RelayLinkClass victim(KEY, now);
		for (int round = 0; round < 2000; round++) {
			bool const is_data = random() % 2 == 0;
			Bytes packet = good;
			packet[KIND_AT] = static_cast<std::uint8_t>(random() % 16 == 0 ? random() : is_data ? 1 : 2);
			packet.resize(is_data ? RelayLinkClass::DATA_HEADER + random() % 40 : BODY_AT + 4 + 2 + 16);
			for (std::size_t at = BODY_AT; at < packet.size(); at++) {
				packet[at] = static_cast<std::uint8_t>(random());
			}
			if (random() % 4 != 0) {
				std::fill(packet.begin() + BODY_AT + 1, packet.begin() + BODY_AT + 4, std::uint8_t(0));
			}
			if (is_data) {
				packet[RelayLinkClass::DATA_HEADER - 1] = random() % 500 == 0;
			}
			later += 1ms;
			taken += victim.Receive(packet.data(), packet.size(), later);
			victim.Write(text.data(), text.size());
			victim.Next_Packet(later, RelayLinkClass::SEGMENT_LIMIT);
			if (random() % 100 == 0) {
				most_read = std::max(most_read, victim.Read().size());
			}
		}
	}
	Check(taken > 300000 && most_read > 0 && most_read <= RelayLinkClass::INPUT_LIMIT, "nonsense behind the right key does no harm");
}


void Check_Packing(void)
{
	Bytes text;
	for (int line = 0; line < 20000; line++) {
		std::string const words = "frame " + std::to_string(line) + " hash " + std::to_string(line * 7919) + "\n";
		text.insert(text.end(), words.begin(), words.end());
	}
	StreamPackerClass packer;
	StreamUnpackerClass unpacker;
	Bytes unpacked;
	std::size_t packed_size = 0;
	bool in_step = true;
	for (std::size_t at = 0; at < text.size(); at += 1000) {
		std::size_t const count = std::min<std::size_t>(1000, text.size() - at);
		Bytes packed;
		in_step = packer.Pack(text.data() + at, count, packed) && unpacker.Unpack(packed.data(), packed.size(), unpacked, 1 << 20) && unpacked.size() == at + count && in_step;
		packed_size += packed.size();
	}
	Check(in_step && unpacked == text, "each piece of a packed stream can be read at once");
	Check(packed_size < text.size() / 2, "and the stream shrinks");

	StreamPackerClass other;
	Bytes bomb;
	other.Pack(Bytes(1 << 20).data(), 1 << 20, bomb);
	StreamUnpackerClass victim;
	Bytes out;
	Check(!victim.Unpack(bomb.data(), bomb.size(), out, 1000) && out.size() <= 1000, "a small packet cannot unpack to more than the limit");
	StreamUnpackerClass confused;
	Bytes const noise = Noise(5000, 4);
	Check(!confused.Unpack(noise.data(), noise.size(), out, 1 << 20), "damaged bytes are refused");
}


void Check_Request(void)
{
	CnCNetWatchRequestType request;
	request.Channel = "#cncnet-yr-game1234567890";
	request.TunnelId = 0xDEADBEEF;
	request.Nonce = 77;
	request.Proof = CnCNet_Watch_Proof(request, "Anna", "secret");
	std::string const text = CnCNet_Format_Watch_Request(request);
	Check(CnCNet_Parse_Watch_Request(text) == request, "a request survives the trip");
	Check(text.find("secret") == std::string::npos, "and does not tell the password");
	Check(request.Proof != CnCNet_Watch_Proof(request, "Bert", "secret") && request.Proof != CnCNet_Watch_Proof(request, "Anna", "wrong"),
		"a proof holds for one person and one password");
	CnCNetWatchRequestType again = request;
	again.Nonce = 78;
	Check(CnCNet_Watch_Proof(again, "Anna", "secret") != request.Proof && CnCNet_Watch_Key(again, "secret") != CnCNet_Watch_Key(request, "secret"),
		"and for one request, as the key does");

	bool cut_refused = true;
	for (std::size_t length = 0; length < text.size(); length++) {
		cut_refused = !CnCNet_Parse_Watch_Request(text.substr(0, length)) && cut_refused;
	}
	Check(cut_refused && !CnCNet_Parse_Watch_Request(text + ";x") && !CnCNet_Parse_Watch_Request("2" + text.substr(1)), "a request that makes no sense, or of another revision, is refused");

	CnCNetWatchAnswerType answer;
	answer.Nonce = 77;
	answer.Verdict = CnCNetWatchVerdict::WELCOME;
	answer.TunnelHost = "192.0.2.1";
	answer.TunnelPort = 50001;
	answer.TunnelId = 5;
	std::string const welcome = CnCNet_Format_Watch_Answer(answer);
	Check(CnCNet_Parse_Watch_Answer(welcome) == answer, "a welcome survives the trip");
	CnCNetWatchAnswerType refusal;
	refusal.Nonce = 77;
	refusal.Verdict = CnCNetWatchVerdict::FULL;
	Check(CnCNet_Parse_Watch_Answer(CnCNet_Format_Watch_Answer(refusal)) == refusal, "a refusal too");
	Check(!CnCNet_Parse_Watch_Answer("1;0000004d;0") && !CnCNet_Parse_Watch_Answer("1;0000004d;6") && !CnCNet_Parse_Watch_Answer("1;0000004d;-1")
		&& !CnCNet_Parse_Watch_Answer("1;0000004d;0;192.0.2.1;0;00000005") && !CnCNet_Parse_Watch_Answer("1;0000004d;0;192.0.2.1;70000;00000005"),
		"an answer that makes no sense is refused");

	int mistaken = 0;
	bool all_marked = true;
	for (std::uint32_t number = 0; number < 10000; number++) {
		all_marked = CnCNet_Is_Watch_Room("#cncnet-yr-game" + CnCNet_Watch_Room_Digits(number * 997)) && all_marked;
		char digits[16];
		std::snprintf(digits, sizeof(digits), "%07u", number * 997 % 10000000u);
		mistaken += CnCNet_Is_Watch_Room("#cncnet-yr-game" + std::string(digits));
	}
	Check(all_marked, "a room of ours is known by its digits");
	Check(mistaken == 0 && !CnCNet_Is_Watch_Room("") && !CnCNet_Is_Watch_Room("#cncnet-yr-game") && !CnCNet_Is_Watch_Room("#cncnet-yr-game1234567890123"),
		"a room of another client or an older version is not");
}


// A stand-in for the CnCNet server on this machine: it brings a datagram to whoever last sent one with that number, and loses some.
class TunnelClass
{
	public:

		explicit TunnelClass(int loss_percent) : LossPercent(loss_percent)
		{
			Handle = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
			sockaddr_in own{};
			own.sin_family = AF_INET;
			own.sin_addr.s_addr = LOOPBACK;
			AddressLength length = sizeof(own);
			bind(Handle, reinterpret_cast<sockaddr *>(&own), sizeof(own));
			getsockname(Handle, reinterpret_cast<sockaddr *>(&own), &length);
			Port = ntohs(own.sin_port);
			Set_Non_Blocking(Handle);
			Thread = std::thread([this](void) { Run(); });
		}

		~TunnelClass(void)
		{
			Stopping = true;
			Thread.join();
			Close_Native(Handle);
		}

		std::uint16_t Port = 0;
		std::atomic<bool> IsCut{false};
		std::atomic<std::size_t> Largest{0};
		std::atomic<std::size_t> Carried{0};

	private:

		void Run(void)
		{
			std::mt19937 random(11);
			std::map<std::uint32_t, sockaddr_in> known;
			char buffer[2048];
			while (!Stopping) {
				sockaddr_in from{};
				AddressLength length = sizeof(from);
				int const read = static_cast<int>(recvfrom(Handle, buffer, sizeof(buffer), 0, reinterpret_cast<sockaddr *>(&from), &length));
				if (read < 8) {
					std::this_thread::sleep_for(1ms);
					continue;
				}
				Largest = std::max(Largest.load(), static_cast<std::size_t>(read));
				auto const * bytes = reinterpret_cast<std::uint8_t const *>(buffer);
				known[Read_U32_LE(bytes)] = from;
				auto const to = known.find(Read_U32_LE(bytes + 4));
				if (to != known.end() && !IsCut && static_cast<int>(random() % 100) >= LossPercent) {
					Carried += static_cast<std::size_t>(read);
					sendto(Handle, buffer, read, 0, reinterpret_cast<sockaddr *>(&to->second), sizeof(to->second));
				}
			}
		}

		int LossPercent;
		NativeSocket Handle;
		std::thread Thread;
		std::atomic<bool> Stopping{false};
};


WatchStream::IdentityType Sample_Identity(void)
{
	return(WatchStream::IdentityType{"0123abcd/x64/010203;1790000000;Beta", "none"});
}


WatchStream::ServerSettings Relayed_Settings(void)
{
	WatchStream::ServerSettings settings;
	settings.Address = LOOPBACK;
	settings.Delay = 0ms;
	settings.IsRelayed = true;
	return(settings);
}


// A spectator with their lobby's end of the relay.
struct WatcherType
{
	WatchRelayGuestClass Relay;
	WatchStream::ClientClass Client;
	std::vector<Bytes> Pieces;

	bool Start(TunnelClass const & tunnel, std::uint32_t own_id, std::uint32_t host_id, std::uint64_t key)
	{
		if (!Relay.Start("127.0.0.1", tunnel.Port, own_id, host_id, key)) {
			return(false);
		}
		Client.Start("127.0.0.1", Relay.Port(), Sample_Identity(), "Watcher");
		return(true);
	}

	void Pump(void)
	{
		for (Bytes & piece : Client.Take()) {
			Pieces.push_back(std::move(piece));
		}
	}

	bool Has(std::size_t count, std::chrono::milliseconds limit = 20s)
	{
		return(Wait_For([&]() { Pump(); return(Pieces.size() >= count); }, limit));
	}

	bool Ends(WatchStream::ClientEnd end, std::chrono::milliseconds limit = 20s)
	{
		bool const ended = Wait_For([&]() { return(Client.State() == WatchStream::ClientState::ENDED); }, limit);
		Pump();
		return(ended && Client.End() == end);
	}
};


void Check_Whole_Way(int loss_percent)
{
	std::printf("   through a tunnel that loses %d%%\n", loss_percent);
	TunnelClass tunnel(loss_percent);
	WatchStream::ServerClass match;
	match.Open(Relayed_Settings(), Sample_Identity());
	Bytes const header = Noise(200000, 5);
	match.Append(header);
	match.Append(Bytes(10, 1));

	WatchRelayHostClass host;
	Check(host.Start("127.0.0.1", tunnel.Port, 1000, match.Port()), "the host's relay starts");
	host.Admit(2001, KEY, "Anna");
	WatcherType anna;
	Check(anna.Start(tunnel, 2001, 1000, KEY) && anna.Has(2) && anna.Pieces[0] == header && anna.Pieces[1] == Bytes(10, 1), "a spectator gets the match so far");

	WatcherType uninvited;
	uninvited.Start(tunnel, 2002, 1000, KEY);
	WatcherType guessing;
	guessing.Start(tunnel, 2003, 1000, KEY + 1);
	host.Admit(2003, KEY, "Carl");

	host.Admit(2004, KEY + 4, "Bert");
	WatcherType bert;
	Check(bert.Start(tunnel, 2004, 1000, KEY + 4) && bert.Has(2) && bert.Pieces == anna.Pieces, "a second one gets the same, though all come from one address");
	uninvited.Pump();
	guessing.Pump();
	Check(uninvited.Pieces.empty() && guessing.Pieces.empty() && match.Watchers() == 2, "one who was not let in or has the wrong key gets nothing");

	match.Append(Bytes(20, 2));
	Check(anna.Has(3) && bert.Has(3), "what comes later reaches both");

	std::vector<WatchStream::WatcherType> const people = match.List();
	Check(people.size() == 2 && people.front().Name == "Anna" && people.back().Name == "Bert", "the match knows both by the names the host's lobby let in");
	match.Remove(people.back().ID);
	Check(bert.Ends(WatchStream::ClientEnd::REMOVED) && Wait_For([&]() { return(host.Was_Removed("Bert")); }) && !host.Was_Removed("Anna"),
		"a removed spectator is told, and the host's lobby knows it");
	Check(host.Was_Removed("bERT"), "whatever the case of the name");
	match.Append(Bytes(30, 3));
	Check(anna.Has(4), "the others stay, whatever their address");

	Bytes const rest = Noise(300000, 6);
	match.Append(rest);
	match.Finish(true);
	Check(Wait_For([&]() { return(!match.Is_Running()); }, 5s), "the match can close before the rest has crossed the tunnel");
	host.End_Match();
	Check(anna.Ends(WatchStream::ClientEnd::COMPLETE, 40s) && anna.Pieces.size() == 5 && anna.Pieces.back() == rest, "the spectator still gets the rest and is told the match is complete");
	Check(Wait_For([&]() { auto const left = host.Watching(); return(std::find(left.begin(), left.end(), "Anna") == left.end()); }), "and is forgotten then");
	Check(tunnel.Largest <= 1024, "no datagram is larger than the tunnel takes");
}


void Check_Places(void)
{
	TunnelClass tunnel(0);
	WatchStream::ServerClass match;
	WatchStream::ServerSettings settings = Relayed_Settings();
	settings.HelloTime = 200ms;
	match.Open(settings, Sample_Identity());
	match.Append(Bytes(100, 1));
	WatchRelayHostClass host;
	host.Start("127.0.0.1", tunnel.Port, 1000, match.Port());

	host.Admit(2001, KEY, "Dora[1]");
	host.Admit(2002, KEY + 1, "dORA{1}");
	Check(host.Watching().size() == 1, "a name in another case takes no second place");

	// Says that it is there, but never Hello, and never that it got something.
	host.Admit(2003, KEY + 2, "Mute");
	TunnelSocketClass mute;
	mute.Open("127.0.0.1", tunnel.Port, 2003);
	auto const is_there = [&host](void) {
		std::vector<std::string> const people = host.Watching();
		return(std::find(people.begin(), people.end(), "Mute") != people.end());
	};
	Clock::time_point const begin = Clock::now();
	while (is_there() && Clock::now() - begin < 30s) {
		mute.Send(1000, RelayLinkClass(KEY + 2, Clock::now()).Next_Packet(Clock::now(), 0));
		std::this_thread::sleep_for(100ms);
	}
	std::printf("   it kept its place for %.1f s\n", std::chrono::duration<double>(Clock::now() - begin).count());
	Check(!is_there(), "one whom the match does not serve loses the place");
}


void Check_Rate(void)
{
	TunnelClass tunnel(0);
	WatchStream::ServerClass match;
	match.Open(Relayed_Settings(), Sample_Identity());
	match.Append(Noise(2000000, 8));
	WatchRelayHostClass host;
	host.Start("127.0.0.1", tunnel.Port, 1000, match.Port());
	std::vector<std::unique_ptr<WatcherType>> people;
	for (std::uint32_t number = 0; number < 4; number++) {
		host.Admit(3000 + number, KEY + number, "Watcher " + std::to_string(number));
		people.push_back(std::make_unique<WatcherType>());
		people.back()->Start(tunnel, 3000 + number, 1000, KEY + number);
	}
	Wait_For([&]() { return(match.Watchers() == 4); });
	std::size_t const before = tunnel.Carried;
	Clock::time_point const begin = Clock::now();
	std::this_thread::sleep_for(4s);
	double const rate = static_cast<double>(tunnel.Carried - before) / std::chrono::duration<double>(Clock::now() - begin).count();
	std::printf("   four spectators take %.0f bytes a second together\n", rate);
	Check(rate > WatchRelayHostClass::BYTES_PER_SECOND * 0.5 && rate < WatchRelayHostClass::BYTES_PER_SECOND * 1.25, "all spectators share one rate");
}


void Check_Lost_Host(void)
{
	TunnelClass tunnel(0);
	WatchStream::ServerClass match;
	match.Open(Relayed_Settings(), Sample_Identity());
	match.Append(Bytes(100, 1));
	auto host = std::make_unique<WatchRelayHostClass>();
	host->Start("127.0.0.1", tunnel.Port, 1000, match.Port());
	host->Admit(2001, KEY, "Anna");
	WatcherType anna;
	anna.Start(tunnel, 2001, 1000, KEY);
	Check(anna.Has(1), "a spectator watches");
	host.reset();
	Check(anna.Ends(WatchStream::ClientEnd::LOST, 40s), "and is told when the host is gone");
}

}


int main(void)
{
	WinsockGuard network;
	Check_Link();
	Check_Hostile_Packets();
	Check_Packing();
	Check_Request();
	Check_Whole_Way(0);
	Check_Whole_Way(5);
	Check_Places();
	Check_Rate();
	Check_Lost_Host();
	std::printf(Failures == 0 ? "all passed\n" : "%d failed\n", Failures);
	return(Failures == 0 ? 0 : 1);
}
