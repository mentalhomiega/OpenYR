/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "cncnet/tcpstream.h"

#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

/*
 * How a match is sent to people who watch it late. The host's game hands the bytes of its replay to a ServerClass as
 * they are recorded, and a thread of the server sends them, held back by a delay, to every spectator over TCP. A
 * ClientClass is the other end. docs/REPLAYS.md describes the rules.
 *
 * Every message is a type byte, a 32-bit little-endian length and that many bytes. A spectator sends one message, Hello,
 * and nothing after it. The host can end any spectator's view. Both ends check each length against a limit for its type
 * before they keep any of it.
 *
 * This module knows nothing of the engine or of what the replay bytes mean.
 */
namespace WatchStream
{
	using Bytes = std::vector<std::uint8_t>;
	using Clock = std::chrono::steady_clock;

	// Bump when a message changes. A host refuses a spectator of another revision.
	constexpr std::uint32_t REVISION = 2;

	constexpr std::uint32_t HELLO_LIMIT = 4 * 1024;
	constexpr std::uint32_t ANSWER_LIMIT = 4 * 1024;
	constexpr std::uint32_t HEADER_LIMIT = 20 * 1024 * 1024;
	constexpr std::uint32_t PART_LIMIT = 64 * 1024;
	constexpr std::uint32_t RECORDS_LIMIT = 1024 * 1024;

	// The most a host keeps of one match, and the most a spectator takes from one host.
	constexpr std::size_t HISTORY_LIMIT = 64 * 1024 * 1024;
	constexpr std::size_t STREAM_LIMIT = 96 * 1024 * 1024;

	// The most spectators, and the most when the host lifts that limit. At the ceiling ServerSettings::MostBytesPerSecond
	// leaves each about 4 KB a second, an estimate of what a large match takes.
	constexpr int WATCHER_LIMIT = 4;
	constexpr int WATCHER_CEILING = 1000;

	// So that one machine cannot take the whole of a match without a limit.
	constexpr int WATCHERS_PER_ADDRESS = 4;

	// The most bytes of a spectator's name, as of a player's.
	constexpr std::size_t NAME_LIMIT = 63;

	// Connections that have not said Hello yet, together and from one address.
	constexpr int GUEST_LIMIT = 4;
	constexpr int GUESTS_PER_ADDRESS = 2;

	// The game a machine runs: its build as Build_Identity_Encode writes it, and its mods as ModSync::Encode does.
	struct IdentityType
	{
		std::string Build;
		std::string Mods;

		bool operator==(IdentityType const &) const = default;
	};

	enum class VerdictType : std::uint8_t
	{
		WELCOME = 0,
		OTHER_PROTOCOL = 1,
		OTHER_GAME = 2,
		FULL = 3,
		REMOVED = 4,		// The host removed somebody at this address from the match.
	};

	// The host's answer to Hello. Wait is the seconds until the first bytes are old enough to be sent.
	struct AnswerType
	{
		std::uint32_t Revision = 0;
		VerdictType Verdict = VerdictType::WELCOME;
		std::uint32_t Wait = 0;
		IdentityType Host;
	};

	enum class MessageType : std::uint8_t
	{
		HELLO = 'G',
		ANSWER = 'A',

		// The length of the replay's header, and then the header in parts, so that no message is long.
		HEADER = 'H',
		PART = 'P',
		RECORDS = 'R',

		// The match was decided here: what follows was still held back and comes at once.
		DECIDED = 'D',
		KEEP_ALIVE = 'K',
		END = 'E',
	};

	// Whether the host sent everything up to the end of its recording, stopped before that, or removed the spectator.
	enum class EndType : std::uint8_t
	{
		COMPLETE = 0,
		STOPPED = 1,
		REMOVED = 2,
	};

	void Put_Message(Bytes & out, MessageType type, Bytes const & payload);
	Bytes Encode_Hello(IdentityType const & identity, std::string const & name);
	Bytes Encode_Answer(AnswerType const & answer);

	// Reads the payload of a Hello. False for a damaged one. A Hello of another revision leaves only revision set.
	bool Decode_Hello(Bytes const & payload, std::uint32_t & revision, IdentityType & identity, std::string & name);
	bool Decode_Answer(Bytes const & payload, AnswerType & answer);

	// A name that anybody may have written, fit to show: valid text of letters, digits and signs that stand on their own, without
	// blanks around it and cut to NAME_LIMIT. A name with none of them becomes "Spectator".
	std::string Clean_Name(std::string const & name);

	// Takes messages apart as their bytes arrive.
	class SplitterClass
	{
		public:

			enum class ResultType { MESSAGE, INCOMPLETE, REFUSED };

			void Add(char const * bytes, std::size_t length);

			// The next whole message, INCOMPLETE until its bytes are there, or REFUSED when limit_of answers -1 for its type or
			// less than its length. After REFUSED the stream cannot be read on.
			template<class LimitFunction>
			ResultType Next(LimitFunction limit_of, MessageType & type, Bytes & payload)
			{
				std::uint32_t length = 0;
				if (!Peek(type, length)) {
					return(ResultType::INCOMPLETE);
				}
				std::int64_t const limit = limit_of(type);
				if (limit < 0 || length > limit) {
					return(ResultType::REFUSED);
				}
				return(Take(length, payload) ? ResultType::MESSAGE : ResultType::INCOMPLETE);
			}

			std::size_t Held(void) const { return(Buffer.size() - Position); }

		private:

			bool Peek(MessageType & type, std::uint32_t & length) const;
			bool Take(std::uint32_t length, Bytes & payload);

			Bytes Buffer;
			std::size_t Position = 0;
	};

	struct ServerSettings
	{
		// Network order; 0 takes connections on every address of the machine. Port 0 takes a free one.
		std::uint32_t Address = 0;
		std::uint16_t Port = 0;

		// How long each piece of the match is held back.
		std::chrono::milliseconds Delay{180000};

		// A relay on this machine brings every spectator, so their address tells nothing about them. It keeps out those who were removed.
		bool IsRelayed = false;

		int WatcherLimit = WATCHER_LIMIT;
		int WatchersPerAddress = WATCHERS_PER_ADDRESS;

		// For all spectators together, so that those who join cannot crowd out the match's own packets. Each spectator past
		// WATCHER_LIMIT adds to it, up to the most.
		std::size_t BytesPerSecond = 1024 * 1024;
		std::size_t BytesPerExtraWatcher = 128 * 1024;
		std::size_t MostBytesPerSecond = 4 * 1024 * 1024;

		// A connection has this long to say Hello, and may leave bytes untaken this long.
		std::chrono::milliseconds HelloTime{5000};
		std::chrono::milliseconds StallTime{30000};
		std::chrono::milliseconds KeepAliveTime{5000};
	};

	// Somebody who watches.
	struct WatcherType
	{
		std::uint32_t ID = 0;			// Counts up from 1 in the order they came, and is not used again.
		std::uint32_t Address = 0;		// IPv4, network order.
		std::string Name;				// As the spectator gave it, through Clean_Name.
	};

	class ServerClass
	{
		public:

			ServerClass(void) = default;
			~ServerClass(void);
			ServerClass(ServerClass const &) = delete;
			ServerClass & operator=(ServerClass const &) = delete;

			// False when the port is taken.
			bool Open(ServerSettings const & settings, IdentityType const & identity);

			// Called by the game thread. The first piece is the replay's header, each later one a block of whole records. It copies
			// the bytes and returns; nothing here waits for a spectator.
			void Append(Bytes const & piece);

			// The recording is over: no more pieces come. The rest still goes out after the delay, or at once when the match was
			// decided and there is nothing left to hold back. The server stops by itself once it is sent.
			void Finish(bool decided);

			void Close(void);

			// False once Close was called or the server has stopped by itself.
			bool Is_Running(void) const { return(Running.load()); }
			std::uint16_t Port(void) const { return(ServedPort); }
			int Watchers(void) const { return(WatcherCount.load()); }

			// Who watches, in the order they came.
			std::vector<WatcherType> List(void);

			// Ends that spectator's connection with the reason, and refuses everybody from its address until the next Open. The thread
			// of the server does it, so the spectator stays in List for a moment.
			void Remove(std::uint32_t id);

		private:

			struct PieceType
			{
				Bytes Data;
				Clock::time_point Added;
			};

			// What may be sent in one round of the serving thread.
			struct RoundType
			{
				std::size_t Released = 0;		// The pieces that may go out.
				std::optional<std::size_t> Decided;	// The piece before which spectators hear that the match was decided.
				std::optional<EndType> End;		// Set when no more pieces will come after these.
			};

			struct ConnectionType
			{
				TCPStreamClass Stream;
				WatcherType Who;
				SplitterClass Input;
				bool IsWatcher = false;

				// Set once its last message is queued. The connection closes when the other side does, or at the deadline.
				bool IsEnding = false;
				Clock::time_point Deadline;

				// When the connection of a removed spectator closes, whether or not it took its last message.
				std::optional<Clock::time_point> CloseBy;

				Clock::time_point LastProgress;
				Clock::time_point LastQueued;
				std::size_t NextPiece = 0;
				std::size_t HeaderSent = 0;
				bool KnowsDecided = false;

				bool Is_Watching(void) const { return(IsWatcher && !IsEnding); }
				Bytes Output;
				std::size_t Sent = 0;
			};

			void Run(void);
			void Admit(Clock::time_point now);
			void Serve_Removals(Clock::time_point now);
			void Update_List(void);
			std::size_t Rate(void) const;
			VerdictType Judge(ConnectionType const & connection, std::uint32_t revision, IdentityType const & theirs) const;
			bool Serve(ConnectionType & connection, RoundType const & round, std::size_t & budget, Clock::time_point now);
			bool Read_Hello(ConnectionType & connection, Clock::time_point now);
			void Queue(ConnectionType & connection, MessageType type, Bytes const & payload, Clock::time_point now);
			void Queue_Pieces(ConnectionType & connection, RoundType const & round, Clock::time_point now);
			RoundType Plan_Round(Clock::time_point now);

			ServerSettings Settings;
			IdentityType Identity;
			std::uint16_t ServedPort = 0;

			// The serving thread alone touches it while it runs.
			TCPListenerClass Listener;
			std::thread Thread;
			std::atomic<bool> Running{false};
			std::atomic<bool> Stopping{false};
			std::atomic<int> WatcherCount{0};

			// The serving thread alone touches these.
			std::vector<std::unique_ptr<ConnectionType>> Connections;
			std::vector<std::uint32_t> BlockedAddresses;
			std::uint32_t LastID = 0;
			std::size_t ReleasedCount = 0;

			// Lock guards the rest. A piece never changes once it is in the list, and a deque keeps it in place.
			std::mutex Lock;
			std::vector<WatcherType> Listed;
			std::vector<WatcherType> Removals;
			std::deque<PieceType> Pieces;
			std::size_t HistoryBytes = 0;
			Clock::time_point Started;
			bool IsFinished = false;
			bool IsDecided = false;
			bool IsTooLong = false;

			// The pieces that were old enough on their own when the match was decided.
			std::size_t DecidedAt = 0;
	};

	enum class ClientState
	{
		CONNECTING,

		// The host welcomed us, and its first bytes are still held back.
		WAITING,
		STREAMING,
		ENDED,
	};

	enum class ClientEnd
	{
		NONE,
		UNREACHABLE,
		REFUSED,
		LOST,
		DAMAGED,
		COMPLETE,
		STOPPED,
		REMOVED,
	};

	class ClientClass
	{
		public:

			ClientClass(void) = default;
			~ClientClass(void);
			ClientClass(ClientClass const &) = delete;
			ClientClass & operator=(ClientClass const &) = delete;

			void Start(std::string const & host, std::uint16_t port, IdentityType const & identity, std::string const & name);

			// Ends the connection. What was received and not taken is dropped.
			void Stop(void);

			ClientState State(void);

			// Why the stream ended, once State is ENDED.
			ClientEnd End(void);

			// The host's answer, once it is there.
			AnswerType Answer(void);

			// Seconds until the first bytes are due.
			int Seconds_Left(void);

			// How much of the header is here, in percent. Empty until the host begins to send it.
			std::optional<int> Header_Percent(void);

			// The pieces that arrived since the last call, in order. The first of a stream is the replay's header, and an empty one
			// stands where the match was decided.
			std::vector<Bytes> Take(void);

			// How long the host may say nothing before the connection counts as lost. Set it before Start.
			std::chrono::milliseconds SilenceTime{20000};

		private:

			void Run(std::string host, std::uint16_t port, Bytes hello);
			ClientEnd Read_Stream(TCPStreamClass & stream);

			std::int64_t Limit_Of(MessageType type);

			// Keeps one message. Returns NONE to read on, else why the stream ends with it.
			ClientEnd Take_Message(MessageType type, Bytes & payload);

			std::thread Thread;
			std::atomic<bool> Stopping{false};

			std::mutex Lock;		// Guards the rest.
			ClientState Current = ClientState::ENDED;
			ClientEnd Ended = ClientEnd::NONE;
			AnswerType HostAnswer;
			Clock::time_point Due;
			std::uint32_t HeaderLength = 0;		// 0 until the host names it.
			Bytes Header;
			std::vector<Bytes> Arrived;
	};
}
