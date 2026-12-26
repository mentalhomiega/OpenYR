/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Pins how a match reaches late spectators: what is held back and for how long, who is let in, and
// that nothing one connection does or leaves undone holds up the host or the others.

#include "cncnet/cncnetnative.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#include "cncnet/tcpstream.h"
#include "littleendian.h"
#include "watchstream.h"

namespace {

using namespace WatchStream;
using namespace std::chrono_literals;

constexpr std::uint32_t LOOPBACK = 0x0100007F;
int Failures = 0;


void Check(bool condition, char const * what)
{
	std::printf("%-88s %s\n", what, condition ? "ok" : "FAILED");

	if (!condition) {
		Failures++;
	}
}


template<class Condition>
bool Wait_For(Condition condition, std::chrono::milliseconds limit = 5s)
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


IdentityType Sample_Identity(void)
{
	return(IdentityType{"0123abcd/x64/010203;1790000000;Beta", "none"});
}


ServerSettings Quick_Settings(void)
{
	ServerSettings settings;
	settings.Address = LOOPBACK;
	settings.Delay = 0ms;
	return(settings);
}


Bytes Piece(std::uint8_t value, std::size_t length)
{
	return(Bytes(length, value));
}


// Everything a client got, taken as it arrives.
struct SpectatorType
{
	ClientClass Client;
	std::vector<Bytes> Pieces;

	void Pump(void)
	{
		for (Bytes & piece : Client.Take()) {
			Pieces.push_back(std::move(piece));
		}
	}

	bool Has(std::size_t count, std::chrono::milliseconds limit = 5s)
	{
		return(Wait_For([&]() { Pump(); return(Pieces.size() >= count); }, limit));
	}

	bool Ends(ClientEnd end)
	{
		bool const ended = Wait_For([&]() { return(Client.State() == ClientState::ENDED); });
		Pump();
		return(ended && Client.End() == end);
	}
};


bool Send(TCPStreamClass & stream, Bytes const & bytes)
{
	return(stream.Send_All(std::string_view(reinterpret_cast<char const *>(bytes.data()), bytes.size()), 2000));
}


// True when the other side closes the connection in time. What it sends before that is dropped.
bool Is_Closed(TCPStreamClass & stream, std::chrono::milliseconds limit)
{
	return(Wait_For([&]() {
		char buffer[4096];
		return(stream.Receive(buffer, sizeof(buffer), 1) < 0);
	}, limit));
}


// The address 127.0.0.<number> of this machine, in network order.
std::uint32_t Loopback(int number)
{
	return(htonl(0x7F000000u + static_cast<std::uint32_t>(number)));
}


// Connects to a server on this machine from one of its loopback addresses.
bool Connect_From(NativeSocket & handle, std::uint32_t address, std::uint16_t port)
{
	handle = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	sockaddr_in from{};
	from.sin_family = AF_INET;
	from.sin_addr.s_addr = address;
	sockaddr_in to{};
	to.sin_family = AF_INET;
	to.sin_addr.s_addr = LOOPBACK;
	to.sin_port = htons(port);
	return(bind(handle, reinterpret_cast<sockaddr *>(&from), sizeof(from)) == 0
		&& connect(handle, reinterpret_cast<sockaddr *>(&to), sizeof(to)) == 0);
}


// Holds open connections from another address of this machine that say nothing.
class SilentGuestsClass
{
	public:

		SilentGuestsClass(std::uint16_t port, int count)
		{
			for (int index = 0; index < count; index++) {
				NativeSocket handle;
				Connected += Connect_From(handle, Loopback(2), port);
				Handles.push_back(handle);
			}
		}

		~SilentGuestsClass(void)
		{
			for (NativeSocket handle : Handles) {
				Close_Native(handle);
			}
		}

		int Connected = 0;

	private:

		std::vector<NativeSocket> Handles;
};


bool Connect(TCPStreamClass & stream, std::uint16_t port)
{
	std::string error;
	return(stream.Connect("127.0.0.1", port, 2000, error));
}


Bytes Hello_Message(IdentityType const & identity)
{
	Bytes out;
	Put_Message(out, MessageType::HELLO, Encode_Hello(identity, "Watcher"));
	return(out);
}


// A spectator without a thread of its own, from one of this machine's loopback addresses. It reads what it is sent and drops it,
// but keeps count.
class BareSpectatorClass
{
	public:

		BareSpectatorClass(int number, std::uint16_t port)
		{
			Bytes const hello = Hello_Message(Sample_Identity());
			IsConnected = Connect_From(Handle, Loopback(number), port)
				&& send(Handle, reinterpret_cast<char const *>(hello.data()), static_cast<int>(hello.size()), 0) == static_cast<int>(hello.size());
			Set_Non_Blocking(Handle);
		}

		~BareSpectatorClass(void) { Close_Native(Handle); }

		// Reads what is there.
		void Pump(void)
		{
			char buffer[65536];
			int length;
			while ((length = static_cast<int>(recv(Handle, buffer, sizeof(buffer), 0))) > 0) {
				Received += static_cast<std::size_t>(length);
			}
		}

		bool IsConnected = false;
		std::size_t Received = 0;

	private:

		NativeSocket Handle;
};


void Check_Messages(void)
{
	IdentityType identity;
	std::uint32_t revision = 0;
	std::string name;
	Bytes const hello = Encode_Hello(Sample_Identity(), "Watcher");
	Check(Decode_Hello(hello, revision, identity, name) && revision == REVISION && identity == Sample_Identity() && name == "Watcher", "a hello survives the trip");

	bool cut_refused = true;
	for (std::size_t length = 0; length < hello.size(); length++) {
		cut_refused = cut_refused && !Decode_Hello(Bytes(hello.begin(), hello.begin() + static_cast<std::ptrdiff_t>(length)), revision, identity, name);
	}
	Check(cut_refused, "a hello cut anywhere is refused");

	Bytes longer = hello;
	longer.push_back(0);
	Check(!Decode_Hello(longer, revision, identity, name), "a hello with bytes left over is refused");

	Bytes lying = hello;
	lying[12] = lying[13] = lying[14] = lying[15] = 0xFF;
	Check(!Decode_Hello(lying, revision, identity, name), "a text length past the end is refused");

	// What another build or a hand-made program may put where the name goes.
	Bytes hostile(hello.begin(), hello.end() - 11);
	Put_Text_LE(hostile, "\x1b[31m\n<b>Boss</b>\x01\xFF\xE2\x80\xAE" + std::string(300, 'x'));
	Check(Decode_Hello(hostile, revision, identity, name) && name.size() == NAME_LIMIT && name.starts_with("[31m<b>Boss</b>x"),
		"a name loses what cannot be shown, and its length is limited");
	Check(Clean_Name("  \t\r\n ") == "Spectator" && Clean_Name("") == "Spectator" && Clean_Name("\xE2\x80\x8B\xCC\x81\xD2\x89\xE3\x85\xA4") == "Spectator",
		"a name with nothing to show is replaced");
	Check(Clean_Name(" Zo\xC3\xAB  \xD0\x98 ") == "Zo\xC3\xAB  \xD0\x98", "letters of other languages stay");
	std::string const wide = Clean_Name(std::string(62, 'a') + "\xC3\xAB");
	Check(wide == std::string(62, 'a'), "a letter is not cut in half");

	Bytes other = hello;
	other[8] = 99;
	other.resize(12);
	Check(Decode_Hello(other, revision, identity, name) && revision == 99, "a hello of another revision is known as one");

	AnswerType answer;
	answer.Revision = REVISION;
	answer.Verdict = VerdictType::OTHER_GAME;
	answer.Wait = 77;
	answer.Host = Sample_Identity();
	AnswerType read;
	Bytes encoded = Encode_Answer(answer);
	Check(Decode_Answer(encoded, read) && read.Verdict == VerdictType::OTHER_GAME && read.Wait == 77 && read.Host == Sample_Identity(),
		"an answer survives the trip");
	encoded[4] = static_cast<std::uint8_t>(VerdictType::REMOVED) + 1;
	Check(!Decode_Answer(encoded, read), "an unknown verdict is refused");
}


void Check_Stream(void)
{
	ServerClass server;
	Check(server.Open(Quick_Settings(), Sample_Identity()), "a server opens a free port");

	server.Append(Piece('h', 300000));
	server.Append(Piece(1, 10));
	server.Append(Piece(2, 20));

	SpectatorType first;
	first.Client.Start("127.0.0.1", server.Port(), Sample_Identity(), "First");
	Check(first.Has(3) && first.Pieces[0] == Piece('h', 300000) && first.Pieces[1] == Piece(1, 10) && first.Pieces[2] == Piece(2, 20),
		"a late spectator gets everything so far, in order");

	server.Append(Piece(3, 30));
	Check(first.Has(4) && first.Pieces[3] == Piece(3, 30), "and what comes after");

	SpectatorType second;
	second.Client.Start("127.0.0.1", server.Port(), Sample_Identity(), "Watcher");
	Check(second.Has(4) && second.Pieces == first.Pieces && server.Watchers() == 2, "a second one gets the same");

	first.Client.Stop();
	Check(Wait_For([&]() { return(server.Watchers() == 1); }), "one that leaves is forgotten");

	server.Append(Piece(4, 40));
	server.Finish(false);
	Check(second.Ends(ClientEnd::COMPLETE) && second.Pieces.size() == 5, "the other gets the rest and is told the match is complete");
	std::uint16_t const port = server.Port();
	Check(Wait_For([&]() { return(!server.Is_Running()); }), "a server with nothing left to send stops by itself");
	TCPStreamClass late;
	Check(port != 0 && server.Port() == port && !Connect(late, port), "and its port is closed then");
}


// People who keep coming do not keep a finished match going.
void Check_End_Under_Load(void)
{
	ServerClass server;
	server.Open(Quick_Settings(), Sample_Identity());
	server.Append(Piece('h', 10));
	std::atomic<bool> done{false};
	std::thread crowd([&]() {
		std::vector<std::unique_ptr<TCPStreamClass>> held;
		while (!done.load()) {
			held.push_back(std::make_unique<TCPStreamClass>());
			Connect(*held.back(), server.Port());
			if (held.size() > 20) {
				held.erase(held.begin());
			}
			std::this_thread::sleep_for(20ms);
		}
	});
	std::this_thread::sleep_for(500ms);
	server.Finish(true);
	bool const stopped = Wait_For([&]() { return(!server.Is_Running()); }, 8s);
	done = true;
	crowd.join();
	Check(stopped, "a finished match ends though people keep coming");
}


void Check_Delay(void)
{
	ServerSettings settings = Quick_Settings();
	settings.Delay = 700ms;
	ServerClass server;
	server.Open(settings, Sample_Identity());
	auto const start = Clock::now();
	server.Append(Piece('h', 10));

	SpectatorType watcher;
	watcher.Client.Start("127.0.0.1", server.Port(), Sample_Identity(), "Watcher");
	Check(Wait_For([&]() { return(watcher.Client.State() == ClientState::WAITING); }), "a spectator is welcomed before the first bytes are due");
	Check(watcher.Has(1) && Clock::now() - start >= 700ms, "and gets nothing until the delay has passed");

	auto const later = Clock::now();
	server.Append(Piece(1, 10));
	Check(watcher.Has(2) && Clock::now() - later >= 700ms, "each piece is held back as long");

	server.Append(Piece(2, 10));
	auto const left = Clock::now();
	server.Finish(false);
	Check(watcher.Ends(ClientEnd::COMPLETE) && watcher.Pieces.size() == 3 && Clock::now() - left >= 600ms,
		"when the host leaves an undecided match the rest is still held back");

	settings.Delay = 1h;
	server.Open(settings, Sample_Identity());
	server.Append(Piece('h', 10));
	server.Append(Piece(1, 10));
	SpectatorType other;
	other.Client.Start("127.0.0.1", server.Port(), Sample_Identity(), "Watcher");
	Check(Wait_For([&]() { return(other.Client.State() == ClientState::WAITING); }) && other.Client.Seconds_Left() > 3500, "the time to wait is told");
	server.Finish(true);
	Check(other.Ends(ClientEnd::COMPLETE) && other.Pieces.size() == 3 && other.Pieces[1].empty() && other.Pieces[2] == Piece(1, 10),
		"a decided match is sent to its end at once, with a mark where that happened");
}


void Check_Refusals(void)
{
	ServerClass server;
	server.Open(Quick_Settings(), Sample_Identity());
	server.Append(Piece('h', 10));

	IdentityType other = Sample_Identity();
	other.Mods = "A Mod/1.0/abcd";
	SpectatorType stranger;
	stranger.Client.Start("127.0.0.1", server.Port(), other, "Watcher");
	Check(stranger.Ends(ClientEnd::REFUSED) && stranger.Client.Answer().Verdict == VerdictType::OTHER_GAME
		&& stranger.Client.Answer().Host == Sample_Identity() && stranger.Pieces.empty(), "another mod is refused and told what the host has");

	{
		TCPStreamClass stream;
		Connect(stream, server.Port());
		Bytes hello = Encode_Hello(Sample_Identity(), "Watcher");
		hello[8] = 99;
		Bytes message;
		Put_Message(message, MessageType::HELLO, hello);
		Send(stream, message);
		char buffer[4096];
		int received = 0;
		Wait_For([&]() { received = stream.Receive(buffer, sizeof(buffer), 10); return(received != 0); });
		Check(received > 10 && buffer[0] == 'A' && buffer[9] == static_cast<char>(VerdictType::OTHER_PROTOCOL), "another revision is refused");
	}

	std::vector<std::unique_ptr<SpectatorType>> watchers;
	for (int index = 0; index < WATCHER_LIMIT; index++) {
		watchers.push_back(std::make_unique<SpectatorType>());
		watchers.back()->Client.Start("127.0.0.1", server.Port(), Sample_Identity(), "Watcher");
		watchers.back()->Has(1);
	}
	SpectatorType extra;
	extra.Client.Start("127.0.0.1", server.Port(), Sample_Identity(), "Watcher");
	Check(extra.Ends(ClientEnd::REFUSED) && extra.Client.Answer().Verdict == VerdictType::FULL && server.Watchers() == WATCHER_LIMIT,
		"one spectator too many is refused");

	SpectatorType nobody;
	std::uint16_t const port = server.Port();
	server.Close();
	Check(watchers[0]->Ends(ClientEnd::LOST), "a server that closes loses its spectators");
	nobody.Client.Start("127.0.0.1", port, Sample_Identity(), "Watcher");
	Check(nobody.Ends(ClientEnd::UNREACHABLE), "a host that is gone cannot be reached");
}


void Check_Hostile_Spectators(void)
{
	ServerSettings settings = Quick_Settings();
	settings.HelloTime = 400ms;
	settings.StallTime = 600ms;
	ServerClass server;
	server.Open(settings, Sample_Identity());
	server.Append(Piece('h', 10));

	{
		TCPStreamClass stream;
		Connect(stream, server.Port());
		Check(!Is_Closed(stream, 200ms) && Is_Closed(stream, 2s), "a connection that says nothing is closed in time");
	}
	{
		TCPStreamClass stream;
		Connect(stream, server.Port());
		Send(stream, Bytes{'G', 0xFF, 0xFF, 0xFF, 0xFF});
		Check(Is_Closed(stream, 300ms), "a hello over its limit is closed at once");
	}
	{
		TCPStreamClass stream;
		Connect(stream, server.Port());
		Send(stream, Bytes{'R', 1, 0, 0, 0, 7});
		Check(Is_Closed(stream, 300ms), "a spectator cannot send records");
	}
	{
		TCPStreamClass stream;
		Connect(stream, server.Port());
		Send(stream, Bytes{'R', 0, 0, 0, 0x7F});
		Check(Is_Closed(stream, 300ms), "nor announce them");
	}
	{
		TCPStreamClass stream;
		Connect(stream, server.Port());
		Bytes bytes = Hello_Message(Sample_Identity());
		bytes.push_back('G');
		Send(stream, bytes);
		Check(Is_Closed(stream, 300ms), "nothing may follow a hello");
	}
	{
		TCPStreamClass stream;
		Connect(stream, server.Port());
		Send(stream, Hello_Message(Sample_Identity()));
		Check(Wait_For([&]() { return(server.Watchers() == 1); }), "a welcome spectator counts");
		Send(stream, Bytes{0});
		Check(Is_Closed(stream, 1s) && Wait_For([&]() { return(server.Watchers() == 0); }), "and is closed when it speaks again");
	}

	{
		ServerSettings patient = Quick_Settings();
		patient.HelloTime = 1min;
		ServerClass other;
		other.Open(patient, Sample_Identity());
		other.Append(Piece('h', 10));
		SilentGuestsClass const silent(other.Port(), 2 * GUEST_LIMIT);
		std::this_thread::sleep_for(1s);
		SpectatorType friendly;
		friendly.Client.Start("127.0.0.1", other.Port(), Sample_Identity(), "Watcher");
		Check(silent.Connected == 2 * GUEST_LIMIT && friendly.Has(1), "one machine's silent connections keep nobody else out");
	}

	std::vector<std::unique_ptr<TCPStreamClass>> flood;
	for (int index = 0; index < 40; index++) {
		flood.push_back(std::make_unique<TCPStreamClass>());
		Connect(*flood.back(), server.Port());
	}
	flood.clear();
	SpectatorType after;
	Wait_For([&]() {
		after.Client.Start("127.0.0.1", server.Port(), Sample_Identity(), "Watcher");
		return(after.Has(1, 1s));
	});
	Check(after.Pieces.size() == 1, "a flood of connections keeps nobody out for long");

	// One that never reads fills its buffers and is dropped, while the other goes on and the host never waits.
	settings.BytesPerSecond = 100 * 1024 * 1024;
	server.Open(settings, Sample_Identity());
	server.Append(Piece('h', 10));
	TCPStreamClass hung;
	Connect(hung, server.Port());
	Send(hung, Hello_Message(Sample_Identity()));
	SpectatorType good;
	good.Client.Start("127.0.0.1", server.Port(), Sample_Identity(), "Watcher");
	Check(good.Has(1) && Wait_For([&]() { return(server.Watchers() == 2); }), "a hung spectator and a good one are in");
	auto longest = Clock::duration::zero();
	for (int index = 0; index < 40; index++) {
		auto const before = Clock::now();
		server.Append(Piece(static_cast<std::uint8_t>(index), 1000000));
		longest = std::max(longest, Clock::now() - before);
	}
	Check(longest < 100ms, "handing over a piece never waits for a spectator");
	Check(good.Has(41, 60s), "the good one gets everything");
	Check(Wait_For([&]() { return(server.Watchers() == 1); }), "the hung one is dropped");
}


void Check_Limits(void)
{
	ServerSettings settings = Quick_Settings();
	settings.BytesPerSecond = 200000;
	ServerClass server;
	server.Open(settings, Sample_Identity());
	server.Append(Piece('h', 200000));
	auto const start = Clock::now();
	SpectatorType watcher;
	watcher.Client.Start("127.0.0.1", server.Port(), Sample_Identity(), "Watcher");
	Check(watcher.Has(1) && Clock::now() - start > 700ms, "spectators together stay under the rate");

	server.Append(Piece(1, RECORDS_LIMIT + 1));
	server.Append(Piece(2, 10));
	Check(watcher.Ends(ClientEnd::STOPPED) && watcher.Pieces.size() == 1, "a match too large to serve stops without a gap");
}


void Check_Removal(void)
{
	ServerClass server;
	server.Open(Quick_Settings(), Sample_Identity());
	server.Append(Piece('h', 10));

	SpectatorType first;
	first.Client.Start("127.0.0.1", server.Port(), Sample_Identity(), "One");
	first.Has(1);
	SpectatorType second;
	second.Client.Start("127.0.0.1", server.Port(), Sample_Identity(), "Two\n");
	second.Has(1);
	std::vector<WatchStream::WatcherType> list;
	bool const listed = Wait_For([&]() { list = server.List(); return(list.size() == 2); });
	Check(listed && list[0].Name == "One" && list[1].Name == "Two" && list[0].ID == 1 && list[1].ID == 2 && list[0].Address == LOOPBACK,
		"the host sees who watches, in the order they came");

	server.Remove(99);
	server.Remove(1);
	Check(first.Ends(ClientEnd::REMOVED), "a removed spectator is told so");
	server.Append(Piece(1, 10));
	Check(second.Has(2) && server.List().size() == 1 && server.List()[0].ID == 2, "the other one watches on");

	SpectatorType again;
	again.Client.Start("127.0.0.1", server.Port(), Sample_Identity(), "Another name");
	Check(again.Ends(ClientEnd::REFUSED) && again.Client.Answer().Verdict == VerdictType::REMOVED && again.Pieces.empty(),
		"nobody at its address comes back, under any name");
	{
		BareSpectatorClass const elsewhere(3, server.Port());
		Check(elsewhere.IsConnected && Wait_For([&]() { return(server.Watchers() == 2); }), "another address still gets in");
	}

	server.Open(Quick_Settings(), Sample_Identity());
	server.Append(Piece('h', 10));
	SpectatorType next;
	next.Client.Start("127.0.0.1", server.Port(), Sample_Identity(), "One");
	Check(next.Has(1), "the next match knows nothing of it");

	// In the middle of a long header, with most of it still to go out.
	ServerSettings slow = Quick_Settings();
	slow.BytesPerSecond = 200000;
	server.Open(slow, Sample_Identity());
	server.Append(Piece('h', 5000000));
	SpectatorType loading;
	loading.Client.Start("127.0.0.1", server.Port(), Sample_Identity(), "Loading");
	Check(Wait_For([&]() { return(loading.Client.Header_Percent().value_or(0) > 0); }), "how much of a long header is here is told");
	auto const start = Clock::now();
	server.Remove(1);
	Check(loading.Ends(ClientEnd::REMOVED) && loading.Pieces.empty() && Clock::now() - start < 2s, "a removal does not wait for the header to go out");

	// One that never reads does not hear the reason, but goes all the same.
	ServerSettings fast = Quick_Settings();
	fast.BytesPerSecond = 100 * 1024 * 1024;
	server.Open(fast, Sample_Identity());
	server.Append(Piece('h', 19000000));
	TCPStreamClass hung;
	Connect(hung, server.Port());
	Send(hung, Hello_Message(Sample_Identity()));
	Wait_For([&]() { return(server.Watchers() == 1); });
	std::this_thread::sleep_for(300ms);
	server.Remove(1);
	Check(Wait_For([&]() { return(server.Watchers() == 0); }, 1s), "one that never reads leaves the list at once");
}


// The most spectators that get in under the settings, of those that try from an address each.
int Admitted(ServerSettings const & settings, int count)
{
	ServerClass server;
	server.Open(settings, Sample_Identity());
	server.Append(Piece('h', 10));
	std::vector<std::unique_ptr<BareSpectatorClass>> crowd;
	for (int index = 0; index < count; index++) {
		int const before = server.Watchers();
		crowd.push_back(std::make_unique<BareSpectatorClass>(index + 2, server.Port()));
		Wait_For([&]() { return(server.Watchers() > before); }, 300ms);
	}
	return(server.Watchers());
}


void Check_Many(void)
{
	ServerSettings settings = Quick_Settings();
	Check(Admitted(settings, WATCHER_LIMIT + 3) == 4, "exactly four get in under the usual limit");
	settings.WatcherLimit = WATCHER_CEILING;
	Check(Admitted(settings, 9) == 9, "more than four get in without it");

	{
		ServerClass server;
		server.Open(settings, Sample_Identity());
		server.Append(Piece('h', 10));
		std::vector<std::unique_ptr<BareSpectatorClass>> same;
		for (int index = 0; index < WATCHERS_PER_ADDRESS + 3; index++) {
			same.push_back(std::make_unique<BareSpectatorClass>(2, server.Port()));
			std::this_thread::sleep_for(150ms);
		}
		Check(server.Watchers() == WATCHERS_PER_ADDRESS, "one address holds no more than its share of them");
	}

	// A hundred who come at once, more than one select call can wait for on Windows. Each gets the header and the rest.
	constexpr int CROWD = 100;
	constexpr std::size_t HEADER = 100000;
	ServerClass server;
	server.Open(settings, Sample_Identity());
	server.Append(Piece('h', HEADER));
	SpectatorType early;
	early.Client.Start("127.0.0.1", server.Port(), Sample_Identity(), "Early");
	Check(early.Has(1), "one watches before the crowd comes");

	auto const start = Clock::now();
	std::vector<std::unique_ptr<BareSpectatorClass>> crowd;
	for (int index = 0; index < CROWD; index++) {
		crowd.push_back(std::make_unique<BareSpectatorClass>(index + 2, server.Port()));
	}
	auto const pump = [&]() {
		bool all = true;
		for (auto & each : crowd) {
			each->Pump();
			all = all && each->Received > HEADER;
		}
		return(all);
	};

	// The match goes on meanwhile, and the one who was there before keeps up with it.
	auto longest = Clock::duration::zero();
	std::size_t pieces = 1;
	bool all = false;
	while (!all && Clock::now() - start < 40s) {
		auto const sent = Clock::now();
		server.Append(Piece(1, 200));
		pieces++;
		early.Has(pieces);
		longest = std::max(longest, Clock::now() - sent);
		std::this_thread::sleep_for(20ms);
		all = pump();
	}
	auto const taken = std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - start).count();
	std::printf("  %d spectators in %lld ms, the longest wait of the one before them %lld ms\n", server.Watchers(), static_cast<long long>(taken),
		static_cast<long long>(std::chrono::duration_cast<std::chrono::milliseconds>(longest).count()));
	Check(all && server.Watchers() == CROWD + 1 && server.List().size() == CROWD + 1, "a hundred more get in and get the match");
	Check(early.Pieces.size() == pieces && longest < 1s, "and the one before them never waits long");

	server.Finish(true);
	Check(Wait_For([&]() { pump(); return(early.Client.State() == ClientState::ENDED); }) && early.Client.End() == ClientEnd::COMPLETE,
		"the end reaches it too");
}


// A host that sends the given bytes after taking a hello.
ClientEnd Hostile_Host(Bytes const & bytes)
{
	TCPListenerClass listener;
	listener.Open(LOOPBACK, 0);
	SpectatorType watcher;
	watcher.Client.SilenceTime = 300ms;
	watcher.Client.Start("127.0.0.1", listener.Port(), Sample_Identity(), "Watcher");
	TCPStreamClass stream;
	std::uint32_t address = 0;
	if (!listener.Accept(stream, address, 2000) || address != LOOPBACK) {
		return(ClientEnd::NONE);
	}
	Send(stream, bytes);
	Wait_For([&]() { return(watcher.Client.State() == ClientState::ENDED); });
	return(watcher.Client.End());
}


void Check_Hostile_Host(void)
{
	AnswerType answer;
	answer.Revision = REVISION;
	Bytes welcome;
	Put_Message(welcome, MessageType::ANSWER, Encode_Answer(answer));

	auto after_welcome = [&](Bytes const & more) {
		Bytes bytes = welcome;
		bytes.insert(bytes.end(), more.begin(), more.end());
		return(bytes);
	};
	Check(Hostile_Host({}) == ClientEnd::LOST, "a host that says nothing counts as lost");
	Check(Hostile_Host({'H', 1, 0, 0, 0, 5}) == ClientEnd::DAMAGED, "a header before the answer is refused");
	Check(Hostile_Host(after_welcome({'E', 1, 0, 0, 0, 2})) == ClientEnd::REMOVED, "a removal is told before anything was sent");
	Check(Hostile_Host({'A', 0, 0, 0, 0}) == ClientEnd::DAMAGED, "an empty answer is refused");
	Check(Hostile_Host(after_welcome({'H', 4, 0, 0, 0, 0, 0, 0, 0x7F})) == ClientEnd::DAMAGED, "a header over its limit is refused before it arrives");
	Check(Hostile_Host(after_welcome({'H', 4, 0, 0, 0, 0, 0, 0, 0})) == ClientEnd::DAMAGED, "an empty header is refused");
	Check(Hostile_Host(after_welcome({'P', 1, 0, 0, 0, 5})) == ClientEnd::DAMAGED, "a part without a header is refused");
	Check(Hostile_Host(after_welcome({'H', 4, 0, 0, 0, 2, 0, 0, 0, 'P', 3, 0, 0, 0})) == ClientEnd::DAMAGED, "a part past the end of the header is refused");
	Check(Hostile_Host(after_welcome({'H', 4, 0, 0, 0, 2, 0, 0, 0, 'P', 0, 0, 0, 0})) == ClientEnd::DAMAGED, "an empty part is refused");
	Check(Hostile_Host(after_welcome({'H', 4, 0, 0, 0, 2, 0, 0, 0, 'P', 1, 0, 0, 0, 5, 'R', 1, 0, 0, 0, 5})) == ClientEnd::DAMAGED,
		"records inside the header are refused");
	Check(Hostile_Host(after_welcome({'R', 1, 0, 0, 0, 5})) == ClientEnd::DAMAGED, "records before the header are refused");
	Check(Hostile_Host(after_welcome({'H', 4, 0, 0, 0, 2, 0, 0, 0, 'H', 4, 0, 0, 0, 2, 0, 0, 0})) == ClientEnd::DAMAGED, "a second header is refused");
	Check(Hostile_Host(after_welcome({'D', 0, 0, 0, 0})) == ClientEnd::DAMAGED, "a decision before the header is refused");
	Check(Hostile_Host(after_welcome({'x', 0, 0, 0, 0})) == ClientEnd::DAMAGED, "an unknown message is refused");
	Check(Hostile_Host(after_welcome({'K', 1, 0, 0, 0, 5})) == ClientEnd::DAMAGED, "a keep-alive carries nothing");
	Check(Hostile_Host(after_welcome({'E', 1, 0, 0, 0, 0})) == ClientEnd::COMPLETE, "a match may end before anything was sent");
}

}


int main(void)
{
	Check_Messages();
	Check_Stream();
	Check_End_Under_Load();
	Check_Delay();
	Check_Refusals();
	Check_Hostile_Spectators();
	Check_Limits();
	Check_Removal();
	Check_Many();
	Check_Hostile_Host();
	std::printf(Failures == 0 ? "all passed\n" : "%d failed\n", Failures);
	return(Failures == 0 ? 0 : 1);
}
