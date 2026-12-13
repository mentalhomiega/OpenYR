/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "cncnet/cncnetroom.h"

#include "cncnet/cncnetlobby.h"
#include "cncnet/cncnetsha1.h"
#include "cncnet/cncnettext.h"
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
// START carries this digest of the host's options so a guest holding stale ones refuses the start.
char const * const OPTIONS_DIGEST_KEY = "OptDigest";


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


CnCNetRoomPlayerType * CnCNetRoomClass::Player(std::string const & name)
{
	return(const_cast<CnCNetRoomPlayerType *>(Find_Player(name)));
}


void CnCNetRoomClass::Apply(IRCEventType const & event, uint64_t now)
{
	if (CurrentStatus == CnCNetRoomStatus::CLOSED) {
		return;
	}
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

		case IRCEventKind::CHANNEL_REFUSED:
			if (here) {
				Close(event.Command == "475" ? "The room password is wrong." : event.Command == "471" ? "The room is full." : "The room could not be joined.");
			}
			break;

		default:
			break;
	}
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
			Outgoing.push_back({CnCNetRoomSendKind::MODE, Config.Channel, std::string(),
				std::string(), std::string(), {"+klnNs", Config.Key, std::to_string(Config.Limits.MaxPlayers)}});
		} else {
			CurrentStatus = CnCNetRoomStatus::WAITING_HOST;
			Send_CTCP(HELLO, std::to_string(CNCNET_ROOM_PROTOCOL) + ";" + Escape(Config.Build));
		}
		Changed();
	} else if (IsHost && Find_Player(event.Nick) == nullptr) {
		// Listed as not OpenYR until its hello arrives; Tick removes it if no hello comes.
		Pending.push_back({event.Nick, now});
		CnCNetRoomPlayerType player;
		player.Name = event.Nick;
		if (Admit(player) && !Config.Notice.empty()) {
			Outgoing.push_back({CnCNetRoomSendKind::SAY, Config.Channel, std::string(), Config.Notice, "notice:" + event.Nick});
		}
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
	if (player == nullptr || CurrentStatus != CnCNetRoomStatus::IN_ROOM) {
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
	std::string const build = readable && parts.size() > 1 ? Unescape(parts[1]) : std::string();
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
	player.Ready = event.Text == "1";
	Changed();
	Send_Players();
}


void CnCNetRoomClass::Guest_Message(IRCEventType const & event)
{
	if (event.Command == OPTIONS) {
		Guest_Options(event);
	} else if (event.Command == PLAYERS) {
		Guest_Players(event);
	} else if (event.Command == REFUSE) {
		Guest_Refuse(event);
	} else if (event.Command == START && CurrentStatus == CnCNetRoomStatus::IN_ROOM) {
		Guest_Start(event);
	}
}


void CnCNetRoomClass::Guest_Options(IRCEventType const & event)
{
	OptionList = Decode_Map(event.Text);
	if (CurrentStatus == CnCNetRoomStatus::WAITING_HOST) {
		CurrentStatus = CnCNetRoomStatus::IN_ROOM;
	}
	Changed();
}


void CnCNetRoomClass::Guest_Players(IRCEventType const & event)
{
	PlayerList = Decode_Players(event.Text);
	Changed();
}


void CnCNetRoomClass::Guest_Refuse(IRCEventType const & event)
{
	std::size_t const split = event.Text.find(';');
	std::string const nick = Unescape(std::string_view(event.Text).substr(0, split));
	if (CnCNetLobbyClass::Same_Nick(nick, Config.OwnNick)) {
		Close(split == std::string::npos ? std::string("The host refused to let you join.") : Unescape(std::string_view(event.Text).substr(split + 1)));
	}
}


void CnCNetRoomClass::Guest_Start(IRCEventType const & event)
{
	CnCNetRoomPlayerType const * self = Find_Player(Config.OwnNick);
	if (self == nullptr || !self->Ready || !CnCNetLobbyClass::Same_Nick(event.Nick, Config.HostNick) || Build_Differs_From_Host()
			|| (Config.Options_Playable && !Config.Options_Playable(OptionList))) {
		return;
	}
	std::map<std::string, std::string> info = Decode_Map(event.Text);
	// A START without a digest comes from an older build and is taken as before.
	auto const digest = info.find(OPTIONS_DIGEST_KEY);
	if (digest != info.end()) {
		bool const same = digest->second == Options_Digest(OptionList);
		info.erase(digest);
		if (!same) {
			ProblemText = "The host started with room options this machine has not received, so it stayed in the room.";
			return;
		}
	}
	if (Config.Start_Refusal) {
		std::string const reason = Config.Start_Refusal(info);
		if (!reason.empty()) {
			ProblemText = reason;
			return;
		}
	}
	StartList = std::move(info);
	StartOptions = OptionList;
	CurrentStatus = CnCNetRoomStatus::STARTING;
	Changed();
}


void CnCNetRoomClass::Player_Left(std::string const & nick)
{
	Forget_Pending(nick);
	if (!IsHost && CnCNetLobbyClass::Same_Nick(nick, Config.HostNick)) {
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
	if (CurrentStatus == CnCNetRoomStatus::WAITING_HOST && now - JoinedAt >= Config.HelloTimeoutMS) {
		Send_Part();
		Close("The host did not answer. The room may not be an OpenYR game.");
		return;
	}
	if (IsHost) {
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
	}
}


void CnCNetRoomClass::Seat_Joiner(CnCNetRoomPlayerType player)
{
	for (int color = 0; color < Config.Limits.Colors && player.Color < 0; ++color) {
		if (Setup_Allowed(player, -1, color, -1, -1)) {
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
	if (static_cast<int>(PlayerList.size()) >= Config.Limits.MaxPlayers) {
		Refuse(player.Name, "The room is full.");
		return(false);
	}
	Seat_Joiner(player);
	return(true);
}


bool CnCNetRoomClass::Host_Build(std::string & build) const
{
	for (CnCNetRoomPlayerType const & player : PlayerList) {
		if (player.Host) {
			build = player.Build;
			return(true);
		}
	}
	return(false);
}


std::string CnCNetRoomClass::Build_Problem(CnCNetRoomPlayerType const & player) const
{
	if (!player.OpenYR && !player.Host) {
		return("not OpenYR");
	}
	std::string reference;
	if (IsHost) {
		reference = Config.Build;
	} else if (!Host_Build(reference)) {
		return(std::string());
	}
	if (player.Build == reference) {
		return(std::string());
	}
	std::string const commit = CnCNet_Build_Short(player.Build);
	return(commit.empty() ? std::string("different OpenYR build") : "different OpenYR build (" + commit + ")");
}


bool CnCNetRoomClass::Build_Differs_From_Host(void) const
{
	std::string host_build;
	return(!IsHost && Host_Build(host_build) && host_build != Config.Build);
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
	if (spectator && (start != -1 || team != -1)) {
		return(false);
	}
	if ((!spectator && (side < -1 || side >= limits.Sides)) || color < -1 || color >= limits.Colors
		|| start < -1 || start >= limits.Starts || team < -1 || team >= limits.Teams) {
		return(false);
	}
	for (CnCNetRoomPlayerType const & other : PlayerList) {
		if (&other == &player) {
			continue;
		}
		if ((color >= 0 && other.Color == color) || (start >= 0 && other.Start == start)) {
			return(false);
		}
	}
	return(true);
}


void CnCNetRoomClass::Apply_Setup(CnCNetRoomPlayerType & player, int side, int color, int start, int team)
{
	player.Side = side;
	player.Color = color;
	player.Start = start;
	player.Team = team;
}


void CnCNetRoomClass::Request_Setup(int side, int color, int start, int team)
{
	if (CurrentStatus != CnCNetRoomStatus::IN_ROOM) {
		return;
	}
	if (!IsHost) {
		Send_CTCP(REQUEST, std::to_string(side) + "," + std::to_string(color) + "," + std::to_string(start) + "," + std::to_string(team),
			"oyrreq:" + Config.Channel);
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
	Send_CTCP(READY, ready ? "1" : "0", "oyrready:" + Config.Channel);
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
	for (CnCNetRoomPlayerType & player : PlayerList) {
		if (player.Side >= limits.Sides) player.Side = -1;
		if (player.Color >= limits.Colors) player.Color = -1;
		if (player.Start >= limits.Starts) player.Start = -1;
		if (player.Team >= limits.Teams) player.Team = -1;
	}
	Changed();
	Send_Players();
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
	if (!IsHost || CurrentStatus != CnCNetRoomStatus::IN_ROOM || PlayerList.size() < 2 || !Pending.empty() || OptionsTooLong) {
		return(false);
	}
	// A player on another build, or not on OpenYR, holds the start back even when it is ready.
	return(std::all_of(PlayerList.begin(), PlayerList.end(),
		[this](CnCNetRoomPlayerType const & player) { return(player.Host || (player.Ready && Build_Problem(player).empty())); }));
}


bool CnCNetRoomClass::Start(std::map<std::string, std::string> info)
{
	if (!Can_Start()) {
		if (OptionsTooLong && ProblemText.empty()) {
			ProblemText = "The room options are too long to send, so guests do not have them. Use a shorter map name before starting.";
		}
		return(false);
	}
	std::map<std::string, std::string> wire = info;
	wire[OPTIONS_DIGEST_KEY] = Options_Digest(OptionList);
	std::string const arguments = Encode_Map(wire);
	std::size_t const length = CnCNet_Room_Line_Length(Config.Channel, START, arguments);
	if (length > CNCNET_ROOM_LINE_LIMIT) {
		ProblemText = "The start message is " + std::to_string(length) + " bytes, over the " + std::to_string(CNCNET_ROOM_LINE_LIMIT)
			+ " the chat server passes on whole. Use shorter player names or fewer players.";
		return(false);
	}
	StartList = std::move(info);
	StartOptions = OptionList;
	CurrentStatus = CnCNetRoomStatus::STARTING;
	Changed();
	Send_CTCP(START, arguments);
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


void CnCNetRoomClass::Send_Options(void)
{
	std::string const arguments = Encode_Map(OptionList);
	std::size_t const length = CnCNet_Room_Line_Length(Config.Channel, OPTIONS, arguments);
	if (length > CNCNET_ROOM_LINE_LIMIT) {
		// The host is told once per overlong set, not on every change, and guests keep the options they have.
		if (!OptionsTooLong) {
			OptionsTooLong = true;
			ProblemText = "The room options are " + std::to_string(length) + " bytes, over the " + std::to_string(CNCNET_ROOM_LINE_LIMIT)
				+ " the chat server passes on whole, so guests no longer see changes to them. Use a shorter map name.";
		}
		return;
	}
	OptionsTooLong = false;
	Send_CTCP(OPTIONS, arguments, "oyropts:" + Config.Channel);
}


void CnCNetRoomClass::Send_Players(void)
{
	std::string const arguments = Encode_Players(PlayerList);
	std::size_t const length = CnCNet_Room_Line_Length(Config.Channel, PLAYERS, arguments);
	if (length > CNCNET_ROOM_LINE_LIMIT) {
		// The host is told once per overlong list, not on every change.
		if (!PlayersTooLong) {
			PlayersTooLong = true;
			ProblemText = "The player list is " + std::to_string(length) + " bytes, over the " + std::to_string(CNCNET_ROOM_LINE_LIMIT)
				+ " the chat server passes on whole, so guests no longer see changes to it. Use shorter player names or fewer players.";
		}
		return;
	}
	PlayersTooLong = false;
	Send_CTCP(PLAYERS, arguments, "oyrplayers:" + Config.Channel);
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
			+ std::to_string(player.Start) + "," + std::to_string(player.Team) + "," + flags + "," + Escape(player.Build);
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
			player.Build = Unescape(fields[6]);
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
	char digits[8];
	std::snprintf(digits, sizeof(digits), "%07u", static_cast<unsigned>(random % 10000000u));
	return(prefix + digits);
}


std::string CnCNet_Build_Identity(std::string_view commit, bool modified, std::string_view architecture, uint32_t packed_version)
{
	char version[16];
	std::snprintf(version, sizeof(version), "%X", static_cast<unsigned>(packed_version));
	std::string identity(commit);
	if (modified) {
		identity += "-modified";
	}
	return(identity + "/" + std::string(architecture) + "/" + version);
}


std::string CnCNet_Build_Short(std::string_view build)
{
	std::size_t const slash = build.find('/');
	if (slash == std::string_view::npos || slash == 0) {
		return(std::string());
	}
	return(std::string(build.substr(0, slash)));
}


std::size_t CnCNet_Room_Line_Length(std::string const & channel, std::string_view command, std::string_view arguments)
{
	return(IRC_Format_Line("NOTICE", {channel, CTCP_Wrap(command, arguments)}).size() + 2);
}
