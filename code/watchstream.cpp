/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/


#include "watchstream.h"

#include "bytereader.h"
#include "littleendian.h"
#include "strutil.h"
#include "utf8.h"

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

// The least a connection may send in its turn, about one packet, so that a small budget is not cut into crumbs.
constexpr std::size_t LEAST_TURN = 1400;

// Connections that may stand in line for the server, which takes one each round, without and with the limit on spectators.
constexpr int WAITING_FEW = 8;
constexpr int WAITING_MANY = 64;

constexpr int CONNECT_TIME_MS = 5000;
constexpr int SEND_TIME_MS = 5000;
constexpr int RECEIVE_WAIT_MS = 100;


void Put_Identity(Bytes & out, IdentityType const & identity)
{
	Put_Text_LE(out, identity.Build);
	Put_Text_LE(out, identity.Mods);
}


// The limit of a message that may come now, or -1. The limits are unsigned, so a plain -1 beside one would become a huge limit.
std::int64_t Limit_If(bool may_come, std::uint32_t limit)
{
	return(may_come ? static_cast<std::int64_t>(limit) : -1);
}


// Text of the other side ends up in messages and the log, so anything but printable ASCII is dropped.
bool Get_Printable(ByteReaderClass & reader, std::string & text)
{
	if (!reader.Get_Text(text)) {
		return(false);
	}
	std::erase_if(text, [](char letter) { return(letter < 0x20 || letter >= 0x7F); });
	return(true);
}


bool Get_Identity(ByteReaderClass & reader, IdentityType & identity)
{
	return(Get_Printable(reader, identity.Build) && Get_Printable(reader, identity.Mods));
}


// Leaves out marks that change or hide the letters beside them, or the direction of the line. What remains are the letters of
// Latin, Greek and Cyrillic and of Chinese, Japanese and Korean.
bool Is_Name_Letter(char32_t code)
{
	constexpr char32_t SOFT_HYPHEN = 0xAD;
	constexpr std::pair<char32_t, char32_t> RANGES[] = {
		{0x20, 0x2FF}, {0x370, 0x482}, {0x48A, 0x52F},							// Latin, Greek, Cyrillic
		{0x3041, 0x3096}, {0x309B, 0x30FF}, {0x3400, 0x9FFF}, {0xAC00, 0xD7A3},	// Kana, Han, Hangul
	};
	return(UTF8::Is_Printable(code) && code != SOFT_HYPHEN
		&& std::any_of(std::begin(RANGES), std::end(RANGES), [code](auto const & range) { return(code >= range.first && code <= range.second); }));
}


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


Bytes Encode_Hello(IdentityType const & identity, std::string const & name)
{
	Bytes out(MAGIC, MAGIC + sizeof(MAGIC));
	Put_U32_LE(out, REVISION);
	Put_Identity(out, identity);
	Put_Text_LE(out, Clean_Name(name));
	return(out);
}


std::string Clean_Name(std::string const & name)
{
	std::string clean;
	char const * next = name.c_str();
	while (*next != '\0') {
		char32_t const code = UTF8::Decode(next);
		if (Is_Name_Letter(code)) {
			char letter[UTF8::MAX_SEQUENCE];
			clean.append(letter, static_cast<std::size_t>(UTF8::Encode(code, letter)));
		}
	}
	clean = Trimmed(clean, " ");
	if (clean.size() > NAME_LIMIT) {
		clean.resize(UTF8::Boundary_Before(clean.c_str(), NAME_LIMIT));
		clean = Trimmed(clean, " ");
	}
	return(clean.empty() ? "Spectator" : clean);
}


bool Decode_Hello(Bytes const & payload, std::uint32_t & revision, IdentityType & identity, std::string & name)
{
	ByteReaderClass reader(payload);
	std::uint8_t const * magic = nullptr;
	if (!reader.Get_Range(sizeof(MAGIC), magic) || std::memcmp(magic, MAGIC, sizeof(MAGIC)) != 0 || !reader.Get_U32(revision)) {
		return(false);
	}
	if (revision != REVISION) {
		return(true);
	}
	std::string given;
	if (!Get_Identity(reader, identity) || !reader.Get_Text(given) || !reader.At_End()) {
		return(false);
	}
	name = Clean_Name(given);
	return(true);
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
	ByteReaderClass reader(payload);
	std::uint8_t verdict = 0;
	if (!reader.Get_U32(answer.Revision) || !reader.Get_U8(verdict) || verdict > static_cast<std::uint8_t>(VerdictType::REMOVED)) {
		return(false);
	}
	answer.Verdict = static_cast<VerdictType>(verdict);
	return(reader.Get_U32(answer.Wait) && Get_Identity(reader, answer.Host) && reader.At_End());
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
	length = Read_U32_LE(Buffer.data() + Position + 1);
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
	std::string name;
	Decode_Hello(Encode_Hello(identity, name), revision, Identity, name);
	if (!Listener.Open(settings.Address, settings.Port, settings.WatcherLimit > WATCHER_LIMIT ? WAITING_MANY : WAITING_FEW)) {
		return(false);
	}
	ServedPort = Listener.Port();

	Listed.clear();
	Removals.clear();
	BlockedAddresses.clear();
	LastID = 0;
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


std::vector<WatcherType> ServerClass::List(void)
{
	std::lock_guard<std::mutex> guard(Lock);
	return(Listed);
}


void ServerClass::Remove(std::uint32_t id)
{
	std::lock_guard<std::mutex> guard(Lock);
	std::copy_if(Listed.begin(), Listed.end(), std::back_inserter(Removals), [id](WatcherType const & who) { return(who.ID == id); });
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
		RoundType const round = Plan_Round(now);
		if (round.End) {
			// Nobody new is let in, so that those who are in are the last and the port is free for the next match.
			Listener.Close();
		} else {
			Admit(now);
		}

		Serve_Removals(now);

		double const passed = std::chrono::duration<double>(now - last).count();
		last = now;
		std::size_t const rate = Rate();
		std::size_t const share = rate / 10;
		budget = std::min(budget + static_cast<std::size_t>(passed * static_cast<double>(rate)), std::max<std::size_t>(share, 1));

		// Each gets an even part of what is left, so those who are up to date get the few bytes they need and the rest goes to those
		// who have just come.
		std::size_t reached = 0;
		for (std::size_t index = 0; index < Connections.size(); ) {
			std::size_t const turn = std::min(budget, std::max(budget / (Connections.size() - index), LEAST_TURN));
			std::size_t left = turn;
			bool const stays = Serve(*Connections[index], round, left, now);
			budget -= turn - left;
			if (!stays) {
				Connections.erase(Connections.begin() + static_cast<std::ptrdiff_t>(index));
				continue;
			}
			index++;
			if (turn > 0) {
				reached = index;
			}
		}
		// The next round starts with the first that got no turn, or else with another than this one did.
		if (Connections.size() > 1) {
			std::size_t const next = reached < Connections.size() ? std::max<std::size_t>(reached, 1) : 1;
			std::rotate(Connections.begin(), Connections.begin() + static_cast<std::ptrdiff_t>(next), Connections.end());
		}
		Update_List();

		if (round.End && Connections.empty()) {
			break;
		}
	}

	Connections.clear();
	Listener.Close();
	Update_List();
	Running = false;
}


/// <summary>
/// The bytes a second that all spectators together may get now.
/// </summary>
std::size_t ServerClass::Rate(void) const
{
	std::size_t const extra = static_cast<std::size_t>(std::max(WatcherCount.load() - WATCHER_LIMIT, 0));
	return(std::max(Settings.BytesPerSecond, std::min(Settings.BytesPerSecond + extra * Settings.BytesPerExtraWatcher, Settings.MostBytesPerSecond)));
}


void ServerClass::Update_List(void)
{
	std::vector<WatcherType> list;
	for (std::unique_ptr<ConnectionType> const & connection : Connections) {
		if (connection->Is_Watching()) {
			list.push_back(connection->Who);
		}
	}
	std::sort(list.begin(), list.end(), [](WatcherType const & left, WatcherType const & right) { return(left.ID < right.ID); });
	WatcherCount = static_cast<int>(list.size());
	std::lock_guard<std::mutex> guard(Lock);
	Listed.swap(list);
}


/// <summary>
/// Ends the connections of those the host removed. What had not begun to go out to them is dropped.
/// </summary>
void ServerClass::Serve_Removals(Clock::time_point now)
{
	std::vector<WatcherType> removals;
	{
		std::lock_guard<std::mutex> guard(Lock);
		removals.swap(Removals);
	}
	for (WatcherType const & who : removals) {
		BlockedAddresses.push_back(who.Address);
		auto const found = std::find_if(Connections.begin(), Connections.end(),
			[&who](auto const & each) { return(each->Is_Watching() && each->Who.ID == who.ID); });
		if (found == Connections.end()) {
			continue;
		}
		ConnectionType & connection = **found;

		// A message that has begun has to be finished, or the reason after it could not be read.
		std::size_t end = 0;
		while (end < connection.Sent) {
			end += MESSAGE_HEAD + Read_U32_LE(connection.Output.data() + end + 1);
		}
		connection.Output.resize(end);
		Queue(connection, MessageType::END, Bytes{static_cast<std::uint8_t>(EndType::REMOVED)}, now);
		connection.IsEnding = true;
		connection.Deadline = now + LINGER_TIME;
		connection.CloseBy = connection.Deadline;
	}
}


/// <summary>
/// Takes a waiting connection, and closes it again when too many have not said Hello, together or from its address.
/// </summary>
void ServerClass::Admit(Clock::time_point now)
{
	std::unique_ptr<ConnectionType> connection = std::make_unique<ConnectionType>();
	std::uint32_t & address = connection->Who.Address;
	if (!Listener.Accept(connection->Stream, address, 0)) {
		return;
	}
	int guests = 0;
	int from_there = 0;
	for (std::unique_ptr<ConnectionType> const & other : Connections) {
		guests += !other->IsWatcher;
		from_there += !other->IsWatcher && other->Who.Address == address;
	}
	if (guests >= GUEST_LIMIT || (from_there >= GUESTS_PER_ADDRESS && !Settings.IsRelayed)) {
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
		connection.Output = Bytes();
		connection.Sent = 0;
		connection.LastProgress = now;
	}
	Put_Message(connection.Output, type, payload);
	connection.LastQueued = now;
}


/// <summary>
/// Whether the sender of a hello may watch.
/// </summary>
VerdictType ServerClass::Judge(ConnectionType const & connection, std::uint32_t revision, IdentityType const & theirs) const
{
	std::uint32_t const address = connection.Who.Address;
	if (revision != REVISION) {
		return(VerdictType::OTHER_PROTOCOL);
	}
	if (!Settings.IsRelayed && std::find(BlockedAddresses.begin(), BlockedAddresses.end(), address) != BlockedAddresses.end()) {
		return(VerdictType::REMOVED);
	}
	if (theirs != Identity) {
		return(VerdictType::OTHER_GAME);
	}
	int watchers = 0;
	int from_there = 0;
	for (std::unique_ptr<ConnectionType> const & other : Connections) {
		watchers += other->Is_Watching();
		from_there += other->Is_Watching() && other->Who.Address == address;
	}
	return(watchers >= Settings.WatcherLimit || (from_there >= Settings.WatchersPerAddress && !Settings.IsRelayed) ? VerdictType::FULL : VerdictType::WELCOME);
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
	if (connection.Input.Held() != 0 || !Decode_Hello(payload, revision, theirs, connection.Who.Name)) {
		return(false);
	}

	AnswerType answer;
	answer.Revision = REVISION;
	answer.Host = Identity;
	answer.Verdict = Judge(connection, revision, theirs);
	auto const left = Settings.Delay - (now - Started);
	answer.Wait = static_cast<std::uint32_t>(std::max<long long>(0, std::chrono::duration_cast<std::chrono::seconds>(left).count()));

	Queue(connection, MessageType::ANSWER, Encode_Answer(answer), now);
	connection.IsWatcher = answer.Verdict == VerdictType::WELCOME;
	connection.IsEnding = !connection.IsWatcher;
	if (connection.IsWatcher) {
		connection.Who.ID = ++LastID;
	}
	connection.Deadline = now + LINGER_TIME;
	return(true);
}


void ServerClass::Queue_Pieces(ConnectionType & connection, RoundType const & round, Clock::time_point now)
{
	while (connection.NextPiece < round.Released && connection.Output.size() - connection.Sent < OUTPUT_BYTES) {
		// The whole header comes first in any case.
		if (round.Decided && connection.NextPiece >= std::max<std::size_t>(*round.Decided, 1) && !connection.KnowsDecided) {
			Queue(connection, MessageType::DECIDED, Bytes(), now);
			connection.KnowsDecided = true;
		}
		PieceType const * piece = nullptr;
		{
			std::lock_guard<std::mutex> guard(Lock);
			piece = &Pieces[connection.NextPiece];
		}
		if (connection.NextPiece > 0) {
			Queue(connection, MessageType::RECORDS, piece->Data, now);
			connection.NextPiece++;
			continue;
		}
		if (connection.HeaderSent == 0) {
			Bytes length;
			Put_U32_LE(length, static_cast<std::uint32_t>(piece->Data.size()));
			Queue(connection, MessageType::HEADER, length, now);
		}
		auto const from = piece->Data.begin() + static_cast<std::ptrdiff_t>(connection.HeaderSent);
		std::size_t const size = std::min<std::size_t>(piece->Data.size() - connection.HeaderSent, PART_LIMIT);
		Queue(connection, MessageType::PART, Bytes(from, from + static_cast<std::ptrdiff_t>(size)), now);
		connection.HeaderSent += size;
		connection.NextPiece = connection.HeaderSent == piece->Data.size() ? 1 : 0;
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

	if (connection.CloseBy && now >= *connection.CloseBy) {
		return(false);
	}

	if (connection.Is_Watching() && connection.Sent == connection.Output.size()) {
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


void ClientClass::Start(std::string const & host, std::uint16_t port, IdentityType const & identity, std::string const & name)
{
	Stop();

	Current = ClientState::CONNECTING;
	Ended = ClientEnd::NONE;
	HostAnswer = AnswerType();
	Due = Clock::now();
	HeaderLength = 0;
	Header.clear();
	Arrived.clear();
	Stopping = false;
	Bytes hello;
	Put_Message(hello, MessageType::HELLO, Encode_Hello(identity, name));
	Thread = std::thread([this, host, port, hello]() { Run(host, port, hello); });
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


std::optional<int> ClientClass::Header_Percent(void)
{
	std::lock_guard<std::mutex> guard(Lock);
	if (HeaderLength == 0) {
		return(std::nullopt);
	}
	return(Current == ClientState::WAITING ? static_cast<int>(Header.size() * 100 / HeaderLength) : 100);
}


std::vector<Bytes> ClientClass::Take(void)
{
	std::lock_guard<std::mutex> guard(Lock);
	return(std::exchange(Arrived, std::vector<Bytes>()));
}


void ClientClass::Run(std::string host, std::uint16_t port, Bytes hello)
{
	TCPStreamClass stream;
	std::string error;
	ClientEnd end = ClientEnd::UNREACHABLE;
	if (stream.Connect(host, port, CONNECT_TIME_MS, error, &Stopping)) {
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
			return(Limit_If(Current == ClientState::WAITING && HeaderLength == 0, static_cast<std::uint32_t>(sizeof(HeaderLength))));
		case MessageType::PART:
			return(Limit_If(Current == ClientState::WAITING && HeaderLength != 0, std::min<std::uint32_t>(PART_LIMIT, HeaderLength - static_cast<std::uint32_t>(Header.size()))));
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

		case MessageType::HEADER: {
			ByteReaderClass reader(payload);
			if (!reader.Get_U32(HeaderLength) || HeaderLength == 0 || HeaderLength > HEADER_LIMIT) {
				return(ClientEnd::DAMAGED);
			}
			break;
		}

		case MessageType::PART:
			if (payload.empty()) {
				return(ClientEnd::DAMAGED);
			}
			Header.insert(Header.end(), payload.begin(), payload.end());
			if (Header.size() == HeaderLength) {
				Arrived.push_back(std::exchange(Header, Bytes()));
				Current = ClientState::STREAMING;
			}
			break;

		case MessageType::RECORDS:
		case MessageType::DECIDED:
			Arrived.push_back(std::move(payload));
			break;

		case MessageType::END:
			if (payload.empty()) {
				return(ClientEnd::STOPPED);
			}
			return(payload[0] == static_cast<std::uint8_t>(EndType::COMPLETE) ? ClientEnd::COMPLETE
				: payload[0] == static_cast<std::uint8_t>(EndType::REMOVED) ? ClientEnd::REMOVED : ClientEnd::STOPPED);

		default:
			break;
	}
	return(ClientEnd::NONE);
}

}
