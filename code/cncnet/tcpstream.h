/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// TCP connections for worker threads: the CnCNet lobby's, and those of a match that late spectators watch. Every
// call may wait up to the time it is given, so none of it belongs on the game thread.

#pragma once

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <string_view>


// Waits for wait_once to report an event, in slices of slice_ms so that stop can end the wait early. wait_once
// takes the milliseconds it may wait and returns 1 for ready, -1 for failed and 0 for nothing yet; the result
// is 1 or -1 as it said, 0 when total_ms ran out, and -2 when stop was set first. A null stop never ends it.
int TCP_Wait_Sliced(int total_ms, int slice_ms, std::atomic<bool> const * stop, std::function<int(int)> const & wait_once);


class WinsockGuard;


class TCPStreamClass
{
	public:
		TCPStreamClass(void);
		~TCPStreamClass(void);
		TCPStreamClass(TCPStreamClass const &) = delete;
		TCPStreamClass & operator=(TCPStreamClass const &) = delete;

		// Setting stop from another thread ends the call within about 100 ms, in the host name lookup as well
		// as in the wait on each address; error then reads "stopped".
		bool Connect(std::string const & host, uint16_t port, int timeout_ms, std::string & error, std::atomic<bool> const * stop = nullptr);
		void Close(void);
		bool Is_Open(void) const { return(Handle != INVALID); }

		// Bytes read into the buffer: 0 when nothing arrived within wait_ms,
		// -1 when the connection closed or failed.
		int Receive(char * buffer, int length, int wait_ms);

		bool Send_All(std::string_view data, int timeout_ms);

		// Hands over what the connection takes at once and returns that many bytes: 0 while its send buffer is
		// full, -1 when the connection failed. It never waits.
		int Send_Some(std::string_view data);

	private:
		friend class TCPListenerClass;

#if defined(_WIN64)
		using SocketHandle = uint64_t;
#else
		using SocketHandle = intptr_t;
#endif
		static constexpr SocketHandle INVALID = static_cast<SocketHandle>(-1);

		SocketHandle Handle = INVALID;
		std::unique_ptr<WinsockGuard> Network;
};


// Takes connections on one port of this machine.
class TCPListenerClass
{
	public:
		TCPListenerClass(void);
		~TCPListenerClass(void);
		TCPListenerClass(TCPListenerClass const &) = delete;
		TCPListenerClass & operator=(TCPListenerClass const &) = delete;

		// address is an IPv4 address in network order; 0 listens on every address. port 0 takes a free one.
		// waiting is how many connections may stand in line for Accept. False when another program holds the port.
		bool Open(uint32_t address, uint16_t port, int waiting = 8);
		void Close(void);
		uint16_t Port(void) const { return(BoundPort); }

		// Waits up to wait_ms for a connection and puts it in stream, and its IPv4 address in network order in address. False
		// when none came.
		bool Accept(TCPStreamClass & stream, uint32_t & address, int wait_ms);

	private:
		TCPStreamClass::SocketHandle Handle = TCPStreamClass::INVALID;
		uint16_t BoundPort = 0;
		std::unique_ptr<WinsockGuard> Network;
};
