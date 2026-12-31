/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Late spectators of a CnCNet match. The match serves its recording on this machine alone, as watchstream.h describes. The
// host's lobby carries that connection through the tunnel to a spectator's lobby, and that one offers it to the spectator's
// game as if the match ran there. Each spectator has a RelayLinkClass. The match's own datagrams go through another socket
// and thread (cncnettunnel.h). docs/REPLAYS.md describes the whole way.

#pragma once

#include "cncnet/relaylink.h"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>


class TCPListenerClass;


// A UDP socket to a CnCNet V3 tunnel. Every datagram carries the tunnel numbers of its sender and its receiver.
class TunnelSocketClass
{
	public:
		TunnelSocketClass(void);
		~TunnelSocketClass(void);
		TunnelSocketClass(TunnelSocketClass const &) = delete;
		TunnelSocketClass & operator=(TunnelSocketClass const &) = delete;

		// tunnel is an IPv4 address as text, so that nothing here waits for a name.
		bool Open(std::string const & tunnel, uint16_t port, uint32_t own_id);

		void Send(uint32_t receiver, std::vector<uint8_t> const & packet);

		// Waits up to wait_ms for a datagram that the tunnel brought us. False when none came.
		bool Receive(uint32_t & sender, std::vector<uint8_t> & packet, int wait_ms);

	private:
		struct SocketType;
		std::unique_ptr<SocketType> Socket;
		uint32_t OwnId = 0;
};


// The host's end, for every spectator of one match.
class WatchRelayHostClass
{
	public:
		// What all spectators together may take of the host's upload and of the tunnel, in bytes a second.
		static constexpr std::size_t BYTES_PER_SECOND = 64 * 1024;

		WatchRelayHostClass(void);
		~WatchRelayHostClass(void);
		WatchRelayHostClass(WatchRelayHostClass const &) = delete;
		WatchRelayHostClass & operator=(WatchRelayHostClass const &) = delete;

		// match_port is the port on this machine where the match serves its spectators. False when no socket can be opened.
		bool Start(std::string const & tunnel, uint16_t tunnel_port, uint32_t own_id, uint16_t match_port);
		void Stop(void);
		bool Is_Running(void) const { return(Thread.joinable()); }

		// The match has ended and serves nobody any more. Those who watch still get what is under way to them.
		void End_Match(void) { MatchPort = 0; }

		// Lets in the spectator who comes with that tunnel number and key. A person who is let in again
		// with another number or key leaves the place they had; the same request heard twice changes nothing.
		void Admit(uint32_t tunnel_id, uint64_t key, std::string const & who);

		// The people let in who are still here.
		std::vector<std::string> Watching(void);

		// Whether the host removed that person from the match.
		bool Was_Removed(std::string const & who);

	private:
		struct ConnectionType;

		void Run(void);
		void Receive_All(void);
		void Send_All(RelayLinkClass::Clock::time_point now, std::size_t & budget);

		std::unique_ptr<TunnelSocketClass> Socket;
		std::thread Thread;
		std::atomic<bool> Stopping{false};
		std::atomic<uint16_t> MatchPort{0};

		std::mutex Lock;		// Guards the rest.
		std::vector<std::shared_ptr<ConnectionType>> Connections;
		std::vector<std::string> Removed;
};


// The spectator's end.
class WatchRelayGuestClass
{
	public:
		WatchRelayGuestClass(void);
		~WatchRelayGuestClass(void);
		WatchRelayGuestClass(WatchRelayGuestClass const &) = delete;
		WatchRelayGuestClass & operator=(WatchRelayGuestClass const &) = delete;

		// Takes one connection on Port of this machine and carries it to the host. False when no socket can be opened.
		bool Start(std::string const & tunnel, uint16_t tunnel_port, uint32_t own_id, uint32_t host_id, uint64_t key);
		void Stop(void);
		uint16_t Port(void) const { return(LocalPort); }

	private:
		void Run(uint32_t host_id, uint64_t key);

		std::unique_ptr<TunnelSocketClass> Socket;
		std::unique_ptr<TCPListenerClass> Listener;
		std::thread Thread;
		std::atomic<bool> Stopping{false};
		uint16_t LocalPort = 0;
};
