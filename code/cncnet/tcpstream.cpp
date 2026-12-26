/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "cncnet/tcpstream.h"
#include "cncnet/cncnetnative.h"

#if !defined(_WIN32)
#include <errno.h>
#include <netinet/tcp.h>
#include <poll.h>
#endif

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <thread>


namespace {

#if defined(_WIN32)
bool Would_Block(void)
{
	int const error = WSAGetLastError();
	return(error == WSAEWOULDBLOCK || error == WSAEINPROGRESS);
}
#else
bool Would_Block(void)
{
	return(errno == EWOULDBLOCK || errno == EAGAIN || errno == EINPROGRESS || errno == EINTR);
}
#endif


// Waits until the socket can be read (or written), the time runs out, or it
// fails. Returns 1, 0 or -1.
int Wait(NativeSocket handle, bool for_write, int wait_ms)
{
#if !defined(_WIN32)
	// An fd_set has no room for a handle past 1023, which a host with many spectators reaches.
	pollfd entry{handle, static_cast<short>(for_write ? POLLOUT : POLLIN), 0};
	int const ready = poll(&entry, 1, wait_ms);
	return(ready <= 0 ? ready : (entry.revents & POLLNVAL) != 0 ? -1 : 1);
#else
	fd_set set;
	FD_ZERO(&set);
	FD_SET(handle, &set);
	fd_set errors;
	FD_ZERO(&errors);
	FD_SET(handle, &errors);

	timeval timeout;
	timeout.tv_sec = wait_ms / 1000;
	timeout.tv_usec = (wait_ms % 1000) * 1000;

	int const result = select(static_cast<int>(handle) + 1, for_write ? nullptr : &set, for_write ? &set : nullptr, &errors, &timeout);
	if (result < 0) {
		return(-1);
	}
	if (result == 0) {
		return(0);
	}
	return(FD_ISSET(handle, &set) ? 1 : -1);
#endif
}

}


namespace {

constexpr int STOP_SLICE_MS = 100;
constexpr int LOOKUP_LIMIT_MS = 20000;


// What a lookup thread leaves for the caller. The thread owns the answer until the caller takes it; a caller
// that stopped waiting leaves it to the thread, which frees it.
struct LookupType
{
	std::mutex Lock;
	std::condition_variable Ready;
	bool Done = false;
	bool Abandoned = false;
	int Result = -1;
	addrinfo * Found = nullptr;
};


// Looks up host and sets found to its answer, which the caller frees. On false, error says why.
bool Resolve_Host(std::string const & host, std::string const & service, addrinfo const & hints, std::atomic<bool> const * stop, addrinfo *& found, std::string & error)
{
	if (stop == nullptr) {
		if (getaddrinfo(host.c_str(), service.c_str(), &hints, &found) != 0 || found == nullptr) {
			error = "could not look up " + host;
			return(false);
		}
		return(true);
	}

	// getaddrinfo cannot be interrupted, so a caller that may be stopped looks the name up on its own thread
	// and waits for it in slices.
	// The thread may still be inside getaddrinfo when the stream and its own network reference are gone, and
	// Winsock must stay up until it is out, so the thread gets a reference of its own, taken here before it
	// starts.
	auto const lookup = std::make_shared<LookupType>();
	WinsockGuard thread_network;
	std::thread([lookup, host, service, hints, network = std::move(thread_network)]() {
		addrinfo * answer = nullptr;
		int const result = getaddrinfo(host.c_str(), service.c_str(), &hints, &answer);
		{
			std::lock_guard<std::mutex> guard(lookup->Lock);
			if (lookup->Abandoned) {
				if (result == 0 && answer != nullptr) {
					freeaddrinfo(answer);
				}
			} else {
				lookup->Result = result;
				lookup->Found = answer;
				lookup->Done = true;
				lookup->Ready.notify_all();
			}
		}
	}).detach();
	int const waited = TCP_Wait_Sliced(LOOKUP_LIMIT_MS, STOP_SLICE_MS, stop, [&lookup](int slice_ms) {
		std::unique_lock<std::mutex> guard(lookup->Lock);
		lookup->Ready.wait_for(guard, std::chrono::milliseconds(slice_ms), [&lookup]() { return(lookup->Done); });
		return(lookup->Done ? 1 : 0);
	});
	std::lock_guard<std::mutex> guard(lookup->Lock);
	if (waited != 1 || !lookup->Done) {
		lookup->Abandoned = !lookup->Done;
		error = waited == -2 ? "stopped" : "could not look up " + host;
		if (lookup->Done && lookup->Found != nullptr) {
			freeaddrinfo(lookup->Found);
		}
		return(false);
	}
	if (lookup->Result != 0 || lookup->Found == nullptr) {
		error = "could not look up " + host;
		return(false);
	}
	found = lookup->Found;
	return(true);
}


// How one address attempt ended. Stopped ends the whole connect with the error "stopped"; Failed moves on to
// the next address.
enum class AddressAttempt
{
	Connected,
	Failed,
	Stopped,
};


// Tries one address from the lookup. On Connected, opened holds a connected socket with TCP_NODELAY set; on
// Failed and Stopped no socket is left open.
AddressAttempt Connect_To_Address(addrinfo const * entry, int timeout_ms, std::atomic<bool> const * stop, NativeSocket & opened)
{
	NativeSocket const handle = socket(entry->ai_family, entry->ai_socktype, entry->ai_protocol);
#if defined(_WIN32)
	if (handle == INVALID_SOCKET) {
		return(AddressAttempt::Failed);
	}
#else
	if (handle < 0) {
		return(AddressAttempt::Failed);
	}
#endif
	if (!Set_Non_Blocking(handle)) {
		Close_Native(handle);
		return(AddressAttempt::Failed);
	}

	bool connected = connect(handle, entry->ai_addr, static_cast<int>(entry->ai_addrlen)) == 0;
	bool const pending = !connected && Would_Block();
	int const ready = pending ? TCP_Wait_Sliced(timeout_ms, STOP_SLICE_MS, stop, [handle](int slice_ms) { return(Wait(handle, true, slice_ms)); }) : 0;
	if (ready == -2) {
		Close_Native(handle);
		return(AddressAttempt::Stopped);
	}
	if (ready == 1) {
		int socket_error = 0;
#if defined(_WIN32)
		int size = sizeof(socket_error);
		getsockopt(handle, SOL_SOCKET, SO_ERROR, reinterpret_cast<char *>(&socket_error), &size);
#else
		socklen_t size = sizeof(socket_error);
		getsockopt(handle, SOL_SOCKET, SO_ERROR, &socket_error, &size);
#endif
		connected = socket_error == 0;
	}

	if (!connected) {
		Close_Native(handle);
		return(AddressAttempt::Failed);
	}
	int on = 1;
	setsockopt(handle, IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<char const *>(&on), sizeof(on));
	opened = handle;
	return(AddressAttempt::Connected);
}

}


int TCP_Wait_Sliced(int total_ms, int slice_ms, std::atomic<bool> const * stop, std::function<int(int)> const & wait_once)
{
	slice_ms = std::max(slice_ms, 1);
	for (int waited = 0; ; waited += slice_ms) {
		if (stop != nullptr && stop->load()) {
			return(-2);
		}
		if (waited >= total_ms) {
			return(0);
		}
		int const result = wait_once(std::min(slice_ms, total_ms - waited));
		if (result != 0) {
			return(result);
		}
	}
}


TCPStreamClass::TCPStreamClass(void) = default;


TCPStreamClass::~TCPStreamClass(void)
{
	Close();
}


/// <summary>
/// Opens a connection to the first address of the host that answers within
/// the time given for each attempt. On failure, error says why and the stream
/// stays closed.
/// </summary>
bool TCPStreamClass::Connect(std::string const & host, uint16_t port, int timeout_ms, std::string & error, std::atomic<bool> const * stop)
{
	Close();

	if (!Network) {
		std::unique_ptr<WinsockGuard> network = std::make_unique<WinsockGuard>();
		if (!network->Started()) {
			error = "the network library did not start";
			return(false);
		}
		Network = std::move(network);
	}

	addrinfo hints{};
	hints.ai_family = AF_UNSPEC;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_protocol = IPPROTO_TCP;

	addrinfo * found = nullptr;
	std::string const service = std::to_string(port);
	if (!Resolve_Host(host, service, hints, stop, found, error)) {
		return(false);
	}

	error = "could not reach " + host;
	for (addrinfo * entry = found; entry != nullptr; entry = entry->ai_next) {
		if (stop != nullptr && stop->load()) {
			error = "stopped";
			break;
		}
		NativeSocket opened = NO_SOCKET;
		AddressAttempt const attempt = Connect_To_Address(entry, timeout_ms, stop, opened);
		if (attempt == AddressAttempt::Stopped) {
			error = "stopped";
			break;
		}
		if (attempt == AddressAttempt::Connected) {
			Handle = static_cast<SocketHandle>(opened);
			error.clear();
			break;
		}
	}

	freeaddrinfo(found);
	return(Is_Open());
}


void TCPStreamClass::Close(void)
{
	if (Is_Open()) {
		Close_Native(static_cast<NativeSocket>(Handle));
		Handle = INVALID;
	}
}


int TCPStreamClass::Receive(char * buffer, int length, int wait_ms)
{
	if (!Is_Open()) {
		return(-1);
	}
	NativeSocket const handle = static_cast<NativeSocket>(Handle);

	// Without a wait the read itself tells whether anything is there, which saves a call for each of a host's spectators.
	int const ready = wait_ms > 0 ? Wait(handle, false, wait_ms) : 1;
	if (ready <= 0) {
		return(ready);
	}

	int const received = static_cast<int>(recv(handle, buffer, length, 0));
	if (received > 0) {
		return(received);
	}
	if (received < 0 && Would_Block()) {
		return(0);
	}
	return(-1);
}


/// <summary>
/// Writes all of the data, waiting while the connection's send buffer is full.
/// False when the connection failed or did not take the data in time.
/// </summary>
bool TCPStreamClass::Send_All(std::string_view data, int timeout_ms)
{
	if (!Is_Open()) {
		return(false);
	}
	NativeSocket const handle = static_cast<NativeSocket>(Handle);

	auto const deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeout_ms);
	while (!data.empty()) {
		int const sent = Send_Some(data);
		if (sent > 0) {
			data.remove_prefix(static_cast<std::size_t>(sent));
			continue;
		}
		if (sent < 0) {
			return(false);
		}
		auto const left = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - std::chrono::steady_clock::now()).count();
		if (left <= 0 || Wait(handle, true, static_cast<int>(left)) != 1) {
			return(false);
		}
	}
	return(true);
}


int TCPStreamClass::Send_Some(std::string_view data)
{
	if (!Is_Open()) {
		return(-1);
	}
	if (data.empty()) {
		return(0);
	}
	NativeSocket const handle = static_cast<NativeSocket>(Handle);
#if defined(_WIN32)
	int const sent = send(handle, data.data(), static_cast<int>(data.size()), 0);
#else
	int const sent = static_cast<int>(send(handle, data.data(), data.size(), MSG_NOSIGNAL));
#endif
	if (sent > 0) {
		return(sent);
	}
	return(sent < 0 && Would_Block() ? 0 : -1);
}


TCPListenerClass::TCPListenerClass(void) = default;


TCPListenerClass::~TCPListenerClass(void)
{
	Close();
}


bool TCPListenerClass::Open(uint32_t address, uint16_t port, int waiting)
{
	Close();

	if (!Network) {
		std::unique_ptr<WinsockGuard> network = std::make_unique<WinsockGuard>();
		if (!network->Started()) {
			return(false);
		}
		Network = std::move(network);
	}

	NativeSocket const handle = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	if (handle == NO_SOCKET) {
		return(false);
	}

	int on = 1;
#if defined(_WIN32)
	// Without this, Windows lets another program bind the same port and take the connections.
	setsockopt(handle, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, reinterpret_cast<char const *>(&on), sizeof(on));
#else
	// A port whose last connections are still closing down can be taken again.
	setsockopt(handle, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<char const *>(&on), sizeof(on));
#endif

	sockaddr_in local{};
	local.sin_family = AF_INET;
	local.sin_port = htons(port);
	local.sin_addr.s_addr = address;
	AddressLength length = sizeof(local);
	if (!Set_Non_Blocking(handle)
		|| bind(handle, reinterpret_cast<sockaddr *>(&local), sizeof(local)) != 0
		|| listen(handle, waiting) != 0
		|| getsockname(handle, reinterpret_cast<sockaddr *>(&local), &length) != 0) {
		Close_Native(handle);
		return(false);
	}

	Handle = static_cast<TCPStreamClass::SocketHandle>(handle);
	BoundPort = ntohs(local.sin_port);
	return(true);
}


void TCPListenerClass::Close(void)
{
	if (Handle != TCPStreamClass::INVALID) {
		Close_Native(static_cast<NativeSocket>(Handle));
		Handle = TCPStreamClass::INVALID;
		BoundPort = 0;
	}
}


bool TCPListenerClass::Accept(TCPStreamClass & stream, uint32_t & address, int wait_ms)
{
	if (Handle == TCPStreamClass::INVALID) {
		return(false);
	}
	NativeSocket const listener = static_cast<NativeSocket>(Handle);
	if (Wait(listener, false, wait_ms) != 1) {
		return(false);
	}

	sockaddr_in peer{};
	AddressLength length = sizeof(peer);
	NativeSocket const handle = accept(listener, reinterpret_cast<sockaddr *>(&peer), &length);
	if (handle == NO_SOCKET) {
		return(false);
	}
	if (!Set_Non_Blocking(handle)) {
		Close_Native(handle);
		return(false);
	}
	int on = 1;
	setsockopt(handle, IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<char const *>(&on), sizeof(on));
	stream.Close();
	stream.Handle = static_cast<TCPStreamClass::SocketHandle>(handle);
	address = peer.sin_addr.s_addr;
	return(true);
}
