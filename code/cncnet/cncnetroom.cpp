/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "cncnet/cncnetroom.h"

#include "cncnet/watchrequest.h"

#include "cncnet/cncnetlobby.h"
#include "cncnet/cncnetspawn.h"
#include "cncnet/cncnetsha1.h"
#include "cncnet/cncnettext.h"
#include "forcestart.h"
#include "hexdigit.h"
#include "strutil.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cstdio>


namespace {

char const * const HELLO = "OYRHELLO";
char const * const OPTIONS = "OYROPTS";
char const * const PLAYERS = "OYRPLAYERS";
char const * const REQUEST = "OYRREQ";
char const * const READY = "OYRREADY";
char const * const REFUSE = "OYRREFUSE";
char const * const START = "OYRSTART";
// A guest tells the host what it lacks (FILES) or that it cannot play the start it got (DECLINE); the host cancels the
// match for everybody (ABORT). Old builds ignore all three.
char const * const FILES = "OYRFILES";
char const * const DECLINE = "OYRDECLINE";
char const * const ABORT = "OYRABORT";
// The host names its build to a guest on another one: the guest's nick, then the encoded identity. Old builds ignore it.
char const * const BUILD = "OYRBUILD";
// The pieces of options, a roster or a start message too long for one line; see CnCNet_Split_Room_Text.
char const * const OPTIONS_PIECE = "OYROPTSP";
char const * const PLAYER_PIECE = "OYRPLAYERP";
char const * const START_PIECE = "OYRSTARTP";
// START carries this digest of the host's options so a guest holding stale ones refuses the start.
char const * const OPTIONS_DIGEST_KEY = "OptDigest";
// START lists the guests who are not ready and are started anyway, as nicks apart by a space.
char const * const FORCED_KEY = "Forced";
// How long after a start the match can still be cancelled, and how often a guest looks at its files again.
constexpr uint64_t ABORT_WINDOW_MS = 60000;
constexpr uint64_t FILES_CHECK_MS = 2000;
constexpr uint64_t READY_ANSWER_MS = 15000;
constexpr uint64_t NOTICE_SPACING_MS = 15000;
constexpr std::size_t DECLINE_REASON_LIMIT = 160;
// What a guest's report says while its copy of a match runs; it follows the guest's name.
char const * const IN_MATCH = "is still in the last match";


// Commas separate the fields of a player row, so a name needs them escaped; an option value is cut at ';'
// only, and its commas stay as they are to keep the line short.
std::string Escape(std::string_view text, bool commas = true)
{
	static char const digits[] = "0123456789ABCDEF";
	std::string escaped;
	for (char ch : text) {
		unsigned char const byte = static_cast<unsigned char>(ch);
		if (CnCNet_Is_Control_Byte(ch) || ch == ';' || (commas && ch == ',') || ch == '=' || ch == '|' || ch == '%') {
			escaped.push_back('%');
			escaped.push_back(digits[byte >> 4]);
			escaped.push_back(digits[byte & 15]);
		} else {
			escaped.push_back(ch);
		}
	}
	return(escaped);
}


// Control characters never survive unescaping: a value that reaches a text file cannot add a line to it.
std::string Unescape(std::string_view text)
{
	std::string plain;
	auto const push = [&plain](char ch) {
		if (!CnCNet_Is_Control_Byte(ch)) {
			plain.push_back(ch);
		}
	};
	for (std::size_t index = 0; index < text.size(); ++index) {
		if (text[index] == '%' && index + 2 < text.size()) {
			int const high = Hex_Digit_Value(text[index + 1]);
			int const low = Hex_Digit_Value(text[index + 2]);
			if (high >= 0 && low >= 0) {
				push(static_cast<char>(high * 16 + low));
				index += 2;
				continue;
			}
		}
		push(text[index]);
	}
	return(plain);
}


int To_Int(std::string_view text, int fallback)
{
	return(Parse_Decimal_Int(text).value_or(fallback));
}

}


CnCNetRoomClass CnCNetRoomClass::Host(CnCNetRoomConfigType config, std::map<std::string, std::string> options, uint64_t now)
{
	CnCNetRoomClass room;
	room.Config = std::move(config);
	if (room.Config.Key.empty()) {
		room.Config.Key = CnCNet_Room_Key(room.Config.Channel);
	}
	room.Config.HostNick = room.Config.OwnNick;
	room.IsHost = true;
	room.JoinedAt = now;
	room.OptionList = std::move(options);
	CnCNetRoomPlayerType host;
	host.Name = room.Config.OwnNick;
	host.Host = true;
	host.OpenYR = true;
	host.Build = room.Config.Build;
	host.Color = 0;
	room.PlayerList.push_back(host);
	return(room);
}


CnCNetRoomClass CnCNetRoomClass::Guest(CnCNetRoomConfigType config, uint64_t now)
{
	CnCNetRoomClass room;
	room.Config = std::move(config);
	if (room.Config.Key.empty()) {
		room.Config.Key = CnCNet_Room_Key(room.Config.Channel);
	}
	room.JoinedAt = now;
	return(room);
}


CnCNetRoomPlayerType const * CnCNetRoomClass::Find_Player(std::string const & name) const
{
	for (CnCNetRoomPlayerType const & player : PlayerList) {
		if (CnCNetLobbyClass::Same_Nick(player.Name, name)) {
			return(&player);
		}
	}
	return(nullptr);
}


int CnCNetRoomClass::Playing_Count(void) const
{
	return(static_cast<int>(std::count_if(PlayerList.begin(), PlayerList.end(),
		[](CnCNetRoomPlayerType const & player) { return(player.Side != CNCNET_SPECTATOR_SIDE); })));
}


int CnCNetRoomClass::Watching_Count(void) const
{
	return(static_cast<int>(PlayerList.size()) - Playing_Count());
}


bool CnCNetRoomClass::Spectators_On(void) const
{
	auto const found = OptionList.find(CNCNET_OPTION_SPECTATORS);
	return(found == OptionList.end() || found->second != "0");
}


std::string CnCNetRoomClass::Sides_Note(void) const
{
	std::vector<int> teams;
	for (CnCNetRoomPlayerType const & player : PlayerList) {
		if (player.Side != CNCNET_SPECTATOR_SIDE) {
			teams.push_back(player.Team);
		}
	}
	auto const computers = OptionList.find(CNCNET_OPTION_AI_PLAYERS);
	int const ai = computers == OptionList.end() ? 0 : std::max(0, To_Int(computers->second, 0));
	ComputerSeatListType const seats = CnCNet_Computer_Seats(OptionList);
	for (int seat = 0; seat < ai; seat++) {
		teams.push_back(Computer_Seat_At(seats, seat).Team);
	}
	return(Room_Sides_Problem(teams, Watching_Count()));
}


CnCNetRoomPlayerType * CnCNetRoomClass::Player(std::string const & name)
{
	return(const_cast<CnCNetRoomPlayerType *>(Find_Player(name)));
}


void CnCNetRoomClass::Apply(IRCEventType const & event, uint64_t now)
{
	if (CurrentStatus == CnCNetRoomStatus::CLOSED) {
		return;
	}
	Now = now;
	bool const here = CnCNetLobbyClass::Same_Nick(event.Channel, Config.Channel);
	bool const own = CnCNetLobbyClass::Same_Nick(event.Nick, Config.OwnNick);

	switch (event.Kind) {
		case IRCEventKind::JOINED:
			Apply_Joined(event, here, own, now);
			break;

		case IRCEventKind::PARTED:
			Apply_Parted(event, here, own);
			break;

		case IRCEventKind::KICKED:
			Apply_Kicked(event, here);
			break;

		case IRCEventKind::QUIT:
			Player_Left(event.Nick);
			break;

		case IRCEventKind::NICK_CHANGED:
			Apply_Nick_Changed(event, own);
			break;

		case IRCEventKind::CTCP:
			Apply_CTCP(event, here, own);
			break;

		case IRCEventKind::DISCONNECT:
			Close("The connection to the chat server was lost, so the room closed.");
			break;

		case IRCEventKind::CHANNEL_REFUSED:
			if (here) {
				Close(event.Command == "475" ? "The room password is wrong." : event.Command == "471" ? "The room is full." : "The room could not be joined.");
			}
			break;

		default:
			break;
	}
	Seat_Waiting(now);
}


void CnCNetRoomClass::Apply_Joined(IRCEventType const & event, bool here, bool own, uint64_t now)
{
	if (!here) {
		return;
	}
	if (own) {
		JoinedAt = now;
		if (IsHost) {
			CurrentStatus = CnCNetRoomStatus::IN_ROOM;
			ChannelLimit = Config.Limits.MaxPlayers;
			Outgoing.push_back({CnCNetRoomSendKind::MODE, Config.Channel, std::string(),
				std::string(), std::string(), {"+klnNs", Config.Key, std::to_string(ChannelLimit)}});
		} else {
			CurrentStatus = CnCNetRoomStatus::WAITING_HOST;
			Send_CTCP(HELLO, std::to_string(CNCNET_ROOM_PROTOCOL) + ";" + Build_Identity_Encode(Config.Build));
		}
		Changed();
	} else if (IsHost && Find_Player(event.Nick) == nullptr) {
		// Listed as not OpenYR until its hello arrives; Tick removes it if no hello comes.
		Pending.push_back({event.Nick, now});
		CnCNetRoomPlayerType player;
		player.Name = event.Nick;
		if (Admit(player) && !Config.Notice.empty()) {
			IsNoticeDue = true;
			Say_Notice(now);
		}
	}
}


/// <summary>
/// Says the room's notice for whoever joined since it was last said. People who join one after another share a line, which comes early
/// enough that nobody is removed for a missing hello before it.
/// </summary>
void CnCNetRoomClass::Say_Notice(uint64_t now)
{
	if (!IsNoticeDue || now < NextNotice) {
		return;
	}
	IsNoticeDue = false;
	if (PlayerList.size() > 1) {
		Outgoing.push_back({CnCNetRoomSendKind::SAY, Config.Channel, std::string(), Config.Notice, "notice"});
		NextNotice = now + NOTICE_SPACING_MS;
	}
}


void CnCNetRoomClass::Apply_Parted(IRCEventType const & event, bool here, bool own)
{
	if (!here) {
		return;
	}
	if (own) {
		Close("You left the room.");
	} else {
		Player_Left(event.Nick);
	}
}


void CnCNetRoomClass::Apply_Kicked(IRCEventType const & event, bool here)
{
	if (!here) {
		return;
	}
	if (CnCNetLobbyClass::Same_Nick(event.Text, Config.OwnNick)) {
		if (CurrentStatus != CnCNetRoomStatus::CLOSED) {
			Close("You were removed from the room by " + event.Nick + ".");
		}
	} else {
		Player_Left(event.Text);
	}
}


void CnCNetRoomClass::Apply_Nick_Changed(IRCEventType const & event, bool own)
{
	if (own) {
		Config.OwnNick = event.Text;
	}
	if (CnCNetLobbyClass::Same_Nick(Config.HostNick, event.Nick)) {
		Config.HostNick = event.Text;
	}
	for (PendingType & pending : Pending) {
		if (CnCNetLobbyClass::Same_Nick(pending.Nick, event.Nick)) {
			pending.Nick = event.Text;
		}
	}
	for (WaitingType & waiting : Waiting) {
		if (CnCNetLobbyClass::Same_Nick(waiting.Player.Name, event.Nick)) {
			waiting.Player.Name = event.Text;
		}
	}
	if (CnCNetRoomPlayerType * player = Player(event.Nick)) {
		player->Name = event.Text;
		Changed();
		if (IsHost) {
			Send_Players();
		}
	}
}


void CnCNetRoomClass::Apply_CTCP(IRCEventType const & event, bool here, bool own)
{
	if (!here || own) {
		return;
	}
	if (IsHost) {
		Host_Message(event);
	} else if (CnCNetLobbyClass::Same_Nick(event.Nick, Config.HostNick)) {
		Guest_Message(event);
	}
}


void CnCNetRoomClass::Host_Message(IRCEventType const & event)
{
	if (event.Command == HELLO) {
		Host_Hello(event);
		return;
	}

	CnCNetRoomPlayerType * player = Player(event.Nick);
	if (player == nullptr) {
		return;
	}
	if (event.Command == DECLINE) {
		Host_Decline(*player, event);
		return;
	}
	// A guest reports as its match starts, when the host's has started too.
	if (event.Command == FILES) {
		Host_Files(*player, event);
		return;
	}
	if (CurrentStatus != CnCNetRoomStatus::IN_ROOM) {
		return;
	}
	if (event.Command == REQUEST) {
		Host_Request(*player, event);
	} else if (event.Command == READY) {
		Host_Ready(*player, event);
	}
}


void CnCNetRoomClass::Host_Hello(IRCEventType const & event)
{
	Forget_Pending(event.Nick);
	std::vector<std::string_view> const parts = Split_Views(event.Text, ';');
	// A hello in another room protocol announces no build id, so it differs from ours.
	bool const readable = To_Int(parts[0], 0) == CNCNET_ROOM_PROTOCOL;
	BuildIdentity const build = readable && parts.size() > 1 ? Build_Identity_Decode(std::string_view(event.Text).substr(parts[0].size() + 1)) : BuildIdentity();
	if (!build.Same_Build(Config.Build)) {
		Send_CTCP(BUILD, Escape(event.Nick) + ";" + Build_Identity_Encode(Config.Build));
	}
	if (CnCNetRoomPlayerType * known = Player(event.Nick)) {
		// A listed player who says hello again, such as one listed as not OpenYR, takes the build it now announces.
		known->OpenYR = true;
		known->Build = build;
		Changed();
		Send_Options();
		Send_Players();
		return;
	}
	CnCNetRoomPlayerType player;
	player.Name = event.Nick;
	player.OpenYR = true;
	player.Build = build;
	if (static_cast<int>(PlayerList.size()) >= MAX_CNCNET_PLAYERS && Wide_Room()) {
		// A joiner past the eighth was not seated at its join, since only its hello tells whether it runs our build.
		if (!player.Build.Same_Build(Config.Build)) {
			Refuse(player.Name, "A room of more than " + std::to_string(MAX_CNCNET_PLAYERS) + " players needs everyone on the host's OpenYR build.");
		} else if (Is_Banned(player.Name) || IsLocked || CurrentStatus == CnCNetRoomStatus::STARTING) {
			Admit(player);
		} else if (std::none_of(Waiting.begin(), Waiting.end(), [&](WaitingType const & waiting) { return(CnCNetLobbyClass::Same_Nick(waiting.Player.Name, event.Nick)); })) {
			Waiting.push_back({player, Now});
			Seat_Waiting(Now);
		}
		return;
	}
	Admit(player);
}


void CnCNetRoomClass::Host_Request(CnCNetRoomPlayerType & player, IRCEventType const & event)
{
	std::vector<std::string_view> const parts = Split_Views(event.Text, ',');
	if (parts.size() >= 4) {
		int const side = To_Int(parts[0], -2);
		int const color = To_Int(parts[1], -2);
		int const start = To_Int(parts[2], -2);
		int const team = To_Int(parts[3], -2);
		if (Setup_Allowed(player, side, color, start, team)) {
			Apply_Setup(player, side, color, start, team);
			player.Ready = false;
			Changed();
		}
	}
	Send_Players();
}


void CnCNetRoomClass::Host_Ready(CnCNetRoomPlayerType & player, IRCEventType const & event)
{
	// An accept names the options it is for. One that crossed a change of the options on its way is not an accept of the new ones.
	std::size_t const split = event.Text.find(';');
	player.Ready = event.Text.substr(0, split) == "1"
		&& (split == std::string::npos || event.Text.substr(split + 1) == Options_Digest(OptionList));
	Changed();
	Send_Players();
}


/// <summary>
/// A guest says whether it holds the map and files the room's options need. The report names the options it is about, so
/// one made before the host changed them is not taken for the new ones.
/// </summary>
void CnCNetRoomClass::Host_Files(CnCNetRoomPlayerType & player, IRCEventType const & event)
{
	std::size_t const split = event.Text.find(';');
	player.FilesDigest = event.Text.substr(0, split);
	player.FilesProblem = split == std::string::npos ? std::string() : Unescape(std::string_view(event.Text).substr(split + 1));
	Changed();
}


/// <summary>
/// A guest cannot play the match it was started into. While the start is young, the host cancels it for everybody, so
/// nobody sits in a match that is missing a player.
/// </summary>
void CnCNetRoomClass::Host_Decline(CnCNetRoomPlayerType & player, IRCEventType const & event)
{
	if (CurrentStatus != CnCNetRoomStatus::STARTING || Aborted || Now - StartedAt > ABORT_WINDOW_MS) {
		return;
	}
	Aborted = true;
	AbortText = player.Name + " cannot play this match: " + Unescape(event.Text.substr(0, DECLINE_REASON_LIMIT * 3));
	Send_CTCP(ABORT, Escape(AbortText), "oyrabort:" + Config.Channel);
	Changed();
}


void CnCNetRoomClass::Guest_Abort(IRCEventType const & event)
{
	if (Aborted || Now - StartedAt > ABORT_WINDOW_MS) {
		return;
	}
	Aborted = true;
	AbortText = Unescape(event.Text);
	Changed();
}


void CnCNetRoomClass::Guest_Message(IRCEventType const & event)
{
	if (event.Command == OPTIONS) {
		Guest_Options(event.Text);
	} else if (event.Command == OPTIONS_PIECE) {
		Guest_Options_Piece(event);
	} else if (event.Command == PLAYERS) {
		Guest_Players(event);
	} else if (event.Command == PLAYER_PIECE) {
		Guest_Player_Piece(event);
	} else if (event.Command == BUILD) {
		Guest_Build(event);
	} else if (event.Command == REFUSE) {
		Guest_Refuse(event);
	} else if (event.Command == ABORT && CurrentStatus == CnCNetRoomStatus::STARTING) {
		Guest_Abort(event);
	} else if (event.Command == START && CurrentStatus == CnCNetRoomStatus::IN_ROOM) {
		Guest_Start(event.Text);
	} else if (event.Command == START_PIECE && CurrentStatus == CnCNetRoomStatus::IN_ROOM) {
		Guest_Start_Piece(event);
	} else if ((event.Command == START || event.Command == START_PIECE) && CurrentStatus == CnCNetRoomStatus::STARTING) {
		Decline_Start(IN_MATCH);
	}
}


void CnCNetRoomClass::Guest_Build(IRCEventType const & event)
{
	std::size_t const split = event.Text.find(';');
	std::string_view const text = event.Text;
	if (split != std::string::npos && CnCNetLobbyClass::Same_Nick(Unescape(text.substr(0, split)), Config.OwnNick)) {
		HostBuild = Build_Identity_Decode(text.substr(split + 1));
		Changed();
	}
}


void CnCNetRoomClass::Guest_Options_Piece(IRCEventType const & event)
{
	std::string text;
	if (OptionPieces.Add(event.Text, ';', text)) {
		Guest_Options(text);
	}
}


void CnCNetRoomClass::Guest_Options(std::string const & text)
{
	std::map<std::string, std::string> options = Decode_Map(text);
	if (options != OptionList) {
		// The host drops every accept when it changes the options.
		ReadyAsked = false;
	}
	OptionList = std::move(options);
	FilesDirty = true;
	if (CurrentStatus == CnCNetRoomStatus::WAITING_HOST) {
		CurrentStatus = CnCNetRoomStatus::IN_ROOM;
	}
	Changed();
}


void CnCNetRoomClass::Guest_Players(IRCEventType const & event)
{
	Take_Players(Decode_Players(event.Text));
}


void CnCNetRoomClass::Guest_Player_Piece(IRCEventType const & event)
{
	std::string text;
	if (PlayerPieces.Add(event.Text, '|', text)) {
		Take_Players(Decode_Players(text));
	}
}


void CnCNetRoomClass::Guest_Start_Piece(IRCEventType const & event)
{
	std::string text;
	if (StartPieces.Add(event.Text, ';', text)) {
		Guest_Start(text);
	}
}


void CnCNetRoomClass::Guest_Refuse(IRCEventType const & event)
{
	std::size_t const split = event.Text.find(';');
	std::string const nick = Unescape(std::string_view(event.Text).substr(0, split));
	if (CnCNetLobbyClass::Same_Nick(nick, Config.OwnNick)) {
		Close(split == std::string::npos ? std::string("The host refused to let you join.") : Unescape(std::string_view(event.Text).substr(split + 1)));
	}
}


void CnCNetRoomClass::Guest_Start(std::string const & text)
{
	CnCNetRoomPlayerType const * self = Find_Player(Config.OwnNick);
	if (self == nullptr) {
		return;
	}
	std::map<std::string, std::string> info = Decode_Map(text);
	bool forced = false;
	auto const named = info.find(FORCED_KEY);
	if (named != info.end()) {
		for (std::string_view const nick : Split_Views(named->second, ' ')) {
			forced = forced || CnCNetLobbyClass::Same_Nick(std::string(nick), Config.OwnNick);
		}
		info.erase(named);
	}
	// A guest that is not ready plays only when the host names it, so a start never takes one that was not asked.
	if (!self->Ready && !forced) {
		return;
	}
	if (Build_Differs_From_Host()) {
		Decline("Your OpenYR build differs from the host's, so it stayed in the room.");
		return;
	}
	if (Config.Options_Playable && !Config.Options_Playable(OptionList)) {
		Decline("This machine has not got the host's map or files, or its copy differs, so it stayed in the room.");
		return;
	}
	// A START without a digest comes from an older build and is taken as before.
	auto const digest = info.find(OPTIONS_DIGEST_KEY);
	if (digest != info.end()) {
		bool const same = digest->second == Options_Digest(OptionList);
		info.erase(digest);
		if (!same) {
			Decline("The host started with room options this machine has not received, so it stayed in the room.");
			return;
		}
	}
	if (Config.Start_Refusal) {
		std::string const reason = Config.Start_Refusal(info);
		if (!reason.empty()) {
			Decline(reason);
			return;
		}
	}
	Forget_Start();
	StartedAt = Now;
	ForcedSelf = forced && !self->Ready;
	StartList = std::move(info);
	StartOptions = OptionList;
	CurrentStatus = CnCNetRoomStatus::STARTING;
	FilesDirty = true;
	Changed();
}


/// <summary>
/// Stays in the room and tells the host why: the room's problem text for this player, and OYRDECLINE for the host, which
/// cancels a match that is already starting.
/// </summary>
void CnCNetRoomClass::Decline(std::string const & reason)
{
	ProblemText = reason;
	Decline_Start(reason);
}


void CnCNetRoomClass::Decline_Start(std::string const & reason)
{
	if (!IsHost) {
		Send_CTCP(DECLINE, Escape(reason.substr(0, DECLINE_REASON_LIMIT)), "oyrdecline:" + Config.Channel);
	} else if (CurrentStatus == CnCNetRoomStatus::STARTING && !Aborted) {
		// The host's own copy failed to start the match, so the guests it started are told to leave it.
		Aborted = true;
		AbortText = reason.substr(0, DECLINE_REASON_LIMIT);
		Send_CTCP(ABORT, Escape(AbortText), "oyrabort:" + Config.Channel);
		Changed();
	}
}


void CnCNetRoomClass::Forget_Start(void)
{
	Aborted = false;
	AbortText.clear();
	ForcedSelf = false;
}


/// <summary>
/// Tells the host whether this machine holds the map and files the room's options need. Sent when the options change and
/// again whenever the answer does, since a player can fetch a map while it sits in the room. A player whose match still
/// runs reports that instead, so the host does not force a start without it.
/// </summary>
void CnCNetRoomClass::Report_Files(void)
{
	bool const in_match = CurrentStatus == CnCNetRoomStatus::STARTING;
	if (IsHost || (CurrentStatus != CnCNetRoomStatus::IN_ROOM && !in_match)) {
		return;
	}
	std::string problem;
	if (in_match) {
		problem = IN_MATCH;
	} else if (Config.Files_Problem) {
		problem = Config.Files_Problem(OptionList);
	} else if (Config.Options_Playable && !Config.Options_Playable(OptionList)) {
		problem = "does not have the map or files";
	}
	std::string const text = Options_Digest(OptionList) + ";" + Escape(problem.substr(0, DECLINE_REASON_LIMIT));
	if (text != FilesSent) {
		FilesSent = text;
		Send_CTCP(FILES, text, "oyrfiles:" + Config.Channel);
	}
}


void CnCNetRoomClass::Player_Left(std::string const & nick)
{
	Forget_Pending(nick);
	std::erase_if(Waiting, [&](WaitingType const & waiting) { return(CnCNetLobbyClass::Same_Nick(waiting.Player.Name, nick)); });
	if (!IsHost && CnCNetLobbyClass::Same_Nick(nick, Config.HostNick)) {
		Send_Part();
		Close("The host left the room.");
		return;
	}
	auto const found = std::find_if(PlayerList.begin(), PlayerList.end(),
		[&](CnCNetRoomPlayerType const & player) { return(CnCNetLobbyClass::Same_Nick(player.Name, nick)); });
	if (found != PlayerList.end()) {
		PlayerList.erase(found);
		Changed();
		if (IsHost) {
			Send_Players();
		}
	}
}


void CnCNetRoomClass::Tick(uint64_t now)
{
	Now = now;
	if (CurrentStatus == CnCNetRoomStatus::WAITING_HOST && now - JoinedAt >= Config.HelloTimeoutMS) {
		Send_Part();
		Close("The host did not answer. The room may not be an OpenYR game.");
		return;
	}
	if (ReadyAsked && now - ReadyAskedAt >= READY_ANSWER_MS) {
		ReadyAsked = false;
		Changed();
	}
	if (!IsHost && (FilesDirty || now >= NextFilesCheck)) {
		FilesDirty = false;
		NextFilesCheck = now + FILES_CHECK_MS;
		Report_Files();
	}
	if (IsHost) {
		Say_Notice(now);
		std::vector<std::string> late;
		for (PendingType const & pending : Pending) {
			if (now - pending.JoinedAt >= Config.HelloTimeoutMS) {
				late.push_back(pending.Nick);
			}
		}
		// A joiner that never said hello is a stock client or an old build. It has been listed as not OpenYR
		// since it joined; the refusal removes it, and the host cannot start while it is listed.
		for (std::string const & nick : late) {
			Refuse(nick, "This room needs OpenYR.");
		}
		Seat_Waiting(now);
	}
}


bool CnCNetRoomClass::Everyone_On_Host_Build(void) const
{
	return(std::all_of(PlayerList.begin(), PlayerList.end(), [this](CnCNetRoomPlayerType const & player) { return(Build_Problem(player).empty()); }));
}


/// <summary>
/// Seats the players who waited for a place beyond the eighth, in the order they said hello. A room above eight players
/// is for builds of the host's own kind only, so they wait while any player listed has not proved to be on the host's
/// build, and are refused when that takes longer than half the time a guest waits for an answer to its hello.
/// </summary>
void CnCNetRoomClass::Seat_Waiting(uint64_t now)
{
	while (IsHost && !Waiting.empty() && CurrentStatus == CnCNetRoomStatus::IN_ROOM) {
		WaitingType const next = Waiting.front();
		if (static_cast<int>(PlayerList.size()) >= People_Cap()) {
			Waiting.erase(Waiting.begin());
			Refuse(next.Player.Name, "The room is full.");
		} else if (Everyone_On_Host_Build()) {
			Waiting.erase(Waiting.begin());
			Seat_Joiner(next.Player);
		} else if (now - next.HelloAt >= Config.HelloTimeoutMS / 2) {
			Waiting.erase(Waiting.begin());
			Refuse(next.Player.Name, "A room of more than " + std::to_string(MAX_CNCNET_PLAYERS)
				+ " players needs everyone in it on the host's OpenYR build, and somebody in this room is not yet.");
		} else {
			break;
		}
	}
}


void CnCNetRoomClass::Seat_Joiner(CnCNetRoomPlayerType player)
{
	// A person who joins once the seats are taken watches.
	bool const watches = Join_Role(Playing_Count(), Watching_Count(), Config.Limits.MaxPlayers, Spectators_On()) == JoinRole::WATCH;
	if (watches) {
		player.Side = CNCNET_SPECTATOR_SIDE;
		player.Color = -1;
	}
	Settle_Player(player);
	for (int color = 0; !watches && color < Config.Limits.Colors && player.Color < 0; ++color) {
		if (Setup_Allowed(player, player.Side, color, -1, -1)) {
			player.Color = color;
		}
	}
	PlayerList.push_back(player);
	Changed();
	Send_Options();
	Send_Players();
}


bool CnCNetRoomClass::Admit(CnCNetRoomPlayerType const & player)
{
	if (Is_Banned(player.Name)) {
		Refuse(player.Name, "The host banned you from this room.");
		return(false);
	}
	if (IsLocked) {
		Refuse(player.Name, "The room is locked.");
		return(false);
	}
	if (CurrentStatus == CnCNetRoomStatus::STARTING) {
		Refuse(player.Name, "The game has already started.");
		return(false);
	}
	if (static_cast<int>(PlayerList.size()) >= People_Cap()) {
		Refuse(player.Name, "The room is full.");
		return(false);
	}
	// A joiner past the eighth is not listed until its hello shows it runs the host's build; Host_Hello seats it.
	if (static_cast<int>(PlayerList.size()) >= MAX_CNCNET_PLAYERS && !player.OpenYR) {
		return(true);
	}
	Seat_Joiner(player);
	return(true);
}


CnCNetRoomPlayerType const * CnCNetRoomClass::Host_Player(void) const
{
	auto const host = std::find_if(PlayerList.begin(), PlayerList.end(), [](CnCNetRoomPlayerType const & player) { return(player.Host); });
	return(host != PlayerList.end() ? &*host : nullptr);
}


std::string CnCNetRoomClass::Build_Problem(CnCNetRoomPlayerType const & player) const
{
	if (!player.OpenYR && !player.Host) {
		return("not OpenYR");
	}
	CnCNetRoomPlayerType const * const host = Host_Player();
	if (!IsHost && host == nullptr) {
		return(std::string());
	}
	BuildIdentity const & reference = IsHost ? Config.Build : host->Build;
	if (player.Build.Same_Build(reference)) {
		return(std::string());
	}
	bool const named = !player.Build.Name.empty() && player.Build.Name != reference.Name;
	std::string const label = named ? player.Build.Name : Build_Id_Commit(player.Build.Id);
	return(label.empty() ? std::string("different OpenYR build") : "different OpenYR build (" + label + ")");
}


bool CnCNetRoomClass::Build_Differs_From_Host(void) const
{
	CnCNetRoomPlayerType const * const host = Host_Player();
	return(!IsHost && host != nullptr && !host->Build.Same_Build(Config.Build));
}


std::string CnCNetRoomClass::Build_Difference(CnCNetRoomPlayerType const & player) const
{
	return(Build_Difference_Text(Config.Build, player.Build, player.Name));
}


std::string CnCNetRoomClass::Host_Build_Difference(void) const
{
	CnCNetRoomPlayerType const * const host = Host_Player();
	bool const named = host == nullptr || HostBuild.Same_Build(host->Build);
	return(Build_Difference_Text(Config.Build, named ? HostBuild : host->Build, "The host"));
}


void CnCNetRoomClass::Forget_Pending(std::string const & nick)
{
	std::erase_if(Pending, [&](PendingType const & pending) { return(CnCNetLobbyClass::Same_Nick(pending.Nick, nick)); });
}


void CnCNetRoomClass::Refuse(std::string const & nick, std::string const & reason)
{
	Forget_Pending(nick);
	Send_CTCP(REFUSE, Escape(nick) + ";" + Escape(reason));
	Outgoing.push_back({CnCNetRoomSendKind::KICK, Config.Channel, nick, reason, std::string()});
}


bool CnCNetRoomClass::Setup_Allowed(CnCNetRoomPlayerType const & player, int side, int color, int start, int team) const
{
	CnCNetRoomLimitsType const & limits = Config.Limits;
	bool const spectator = side == CNCNET_SPECTATOR_SIDE;
	if (spectator && (start != -1 || team != -1 || !Spectators_On())) {
		return(false);
	}
	// A seat is free when the players other than this one leave one.
	if (!spectator) {
		int others = 0;
		for (CnCNetRoomPlayerType const & other : PlayerList) {
			others += &other != &player && other.Side != CNCNET_SPECTATOR_SIDE;
		}
		if (player.Side == CNCNET_SPECTATOR_SIDE && !Seat_Free(others, limits.MaxPlayers)) {
			return(false);
		}
	}
	if ((!spectator && (side < -1 || side >= limits.Sides)) || color < -1 || color >= limits.Colors
		|| start < -1 || start >= limits.Starts || team < -1 || team >= limits.Teams) {
		return(false);
	}
	LobbyLayoutType const & layout = limits.Layout;
	if (!spectator && (!layout.Team_Allowed(team) || !layout.Start_Allowed(start))) {
		return(false);
	}
	if (layout.Coop && !spectator && (!layout.Side_Allowed(side) || (color >= 0 && !layout.Color_Allowed(color)))) {
		return(false);
	}
	for (CnCNetRoomPlayerType const & other : PlayerList) {
		if (&other == &player) {
			continue;
		}
		if ((color >= 0 && !spectator && other.Color == color) || (start >= 0 && other.Start == start)) {
			return(false);
		}
	}
	return(true);
}


void CnCNetRoomClass::Apply_Setup(CnCNetRoomPlayerType & player, int side, int color, int start, int team)
{
	player.Side = side;
	player.Color = side == CNCNET_SPECTATOR_SIDE ? -1 : color;
	player.Start = start;
	player.Team = team;
	Settle_Player(player);
}


void CnCNetRoomClass::Settle_Player(CnCNetRoomPlayerType & player) const
{
	LobbyLayoutType const & layout = Config.Limits.Layout;
	if (player.Side == CNCNET_SPECTATOR_SIDE) {
		return;
	}
	std::vector<int> others;
	for (CnCNetRoomPlayerType const & other : PlayerList) {
		if (&other != &player) {
			others.push_back(other.Team);
		}
	}
	player.Team = layout.Settled_Team(player.Team, others);
	if (!layout.Start_Allowed(player.Start)) {
		player.Start = -1;
	}
	if (!layout.Coop) {
		return;
	}
	int const side = layout.First_Side(Config.Limits.Countries);
	if (!layout.Side_Allowed(player.Side) && side >= 0) {
		player.Side = side;
	}
	// A random color could land on a barred one, so a map that bars any gives the person one.
	if (player.Color < 0 ? !layout.DisallowedColors.empty() : !layout.Color_Allowed(player.Color)) {
		player.Color = layout.First_Color(Config.Limits.Colors, [this, &player](int color) {
			return(std::any_of(PlayerList.begin(), PlayerList.end(), [&player, color](CnCNetRoomPlayerType const & other) {
				return(&other != &player && other.Side != CNCNET_SPECTATOR_SIDE && other.Color == color);
			}));
		});
	}
}


void CnCNetRoomClass::Request_Setup(int side, int color, int start, int team)
{
	if (CurrentStatus != CnCNetRoomStatus::IN_ROOM) {
		return;
	}
	if (!IsHost) {
		// The host drops the accept of a player who changes the setup.
		ReadyAsked = false;
		Send_CTCP(REQUEST, std::to_string(side) + "," + std::to_string(color) + "," + std::to_string(start) + "," + std::to_string(team),
			"oyrreq:" + Config.Channel);
		// The choice shows at once; the host's next player list confirms it or puts the old one back.
		CnCNetRoomPlayerType * mine = Player(Config.OwnNick);
		if (mine != nullptr && Setup_Allowed(*mine, side, color, start, team)) {
			Apply_Setup(*mine, side, color, start, team);
			Changed();
		}
		return;
	}
	CnCNetRoomPlayerType * self = Player(Config.OwnNick);
	if (self != nullptr && Setup_Allowed(*self, side, color, start, team)) {
		Apply_Setup(*self, side, color, start, team);
		Changed();
		Send_Players();
	}
}


void CnCNetRoomClass::Set_Ready(bool ready)
{
	if (CurrentStatus != CnCNetRoomStatus::IN_ROOM || IsHost) {
		return;
	}
	ReadyAsked = ready;
	ReadyAskedAt = Now;
	Changed();
	// A host on another build may read nothing but the number.
	std::string const accept = Build_Differs_From_Host() ? "1" : "1;" + Options_Digest(OptionList);
	Send_CTCP(READY, ready ? accept : "0", "oyrready:" + Config.Channel);
}


bool CnCNetRoomClass::Ready_Asked(void) const
{
	CnCNetRoomPlayerType const * self = Find_Player(Config.OwnNick);
	return(ReadyAsked && CurrentStatus == CnCNetRoomStatus::IN_ROOM && self != nullptr && !self->Ready);
}


/// <summary>
/// Takes the host's list of players. An accept of ours stays asked until a list shows it; a list without it may have left
/// the host before the accept got there.
/// </summary>
void CnCNetRoomClass::Take_Players(std::vector<CnCNetRoomPlayerType> players)
{
	PlayerList = std::move(players);
	CnCNetRoomPlayerType const * self = Find_Player(Config.OwnNick);
	if (self != nullptr && self->Ready) {
		ReadyAsked = false;
	}
	Changed();
}


void CnCNetRoomClass::Clear_Ready(void)
{
	for (CnCNetRoomPlayerType & player : PlayerList) {
		if (!player.Host) {
			player.Ready = false;
		}
	}
}


void CnCNetRoomClass::Set_Options(std::map<std::string, std::string> options)
{
	if (!IsHost || CurrentStatus == CnCNetRoomStatus::STARTING || CurrentStatus == CnCNetRoomStatus::CLOSED) {
		return;
	}
	OptionList = std::move(options);
	if (!Spectators_On()) {
		for (CnCNetRoomPlayerType & player : PlayerList) {
			if (player.Side == CNCNET_SPECTATOR_SIDE) {
				player.Side = -1;
				Settle_Player(player);
			}
		}
	}
	Clear_Ready();
	Changed();
	Send_Options();
	Send_Players();
}


void CnCNetRoomClass::Set_Limits(CnCNetRoomLimitsType const & limits)
{
	if (!IsHost) {
		return;
	}
	Config.Limits = limits;
	Send_Channel_Limit();
	for (CnCNetRoomPlayerType & player : PlayerList) {
		if (player.Side >= limits.Sides) player.Side = -1;
		if (player.Color >= limits.Colors) player.Color = -1;
		if (player.Start >= limits.Starts) player.Start = -1;
		if (player.Team >= limits.Teams) player.Team = -1;
		Settle_Player(player);
	}
	Changed();
	Send_Players();
}


/// <summary>
/// Keeps the channel's user limit at the room's seats when they pass MAX_CNCNET_PLAYERS, and sends nothing for a room
/// of that many or fewer, whose limit stays as it was when the room opened.
/// </summary>
void CnCNetRoomClass::Send_Channel_Limit(void)
{
	if (ChannelLimit == 0) {
		return;
	}
	int const wanted = Spectator_Room() ? People_Cap() : Wide_Room() ? Config.Limits.MaxPlayers : std::min(ChannelLimit, MAX_CNCNET_PLAYERS);
	if (wanted != ChannelLimit) {
		ChannelLimit = wanted;
		Outgoing.push_back({CnCNetRoomSendKind::MODE, Config.Channel, std::string(), std::string(), std::string(), {"+l", std::to_string(wanted)}});
	}
}


void CnCNetRoomClass::Remove_Player(std::string const & name, std::string const & reason)
{
	if (IsHost && !CnCNetLobbyClass::Same_Nick(name, Config.OwnNick)) {
		Refuse(name, reason);
	}
}


void CnCNetRoomClass::Ban_Player(std::string const & name, std::string const & reason)
{
	if (!IsHost || CnCNetLobbyClass::Same_Nick(name, Config.OwnNick) || Is_Banned(name)) {
		return;
	}
	BanList.push_back(name);
	Outgoing.push_back({CnCNetRoomSendKind::MODE, Config.Channel, std::string(), std::string(), std::string(), {"+b", name + "!*@*"}});
	Refuse(name, reason);
}


bool CnCNetRoomClass::Is_Banned(std::string const & name) const
{
	return(std::any_of(BanList.begin(), BanList.end(), [&name](std::string const & banned) { return(CnCNetLobbyClass::Same_Nick(banned, name)); }));
}


void CnCNetRoomClass::Set_Locked(bool locked)
{
	if (!IsHost || IsLocked == locked || CurrentStatus == CnCNetRoomStatus::CLOSED) {
		return;
	}
	IsLocked = locked;
	Outgoing.push_back({CnCNetRoomSendKind::MODE, Config.Channel, std::string(), std::string(), std::string(), {locked ? "+i" : "-i"}});
	Changed();
}


bool CnCNetRoomClass::Can_Start(void) const
{
	// Somebody in the channel who has not said hello may be a stock client, which cannot play this match.
	// Options too long to send leave the guests on old ones, so the host cannot start until they fit again.
	if (!IsHost || CurrentStatus != CnCNetRoomStatus::IN_ROOM || PlayerList.size() < 2 || !Pending.empty() || !Waiting.empty() || OptionsTooLong) {
		return(false);
	}
	// A player on another build, or not on OpenYR, holds the start back even when it is ready.
	return(std::all_of(PlayerList.begin(), PlayerList.end(),
		[this](CnCNetRoomPlayerType const & player) { return(player.Host || (player.Ready && Build_Problem(player).empty())); }));
}


std::vector<std::string> CnCNetRoomClass::Not_Ready(void) const
{
	std::vector<std::string> names;
	if (IsHost) {
		for (CnCNetRoomPlayerType const & player : PlayerList) {
			if (!player.Host && !player.Ready && Build_Problem(player).empty()) {
				names.push_back(player.Name);
			}
		}
	}
	return(names);
}


std::string CnCNetRoomClass::Force_Problem(void) const
{
	if (!IsHost || CurrentStatus != CnCNetRoomStatus::IN_ROOM) {
		return("The room is not open.");
	}
	if (PlayerList.size() < 2) {
		return("Waiting for another player to join this room.");
	}
	if (Pending_Count() > 0) {
		return("Waiting for " + std::to_string(Pending_Count()) + (Pending_Count() == 1 ? " person" : " people") + " who just joined to answer.");
	}
	if (OptionsTooLong) {
		return("The room options are too long to send, so guests do not have them. Use a shorter map name.");
	}
	for (CnCNetRoomPlayerType const & player : PlayerList) {
		std::string const problem = player.Host ? std::string() : Build_Problem(player);
		if (!problem.empty()) {
			return(player.Name + " is not on your OpenYR build (" + problem + ").");
		}
	}
	std::vector<std::string> const unready = Not_Ready();
	if (unready.empty()) {
		return("Everyone is ready.");
	}
	std::string const digest = Options_Digest(OptionList);
	for (std::string const & name : unready) {
		CnCNetRoomPlayerType const * player = Find_Player(name);
		if (player->FilesDigest != digest) {
			return(name + " has not said yet whether it has the map and files.");
		}
		if (!player->FilesProblem.empty()) {
			return(name + " " + player->FilesProblem + ".");
		}
	}
	for (std::size_t first = 0; first < PlayerList.size(); ++first) {
		for (std::size_t second = first + 1; second < PlayerList.size(); ++second) {
			CnCNetRoomPlayerType const & one = PlayerList[first];
			CnCNetRoomPlayerType const & other = PlayerList[second];
			if (one.Color >= 0 && one.Color == other.Color && one.Side != CNCNET_SPECTATOR_SIDE && other.Side != CNCNET_SPECTATOR_SIDE) {
				return(one.Name + " and " + other.Name + " are on the same color.");
			}
		}
	}
	return(std::string());
}


bool CnCNetRoomClass::Start(std::map<std::string, std::string> info, std::vector<std::string> const & named)
{
	std::vector<std::string> const unready = Not_Ready();
	if (unready.empty()) {
		if (!Can_Start()) {
			if (OptionsTooLong && ProblemText.empty()) {
				ProblemText = "The room options are too long to send, so guests do not have them. Use a shorter map name before starting.";
			}
			return(false);
		}
	} else {
		std::string problem = Force_Problem();
		if (problem.empty() && !Force_Start_Covers(named, unready)) {
			problem = "The players who are not ready changed, so the match did not start. Press Force Start again.";
		}
		if (!problem.empty()) {
			ProblemText = problem;
			return(false);
		}
	}
	std::map<std::string, std::string> wire = info;
	wire[OPTIONS_DIGEST_KEY] = Options_Digest(OptionList);
	if (!unready.empty()) {
		std::string forced;
		for (std::string const & name : unready) {
			forced += (forced.empty() ? "" : " ") + name;
		}
		wire[FORCED_KEY] = forced;
	}
	std::string problem;
	if (!Send_Whole(START, START_PIECE, Encode_Map(wire), ';', "oyrstart:" + Config.Channel, Wide_List(), problem)) {
		ProblemText = "The start message cannot be sent: " + problem + " Use shorter player names or fewer players.";
		return(false);
	}
	Forget_Start();
	StartedAt = Now;
	StartList = std::move(info);
	StartOptions = OptionList;
	CurrentStatus = CnCNetRoomStatus::STARTING;
	Changed();
	return(true);
}


std::string CnCNetRoomClass::Options_Digest(std::map<std::string, std::string> const & options)
{
	return(CnCNet_SHA1_Hex(Encode_Map(options)).substr(0, 12));
}


std::string CnCNetRoomClass::Take_Problem(void)
{
	std::string problem;
	problem.swap(ProblemText);
	return(problem);
}


void CnCNetRoomClass::Return_To_Room(void)
{
	if (CurrentStatus != CnCNetRoomStatus::STARTING) {
		return;
	}
	CurrentStatus = CnCNetRoomStatus::IN_ROOM;
	StartList.clear();
	StartOptions.clear();
	Forget_Start();
	FilesDirty = true;
	ReadyAsked = false;
	Clear_Ready();
	Changed();
	if (IsHost) {
		Send_Options();
		Send_Players();
	}
}


void CnCNetRoomClass::Leave(void)
{
	if (CurrentStatus == CnCNetRoomStatus::CLOSED) {
		return;
	}
	Send_Part();
	Close("You left the room.");
}


std::vector<CnCNetRoomSendType> CnCNetRoomClass::Take_Outgoing(void)
{
	std::vector<CnCNetRoomSendType> taken;
	taken.swap(Outgoing);
	return(taken);
}


void CnCNetRoomClass::Send_Part(void)
{
	Outgoing.push_back({CnCNetRoomSendKind::PART, Config.Channel, std::string(), std::string(), std::string()});
}


void CnCNetRoomClass::Send_CTCP(std::string const & command, std::string const & arguments, std::string const & key)
{
	Outgoing.push_back({CnCNetRoomSendKind::CTCP, Config.Channel, command, arguments, key});
}


/// <summary>
/// Sends a room message in one line, or in pieces when it is too long for one. The line and the first piece share the
/// queue key, so a newer message takes the place of one that still waits to be sent.
/// </summary>
/// <param name="in_pieces">Sends pieces even when one line would do.</param>
/// <param name="problem">Why nothing was sent; it is left alone when the message went out.</param>
bool CnCNetRoomClass::Send_Whole(char const * command, char const * piece_command, std::string const & arguments, char separator,
	std::string const & key, bool in_pieces, std::string & problem)
{
	if (!in_pieces && CnCNet_Room_Line_Length(Config.Channel, command, arguments) <= CNCNET_ROOM_LINE_LIMIT) {
		Send_CTCP(command, arguments, key + ":0");
		return(true);
	}
	CnCNetRoomPiecesType const pieces = CnCNet_Split_Room_Text(Config.Channel, piece_command, arguments, separator, ++PieceSet);
	if (!pieces.Problem.empty()) {
		problem = pieces.Problem;
		return(false);
	}
	for (std::size_t index = 0; index < pieces.Pieces.size(); ++index) {
		Send_CTCP(piece_command, pieces.Pieces[index], key + ":" + std::to_string(index));
	}
	return(true);
}


void CnCNetRoomClass::Send_Options(void)
{
	std::string problem;
	bool const sent = Send_Whole(OPTIONS, OPTIONS_PIECE, Encode_Map(OptionList), ';', "oyropts:" + Config.Channel, false, problem);
	// The host is told once per overlong set, not on every change, and guests keep the options they have.
	if (!sent && !OptionsTooLong) {
		ProblemText = "The room options cannot be sent: " + problem + " Guests no longer see changes to them. Use a shorter map name.";
	}
	OptionsTooLong = !sent;
}


void CnCNetRoomClass::Send_Players(void)
{
	if (IsHost) {
		Send_Channel_Limit();
	}
	std::string problem;
	bool const sent = Send_Whole(PLAYERS, PLAYER_PIECE, Encode_Players(PlayerList), '|', "oyrplayers:" + Config.Channel, Wide_List(), problem);
	// The host is told once per overlong list, not on every change.
	if (!sent && !PlayersTooLong) {
		ProblemText = "The player list cannot be sent: " + problem + " Guests no longer see changes to it. Use shorter player names or fewer players.";
	}
	PlayersTooLong = !sent;
}


void CnCNetRoomClass::Close(std::string const & reason)
{
	CurrentStatus = CnCNetRoomStatus::CLOSED;
	StatusText = reason;
	Pending.clear();
	Changed();
}


std::string CnCNetRoomClass::Encode_Map(std::map<std::string, std::string> const & values)
{
	std::string text;
	for (auto const & [key, value] : values) {
		if (!text.empty()) {
			text.push_back(';');
		}
		text += Escape(key, false) + "=" + Escape(value, false);
	}
	return(text);
}


std::map<std::string, std::string> CnCNetRoomClass::Decode_Map(std::string_view text)
{
	std::map<std::string, std::string> values;
	if (text.empty()) {
		return(values);
	}
	for (std::string_view entry : Split_Views(text, ';')) {
		std::size_t const equals = entry.find('=');
		if (equals == std::string_view::npos || equals == 0) {
			continue;
		}
		values[Unescape(entry.substr(0, equals))] = Unescape(entry.substr(equals + 1));
	}
	return(values);
}


std::string CnCNetRoomClass::Encode_Players(std::vector<CnCNetRoomPlayerType> const & players)
{
	std::string text;
	for (CnCNetRoomPlayerType const & player : players) {
		if (!text.empty()) {
			text.push_back('|');
		}
		std::string flags;
		if (player.Host) flags.push_back('H');
		if (player.Ready) flags.push_back('R');
		if (player.OpenYR) flags.push_back('O');
		text += Escape(player.Name) + "," + std::to_string(player.Side) + "," + std::to_string(player.Color) + ","
			+ std::to_string(player.Start) + "," + std::to_string(player.Team) + "," + flags + "," + Escape(player.Build.Id);
	}
	return(text);
}


std::vector<CnCNetRoomPlayerType> CnCNetRoomClass::Decode_Players(std::string_view text)
{
	std::vector<CnCNetRoomPlayerType> players;
	if (text.empty()) {
		return(players);
	}
	for (std::string_view entry : Split_Views(text, '|')) {
		std::vector<std::string_view> const fields = Split_Views(entry, ',');
		if (fields.size() < 6 || fields[0].empty()) {
			continue;
		}
		CnCNetRoomPlayerType player;
		player.Name = Unescape(fields[0]);
		player.Side = To_Int(fields[1], -1);
		if (player.Side != CNCNET_SPECTATOR_SIDE) {
			player.Side = std::max(player.Side, -1);
		}
		player.Color = std::max(To_Int(fields[2], -1), -1);
		player.Start = std::max(To_Int(fields[3], -1), -1);
		player.Team = std::max(To_Int(fields[4], -1), -1);
		player.Host = fields[5].find('H') != std::string_view::npos;
		player.Ready = fields[5].find('R') != std::string_view::npos;
		player.OpenYR = fields[5].find('O') != std::string_view::npos;
		// Rows from builds before the build id have no seventh field.
		if (fields.size() > 6) {
			player.Build.Id = Unescape(fields[6]);
		}
		players.push_back(player);
	}
	return(players);
}


int CnCNet_Find_Local_Map(std::string_view named, std::vector<std::string> const & local_files)
{
	if (named.empty() || named.find_first_of("/\\:") != std::string_view::npos || named.find("..") != std::string_view::npos
		|| std::any_of(named.begin(), named.end(), CnCNet_Is_Control_Byte)) {
		return(-1);
	}
	for (std::size_t index = 0; index < local_files.size(); ++index) {
		std::string const & file = local_files[index];
		if (CnCNet_Equals_No_Case(file, named)) {
			return(static_cast<int>(index));
		}
	}
	return(-1);
}


int CnCNet_Option_Number(std::map<std::string, std::string> const & options, std::string const & key, int fallback, int low, int high)
{
	auto const found = options.find(key);
	if (found == options.end()) {
		return(fallback);
	}
	std::string const & text = found->second;
	long long value = 0;
	auto const result = std::from_chars(text.data(), text.data() + text.size(), value);
	if (result.ec == std::errc::result_out_of_range) {
		return(!text.empty() && text.front() == '-' ? low : high);
	}
	if (result.ec != std::errc() || result.ptr != text.data() + text.size()) {
		return(fallback);
	}
	return(static_cast<int>(std::clamp<long long>(value, low, high)));
}


std::string CnCNet_Room_Password_Problem(std::string_view password)
{
	if (!password.empty() && password.front() == ':') {
		return("The password cannot start with a colon.");
	}
	if (std::any_of(password.begin(), password.end(), CnCNet_Is_Join_Unsafe)) {
		return("The password cannot contain spaces or commas.");
	}
	return(std::string());
}


std::string CnCNet_Room_Channel(uint32_t random, std::string const & prefix)
{
	return(prefix + CnCNet_Watch_Room_Digits(random));
}


int CnCNet_Max_AI_Players(int seats)
{
	constexpr int CLASSIC_AI_PLAYERS = 6;
	return(seats <= MAX_CNCNET_PLAYERS ? CLASSIC_AI_PLAYERS : std::clamp(seats - 2, CLASSIC_AI_PLAYERS, CNCNET_MAX_AI_PLAYERS));
}


CnCNetRoomPiecesType CnCNet_Split_Room_Text(std::string const & channel, std::string_view command, std::string_view text,
	char separator, uint32_t set)
{
	// The index and count are two digits at most, so the longest header is "<set>;99;99;".
	std::string const prefix = std::to_string(set) + ";";
	std::string const worst_header = prefix + "99;99;";
	std::vector<std::string> groups;
	std::string group;
	for (std::string_view item : Split_Views(text, separator)) {
		std::string const joined = group.empty() ? std::string(item) : group + separator + std::string(item);
		if (CnCNet_Room_Line_Length(channel, command, worst_header + joined) <= CNCNET_ROOM_LINE_LIMIT) {
			group = joined;
			continue;
		}
		if (group.empty() || CnCNet_Room_Line_Length(channel, command, worst_header + std::string(item)) > CNCNET_ROOM_LINE_LIMIT) {
			CnCNetRoomPiecesType refused;
			refused.Problem = "an entry is " + std::to_string(item.size()) + " bytes, more than fits one line.";
			return(refused);
		}
		groups.push_back(group);
		group = std::string(item);
	}
	if (!group.empty()) {
		groups.push_back(group);
	}
	CnCNetRoomPiecesType result;
	if (groups.size() > 99) {
		result.Problem = "it would take " + std::to_string(groups.size()) + " lines.";
		return(result);
	}
	for (std::size_t index = 0; index < groups.size(); ++index) {
		result.Pieces.push_back(prefix + std::to_string(index) + ";" + std::to_string(groups.size()) + ";" + groups[index]);
	}
	return(result);
}


bool CnCNetRoomPiecesReaderClass::Add(std::string_view arguments, char separator, std::string & text)
{
	std::size_t const first = arguments.find(';');
	std::size_t const second = first == std::string_view::npos ? first : arguments.find(';', first + 1);
	std::size_t const third = second == std::string_view::npos ? second : arguments.find(';', second + 1);
	if (third == std::string_view::npos) {
		return(false);
	}
	std::optional<int> const set = Parse_Decimal_Int(arguments.substr(0, first));
	std::optional<int> const index = Parse_Decimal_Int(arguments.substr(first + 1, second - first - 1));
	std::optional<int> const count = Parse_Decimal_Int(arguments.substr(second + 1, third - second - 1));
	if (!set || !index || !count || *count < 1 || *count > 99 || *index < 0 || *index >= *count) {
		return(false);
	}
	uint32_t const number = static_cast<uint32_t>(*set);
	if (Seen && number != Set && static_cast<int32_t>(number - Set) < 0) {
		return(false);
	}
	if (!Seen || number != Set) {
		Seen = true;
		Done = false;
		Set = number;
		Parts.assign(*count, std::string());
		Have.assign(*count, false);
	}
	if (Done || static_cast<int>(Parts.size()) != *count) {
		return(false);
	}
	Parts[*index] = std::string(arguments.substr(third + 1));
	Have[*index] = true;
	if (std::find(Have.begin(), Have.end(), false) != Have.end()) {
		return(false);
	}
	Done = true;
	text.clear();
	for (std::string const & part : Parts) {
		text += (text.empty() ? "" : std::string(1, separator)) + part;
	}
	return(true);
}


std::size_t CnCNet_Room_Line_Length(std::string const & channel, std::string_view command, std::string_view arguments)
{
	return(IRC_Format_Line("NOTICE", {channel, CTCP_Wrap(command, arguments)}).size() + 2);
}
