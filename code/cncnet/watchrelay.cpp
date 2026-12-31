/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "cncnet/watchrelay.h"

#include "cncnet/cncnetlobby.h"
#include "cncnet/cncnetnative.h"
#include "cncnet/streampack.h"
#include "cncnet/tcpstream.h"
#include "littleendian.h"
#include "watchstream.h"

#include <algorithm>
#include <chrono>
#include <optional>
#include <string_view>
#include <utility>


namespace {

using Bytes = RelayLinkClass::Bytes;
using Clock = RelayLinkClass::Clock;

constexpr std::size_t ENVELOPE = 8;
constexpr char const * LOOPBACK = "127.0.0.1";

// How long a thread sleeps at most, for a datagram that may come.
constexpr int WAIT_MS = 5;

// Datagrams taken in before the thread looks after its connections again.
constexpr int RECEIVE_AT_ONCE = 256;

// What is read from the match at a time, and the most of it that waits for the tunnel. The match closes soon after its end,
// so all of it is taken early; watchstream.h keeps no more than this of a match.
constexpr std::size_t READ_BYTES = 32 * 1024;
constexpr std::size_t WAITING_LIMIT = WatchStream::STREAM_LIMIT;

// The match is asked for a connection this often while it loads. The call holds up the other spectators this long at most.
constexpr std::chrono::milliseconds CONNECT_INTERVAL{2000};
constexpr int CONNECT_TIME_MS = 200;


// The most that one read of packed bytes may unpack to.
constexpr std::size_t UNPACK_LIMIT = 32 * 1024 * 1024;

// Somebody whom the match no longer serves, while it goes on, has this long to take what is under way and then loses the place.
constexpr std::chrono::milliseconds LEAVE_TIME{10000};

// The links end by themselves after this once both sides have nothing more to say.
constexpr std::chrono::milliseconds CLOSE_TIME{3000};


std::string_view Text_Of(Bytes const & bytes, std::size_t from)
{
	return(std::string_view(reinterpret_cast<char const *>(bytes.data()) + from, bytes.size() - from));
}


/// <summary>Moves bytes on without waiting, and drops them from the front of the buffer in large steps.</summary>
/// <returns>bool; Is the connection still good?</returns>
bool Send_Waiting(TCPStreamClass & stream, Bytes & waiting, std::size_t & sent)
{
	while (sent < waiting.size()) {
		int const count = stream.Send_Some(Text_Of(waiting, sent));
		if (count < 0) {
			return(false);
		}
		if (count == 0) {
			break;
		}
		sent += static_cast<std::size_t>(count);
	}
	if (sent == waiting.size()) {
		waiting.clear();
		sent = 0;
	}
	return(true);
}

}


struct TunnelSocketClass::SocketType
{
	WinsockGuard Network;
	NativeSocket Handle = NO_SOCKET;
	sockaddr_in Tunnel{};
};


TunnelSocketClass::TunnelSocketClass(void) = default;


TunnelSocketClass::~TunnelSocketClass(void)
{
	if (Socket != nullptr && Socket->Handle != NO_SOCKET) {
		Close_Native(Socket->Handle);
	}
}


bool TunnelSocketClass::Open(std::string const & tunnel, uint16_t port, uint32_t own_id)
{
	Socket = std::make_unique<SocketType>();
	OwnId = own_id;
	Socket->Tunnel.sin_family = AF_INET;
	Socket->Tunnel.sin_port = htons(port);
	if (!Socket->Network.Started() || inet_pton(AF_INET, tunnel.c_str(), &Socket->Tunnel.sin_addr) != 1) {
		return(false);
	}
	Socket->Handle = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
	if (Socket->Handle == NO_SOCKET) {
		return(false);
	}
	// A tunnel on this machine, as a test's stand-in is, needs no address the network can reach.
	bool const is_local = ntohl(Socket->Tunnel.sin_addr.s_addr) >> 24 == 127;
	sockaddr_in own{};
	own.sin_family = AF_INET;
	own.sin_addr.s_addr = htonl(is_local ? INADDR_LOOPBACK : INADDR_ANY);
	return(Set_Non_Blocking(Socket->Handle) && bind(Socket->Handle, reinterpret_cast<sockaddr *>(&own), sizeof(own)) == 0);
}


void TunnelSocketClass::Send(uint32_t receiver, std::vector<uint8_t> const & packet)
{
	Bytes envelope;
	envelope.reserve(ENVELOPE + packet.size());
	Put_U32_LE(envelope, OwnId);
	Put_U32_LE(envelope, receiver);
	envelope.insert(envelope.end(), packet.begin(), packet.end());
	sendto(Socket->Handle, reinterpret_cast<char const *>(envelope.data()), static_cast<int>(envelope.size()), 0,
		reinterpret_cast<sockaddr const *>(&Socket->Tunnel), sizeof(Socket->Tunnel));
}


bool TunnelSocketClass::Receive(uint32_t & sender, std::vector<uint8_t> & packet, int wait_ms)
{
	uint8_t buffer[2048];
	for (;;) {
		sockaddr_in from{};
		AddressLength length = sizeof(from);
		int const read = static_cast<int>(recvfrom(Socket->Handle, reinterpret_cast<char *>(buffer), sizeof(buffer), 0, reinterpret_cast<sockaddr *>(&from), &length));
		if (read > static_cast<int>(ENVELOPE)) {
			if (from.sin_addr.s_addr != Socket->Tunnel.sin_addr.s_addr || from.sin_port != Socket->Tunnel.sin_port || Read_U32_LE(buffer + 4) != OwnId) {
				continue;
			}
			sender = Read_U32_LE(buffer);
			packet.assign(buffer + ENVELOPE, buffer + read);
			return(true);
		}
		if (read > 0) {
			continue;
		}
		if (wait_ms <= 0) {
			return(false);
		}
		fd_set readable;
		FD_ZERO(&readable);
		FD_SET(Socket->Handle, &readable);
		timeval wait{0, wait_ms * 1000};
		if (select(static_cast<int>(Socket->Handle) + 1, &readable, nullptr, nullptr, &wait) <= 0) {
			return(false);
		}
		wait_ms = 0;
	}
}


// One spectator: the connection to the match on this machine and the link to the spectator's lobby.
struct WatchRelayHostClass::ConnectionType
{
	ConnectionType(uint32_t tunnel_id, uint64_t key, std::string who, Clock::time_point now) : TunnelId(tunnel_id), Key(key), Who(std::move(who)), Link(key, now) {}

	uint32_t TunnelId;
	uint64_t Key;
	std::string Who;
	RelayLinkClass Link;
	TCPStreamClass Match;
	StreamPackerClass Packer;
	Clock::time_point NextConnect{};

	// From the spectator to the match, and from the match to the spectator.
	Bytes ToMatch;
	std::size_t ToMatchSent = 0;
	WatchStream::SplitterClass Greeting;
	bool HasGreeted = false;
	Bytes ToLink;
	std::size_t ToLinkSent = 0;

	WatchStream::SplitterClass Messages;
	bool IsMatchOver = false;		// The match has sent everything, or its connection ended.
	bool HasAll = false;			// The match has sent everything up to the end of its recording.
	bool WasRemoved = false;
	std::optional<Clock::time_point> LeaveBy;

	bool Pump(uint16_t match_port, Clock::time_point now);
	bool Take_Greeting(Bytes const & arrived);
	void Read_Match(void);
};


/// <summary>
/// Hands the match the one message a spectator sends, Hello, once all of it is here. The match gets the name the chat network knows
/// them by in place of the one in the message, so that nobody can appear under the name of somebody else.
/// </summary>
/// <returns>bool; Did the spectator keep to that?</returns>
bool WatchRelayHostClass::ConnectionType::Take_Greeting(Bytes const & arrived)
{
	if (arrived.empty()) {
		return(true);
	}
	if (HasGreeted) {
		return(false);
	}
	Greeting.Add(reinterpret_cast<char const *>(arrived.data()), arrived.size());
	WatchStream::MessageType type;
	WatchStream::Bytes payload;
	auto const limit = [](WatchStream::MessageType asked) { return(asked == WatchStream::MessageType::HELLO ? std::int64_t(WatchStream::HELLO_LIMIT) : -1); };
	WatchStream::SplitterClass::ResultType const result = Greeting.Next(limit, type, payload);
	if (result != WatchStream::SplitterClass::ResultType::MESSAGE) {
		return(result == WatchStream::SplitterClass::ResultType::INCOMPLETE);
	}
	HasGreeted = true;

	std::uint32_t revision = 0;
	WatchStream::IdentityType identity;
	std::string name;
	if (Greeting.Held() != 0 || !WatchStream::Decode_Hello(payload, revision, identity, name)) {
		return(false);
	}
	// The match answers a Hello of another revision itself.
	WatchStream::Put_Message(ToMatch, type, revision == WatchStream::REVISION ? WatchStream::Encode_Hello(identity, Who) : payload);
	return(true);
}


/// <summary>Moves what the match and the spectator have for each other, as far as it goes without waiting.</summary>
/// <returns>bool; Does the connection go on?</returns>
bool WatchRelayHostClass::ConnectionType::Pump(uint16_t match_port, Clock::time_point now)
{
	if (Link.Is_Lost(now)) {
		return(false);
	}

	if (!Take_Greeting(Link.Read())) {
		return(false);
	}

	if (!Match.Is_Open() && !IsMatchOver && Link.Has_Heard() && now >= NextConnect) {
		std::string error;
		NextConnect = now + CONNECT_INTERVAL;
		IsMatchOver = match_port == 0;
		if (match_port != 0) {
			Match.Connect(LOOPBACK, match_port, CONNECT_TIME_MS, error);
		}
	}
	if (Match.Is_Open()) {
		if (Send_Waiting(Match, ToMatch, ToMatchSent)) {
			Read_Match();
		} else {
			IsMatchOver = true;
		}
		if (IsMatchOver || Link.At_End()) {
			Match.Close();
			IsMatchOver = true;
		}
	}

	std::size_t const count = std::min(Link.Room(), ToLink.size() - ToLinkSent);
	Link.Write(ToLink.data() + ToLinkSent, count);
	ToLinkSent += count;
	if (ToLinkSent == ToLink.size()) {
		ToLink.clear();
		ToLinkSent = 0;
		if (IsMatchOver) {
			Link.Finish();
		}
	}
	if (IsMatchOver && !HasAll && match_port != 0) {
		LeaveBy = LeaveBy.value_or(now + LEAVE_TIME);
		if (now >= *LeaveBy) {
			return(false);
		}
	}
	return(!Link.Is_Delivered() && !Link.At_End());
}


void WatchRelayHostClass::ConnectionType::Read_Match(void)
{
	std::vector<char> buffer(READ_BYTES);
	while (!IsMatchOver && ToLink.size() < WAITING_LIMIT) {
		int const count = Match.Receive(buffer.data(), static_cast<int>(buffer.size()), 0);
		if (count == 0) {
			return;
		}
		if (count < 0 || !Packer.Pack(reinterpret_cast<uint8_t const *>(buffer.data()), static_cast<std::size_t>(count), ToLink)) {
			IsMatchOver = true;
			return;
		}

		// The match tells the spectator, and not us, whom the host removed.
		Messages.Add(buffer.data(), static_cast<std::size_t>(count));
		WatchStream::MessageType type;
		WatchStream::Bytes payload;
		while (Messages.Next([](WatchStream::MessageType) { return(std::int64_t(WatchStream::RECORDS_LIMIT)); }, type, payload) == WatchStream::SplitterClass::ResultType::MESSAGE) {
			if (type == WatchStream::MessageType::END) {
				IsMatchOver = true;
				WasRemoved = payload == WatchStream::Bytes{static_cast<std::uint8_t>(WatchStream::EndType::REMOVED)};
				HasAll = !WasRemoved;
			}
		}
	}
}


WatchRelayHostClass::WatchRelayHostClass(void) = default;


WatchRelayHostClass::~WatchRelayHostClass(void)
{
	Stop();
}


bool WatchRelayHostClass::Start(std::string const & tunnel, uint16_t tunnel_port, uint32_t own_id, uint16_t match_port)
{
	Stop();
	Socket = std::make_unique<TunnelSocketClass>();
	if (!Socket->Open(tunnel, tunnel_port, own_id)) {
		Socket.reset();
		return(false);
	}
	Removed.clear();
	MatchPort = match_port;
	Stopping = false;
	Thread = std::thread([this](void) { Run(); });
	return(true);
}


void WatchRelayHostClass::Stop(void)
{
	Stopping = true;
	if (Thread.joinable()) {
		Thread.join();
	}
	Connections.clear();
	Socket.reset();
}


void WatchRelayHostClass::Admit(uint32_t tunnel_id, uint64_t key, std::string const & who)
{
	std::lock_guard<std::mutex> guard(Lock);
	auto const is_same = [&](std::shared_ptr<ConnectionType> const & each) { return(each->Who == who && each->TunnelId == tunnel_id && each->Key == key); };
	if (std::any_of(Connections.begin(), Connections.end(), is_same)) {
		return;
	}
	std::erase_if(Connections, [&](std::shared_ptr<ConnectionType> const & each) { return(CnCNetLobbyClass::Same_Nick(each->Who, who) || each->TunnelId == tunnel_id); });
	Connections.push_back(std::make_shared<ConnectionType>(tunnel_id, key, who, Clock::now()));
}


std::vector<std::string> WatchRelayHostClass::Watching(void)
{
	std::lock_guard<std::mutex> guard(Lock);
	std::vector<std::string> people;
	for (std::shared_ptr<ConnectionType> const & each : Connections) {
		people.push_back(each->Who);
	}
	return(people);
}


bool WatchRelayHostClass::Was_Removed(std::string const & who)
{
	std::lock_guard<std::mutex> guard(Lock);
	return(std::any_of(Removed.begin(), Removed.end(), [&who](std::string const & each) { return(CnCNetLobbyClass::Same_Nick(each, who)); }));
}


void WatchRelayHostClass::Run(void)
{
	std::size_t budget = 0;
	double share = 0;
	Clock::time_point last = Clock::now();
	while (!Stopping) {
		Receive_All();

		Clock::time_point const now = Clock::now();
		share = std::min<double>(BYTES_PER_SECOND / 10.0, share + std::chrono::duration<double>(now - last).count() * BYTES_PER_SECOND);
		last = now;
		budget = static_cast<std::size_t>(share);
		std::size_t const before = budget;
		Send_All(now, budget);
		share -= static_cast<double>(before - budget);
	}
}


void WatchRelayHostClass::Receive_All(void)
{
	uint32_t sender = 0;
	Bytes packet;
	int wait = WAIT_MS;
	for (int count = 0; count < RECEIVE_AT_ONCE && Socket->Receive(sender, packet, wait); count++) {
		wait = 0;
		std::lock_guard<std::mutex> guard(Lock);
		for (std::shared_ptr<ConnectionType> const & each : Connections) {
			if (each->TunnelId == sender) {
				each->Link.Receive(packet.data(), packet.size(), Clock::now());
			}
		}
	}
}


void WatchRelayHostClass::Send_All(Clock::time_point now, std::size_t & budget)
{
	std::lock_guard<std::mutex> guard(Lock);
	std::erase_if(Connections, [&](std::shared_ptr<ConnectionType> const & each) {
		bool const stays = each->Pump(MatchPort, now);
		if (each->WasRemoved && std::find(Removed.begin(), Removed.end(), each->Who) == Removed.end()) {
			Removed.push_back(each->Who);
		}
		return(!stays);
	});

	// Each sends one datagram in turn, so that those who are up to date are not held back by those who have just come.
	for (bool sent = true; sent; ) {
		sent = false;
		for (std::shared_ptr<ConnectionType> const & each : Connections) {
			Bytes const packet = each->Link.Next_Packet(now, budget >= RelayLinkClass::PACKET_LIMIT ? RelayLinkClass::SEGMENT_LIMIT : 0);
			if (!packet.empty()) {
				Socket->Send(each->TunnelId, packet);
				budget -= std::min(budget, packet.size());
				sent = true;
			}
		}
	}
	if (Connections.size() > 1) {
		std::rotate(Connections.begin(), Connections.begin() + 1, Connections.end());
	}
}


WatchRelayGuestClass::WatchRelayGuestClass(void) = default;


WatchRelayGuestClass::~WatchRelayGuestClass(void)
{
	Stop();
}


bool WatchRelayGuestClass::Start(std::string const & tunnel, uint16_t tunnel_port, uint32_t own_id, uint32_t host_id, uint64_t key)
{
	Stop();
	Socket = std::make_unique<TunnelSocketClass>();
	Listener = std::make_unique<TCPListenerClass>();
	if (!Socket->Open(tunnel, tunnel_port, own_id) || !Listener->Open(htonl(INADDR_LOOPBACK), 0, 1)) {
		Stop();
		return(false);
	}
	LocalPort = Listener->Port();
	Stopping = false;
	Thread = std::thread([this, host_id, key](void) { Run(host_id, key); });
	return(true);
}


void WatchRelayGuestClass::Stop(void)
{
	Stopping = true;
	if (Thread.joinable()) {
		Thread.join();
	}
	Listener.reset();
	Socket.reset();
	LocalPort = 0;
}


void WatchRelayGuestClass::Run(uint32_t host_id, uint64_t key)
{
	RelayLinkClass link(key, Clock::now());
	TCPStreamClass game;
	StreamUnpackerClass unpacker;
	Bytes to_game;
	std::size_t to_game_sent = 0;
	Bytes packet;
	std::vector<char> buffer(WatchStream::HELLO_LIMIT);
	bool has_game = false;
	Clock::time_point closing = Clock::time_point::max();

	while (!Stopping && Clock::now() < closing) {
		uint32_t sender = 0;
		int wait = WAIT_MS;
		for (int count = 0; count < RECEIVE_AT_ONCE && Socket->Receive(sender, packet, wait); count++) {
			wait = 0;
			if (sender == host_id) {
				link.Receive(packet.data(), packet.size(), Clock::now());
			}
		}

		Clock::time_point const now = Clock::now();
		uint32_t address = 0;
		if (!has_game && Listener->Accept(game, address, 0)) {
			has_game = true;
		}

		// The game sees the end of its connection when the host is gone, when the host's side has ended, or when it sent nonsense.
		bool is_over = link.Is_Lost(now);
		if (game.Is_Open()) {
			int const count = link.Room() >= buffer.size() ? game.Receive(buffer.data(), static_cast<int>(buffer.size()), 0) : 0;
			if (count > 0) {
				link.Write(reinterpret_cast<uint8_t const *>(buffer.data()), static_cast<std::size_t>(count));
			}
			is_over = is_over || count < 0;
			if (to_game.empty()) {
				Bytes const arrived = link.Read();
				is_over = is_over || (!arrived.empty() && !unpacker.Unpack(arrived.data(), arrived.size(), to_game, UNPACK_LIMIT));
			}
			is_over = !Send_Waiting(game, to_game, to_game_sent) || is_over || (link.At_End() && to_game.empty());
			if (is_over) {
				game.Close();
			}
		}
		if (is_over && closing == Clock::time_point::max()) {
			link.Finish();
			closing = now + CLOSE_TIME;
		}

		for (Bytes out = link.Next_Packet(now, RelayLinkClass::SEGMENT_LIMIT); !out.empty(); out = link.Next_Packet(now, RelayLinkClass::SEGMENT_LIMIT)) {
			Socket->Send(host_id, out);
		}
	}
}
