/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/


#include "watchstream.h"

#include "littleendian.h"

#include <algorithm>
#include <cstring>
#include <iterator>
#include <string_view>
#include <utility>


namespace WatchStream {

namespace {

constexpr char MAGIC[8] = {'O', 'Y', 'R', 'W', 'A', 'T', 'C', 'H'};
constexpr std::size_t MESSAGE_HEAD = 5;

// How often the server looks after its connections.
constexpr std::chrono::milliseconds SERVE_INTERVAL{50};

// Bytes prepared for one connection at a time.
constexpr std::size_t OUTPUT_BYTES = 64 * 1024;

// How long a connection that was told its last message stays open, so that the message is read before it closes.
constexpr std::chrono::seconds LINGER_TIME{5};

constexpr int CONNECT_TIME_MS = 5000;
constexpr int SEND_TIME_MS = 5000;
constexpr int RECEIVE_WAIT_MS = 100;


void Put_Text(Bytes & out, std::string const & text)
{
	Put_U32_LE(out, static_cast<std::uint32_t>(text.size()));
	out.insert(out.end(), text.begin(), text.end());
}


void Put_Identity(Bytes & out, IdentityType const & identity)
{
	Put_Text(out, identity.Build);
	Put_Text(out, identity.Mods);
}


// The limit of a message that may come now, or -1. The limits are unsigned, so a plain -1 beside one would become a huge limit.
std::int64_t Limit_If(bool may_come, std::uint32_t limit)
{
	return(may_come ? static_cast<std::int64_t>(limit) : -1);
}


std::uint32_t Read_U32(std::uint8_t const * bytes)
{
	return(static_cast<std::uint32_t>(bytes[0]) | (static_cast<std::uint32_t>(bytes[1]) << 8)
		| (static_cast<std::uint32_t>(bytes[2]) << 16) | (static_cast<std::uint32_t>(bytes[3]) << 24));
}


// Reads fields from a payload. A field that would run past the end fails.
class PayloadClass
{
	public:

		explicit PayloadClass(Bytes const & bytes) : Left(bytes.data(), bytes.data() + bytes.size()) {}

		bool At_End(void) const { return(Left.first == Left.second); }

		bool Get(std::size_t length, std::uint8_t const * & start)
		{
			if (static_cast<std::size_t>(Left.second - Left.first) < length) {
				return(false);
			}
			start = Left.first;
			Left.first += length;
			return(true);
		}

		bool Get_U32(std::uint32_t & value)
		{
			std::uint8_t const * start = nullptr;
			if (!Get(4, start)) {
				return(false);
			}
			value = Read_U32(start);
			return(true);
		}

		// Text of the other side ends up in messages and the log, so anything but printable ASCII is dropped.
		bool Get_Text(std::string & text)
		{
			std::uint32_t length = 0;
			std::uint8_t const * start = nullptr;
			if (!Get_U32(length) || !Get(length, start)) {
				return(false);
			}
			text.clear();
			std::copy_if(start, start + length, std::back_inserter(text), [](std::uint8_t byte) { return(byte >= 0x20 && byte < 0x7F); });
			return(true);
		}

		bool Get_Identity(IdentityType & identity)
		{
			return(Get_Text(identity.Build) && Get_Text(identity.Mods));
		}

	private:

		std::pair<std::uint8_t const *, std::uint8_t const *> Left;
};


std::string_view Text_Of(Bytes const & bytes, std::size_t from)
{
	return(std::string_view(reinterpret_cast<char const *>(bytes.data()) + from, bytes.size() - from));
}

}


void Put_Message(Bytes & out, MessageType type, Bytes const & payload)
{
	out.push_back(static_cast<std::uint8_t>(type));
	Put_U32_LE(out, static_cast<std::uint32_t>(payload.size()));
	out.insert(out.end(), payload.begin(), payload.end());
}


Bytes Encode_Hello(IdentityType const & identity)
{
	Bytes out(MAGIC, MAGIC + sizeof(MAGIC));
	Put_U32_LE(out, REVISION);
	Put_Identity(out, identity);
	return(out);
}


bool Decode_Hello(Bytes const & payload, std::uint32_t & revision, IdentityType & identity)
{
	PayloadClass reader(payload);
	std::uint8_t const * magic = nullptr;
	if (!reader.Get(sizeof(MAGIC), magic) || std::memcmp(magic, MAGIC, sizeof(MAGIC)) != 0 || !reader.Get_U32(revision)) {
		return(false);
	}
	return(revision != REVISION || (reader.Get_Identity(identity) && reader.At_End()));
}


Bytes Encode_Answer(AnswerType const & answer)
{
	Bytes out;
	Put_U32_LE(out, answer.Revision);
	out.push_back(static_cast<std::uint8_t>(answer.Verdict));
	Put_U32_LE(out, answer.Wait);
	Put_Identity(out, answer.Host);
	return(out);
}


bool Decode_Answer(Bytes const & payload, AnswerType & answer)
{
	PayloadClass reader(payload);
	std::uint8_t const * verdict = nullptr;
	if (!reader.Get_U32(answer.Revision) || !reader.Get(1, verdict) || *verdict > static_cast<std::uint8_t>(VerdictType::FULL)) {
		return(false);
	}
	answer.Verdict = static_cast<VerdictType>(*verdict);
	return(reader.Get_U32(answer.Wait) && reader.Get_Identity(answer.Host) && reader.At_End());
}


void SplitterClass::Add(char const * bytes, std::size_t length)
{
	if (Position > 0) {
		Buffer.erase(Buffer.begin(), Buffer.begin() + static_cast<std::ptrdiff_t>(Position));
		Position = 0;
	}
	Buffer.insert(Buffer.end(), bytes, bytes + length);
}


bool SplitterClass::Peek(MessageType & type, std::uint32_t & length) const
{
	if (Held() < MESSAGE_HEAD) {
		return(false);
	}
	type = static_cast<MessageType>(Buffer[Position]);
	length = Read_U32(Buffer.data() + Position + 1);
	return(true);
}


bool SplitterClass::Take(std::uint32_t length, Bytes & payload)
{
	if (Held() - MESSAGE_HEAD < length) {
		return(false);
	}
	std::uint8_t const * const start = Buffer.data() + Position + MESSAGE_HEAD;
	payload.assign(start, start + length);
	Position += MESSAGE_HEAD + length;
	return(true);
}


ServerClass::~ServerClass(void)
{
	Close();
}


bool ServerClass::Open(ServerSettings const & settings, IdentityType const & identity)
{
	Close();

	Settings = settings;
	// Compared with what spectators send, which loses the characters a message does not carry.
	std::uint32_t revision = 0;
	Decode_Hello(Encode_Hello(identity), revision, Identity);
	if (!Listener.Open(settings.Address, settings.Port)) {
		return(false);
	}

	Pieces.clear();
	HistoryBytes = 0;
	ReleasedCount = 0;
	Started = Clock::now();
	IsFinished = false;
	IsDecided = false;
	IsTooLong = false;
	DecidedAt = 0;
	Stopping = false;
	Running = true;
	Thread = std::thread([this]() { Run(); });
	return(true);
}


void ServerClass::Append(Bytes const & piece)
{
	if (!Running.load() || piece.empty()) {
		return;
	}
	std::lock_guard<std::mutex> guard(Lock);
	std::size_t const limit = Pieces.empty() ? HEADER_LIMIT : RECORDS_LIMIT;
	if (IsFinished || IsTooLong) {
		return;
	}
	if (piece.size() > limit || HistoryBytes + piece.size() > HISTORY_LIMIT) {
		// A gap would put every spectator out of step, so what follows is not sent either.
		IsTooLong = true;
		return;
	}
	HistoryBytes += piece.size();
	Pieces.push_back(PieceType{piece, Clock::now()});
}


void ServerClass::Finish(bool decided)
{
	std::lock_guard<std::mutex> guard(Lock);
	if (IsFinished) {
		return;
	}
	Clock::time_point const now = Clock::now();
	DecidedAt = static_cast<std::size_t>(std::count_if(Pieces.begin(), Pieces.end(),
		[&](PieceType const & piece) { return(now - piece.Added >= Settings.Delay); }));
	IsFinished = true;
	IsDecided = decided;
}


void ServerClass::Close(void)
{
	Stopping = true;
	if (Thread.joinable()) {
		Thread.join();
	}
	Listener.Close();
	std::lock_guard<std::mutex> guard(Lock);
	Pieces.clear();
}


/// <summary>
/// Works out which pieces are old enough to be sent, and whether they are the last.
/// </summary>
ServerClass::RoundType ServerClass::Plan_Round(Clock::time_point now)
{
	std::lock_guard<std::mutex> guard(Lock);
	while (ReleasedCount < Pieces.size() && (IsDecided || now - Pieces[ReleasedCount].Added >= Settings.Delay)) {
		ReleasedCount++;
	}
	RoundType round;
	round.Released = ReleasedCount;
	if (IsDecided) {
		round.Decided = DecidedAt;
	}
	if ((IsFinished || IsTooLong) && ReleasedCount == Pieces.size()) {
		round.End = IsTooLong ? EndType::STOPPED : EndType::COMPLETE;
	}
	return(round);
}


void ServerClass::Run(void)
{
	std::size_t budget = 0;
	Clock::time_point last = Clock::now();

	while (!Stopping.load()) {
		std::this_thread::sleep_for(SERVE_INTERVAL);
		Clock::time_point const now = Clock::now();
		Admit(now);

		double const passed = std::chrono::duration<double>(now - last).count();
		last = now;
		std::size_t const share = Settings.BytesPerSecond / 10;
		budget = std::min(budget + static_cast<std::size_t>(passed * static_cast<double>(Settings.BytesPerSecond)), std::max<std::size_t>(share, 1));

		RoundType const round = Plan_Round(now);

		int watchers = 0;
		for (std::size_t index = 0; index < Connections.size(); ) {
			if (!Serve(*Connections[index], round, budget, now)) {
				Connections.erase(Connections.begin() + static_cast<std::ptrdiff_t>(index));
				continue;
			}
			watchers += Connections[index]->IsWatcher && !Connections[index]->IsEnding;
			index++;
		}
		// The next round starts with another connection, so that a small budget reaches all of them.
		if (Connections.size() > 1) {
			std::rotate(Connections.begin(), Connections.begin() + 1, Connections.end());
		}
		WatcherCount = watchers;

		if (round.End && Connections.empty()) {
			break;
		}
	}

	Connections.clear();
	WatcherCount = 0;
	Running = false;
}


/// <summary>
/// Takes a waiting connection, and closes it again when there are too many that have not said Hello.
/// </summary>
void ServerClass::Admit(Clock::time_point now)
{
	std::unique_ptr<ConnectionType> connection = std::make_unique<ConnectionType>();
	if (!Listener.Accept(connection->Stream, 0)) {
		return;
	}
	auto const guests = std::count_if(Connections.begin(), Connections.end(), [](auto const & other) { return(!other->IsWatcher); });
	if (guests >= GUEST_LIMIT) {
		return;
	}
	connection->Deadline = now + Settings.HelloTime;
	connection->LastProgress = now;
	connection->LastQueued = now;
	Connections.push_back(std::move(connection));
}


void ServerClass::Queue(ConnectionType & connection, MessageType type, Bytes const & payload, Clock::time_point now)
{
	if (connection.Sent == connection.Output.size()) {
		connection.Output.clear();
		connection.Sent = 0;
		connection.LastProgress = now;
	}
	Put_Message(connection.Output, type, payload);
	connection.LastQueued = now;
}


/// <summary>
/// Reads the one message a spectator sends and answers it.
/// </summary>
/// <returns>bool; Does the connection stay open?</returns>
bool ServerClass::Read_Hello(ConnectionType & connection, Clock::time_point now)
{
	MessageType type = MessageType::HELLO;
	Bytes payload;
	SplitterClass::ResultType const result = connection.Input.Next(
		[](MessageType asked) { return(Limit_If(asked == MessageType::HELLO, HELLO_LIMIT)); }, type, payload);
	if (result != SplitterClass::ResultType::MESSAGE) {
		return(result == SplitterClass::ResultType::INCOMPLETE && now < connection.Deadline);
	}

	std::uint32_t revision = 0;
	IdentityType theirs;
	if (connection.Input.Held() != 0 || !Decode_Hello(payload, revision, theirs)) {
		return(false);
	}

	auto const watchers = std::count_if(Connections.begin(), Connections.end(),
		[](auto const & other) { return(other->IsWatcher && !other->IsEnding); });

	AnswerType answer;
	answer.Revision = REVISION;
	answer.Host = Identity;
	answer.Verdict = revision != REVISION ? VerdictType::OTHER_PROTOCOL
		: !(theirs == Identity) ? VerdictType::OTHER_GAME
		: watchers >= WATCHER_LIMIT ? VerdictType::FULL : VerdictType::WELCOME;
	auto const left = Settings.Delay - (now - Started);
	answer.Wait = static_cast<std::uint32_t>(std::max<long long>(0, std::chrono::duration_cast<std::chrono::seconds>(left).count()));

	Queue(connection, MessageType::ANSWER, Encode_Answer(answer), now);
	connection.IsWatcher = answer.Verdict == VerdictType::WELCOME;
	connection.IsEnding = !connection.IsWatcher;
	connection.Deadline = now + LINGER_TIME;
	return(true);
}


void ServerClass::Queue_Pieces(ConnectionType & connection, RoundType const & round, Clock::time_point now)
{
	while (connection.NextPiece < round.Released && connection.Output.size() - connection.Sent < OUTPUT_BYTES) {
		// The header comes first in any case.
		if (round.Decided && connection.NextPiece >= std::max<std::size_t>(*round.Decided, 1) && !connection.KnowsDecided) {
			Queue(connection, MessageType::DECIDED, Bytes(), now);
			connection.KnowsDecided = true;
		}
		PieceType const * piece = nullptr;
		{
			std::lock_guard<std::mutex> guard(Lock);
			piece = &Pieces[connection.NextPiece];
		}
		Queue(connection, connection.NextPiece == 0 ? MessageType::HEADER : MessageType::RECORDS, piece->Data, now);
		connection.NextPiece++;
	}
}


/// <summary>
/// Moves one connection on as far as it goes without waiting.
/// </summary>
/// <returns>bool; Does the connection stay open?</returns>
bool ServerClass::Serve(ConnectionType & connection, RoundType const & round, std::size_t & budget, Clock::time_point now)
{
	char buffer[HELLO_LIMIT];
	int const received = connection.Stream.Receive(buffer, sizeof(buffer), 0);
	if (received < 0) {
		return(false);
	}
	if (received > 0) {
		// A spectator has nothing to say after Hello, and a connection that is ending is not read.
		if (connection.IsWatcher) {
			return(false);
		}
		if (!connection.IsEnding) {
			connection.Input.Add(buffer, static_cast<std::size_t>(received));
		}
	}
	if (!connection.IsWatcher && !connection.IsEnding && !Read_Hello(connection, now)) {
		return(false);
	}

	if (connection.IsWatcher && !connection.IsEnding && connection.Sent == connection.Output.size()) {
		Queue_Pieces(connection, round, now);
		if (round.End && connection.NextPiece == round.Released) {
			Queue(connection, MessageType::END, Bytes{static_cast<std::uint8_t>(*round.End)}, now);
			connection.IsEnding = true;
			connection.Deadline = now + LINGER_TIME;
		} else if (now - connection.LastQueued >= Settings.KeepAliveTime) {
			Queue(connection, MessageType::KEEP_ALIVE, Bytes(), now);
		}
	}

	std::string_view const waiting = Text_Of(connection.Output, connection.Sent);
	int const sent = connection.Stream.Send_Some(waiting.substr(0, budget));
	if (sent < 0) {
		return(false);
	}
	if (sent > 0) {
		connection.Sent += static_cast<std::size_t>(sent);
		connection.LastProgress = now;
		budget -= static_cast<std::size_t>(sent);
	}

	bool const all_sent = connection.Sent == connection.Output.size();
	if (!all_sent) {
		connection.Deadline = now + LINGER_TIME;
		return(now - connection.LastProgress < Settings.StallTime);
	}
	return(!connection.IsEnding || now < connection.Deadline);
}


ClientClass::~ClientClass(void)
{
	Stop();
}


void ClientClass::Start(std::string const & host, std::uint16_t port, IdentityType const & identity)
{
	Stop();

	Current = ClientState::CONNECTING;
	Ended = ClientEnd::NONE;
	HostAnswer = AnswerType();
	Due = Clock::now();
	Arrived.clear();
	Stopping = false;
	Thread = std::thread([this, host, port, identity]() { Run(host, port, identity); });
}


void ClientClass::Stop(void)
{
	Stopping = true;
	if (Thread.joinable()) {
		Thread.join();
	}
	Arrived.clear();
}


ClientState ClientClass::State(void)
{
	std::lock_guard<std::mutex> guard(Lock);
	return(Current);
}


ClientEnd ClientClass::End(void)
{
	std::lock_guard<std::mutex> guard(Lock);
	return(Ended);
}


AnswerType ClientClass::Answer(void)
{
	std::lock_guard<std::mutex> guard(Lock);
	return(HostAnswer);
}


int ClientClass::Seconds_Left(void)
{
	std::lock_guard<std::mutex> guard(Lock);
	return(static_cast<int>(std::max<long long>(0, std::chrono::ceil<std::chrono::seconds>(Due - Clock::now()).count())));
}


std::vector<Bytes> ClientClass::Take(void)
{
	std::lock_guard<std::mutex> guard(Lock);
	return(std::exchange(Arrived, std::vector<Bytes>()));
}


void ClientClass::Run(std::string host, std::uint16_t port, IdentityType identity)
{
	TCPStreamClass stream;
	std::string error;
	ClientEnd end = ClientEnd::UNREACHABLE;
	if (stream.Connect(host, port, CONNECT_TIME_MS, error, &Stopping)) {
		Bytes hello;
		Put_Message(hello, MessageType::HELLO, Encode_Hello(identity));
		end = stream.Send_All(Text_Of(hello, 0), SEND_TIME_MS) ? Read_Stream(stream) : ClientEnd::LOST;
	}

	std::lock_guard<std::mutex> guard(Lock);
	Ended = end;
	Current = ClientState::ENDED;
}


/// <summary>
/// Reads the host's messages until the stream ends, breaks a rule or is stopped.
/// </summary>
ClientEnd ClientClass::Read_Stream(TCPStreamClass & stream)
{
	SplitterClass input;
	std::vector<char> buffer(OUTPUT_BYTES);
	std::size_t total = 0;
	Clock::time_point heard = Clock::now();

	while (!Stopping.load()) {
		int const received = stream.Receive(buffer.data(), static_cast<int>(buffer.size()), RECEIVE_WAIT_MS);
		Clock::time_point const now = Clock::now();
		if (received < 0) {
			return(ClientEnd::LOST);
		}
		if (received == 0) {
			if (now - heard > SilenceTime) {
				return(ClientEnd::LOST);
			}
			continue;
		}
		heard = now;
		total += static_cast<std::size_t>(received);
		if (total > STREAM_LIMIT) {
			return(ClientEnd::DAMAGED);
		}
		input.Add(buffer.data(), static_cast<std::size_t>(received));

		MessageType type = MessageType::ANSWER;
		Bytes payload;
		SplitterClass::ResultType result;
		while ((result = input.Next([this](MessageType asked) { return(Limit_Of(asked)); }, type, payload)) == SplitterClass::ResultType::MESSAGE) {
			ClientEnd const end = Take_Message(type, payload);
			if (end != ClientEnd::NONE) {
				return(end);
			}
		}
		if (result == SplitterClass::ResultType::REFUSED) {
			return(ClientEnd::DAMAGED);
		}
	}
	return(ClientEnd::STOPPED);
}


/// <summary>
/// The most bytes a message of the type may have at this point of the stream, or -1 when it may not come now.
/// </summary>
std::int64_t ClientClass::Limit_Of(MessageType type)
{
	std::lock_guard<std::mutex> guard(Lock);
	switch (type) {
		case MessageType::ANSWER:
			return(Limit_If(Current == ClientState::CONNECTING, ANSWER_LIMIT));
		case MessageType::HEADER:
			return(Limit_If(Current == ClientState::WAITING, HEADER_LIMIT));
		case MessageType::RECORDS:
			return(Limit_If(Current == ClientState::STREAMING, RECORDS_LIMIT));
		case MessageType::DECIDED:
			return(Limit_If(Current == ClientState::STREAMING, 0));
		case MessageType::KEEP_ALIVE:
			return(Limit_If(Current != ClientState::CONNECTING, 0));
		case MessageType::END:
			return(Limit_If(Current != ClientState::CONNECTING, 1));
		default:
			return(-1);
	}
}


ClientEnd ClientClass::Take_Message(MessageType type, Bytes & payload)
{
	std::lock_guard<std::mutex> guard(Lock);
	switch (type) {
		case MessageType::ANSWER:
			if (!Decode_Answer(payload, HostAnswer)) {
				return(ClientEnd::DAMAGED);
			}
			if (HostAnswer.Verdict != VerdictType::WELCOME) {
				return(ClientEnd::REFUSED);
			}
			Due = Clock::now() + std::chrono::seconds(HostAnswer.Wait);
			Current = ClientState::WAITING;
			break;

		case MessageType::HEADER:
		case MessageType::RECORDS:
		case MessageType::DECIDED:
			Arrived.push_back(std::move(payload));
			Current = ClientState::STREAMING;
			break;

		case MessageType::END:
			return(!payload.empty() && payload[0] == static_cast<std::uint8_t>(EndType::COMPLETE) ? ClientEnd::COMPLETE : ClientEnd::STOPPED);

		default:
			break;
	}
	return(ClientEnd::NONE);
}

}
