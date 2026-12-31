/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Pins the CnCNet lobby's IRC layer and game listings: line parsing and
// building, CTCP, the line buffer, the GAME listing layout, and the client's
// registration, keepalive, nickname retry and send pacing, SHA-1 and room keys,
// the OpenYR game room protocol, the launch file a started room writes, and the
// tunnel bridge. Only the bridge and TCP stream tests open sockets, all on the loopback address.

#include "cncnet/cncnetgame.h"
#include "cncnet/cncnetignore.h"
#include "cncnet/cncnetlobby.h"
#include "cncnet/cncnetroom.h"
#include "cncnet/cncnetsha1.h"
#include "cncnet/cncnetspawn.h"
#include "cncnet/cncnettext.h"
#include "cncnet/cncnettunnel.h"
#include "cncnet/cncnettunnellist.h"
#include "cncnet/ircclient.h"
#include "cncnet/ircmessage.h"
#include "cncnet/tcpstream.h"
#include "cncnet/watchrequest.h"
#include "computerseats.h"

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

#include <algorithm>
#include <array>
#include <atomic>
#include <functional>
#include <chrono>
#include <cstdio>
#include <map>
#include <optional>
#include <random>
#include <set>
#include <string>
#include <thread>
#include <vector>

namespace {

int Failures = 0;


void Check(bool condition, char const * what)
{
	std::printf("%-78s %s\n", what, condition ? "ok" : "FAILED");
	if (!condition) {
		Failures++;
	}
}


std::vector<std::string> Drain(IRCClientClass & client)
{
	std::vector<std::string> lines;
	std::string line;
	while (client.Next_Outgoing(line)) {
		lines.push_back(line);
	}
	return(lines);
}


IRCClientConfigType Test_Config(void)
{
	IRCClientConfigType config;
	config.Nick = "Commander";
	config.Ident = "yr.abc123";
	config.RealName = "9.3.5 YR CnCNet";
	config.MaxNickLength = 11;
	return(config);
}


IRCClientClass Registered_Client(uint64_t now)
{
	IRCClientClass client(Test_Config());
	client.Connected(now);
	Drain(client);
	client.Receive_Line(":irc.test 001 Commander :Welcome", now);
	client.Take_Events();
	return(client);
}


void Test_Parse(void)
{
	auto const message = IRC_Parse_Line(":Nick!yr.abc@host.test PRIVMSG #cncnet-yr :hello there\r\n");
	Check(message.has_value(), "parse: a PRIVMSG line parses");
	Check(message && message->Nick() == "Nick", "parse: nick from prefix");
	Check(message && message->Ident() == "yr.abc", "parse: ident from prefix");
	Check(message && message->Command == "PRIVMSG", "parse: command");
	Check(message && message->Params.size() == 2 && message->Param(1) == "hello there", "parse: trailing parameter keeps spaces");

	auto const tagged = IRC_Parse_Line("@time=x :srv 353 me = #room :@Host Guest");
	Check(tagged && tagged->Command == "353" && tagged->Is_Numeric(), "parse: tags skipped, numeric command");
	Check(tagged && tagged->Param(2) == "#room" && tagged->Param(3) == "@Host Guest", "parse: numeric parameters");

	auto const lower = IRC_Parse_Line("ping :token");
	Check(lower && lower->Command == "PING" && lower->Param(0) == "token", "parse: command upper-cased");
	Check(!IRC_Parse_Line("").has_value(), "parse: empty line refused");
	Check(!IRC_Parse_Line(":prefix.only").has_value(), "parse: prefix without command refused");

	auto const bare = IRC_Parse_Line(":irc.test NOTICE * :*** Looking up");
	Check(bare && bare->Nick() == "irc.test" && bare->Ident().empty(), "parse: server prefix has no ident");
	Check(bare && bare->Param(5).empty(), "parse: missing parameter reads empty");
}


void Test_Format(void)
{
	Check(IRC_Format_Line("PRIVMSG", {"#room", "hi all"}) == "PRIVMSG #room :hi all", "format: spaced last parameter is trailing");
	Check(IRC_Format_Line("NICK", {"Name"}) == "NICK Name", "format: plain last parameter");
	Check(IRC_Format_Line("TOPIC", {"#room", ""}) == "TOPIC #room :", "format: empty last parameter is trailing");
	Check(IRC_Format_Line("PRIVMSG", {"#room", ":)"}) == "PRIVMSG #room ::)", "format: leading colon is trailing");
	Check(IRC_Format_Line("PRIVMSG", {"#room", "a\r\nQUIT :x"}) == "PRIVMSG #room :aQUIT :x", "format: line breaks removed");
	Check(IRC_Format_Line("JOIN", {"#a b", "key"}) == "JOIN #a_b key", "format: middle parameter spaces replaced");
}


void Test_CTCP(void)
{
	std::string const wrapped = CTCP_Wrap("GAME", "A;1;8");
	Check(wrapped == "\x01GAME A;1;8\x01", "ctcp: wrap");
	auto const unwrapped = CTCP_Unwrap(wrapped);
	Check(unwrapped && unwrapped->Command == "GAME" && unwrapped->Arguments == "A;1;8", "ctcp: unwrap round trip");
	auto const open = CTCP_Unwrap("\x01PING 123");
	Check(open && open->Command == "PING" && open->Arguments == "123", "ctcp: unwrap without closing delimiter");
	Check(!CTCP_Unwrap("plain text").has_value(), "ctcp: plain text is not CTCP");
	Check(!CTCP_Unwrap("\x01\x01").has_value(), "ctcp: empty command refused");
}


void Test_Line_Buffer(void)
{
	IRCLineBufferClass buffer(16);
	std::string line;

	buffer.Append("PING :a\r\nPI", 11);
	Check(buffer.Next_Line(line) && line == "PING :a", "buffer: first complete line");
	Check(!buffer.Next_Line(line), "buffer: partial line waits");
	buffer.Append("NG :b\n", 6);
	Check(buffer.Next_Line(line) && line == "PING :b", "buffer: partial line completes");

	std::string const long_line(40, 'x');
	buffer.Append(long_line.data(), long_line.size());
	Check(!buffer.Next_Line(line), "buffer: overlong line without end is held back");
	buffer.Append("tail\r\nOK\r\n", 10);
	Check(buffer.Next_Line(line) && line == "OK", "buffer: overlong line dropped, next line kept");
}


CnCNetGameListingType Sample_Listing(void)
{
	CnCNetGameListingType listing;
	listing.GameVersion = "1.001";
	listing.MaxPlayers = 8;
	listing.RoomChannel = "#cncnet-yr-game1234567";
	listing.RoomName = "Fun game";
	listing.Locked = false;
	listing.CustomPassword = true;
	listing.Players = {"Host", "Guest"};
	listing.MapName = "Little Big Lake";
	listing.GameMode = "Standard";
	listing.TunnelAddress = "203.0.113.5";
	listing.TunnelPort = 50000;
	listing.SkillLevel = 2;
	listing.MapSHA1 = "0123456789abcdef0123456789abcdef01234567";
	listing.OptionValues = "AAAA";
	return(listing);
}


void Test_Game_Listing(void)
{
	CnCNetGameListingType const listing = Sample_Listing();
	std::string const text = CnCNet_Format_Game_Listing(listing);
	Check(text == "A;1.001;8;#cncnet-yr-game1234567;Fun game;01000;Host,Guest;Little Big Lake;Standard;"
		"203.0.113.5:50000;0;2;0123456789abcdef0123456789abcdef01234567;AAAA", "listing: format layout");

	auto const parsed = CnCNet_Parse_Game_Listing(text);
	Check(parsed.has_value(), "listing: parse own output");
	Check(parsed && parsed->MaxPlayers == 8 && parsed->RoomChannel == listing.RoomChannel, "listing: room fields round trip");
	Check(parsed && !parsed->Locked && parsed->CustomPassword && !parsed->Closed, "listing: flags round trip");
	Check(parsed && parsed->Players.size() == 2 && parsed->Players[1] == "Guest", "listing: players round trip");
	Check(parsed && !parsed->DynamicTunnel && parsed->TunnelAddress == "203.0.113.5" && parsed->TunnelPort == 50000, "listing: tunnel round trip");
	Check(parsed && parsed->SkillLevel == 2 && parsed->OptionValues == "AAAA", "listing: tail fields round trip");

	CnCNetGameListingType dynamic = listing;
	dynamic.DynamicTunnel = true;
	dynamic.RoomName = "semi;colon";
	dynamic.Players = {"a,b", ""};
	std::string const dynamic_text = CnCNet_Format_Game_Listing(dynamic);
	auto const dynamic_parsed = CnCNet_Parse_Game_Listing(dynamic_text);
	Check(dynamic_parsed && dynamic_parsed->DynamicTunnel, "listing: dynamic tunnel round trip");
	Check(dynamic_parsed && dynamic_parsed->RoomName == "semicolon", "listing: separator removed from room name");
	Check(dynamic_parsed && dynamic_parsed->Players.size() == 1 && dynamic_parsed->Players[0] == "ab", "listing: separators removed from players");

	auto const unclear = CnCNet_Parse_Game_Listing("A;1;8;#r;n;x?x??;p;m;g;[DYN];0;0;s;o");
	Check(unclear && unclear->Locked && unclear->Closed && !unclear->CustomPassword && !unclear->Ladder, "listing: unclear flags default locked and closed");

	Check(!CnCNet_Parse_Game_Listing("A;1;8;#r;n;00000;p;m;g;[DYN];0;0;s").has_value(), "listing: 13 fields refused");
	Check(!CnCNet_Parse_Game_Listing("A;1;8;#r;n;0000;p;m;g;[DYN];0;0;s;o").has_value(), "listing: short flags refused");
	Check(!CnCNet_Parse_Game_Listing("A;1;8;#r;n;00000;p;m;g;nohost;0;0;s;o").has_value(), "listing: tunnel without port refused");
	Check(!CnCNet_Parse_Game_Listing("A;1;8;#r;n;00000;p;m;g;h:99999;0;0;s;o").has_value(), "listing: tunnel port out of range refused");
}


void Test_Registration(void)
{
	IRCClientClass client(Test_Config());
	client.Connected(1000);
	std::vector<std::string> const sent = Drain(client);
	Check(sent.size() == 2, "client: connect sends two lines");
	Check(sent.size() == 2 && sent[0] == "USER yr.abc123 0 * :9.3.5 YR CnCNet", "client: USER line");
	Check(sent.size() == 2 && sent[1] == "NICK Commander", "client: NICK line");
	Check(!client.Is_Registered(), "client: not registered before 001");

	client.Join("#cncnet-yr");
	Check(client.Queued() == 1, "client: command queued before registration");
	client.Tick(1100);
	Check(Drain(client).empty(), "client: queue held until registration");

	client.Receive_Line(":irc.test 433 * Commander :Nickname is already in use", 1200);
	std::vector<std::string> const retry = Drain(client);
	Check(retry.size() == 1 && retry[0] == "NICK Commander_", "client: 433 retries with an underscore");
	std::vector<IRCEventType> events = client.Take_Events();
	Check(events.size() == 1 && events[0].Kind == IRCEventKind::NICK_IN_USE && events[0].Text == "Commander_", "client: NICK_IN_USE event names the retry");

	client.Receive_Line(":irc.test 433 * Commander_ :Nickname is already in use", 1300);
	Check(Drain(client) == std::vector<std::string>{"NICK Commander__"}, "client: second retry at max length");
	client.Receive_Line(":irc.test 433 * Commander__ :Nickname is already in use", 1400);
	Check(Drain(client) == std::vector<std::string>{"NICK Commande___"}, "client: full-length nick replaces its last letter");
	client.Take_Events();

	client.Receive_Line(":irc.test 001 Commande___ :Welcome", 1500);
	events = client.Take_Events();
	Check(client.Is_Registered() && client.Nick() == "Commande___", "client: 001 registers with the accepted nick");
	Check(events.size() == 1 && events[0].Kind == IRCEventKind::WELCOME, "client: WELCOME event");

	client.Tick(1600);
	Check(Drain(client) == std::vector<std::string>{"JOIN #cncnet-yr"}, "client: queued join sent after registration");
}


void Test_Rename(void)
{
	Check(CnCNet_Nick_From_Name("Red Baron", 15) == "Red_Baron", "nick: a space becomes an underscore");
	Check(CnCNet_Nick_From_Name("1st Ivan-2", 15) == "st_Ivan-2", "nick: no digit comes first");
	Check(CnCNet_Nick_From_Name("ABCDEFGHIJKLMNOPQ", 15) == "ABCDEFGHIJKLMNO", "nick: a long name is cut");
	Check(CnCNet_Nick_From_Name("\xD0\x98 7", 15) == "_7" && CnCNet_Nick_From_Name("!", 15) == "Player", "nick: signs are dropped, and nothing left gives Player");

	IRCClientClass client(Test_Config());
	CnCNetLobbyClass lobby;
	auto const apply = [&](uint64_t now) {
		for (IRCEventType const & event : client.Take_Events()) {
			lobby.Apply(event, now);
		}
	};
	client.Set_Nick("Ivan");
	Check(Drain(client).empty(), "rename: nothing is sent while offline");
	client.Connected(1000);
	std::vector<std::string> sent = Drain(client);
	Check(sent.size() == 2 && sent[1] == "NICK Ivan", "rename: a name taken while offline is used at the next connection");
	client.Set_Nick("Boris");
	Check(Drain(client) == std::vector<std::string>{"NICK Boris"} && client.Nick() == "Boris", "rename: a name taken before the welcome replaces the first");
	client.Receive_Line(":irc.test 001 Boris :Welcome", 1100);
	apply(1100);

	client.Set_Nick("Tanya");
	lobby.Begin_Rename("Tanya", 1200);
	Check(Drain(client) == std::vector<std::string>{"NICK Tanya"} && client.Nick() == "Boris" && lobby.Renaming(), "rename: the nick stays until the server answers");
	client.Receive_Line(":Boris!yr.abc123@x NICK :Tanya", 1300);
	apply(1300);
	Check(client.Nick() == "Tanya" && lobby.Own_Nick() == "Tanya" && !lobby.Renaming(), "rename: the server's answer changes the nick");

	for (char const * code : {"433", "438"}) {
		client.Set_Nick("Yuri");
		lobby.Begin_Rename("Yuri", 1400);
		client.Receive_Line(std::string(":irc.test ") + code + " Tanya Yuri :No", 1500);
		apply(1500);
		Check(client.Nick() == "Tanya" && lobby.Own_Nick() == "Tanya" && !lobby.Renaming(), "rename: a refused name leaves the old one");
	}
	lobby.Begin_Rename("Yuri", 2000);
	lobby.Expire(2000 + RENAME_WAIT_MS - 1);
	Check(lobby.Renaming(), "rename: the lobby waits for an answer");
	lobby.Expire(2000 + RENAME_WAIT_MS);
	Check(!lobby.Renaming(), "rename: the wait ends without one");
}


void Test_Nick_Exhausted(void)
{
	IRCClientConfigType config = Test_Config();
	config.Nick = "__";
	config.MaxNickLength = 2;
	IRCClientClass client(config);
	client.Connected(0);
	Drain(client);
	client.Receive_Line(":irc.test 433 * __ :in use", 10);
	std::vector<IRCEventType> const events = client.Take_Events();
	Check(events.size() == 2 && events[1].Kind == IRCEventKind::DISCONNECT, "client: no nickname left disconnects");
}


void Test_Keepalive(void)
{
	IRCClientClass client = Registered_Client(0);

	client.Receive_Line("PING :irc.test", 10);
	Check(Drain(client) == std::vector<std::string>{"PONG irc.test"}, "keepalive: PING answered");

	client.Tick(10 + 29999);
	Check(Drain(client).empty(), "keepalive: no PING before the first interval");
	client.Tick(10 + 30000);
	std::vector<std::string> ping = Drain(client);
	Check(ping.size() == 1 && ping[0].rfind("PING LAG", 0) == 0 && ping[0].size() == 14, "keepalive: PING LAG with six digits");
	client.Tick(10 + 30000 + 119999);
	Check(Drain(client).empty(), "keepalive: no repeat before the repeat interval");
	client.Tick(10 + 30000 + 120000);
	Check(Drain(client).size() == 1, "keepalive: repeat PING");

	client.Tick(10 + 300000);
	std::vector<IRCEventType> const events = client.Take_Events();
	Check(!events.empty() && events.back().Kind == IRCEventKind::DISCONNECT, "keepalive: silence ends the connection");
}


void Test_Pacing(void)
{
	IRCClientClass client = Registered_Client(0);
	for (int index = 0; index < 6; ++index) {
		client.Say("#room", "line " + std::to_string(index));
	}

	client.Tick(10);
	Check(Drain(client).size() == 3, "pacing: burst of three");
	client.Tick(2000);
	Check(Drain(client).empty(), "pacing: nothing before the delay");
	client.Tick(2510);
	Check(Drain(client).size() == 1, "pacing: one line per delay after the burst");
	client.Tick(7600);
	Check(Drain(client).size() == 2, "pacing: tokens accumulate up to the burst");
	Check(client.Queued() == 0, "pacing: queue empty");

	IRCClientClass ordered = Registered_Client(0);
	ordered.Say("#room", "low");
	ordered.Send_CTCP("#room", "GAME", "first", 60, "listing");
	ordered.Send_CTCP("#room", "GAME", "second", 60, "listing");
	ordered.Join("#join");
	Check(ordered.Queued() == 3, "pacing: same queue key replaces the waiting line");
	ordered.Tick(10);
	std::vector<std::string> const sent = Drain(ordered);
	Check(sent.size() == 3 && sent[0] == "JOIN #join", "pacing: highest priority first");
	Check(sent.size() == 3 && sent[1] == "NOTICE #room :\x01GAME second\x01", "pacing: replaced CTCP carries the newer text");
	Check(sent.size() == 3 && sent[2] == "PRIVMSG #room low", "pacing: lowest priority last");
}


void Test_Events(void)
{
	IRCClientClass client = Registered_Client(0);
	client.Receive_Line(":Host!yr.h@x JOIN #room", 1);
	client.Receive_Line(":irc.test 353 Commander = #room :@Host Guest", 2);
	client.Receive_Line(":irc.test 353 Commander = #room :Third", 3);
	client.Receive_Line(":irc.test 366 Commander #room :End of /NAMES list.", 4);
	client.Receive_Line(":Host!yr.h@x NOTICE #room :\x01GAME A;1\x01", 5);
	client.Receive_Line(":Host!yr.h@x PRIVMSG #room :hello", 6);
	client.Receive_Line(":irc.test NOTICE Commander :*** server chatter", 7);
	client.Receive_Line(":Host!yr.h@x KICK #room Guest :bye", 8);
	client.Receive_Line(":irc.test 475 Commander #locked :Cannot join channel (+k)", 9);
	client.Receive_Line(":Commander!yr.abc123@x NICK :Renamed", 10);

	std::vector<IRCEventType> const events = client.Take_Events();
	Check(events.size() == 7, "events: count (server notice dropped)");
	if (events.size() != 7) {
		return;
	}
	Check(events[0].Kind == IRCEventKind::JOINED && events[0].Nick == "Host" && events[0].Text == "yr.h", "events: JOINED with ident");
	Check(events[1].Kind == IRCEventKind::NAMES && events[1].Names == std::vector<std::string>{"@Host", "Guest", "Third"}, "events: NAMES gathered across 353 lines");
	Check(events[2].Kind == IRCEventKind::CTCP && events[2].Command == "GAME" && events[2].Text == "A;1", "events: CTCP");
	Check(events[3].Kind == IRCEventKind::MESSAGE && events[3].Text == "hello", "events: MESSAGE");
	Check(events[4].Kind == IRCEventKind::KICKED && events[4].Text == "Guest", "events: KICKED names the victim");
	Check(events[5].Kind == IRCEventKind::CHANNEL_REFUSED && events[5].Channel == "#locked" && events[5].Command == "475", "events: CHANNEL_REFUSED");
	Check(events[6].Kind == IRCEventKind::NICK_CHANGED && client.Nick() == "Renamed", "events: own NICK change tracked");
}


IRCEventType Make_Event(IRCEventKind kind, std::string nick, std::string channel, std::string text, std::string command = std::string())
{
	return(IRCEventType{kind, std::move(nick), std::move(channel), std::move(command), std::move(text), {}});
}


void Test_Lobby(void)
{
	CnCNetLobbyConfigType config;
	config.GameVersion = "1.001";
	config.MaxLines = 3;
	CnCNetLobbyClass lobby(config);

	lobby.Apply(Make_Event(IRCEventKind::WELCOME, "", "", "Me"), 0);
	Check(lobby.Status() == CnCNetStatus::ONLINE && lobby.Own_Nick() == "Me", "lobby: WELCOME sets online and own nick");

	lobby.Apply(Make_Event(IRCEventKind::JOINED, "me", "#cncnet-yr", "yr.abc"), 1);
	Check(lobby.Find_Channel("#CNCNET-YR") != nullptr, "lobby: own join opens the channel, case folded");
	lobby.Apply(Make_Event(IRCEventKind::JOINED, "Zed", "#elsewhere", "yr.z"), 2);
	Check(lobby.Find_Channel("#elsewhere") == nullptr, "lobby: another user's join does not open a channel");

	IRCEventType names = Make_Event(IRCEventKind::NAMES, "", "#cncnet-yr", "");
	names.Names = {"zed", "@Op", "+Voice", "Me"};
	lobby.Apply(names, 3);
	lobby.Apply(Make_Event(IRCEventKind::JOINED, "Abe", "#cncnet-yr", "yr.abe"), 4);
	CnCNetChannelType const * chat = lobby.Find_Channel("#cncnet-yr");
	Check(chat && chat->Users.size() == 5, "lobby: NAMES and a join fill the user list");
	Check(chat && chat->Users[0].Nick == "Op" && chat->Users[0].Operator, "lobby: operators first, prefix removed");
	Check(chat && chat->Users[1].Nick == "Abe" && chat->Users[1].Ident == "yr.abe", "lobby: others by nick with ident");
	Check(chat && chat->Users[2].Nick == "Me" && chat->Users[3].Nick == "Voice" && chat->Users[4].Nick == "zed", "lobby: sort ignores case");

	lobby.Apply(Make_Event(IRCEventKind::MESSAGE, "Abe", "#cncnet-yr", "hi"), 5);
	lobby.Apply(Make_Event(IRCEventKind::CTCP, "Abe", "#cncnet-yr", "waves", "ACTION"), 6);
	chat = lobby.Find_Channel("#cncnet-yr");
	Check(chat && chat->Lines.size() == 2 && chat->Lines[1].Kind == CnCNetLineKind::ACTION && chat->Unread == 2, "lobby: chat and action lines counted unread");
	lobby.Mark_Read("#cncnet-yr");
	lobby.Add_Own_Line("#cncnet-yr", "a", 7);
	lobby.Add_Own_Line("#cncnet-yr", "b", 8);
	chat = lobby.Find_Channel("#cncnet-yr");
	Check(chat && chat->Lines.size() == 3 && chat->Lines.front().Text == "waves" && chat->Unread == 0, "lobby: line cap drops the oldest");

	lobby.Apply(Make_Event(IRCEventKind::MESSAGE, "Abe", "Me", "psst"), 9);
	CnCNetChannelType const * query = lobby.Find_Channel("abe");
	Check(query && query->Private && query->Lines.size() == 1, "lobby: private message opens a conversation");
	lobby.Apply(Make_Event(IRCEventKind::NICK_CHANGED, "Abe", "", "Abel"), 10);
	Check(lobby.Find_Channel("Abel") != nullptr && lobby.Find_Channel("Abe") == nullptr, "lobby: conversation follows a rename");

	std::string const listing = CnCNet_Format_Game_Listing(Sample_Listing());
	lobby.Apply(Make_Event(IRCEventKind::CTCP, "Host", "#cncnet-yr-games", listing, "GAME"), 1000);
	lobby.Apply(Make_Event(IRCEventKind::CTCP, "Host", "#cncnet-yr-games", listing, "GAME"), 2000);
	CnCNetGameListingType other = Sample_Listing();
	other.GameVersion = "2.0";
	lobby.Apply(Make_Event(IRCEventKind::CTCP, "Other", "#cncnet-yr-games", CnCNet_Format_Game_Listing(other), "GAME"), 3000);
	lobby.Apply(Make_Event(IRCEventKind::CTCP, "Bad", "#cncnet-yr-games", "A;1;2", "GAME"), 3000);
	lobby.Apply(Make_Event(IRCEventKind::CTCP, "Chat", "#cncnet-yr", listing, "GAME"), 3000);
	Check(lobby.Games().size() == 2, "lobby: one listing per host, bad and off-channel listings ignored");
	Check(lobby.Games().size() == 2 && lobby.Games()[0].Compatible && !lobby.Games()[1].Compatible, "lobby: version decides compatibility");

	lobby.Expire(2000 + 35000);
	Check(lobby.Games().size() == 2, "lobby: listing kept for its lifetime");
	lobby.Expire(2000 + 35001);
	Check(lobby.Games().size() == 1 && lobby.Games()[0].HostNick == "Other", "lobby: stale listing expires");

	CnCNetGameListingType closed = other;
	closed.Closed = true;
	lobby.Apply(Make_Event(IRCEventKind::CTCP, "other", "#cncnet-yr-games", CnCNet_Format_Game_Listing(closed), "GAME"), 4000);
	Check(lobby.Games().empty(), "lobby: closed listing removes the game");

	lobby.Apply(Make_Event(IRCEventKind::CTCP, "Host", "#cncnet-yr-games", listing, "GAME"), 5000);
	lobby.Apply(Make_Event(IRCEventKind::QUIT, "HOST", "", "bye"), 5001);
	Check(lobby.Games().empty(), "lobby: host quitting removes the game");
	lobby.Take_Room_Messages();

	lobby.Apply(Make_Event(IRCEventKind::CTCP, "Host", "#cncnet-yr-game1234567", "x", "GSETTINGS"), 6000);
	std::vector<IRCEventType> const room = lobby.Take_Room_Messages();
	Check(room.size() == 1 && room[0].Command == "GSETTINGS" && lobby.Take_Room_Messages().empty(), "lobby: other CTCP kept for the room once");

	lobby.Apply(Make_Event(IRCEventKind::KICKED, "Op", "#cncnet-yr", "Me"), 7000);
	Check(lobby.Find_Channel("#cncnet-yr") == nullptr, "lobby: being kicked closes the channel");

	lobby.Connection_Lost("timeout", 8000);
	query = lobby.Find_Channel("Abel");
	Check(query && query->Lines.back().Kind == CnCNetLineKind::SYSTEM, "lobby: lost connection keeps conversations with a note");
	std::vector<IRCEventType> const lost = lobby.Take_Room_Messages();
	Check(lost.size() == 1 && lost[0].Kind == IRCEventKind::DISCONNECT, "lobby: a room is told of a lost connection");
}


void Test_Lobby_Private_Cap(void)
{
	CnCNetLobbyConfigType config;
	config.MaxPrivate = 3;
	config.MaxLines = 4;
	CnCNetLobbyClass lobby(config);
	lobby.Apply(Make_Event(IRCEventKind::WELCOME, "", "", "Me"), 0);
	lobby.Apply(Make_Event(IRCEventKind::JOINED, "Me", "#cncnet-yr", "yr.me"), 1);

	auto count_private = [&lobby]() {
		int total = 0;
		for (CnCNetChannelType const & channel : lobby.Channels()) {
			total += channel.Private ? 1 : 0;
		}
		return(total);
	};

	for (int line = 0; line < 10; ++line) {
		lobby.Apply(Make_Event(IRCEventKind::MESSAGE, "A", "Me", "x"), 10 + line);
	}
	CnCNetChannelType const * first = lobby.Find_Channel("A");
	Check(first && first->Lines.size() == 4, "private cap: a conversation keeps no more than MaxLines");

	lobby.Apply(Make_Event(IRCEventKind::MESSAGE, "B", "Me", "x"), 30);
	lobby.Apply(Make_Event(IRCEventKind::MESSAGE, "C", "Me", "x"), 31);
	Check(count_private() == 3, "private cap: conversations up to the limit are all kept");

	lobby.Mark_Read("B");
	lobby.Apply(Make_Event(IRCEventKind::MESSAGE, "D", "Me", "x"), 32);
	Check(count_private() == 3 && lobby.Find_Channel("B") == nullptr && lobby.Find_Channel("A") && lobby.Find_Channel("C") && lobby.Find_Channel("D"),
		"private cap: the oldest conversation with nothing unread is dropped");

	lobby.Mark_Read("A");
	lobby.Mark_Read("D");
	lobby.Set_Viewed("a");
	lobby.Apply(Make_Event(IRCEventKind::MESSAGE, "E", "Me", "x"), 33);
	Check(count_private() == 3 && lobby.Find_Channel("A") && lobby.Find_Channel("D") == nullptr && lobby.Find_Channel("E"),
		"private cap: the open conversation is kept, the next read one is dropped");

	lobby.Mark_Read("A");
	lobby.Mark_Read("E");
	lobby.Apply(Make_Event(IRCEventKind::MESSAGE, "F", "Me", "x"), 34);
	Check(lobby.Find_Channel("A") && lobby.Find_Channel("C") && lobby.Find_Channel("E") == nullptr && lobby.Find_Channel("F"),
		"private cap: a newer read conversation goes before an older unread one");

	lobby.Apply(Make_Event(IRCEventKind::MESSAGE, "C", "Me", "again"), 35);
	lobby.Apply(Make_Event(IRCEventKind::MESSAGE, "A", "Me", "again"), 36);
	Check(lobby.Find_Channel("A") && lobby.Find_Channel("C") && lobby.Find_Channel("F") && count_private() == 3,
		"private cap: a message from an existing conversation drops nothing");

	lobby.Apply(Make_Event(IRCEventKind::MESSAGE, "G", "Me", "x"), 37);
	Check(lobby.Find_Channel("A") && lobby.Find_Channel("C") == nullptr && lobby.Find_Channel("F") && lobby.Find_Channel("G"),
		"private cap: with every conversation unread, the oldest not open is dropped");

	lobby.Add_Own_Line("H", "hello", 38);
	Check(count_private() == 3 && lobby.Find_Channel("H") && lobby.Find_Channel("A") && lobby.Find_Channel("F") == nullptr,
		"private cap: our own message to a new nick follows the same rule");

	CnCNetLobbyConfigType single;
	single.MaxPrivate = 1;
	CnCNetLobbyClass tiny(single);
	tiny.Apply(Make_Event(IRCEventKind::WELCOME, "", "", "Me"), 0);
	tiny.Apply(Make_Event(IRCEventKind::MESSAGE, "A", "Me", "x"), 1);
	tiny.Set_Viewed("A");
	tiny.Apply(Make_Event(IRCEventKind::MESSAGE, "B", "Me", "x"), 2);
	Check(tiny.Find_Channel("A") != nullptr && tiny.Find_Channel("B") == nullptr, "private cap: when only the open conversation could go, the newcomer is refused");
	Check(lobby.Find_Channel("#cncnet-yr") != nullptr, "private cap: public channels are never dropped");
}


void Test_Broadcast_Channel(void)
{
	// GameID=ra2 names the broadcast channel after the game, so the default name is an ordinary channel.
	CnCNetLobbyConfigType config;
	config.BroadcastChannel = "#cncnet-ra2-games";
	CnCNetLobbyClass lobby(config);
	Check(lobby.Is_Broadcast_Channel("#cncnet-ra2-games") && lobby.Is_Broadcast_Channel("#CNCNET-RA2-GAMES"),
		"broadcast channel: the configured name is the broadcast channel, case folded");
	Check(!lobby.Is_Broadcast_Channel("#cncnet-yr-games") && !lobby.Is_Broadcast_Channel("#cncnet-ra2"),
		"broadcast channel: the default name is not the broadcast channel once the config names another");

	CnCNetLobbyClass const default_lobby{CnCNetLobbyConfigType()};
	Check(default_lobby.Is_Broadcast_Channel("#cncnet-yr-games") && !default_lobby.Is_Broadcast_Channel("#cncnet-yr-game1234567"),
		"broadcast channel: the default config names #cncnet-yr-games, not a room channel");
}


void Test_Quit(void)
{
	IRCClientClass client = Registered_Client(0);
	client.Say("#room", "never sent");
	client.Quit("Leaving");
	client.Tick(10);
	Check(Drain(client) == std::vector<std::string>{"QUIT Leaving"}, "quit: QUIT sent, queue dropped");
	client.Say("#room", "after quit");
	Check(client.Queued() == 0, "quit: nothing queued after QUIT");

	client.Receive_Line("ERROR :Closing Link", 20);
	std::vector<IRCEventType> const events = client.Take_Events();
	Check(events.size() == 1 && events[0].Kind == IRCEventKind::DISCONNECT, "quit: ERROR becomes DISCONNECT");
}

void Test_SHA1(void)
{
	Check(CnCNet_SHA1_Hex("") == "da39a3ee5e6b4b0d3255bfef95601890afd80709", "sha1: empty input");
	Check(CnCNet_SHA1_Hex("abc") == "a9993e364706816aba3e25717850c26c9cd0d89d", "sha1: abc");
	Check(CnCNet_SHA1_Hex("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq") == "84983e441c3bd26ebaae4aa1f95129e5e54670f1",
		"sha1: two-block message");

	std::string const million(1000000, 'a');
	CnCNetSHA1Class sha;
	for (std::size_t offset = 0; offset < million.size(); offset += 999) {
		sha.Update(million.data() + offset, std::min<std::size_t>(999, million.size() - offset));
	}
	std::array<uint8_t, 20> const digest = sha.Finish();
	Check(digest[0] == 0x34 && digest[1] == 0xaa && digest[19] == 0x6f, "sha1: a million a's fed in uneven pieces");

	Check(CnCNet_Room_Key("#cncnet-yr-game1234567") == CnCNet_SHA1_Hex("#cncnet-yr-game1234567").substr(0, 10),
		"room key: first 10 digits of the channel's SHA-1");
	Check(CnCNet_Room_Channel(42).starts_with("#cncnet-yr-game0000042") && CnCNet_Is_Watch_Room(CnCNet_Room_Channel(42)),
		"room channel: seven zero-padded digits and those that mark a room that serves late spectators");
}


void Test_Room_Encoding(void)
{
	std::map<std::string, std::string> const options{{"Map", "Lake; North=1|2,%"}, {"Credits", "10000"}, {"Line", "a\r\nb"}};
	std::string const encoded = CnCNetRoomClass::Encode_Map(options);
	Check(encoded.find_first_of("\r\n|") == std::string::npos && std::count(encoded.begin(), encoded.end(), ';') == 2,
		"room encoding: separators and line breaks are escaped");
	Check(encoded.find("Lake%3B North%3D1%7C2,%25") != std::string::npos, "room encoding: a comma in an option value stays as it is");
	std::map<std::string, std::string> const decoded_options = CnCNetRoomClass::Decode_Map(encoded);
	Check(decoded_options.at("Map") == options.at("Map") && decoded_options.at("Credits") == "10000",
		"room encoding: options survive a round trip");
	Check(decoded_options.at("Line").find_first_of(std::string("\r\n\0", 3)) == std::string::npos && decoded_options.at("Line") == "ab",
		"room encoding: a line break in a value cannot survive decoding");
	Check(CnCNetRoomClass::Decode_Map("Map=x.map%0ALoadSaveGame=yes%0D%00%7F;Other=a%0Ab").at("Map") == "x.mapLoadSaveGame=yes"
		&& CnCNetRoomClass::Decode_Map("K%0AInjected=1=v").count("KInjected") == 1,
		"room encoding: escaped control characters are dropped from keys and values");

	std::vector<CnCNetRoomPlayerType> players(2);
	players[0].Name = "Host";
	players[0].Host = true;
	players[0].Color = 2;
	players[1].Name = "Guest[1]";
	players[1].Side = 9;
	players[1].Start = 3;
	players[1].Team = 1;
	players[1].Ready = true;
	std::vector<CnCNetRoomPlayerType> const decoded = CnCNetRoomClass::Decode_Players(CnCNetRoomClass::Encode_Players(players));
	Check(decoded.size() == 2 && decoded[0].Name == "Host" && decoded[0].Host && !decoded[0].Ready && decoded[0].Color == 2
		&& decoded[1].Name == "Guest[1]" && decoded[1].Side == 9 && decoded[1].Start == 3 && decoded[1].Team == 1 && decoded[1].Ready,
		"room encoding: players survive a round trip");
	Check(CnCNetRoomClass::Decode_Players("bad|,1,2,3,4,|x,1").empty(), "room encoding: malformed players are skipped");
}


void Test_Local_Map(void)
{
	std::vector<std::string> const local = {"ALLIES01.MAP", "Lake.map", "ra2_dune.map"};
	Check(CnCNet_Find_Local_Map("lake.MAP", local) == 1, "local map: a listed name matches without regard to case");
	Check(CnCNet_Find_Local_Map("ALLIES01.MAP", local) == 0, "local map: the first listed name is found");
	Check(CnCNet_Find_Local_Map("other.map", local) == -1, "local map: an unlisted name is not found");
	Check(CnCNet_Find_Local_Map("", local) == -1, "local map: an empty name is not found");
	Check(CnCNet_Find_Local_Map("Lake.map", {}) == -1, "local map: nothing is found in an empty list");
	Check(CnCNet_Find_Local_Map("..\\..\\Lake.map", local) == -1 && CnCNet_Find_Local_Map("../Lake.map", local) == -1,
		"local map: a parent reference is refused");
	Check(CnCNet_Find_Local_Map("maps\\Lake.map", local) == -1 && CnCNet_Find_Local_Map("maps/Lake.map", local) == -1,
		"local map: a path is refused even when its file name is listed");
	Check(CnCNet_Find_Local_Map("C:\\Lake.map", local) == -1 && CnCNet_Find_Local_Map("C:Lake.map", local) == -1,
		"local map: a drive is refused");
	Check(CnCNet_Find_Local_Map("\\\\attacker.example@80\\x\\a.map", local) == -1, "local map: a UNC path is refused");
	Check(CnCNet_Find_Local_Map("Lake.map:stream", local) == -1, "local map: a stream name is refused");
	Check(CnCNet_Find_Local_Map(std::string_view("Lake.map\0x", 10), local) == -1 && CnCNet_Find_Local_Map("Lake.map\n", local) == -1,
		"local map: a control character is refused");
	Check(CnCNet_Find_Local_Map("..", {".."}) == -1, "local map: a parent reference is refused even when the list holds it");
}


char const * const ROOM = "#cncnet-yr-game1234567";


IRCEventType Room_Event(IRCEventKind kind, std::string nick, std::string channel, std::string command = std::string(), std::string text = std::string())
{
	IRCEventType event;
	event.Kind = kind;
	event.Nick = std::move(nick);
	event.Channel = std::move(channel);
	event.Command = std::move(command);
	event.Text = std::move(text);
	return(event);
}


// Hands every CTCP the sender queued to each receiver, as the room channel
// would, and returns everything the sender queued.
std::vector<CnCNetRoomSendType> Deliver(CnCNetRoomClass & from, std::string const & nick, std::vector<CnCNetRoomClass *> const & to, uint64_t now)
{
	std::vector<CnCNetRoomSendType> const sent = from.Take_Outgoing();
	for (CnCNetRoomSendType const & send : sent) {
		if (send.Kind != CnCNetRoomSendKind::CTCP) {
			continue;
		}
		for (CnCNetRoomClass * room : to) {
			room->Apply(Room_Event(IRCEventKind::CTCP, nick, send.Target, send.Command, send.Text), now);
		}
	}
	return(sent);
}


CnCNetRoomConfigType Room_Config(std::string nick, std::string build)
{
	CnCNetRoomConfigType config;
	config.OwnNick = std::move(nick);
	config.Channel = ROOM;
	config.HostNick = "Host";
	config.Build.Id = std::move(build);
	return(config);
}


bool Sent(std::vector<CnCNetRoomSendType> const & sent, CnCNetRoomSendKind kind, std::string const & command)
{
	for (CnCNetRoomSendType const & send : sent) {
		if (send.Kind == kind && send.Command == command) {
			return(true);
		}
	}
	return(false);
}


bool Said(std::vector<CnCNetRoomSendType> const & sent, std::string const & text)
{
	for (CnCNetRoomSendType const & send : sent) {
		if (send.Kind == CnCNetRoomSendKind::SAY && send.Text == text) {
			return(true);
		}
	}
	return(false);
}


void Test_Room(void)
{
	CnCNetRoomClass host = CnCNetRoomClass::Host(Room_Config("Host", "b1"), {{"Map", "Lake"}}, 0);
	host.Apply(Room_Event(IRCEventKind::JOINED, "Host", ROOM), 0);
	std::vector<CnCNetRoomSendType> sent = host.Take_Outgoing();
	Check(host.Status() == CnCNetRoomStatus::IN_ROOM && sent.size() == 1 && sent[0].Kind == CnCNetRoomSendKind::MODE
		&& sent[0].Modes == std::vector<std::string>{"+klnNs", CnCNet_Room_Key(ROOM), "8"}, "room: the host locks the channel with the room key");

	CnCNetRoomClass guest = CnCNetRoomClass::Guest(Room_Config("Guest", "b1"), 100);
	guest.Apply(Room_Event(IRCEventKind::JOINED, "Guest", ROOM), 100);
	host.Apply(Room_Event(IRCEventKind::JOINED, "Guest", ROOM), 100);
	Check(guest.Status() == CnCNetRoomStatus::WAITING_HOST, "room: a guest waits for the host after joining");
	sent = Deliver(guest, "Guest", {&host}, 200);
	Check(Sent(sent, CnCNetRoomSendKind::CTCP, "OYRHELLO") && sent[0].Text == "1;b1;0;", "room: the guest says hello with protocol and build");
	Check(host.Players().size() == 2 && host.Find_Player("guest") != nullptr && host.Find_Player("Guest")->Color == 1,
		"room: the host seats a guest with the same build on the first free colour");
	sent = Deliver(host, "Host", {&guest}, 300);
	Check(Sent(sent, CnCNetRoomSendKind::CTCP, "OYROPTS") && Sent(sent, CnCNetRoomSendKind::CTCP, "OYRPLAYERS"),
		"room: the host answers with the options and the players");
	Check(guest.Status() == CnCNetRoomStatus::IN_ROOM && guest.Options().at("Map") == "Lake" && guest.Players().size() == 2
		&& guest.Players()[0].Host, "room: the guest takes the host's options and players");

	guest.Request_Setup(2, 3, 1, 0);
	Deliver(guest, "Guest", {&host}, 400);
	Deliver(host, "Host", {&guest}, 400);
	CnCNetRoomPlayerType const * seated = guest.Find_Player("Guest");
	Check(seated != nullptr && seated->Side == 2 && seated->Color == 3 && seated->Start == 1 && seated->Team == 0,
		"room: the host accepts a free colour and start");

	host.Request_Setup(0, 3, 4, -1);
	host.Take_Outgoing();
	Check(host.Find_Player("Host")->Color == 0, "room: a taken colour is refused, the host's own included");

	guest.Request_Setup(2, 9, 1, 0);
	Deliver(guest, "Guest", {&host}, 450);
	Check(host.Find_Player("Guest")->Color == 3, "room: a colour past the limit is refused");

	guest.Request_Setup(CNCNET_SPECTATOR_SIDE, 3, 1, -1);
	Deliver(guest, "Guest", {&host}, 460);
	Check(host.Find_Player("Guest")->Side == 2, "room: a spectator with a start is refused");
	guest.Request_Setup(CNCNET_SPECTATOR_SIDE, 3, -1, -1);
	Deliver(guest, "Guest", {&host}, 470);
	Check(host.Find_Player("Guest")->Side == CNCNET_SPECTATOR_SIDE && host.Find_Player("Guest")->Start == -1, "room: a player may watch");
	Deliver(host, "Host", {&guest}, 475);
	Check(guest.Find_Player("Guest")->Side == CNCNET_SPECTATOR_SIDE, "room: guests see who watches");
	guest.Request_Setup(2, 3, 1, 0);
	Deliver(guest, "Guest", {&host}, 480);
	Deliver(host, "Host", {&guest}, 480);

	Check(!host.Can_Start(), "room: the host cannot start before the guests are ready");
	guest.Set_Ready(true);
	Check(guest.Ready_Asked() && !guest.Find_Player("Guest")->Ready, "room: an accept shows as asked before the host confirms it");
	host.Request_Setup(1, 0, -1, -1);
	Deliver(host, "Host", {&guest}, 490);
	Check(guest.Ready_Asked(), "room: a player list the host sent before it got the accept leaves it asked");
	Deliver(guest, "Guest", {&host}, 500);
	Deliver(host, "Host", {&guest}, 500);
	Check(host.Can_Start() && guest.Find_Player("Guest")->Ready && !guest.Ready_Asked(), "room: a ready guest lets the host start");

	host.Set_Options({{"Map", "Island"}});
	Deliver(host, "Host", {&guest}, 600);
	Check(!host.Can_Start() && !guest.Find_Player("Guest")->Ready && guest.Options().at("Map") == "Island",
		"room: changed options clear the guests' ready");
	guest.Set_Ready(true);
	guest.Take_Outgoing();
	host.Set_Options({{"Map", "Lake"}});
	Deliver(host, "Host", {&guest}, 610);
	Check(!guest.Ready_Asked(), "room: changed options drop an accept that waits for the host");
	guest.Set_Ready(true);
	guest.Take_Outgoing();
	guest.Tick(610 + 14999);
	Check(guest.Ready_Asked(), "room: an accept waits for the host");
	guest.Tick(610 + 15000);
	Check(!guest.Ready_Asked(), "room: an accept the host never answers can be made again");
	guest.Take_Outgoing();
	host.Set_Options({{"Map", "Island"}});
	Deliver(host, "Host", {&guest}, 620);

	CnCNetRoomClass other = CnCNetRoomClass::Guest(Room_Config("Other", "b2"), 700);
	other.Apply(Room_Event(IRCEventKind::JOINED, "Other", ROOM), 700);
	host.Apply(Room_Event(IRCEventKind::JOINED, "Other", ROOM), 700);
	Deliver(other, "Other", {&host}, 700);
	Deliver(host, "Host", {&other, &guest}, 700);
	Check(host.Players().size() == 3 && host.Find_Player("Other") != nullptr
		&& host.Build_Problem(*host.Find_Player("Other")) == "different OpenYR build", "room: a guest on another build stays listed and is marked");
	Check(other.Status() == CnCNetRoomStatus::IN_ROOM && other.Build_Differs_From_Host() && !guest.Build_Differs_From_Host(),
		"room: the guest on another build learns it differs; the matching guest does not");

	guest.Set_Ready(true);
	Deliver(guest, "Guest", {&host}, 705);
	other.Set_Ready(true);
	Deliver(other, "Other", {&host}, 705);
	Check(!host.Can_Start(), "room: a player on another build holds the start back even when ready");
	host.Apply(Room_Event(IRCEventKind::PARTED, "Other", ROOM), 706);
	Check(host.Can_Start(), "room: the host can start once that player has left");

	host.Apply(Room_Event(IRCEventKind::JOINED, "Stock", ROOM), 1000);
	CnCNetRoomPlayerType const * stock = host.Find_Player("Stock");
	Check(stock != nullptr && host.Build_Problem(*stock) == "not OpenYR", "room: a joiner is listed as not OpenYR until its hello arrives");
	host.Tick(20999);
	Check(!Sent(host.Take_Outgoing(), CnCNetRoomSendKind::KICK, "Stock"), "room: a silent joiner gets the full hello timeout");
	host.Tick(21000);
	Check(Sent(host.Take_Outgoing(), CnCNetRoomSendKind::KICK, "Stock"), "room: a joiner that never says hello is removed when the timeout ends");
	host.Apply(Room_Event(IRCEventKind::KICKED, "Host", ROOM, std::string(), "Stock"), 21001);
	Check(host.Find_Player("Stock") == nullptr, "room: the removed joiner leaves the list when the server confirms the kick");

	guest.Set_Ready(true);
	Deliver(guest, "Guest", {&host}, 22000);
	Deliver(host, "Host", {&guest}, 22000);
	Check(host.Can_Start(), "room: the host can start once the removed joiner has left");
	Check(host.Start({{"Seed", "5"}}), "room: the host starts when everyone is ready");
	Deliver(host, "Host", {&guest}, 22100);
	Check(guest.Status() == CnCNetRoomStatus::STARTING && guest.Start_Info().at("Seed") == "5", "room: the guest receives the start");
	host.Apply(Room_Event(IRCEventKind::JOINED, "Late", ROOM), 22150);
	Check(host.Find_Player("Late") == nullptr && Sent(host.Take_Outgoing(), CnCNetRoomSendKind::KICK, "Late"),
		"room: a joiner after the start is refused at once and not listed");

	host.Return_To_Room();
	sent = Deliver(host, "Host", {&guest}, 30000);
	Check(host.Status() == CnCNetRoomStatus::IN_ROOM && host.Start_Info().empty() && !host.Can_Start()
		&& Sent(sent, CnCNetRoomSendKind::CTCP, "OYRPLAYERS"), "room: after the match the host is back in the room, guests unready");
	Check(guest.Status() == CnCNetRoomStatus::STARTING && !guest.Find_Player("Guest")->Ready,
		"room: a guest still playing keeps its match and learns it is unready");
	guest.Return_To_Room();
	guest.Set_Ready(true);
	Deliver(guest, "Guest", {&host}, 31000);
	Deliver(host, "Host", {&guest}, 31000);
	Check(guest.Status() == CnCNetRoomStatus::IN_ROOM && host.Can_Start(), "room: a returned guest can get ready for another match");

	CnCNetRoomClass lonely = CnCNetRoomClass::Guest(Room_Config("Lonely", "b1"), 0);
	lonely.Apply(Room_Event(IRCEventKind::JOINED, "Lonely", ROOM), 0);
	lonely.Take_Outgoing();
	lonely.Tick(20000);
	Check(lonely.Status() == CnCNetRoomStatus::CLOSED && Sent(lonely.Take_Outgoing(), CnCNetRoomSendKind::PART, std::string()),
		"room: a guest leaves a room whose host never answers");

	CnCNetRoomClass left = CnCNetRoomClass::Guest(Room_Config("Left", "b1"), 0);
	left.Apply(Room_Event(IRCEventKind::JOINED, "Left", ROOM), 0);
	left.Apply(Room_Event(IRCEventKind::QUIT, "Host", std::string()), 10);
	Check(left.Status() == CnCNetRoomStatus::CLOSED && Sent(left.Take_Outgoing(), CnCNetRoomSendKind::PART, std::string()),
		"room: the room closes for guests when the host quits, and they leave its channel");

	CnCNetRoomClass refused = CnCNetRoomClass::Guest(Room_Config("Refused", "b1"), 0);
	refused.Apply(Room_Event(IRCEventKind::CHANNEL_REFUSED, std::string(), ROOM, "475"), 0);
	Check(refused.Status() == CnCNetRoomStatus::CLOSED && refused.Status_Text().find("password") != std::string::npos,
		"room: a wrong password closes the room with a reason");

	CnCNetLobbyClass lobby{CnCNetLobbyConfigType()};
	lobby.Apply(Room_Event(IRCEventKind::JOINED, "Somebody", ROOM), 0);
	lobby.Apply(Room_Event(IRCEventKind::JOINED, "Somebody", "#cncnet-yr"), 0);
	lobby.Apply(Room_Event(IRCEventKind::QUIT, "Somebody", std::string()), 0);
	std::vector<IRCEventType> const messages = lobby.Take_Room_Messages();
	Check(messages.size() == 2 && messages[0].Kind == IRCEventKind::JOINED && messages[1].Kind == IRCEventKind::QUIT,
		"lobby: room joins and quits reach the room, chat joins do not");
}


// Brings a guest into the host's room with the options delivered, and optionally ready.
void Seat_Guest(CnCNetRoomClass & host, CnCNetRoomClass & guest, bool ready)
{
	host.Apply(Room_Event(IRCEventKind::JOINED, "Host", ROOM), 0);
	guest.Apply(Room_Event(IRCEventKind::JOINED, "Guest", ROOM), 100);
	host.Apply(Room_Event(IRCEventKind::JOINED, "Guest", ROOM), 100);
	Deliver(guest, "Guest", {&host}, 200);
	Deliver(host, "Host", {&guest}, 300);
	if (ready) {
		guest.Set_Ready(true);
		Deliver(guest, "Guest", {&host}, 400);
		Deliver(host, "Host", {&guest}, 400);
	}
}


void Test_Guest_Start(void)
{
	IRCEventType const start = Room_Event(IRCEventKind::CTCP, "Host", ROOM, "OYRSTART", "Seed=5");

	CnCNetRoomClass host = CnCNetRoomClass::Host(Room_Config("Host", "b1"), {{"Map", "Lake"}}, 0);
	CnCNetRoomClass guest = CnCNetRoomClass::Guest(Room_Config("Guest", "b1"), 100);
	Seat_Guest(host, guest, false);
	guest.Apply(start, 450);
	Check(guest.Status() == CnCNetRoomStatus::IN_ROOM && guest.Start_Info().empty(), "guest start: a start before the guest is ready is ignored");

	guest.Set_Ready(true);
	Deliver(guest, "Guest", {&host}, 500);
	Deliver(host, "Host", {&guest}, 500);
	guest.Apply(Room_Event(IRCEventKind::CTCP, "Mallory", ROOM, "OYRSTART", "Seed=5"), 550);
	Check(guest.Status() == CnCNetRoomStatus::IN_ROOM, "guest start: a start from somebody other than the host is ignored");
	guest.Apply(start, 600);
	Check(guest.Status() == CnCNetRoomStatus::STARTING && guest.Start_Info().at("Seed") == "5" && guest.Start_Options().at("Map") == "Lake",
		"guest start: a ready guest starts on the host's start");
	guest.Apply(Room_Event(IRCEventKind::CTCP, "Host", ROOM, "OYROPTS", "Map=Island"), 650);
	Check(guest.Options().at("Map") == "Island" && guest.Start_Options().at("Map") == "Lake",
		"guest start: options that arrive after the start do not change the started match");

	bool playable = false;
	CnCNetRoomConfigType picky = Room_Config("Guest", "b1");
	picky.Options_Playable = [&playable](std::map<std::string, std::string> const & options) { return(playable && options.count("Map") != 0); };
	CnCNetRoomClass host_picky = CnCNetRoomClass::Host(Room_Config("Host", "b1"), {{"Map", "Lake"}}, 0);
	CnCNetRoomClass picky_guest = CnCNetRoomClass::Guest(picky, 100);
	Seat_Guest(host_picky, picky_guest, true);
	picky_guest.Apply(start, 700);
	Check(picky_guest.Status() == CnCNetRoomStatus::IN_ROOM, "guest start: a start is ignored when the guest cannot play the host's map");
	playable = true;
	picky_guest.Apply(start, 710);
	Check(picky_guest.Status() == CnCNetRoomStatus::STARTING, "guest start: the same start is taken once the guest can play the map");

	// A guest whose options differ from the host's refuses the start; a matching digest is taken and kept out of the start info.
	CnCNetRoomClass host_digest = CnCNetRoomClass::Host(Room_Config("Host", "b1"), {{"Map", "Lake"}}, 0);
	CnCNetRoomClass stale_guest = CnCNetRoomClass::Guest(Room_Config("Guest", "b1"), 100);
	Seat_Guest(host_digest, stale_guest, true);
	std::string const digest = CnCNetRoomClass::Options_Digest({{"Map", "Lake"}});
	std::string const other = CnCNetRoomClass::Options_Digest({{"Map", "Island"}});
	Check(digest != other, "guest start: different options have different digests");
	stale_guest.Apply(Room_Event(IRCEventKind::CTCP, "Host", ROOM, "OYRSTART", "Seed=5;OptDigest=" + other), 750);
	Check(stale_guest.Status() == CnCNetRoomStatus::IN_ROOM && !stale_guest.Take_Problem().empty(),
		"guest start: a start whose options digest differs from the guest's is refused with a message");
	stale_guest.Apply(Room_Event(IRCEventKind::CTCP, "Host", ROOM, "OYRSTART", "Seed=5;OptDigest=" + digest), 760);
	Check(stale_guest.Status() == CnCNetRoomStatus::STARTING && stale_guest.Start_Info().count("OptDigest") == 0,
		"guest start: a start with the guest's own options digest is taken");
	host_digest.Start({{"Seed", "5"}});
	std::string sent_args;
	for (CnCNetRoomSendType const & line : host_digest.Take_Outgoing()) {
		if (line.Command == "OYRSTART") {
			sent_args = line.Text;
		}
	}
	Check(sent_args.find("OptDigest=" + digest) != std::string::npos, "guest start: the host's start carries its options digest");

	CnCNetRoomClass host_old = CnCNetRoomClass::Host(Room_Config("Host", "b1"), {{"Map", "Lake"}}, 0);
	CnCNetRoomClass old_guest = CnCNetRoomClass::Guest(Room_Config("Guest", "b2"), 100);
	Seat_Guest(host_old, old_guest, true);
	old_guest.Apply(start, 800);
	Check(old_guest.Build_Differs_From_Host() && old_guest.Status() == CnCNetRoomStatus::IN_ROOM,
		"guest start: a start is ignored when the guest's build differs from the host's");
}


void Test_Guest_Start_Refusal(void)
{
	IRCEventType const start = Room_Event(IRCEventKind::CTCP, "Host", ROOM, "OYRSTART", "Seed=5;Tunnel=198.51.100.7:50001");
	std::string refusal = "The host's relay 198.51.100.7:50001 is not on the CnCNet tunnel list.";
	std::map<std::string, std::string> seen;
	CnCNetRoomConfigType config = Room_Config("Guest", "b1");
	config.Start_Refusal = [&refusal, &seen](std::map<std::string, std::string> const & info) { seen = info; return(refusal); };
	CnCNetRoomClass host = CnCNetRoomClass::Host(Room_Config("Host", "b1"), {{"Map", "Lake"}}, 0);
	CnCNetRoomClass guest = CnCNetRoomClass::Guest(config, 100);
	Seat_Guest(host, guest, true);

	guest.Apply(start, 300);
	Check(guest.Status() == CnCNetRoomStatus::IN_ROOM && guest.Start_Info().empty() && guest.Start_Options().empty(),
		"start refusal: a refused start leaves the guest in the room with no match");
	Check(seen.count("Tunnel") != 0 && seen.at("Tunnel") == "198.51.100.7:50001", "start refusal: the check sees the start message's relay");
	Check(guest.Take_Problem() == refusal && guest.Take_Problem().empty(), "start refusal: the reason is the room's problem text, read once");

	refusal.clear();
	guest.Apply(start, 310);
	Check(guest.Status() == CnCNetRoomStatus::STARTING && guest.Start_Info().at("Seed") == "5" && guest.Take_Problem().empty(),
		"start refusal: the same start is taken once the check has no objection");
}


// Brings a guest named nick into the host's room on the host's build with its files report delivered.
CnCNetRoomClass Force_Guest(CnCNetRoomClass & host, std::string const & nick, std::string const & problem, uint64_t now,
	std::function<std::string(std::map<std::string, std::string> const &)> refusal = nullptr)
{
	CnCNetRoomConfigType config = Room_Config(nick, "b1");
	config.Files_Problem = [problem](std::map<std::string, std::string> const &) { return(problem); };
	config.Start_Refusal = std::move(refusal);
	CnCNetRoomClass guest = CnCNetRoomClass::Guest(config, now);
	guest.Apply(Room_Event(IRCEventKind::JOINED, nick, ROOM), now);
	host.Apply(Room_Event(IRCEventKind::JOINED, nick, ROOM), now);
	Deliver(guest, nick, {&host}, now);
	Deliver(host, "Host", {&guest}, now);
	guest.Tick(now);
	Deliver(guest, nick, {&host}, now);
	Deliver(host, "Host", {&guest}, now);
	return(guest);
}


std::string Sent_Text(std::vector<CnCNetRoomSendType> const & sent, std::string const & command)
{
	for (CnCNetRoomSendType const & send : sent) {
		if (send.Command == command) {
			return(send.Text);
		}
	}
	return(std::string());
}


// The server takes everyone it loses out of the room's channel, so a room whose connection dropped is over.
void Test_Room_Connection_Lost(void)
{
	CnCNetRoomClass host = CnCNetRoomClass::Host(Room_Config("Host", "b1"), {{"Map", "Lake"}}, 0);
	host.Apply(Room_Event(IRCEventKind::JOINED, "Host", ROOM), 0);
	CnCNetRoomClass guest = Force_Guest(host, "Guest", std::string(), 100);
	Check(host.Status() == CnCNetRoomStatus::IN_ROOM && guest.Status() == CnCNetRoomStatus::IN_ROOM, "lost connection: both are in the room");
	host.Apply(Make_Event(IRCEventKind::DISCONNECT, "", "", "timeout"), 5000);
	guest.Apply(Make_Event(IRCEventKind::DISCONNECT, "", "", "timeout"), 5000);
	Check(host.Status() == CnCNetRoomStatus::CLOSED && host.Status_Text().find("connection") != std::string::npos, "lost connection: the host's room closes and says why");
	Check(guest.Status() == CnCNetRoomStatus::CLOSED, "lost connection: the guest's room closes");
}


// A host who is back in the room cannot force a start with a guest whose copy of the last match still runs.
void Test_Force_Start_In_Match(void)
{
	CnCNetRoomClass host = CnCNetRoomClass::Host(Room_Config("Host", "b1"), {{"Map", "Lake"}}, 0);
	host.Apply(Room_Event(IRCEventKind::JOINED, "Host", ROOM), 0);
	CnCNetRoomClass guest = Force_Guest(host, "Guest", std::string(), 100);
	Deliver(host, "Host", {&guest}, 200);
	Check(host.Start({{"Seed", "5"}}, {"Guest"}), "in match: the host forces the first start");
	Deliver(host, "Host", {&guest}, 300);
	Check(guest.Status() == CnCNetRoomStatus::STARTING, "in match: the guest plays");
	guest.Tick(310);
	Deliver(guest, "Guest", {&host}, 320);

	host.Return_To_Room();
	Deliver(host, "Host", {&guest}, 90000);
	guest.Tick(90100);
	Deliver(guest, "Guest", {&host}, 90100);
	Check(host.Force_Problem() == "Guest is still in the last match.", "in match: a start cannot be forced on a guest in the last match");
	Check(!host.Start({{"Seed", "6"}}, {"Guest"}) && host.Status() == CnCNetRoomStatus::IN_ROOM, "in match: the forced start does not go ahead");

	host.Set_Options({{"Map", "Island"}});
	Deliver(host, "Host", {&guest}, 90200);
	guest.Tick(90300);
	Deliver(guest, "Guest", {&host}, 90300);
	Check(host.Force_Problem() == "Guest is still in the last match.", "in match: new options do not change that");

	guest.Return_To_Room();
	guest.Tick(95000);
	Deliver(guest, "Guest", {&host}, 95000);
	Check(host.Force_Problem().empty(), "in match: the start is possible once the guest is back");
}


void Test_Force_Start(void)
{
	CnCNetRoomClass host = CnCNetRoomClass::Host(Room_Config("Host", "b1"), {{"Map", "Lake"}}, 0);
	host.Apply(Room_Event(IRCEventKind::JOINED, "Host", ROOM), 0);
	host.Take_Outgoing();
	Check(host.Not_Ready().empty() && !host.Force_Problem().empty(), "force start: a room with nobody else has nobody to force");

	CnCNetRoomClass alpha = Force_Guest(host, "Alpha", std::string(), 100);
	CnCNetRoomClass beta = Force_Guest(host, "Beta", std::string(), 110);
	Check(host.Not_Ready() == std::vector<std::string>({"Alpha", "Beta"}), "force start: the guests who are not ready are listed in order");
	Check(host.Force_Problem().empty() && !host.Can_Start(), "force start: guests that hold the files can be forced; the normal start stays off");

	// A guest that reports a problem, or has not reported for the current options, cannot be forced.
	CnCNetRoomClass gamma = Force_Guest(host, "Gamma", "does not have the room's map", 120);
	Check(host.Force_Problem() == "Gamma does not have the room's map.", "force start: a guest that lacks the map is named with its reason");
	host.Remove_Player("Gamma", "test");
	host.Take_Outgoing();
	CnCNetRoomClass const * gamma_row_check = &gamma;
	(void)gamma_row_check;
	host.Apply(Room_Event(IRCEventKind::PARTED, "Gamma", ROOM), 125);
	Check(host.Force_Problem().empty(), "force start: removing that guest makes the start possible again");

	host.Set_Options({{"Map", "Island"}});
	Check(host.Force_Problem().find("has not said yet") != std::string::npos, "force start: a files report for older options does not count");
	Deliver(host, "Host", {&alpha, &beta}, 200);
	alpha.Tick(2200);
	beta.Tick(2200);
	Deliver(alpha, "Alpha", {&host}, 2200);
	Deliver(beta, "Beta", {&host}, 2200);
	Check(host.Force_Problem().empty(), "force start: the guests report again after the host changes the options");
	Deliver(host, "Host", {&alpha, &beta}, 2300);

	// The start must name every guest who is not ready.
	Check(!host.Start({{"Seed", "5"}}, {"Alpha"}) && !host.Take_Problem().empty() && host.Status() == CnCNetRoomStatus::IN_ROOM,
		"force start: a start that does not name every guest not ready does not go ahead");
	Check(!host.Start({{"Seed", "5"}}) && host.Status() == CnCNetRoomStatus::IN_ROOM, "force start: a start that names nobody does not go ahead either");

	// Alpha gets ready; the question named both, which still covers the one left.
	alpha.Set_Ready(true);
	Deliver(alpha, "Alpha", {&host}, 2400);
	Deliver(host, "Host", {&alpha, &beta}, 2400);
	Check(host.Not_Ready() == std::vector<std::string>({"Beta"}), "force start: a guest that gets ready leaves the list");
	Check(host.Start({{"Seed", "5"}}, {"Alpha", "Beta"}) && host.Status() == CnCNetRoomStatus::STARTING, "force start: a start that names the guest not ready goes ahead");
	std::vector<CnCNetRoomSendType> const sent = host.Take_Outgoing();
	std::string const start = Sent_Text(sent, "OYRSTART");
	Check(start.find("Forced=Beta") != std::string::npos && start.find("Forced=Alpha") == std::string::npos, "force start: the start message names only the guest forced");
	Check(host.Start_Info().count("Forced") == 0 && host.Start_Info().at("Seed") == "5", "force start: the host's start info is the match, without the list");

	// Each guest: the ready one plays, the forced one plays and learns it was forced.
	for (CnCNetRoomSendType const & send : sent) {
		if (send.Kind == CnCNetRoomSendKind::CTCP) {
			alpha.Apply(Room_Event(IRCEventKind::CTCP, "Host", send.Target, send.Command, send.Text), 2500);
			beta.Apply(Room_Event(IRCEventKind::CTCP, "Host", send.Target, send.Command, send.Text), 2500);
		}
	}
	Check(alpha.Status() == CnCNetRoomStatus::STARTING && !alpha.Started_Forced(), "force start: a ready guest plays and was not forced");
	Check(beta.Status() == CnCNetRoomStatus::STARTING && beta.Started_Forced() && beta.Start_Info().count("Forced") == 0,
		"force start: a guest that was not ready plays when the host names it, and knows it was forced");

	// A guest that is not ready and not named ignores the start, as before.
	CnCNetRoomClass host2 = CnCNetRoomClass::Host(Room_Config("Host", "b1"), {{"Map", "Lake"}}, 0);
	host2.Apply(Room_Event(IRCEventKind::JOINED, "Host", ROOM), 0);
	CnCNetRoomClass one = Force_Guest(host2, "One", std::string(), 100);
	CnCNetRoomClass two = Force_Guest(host2, "Two", std::string(), 110);
	one.Apply(Room_Event(IRCEventKind::CTCP, "Host", ROOM, "OYRSTART", "Seed=5;Forced=Two"), 300);
	two.Apply(Room_Event(IRCEventKind::CTCP, "Host", ROOM, "OYRSTART", "Seed=5;Forced=One"), 300);
	Check(one.Status() == CnCNetRoomStatus::IN_ROOM && two.Status() == CnCNetRoomStatus::IN_ROOM, "force start: a guest the start does not name stays out");
	one.Apply(Room_Event(IRCEventKind::CTCP, "Mallory", ROOM, "OYRSTART", "Seed=5;Forced=One"), 310);
	Check(one.Status() == CnCNetRoomStatus::IN_ROOM, "force start: a start from somebody other than the host is ignored even when it names the guest");

	// A forced guest that cannot play declines; the host cancels the match for everybody while the start is young.
	CnCNetRoomClass host3 = CnCNetRoomClass::Host(Room_Config("Host", "b1"), {{"Map", "Lake"}}, 0);
	host3.Apply(Room_Event(IRCEventKind::JOINED, "Host", ROOM), 0);
	CnCNetRoomClass fine = Force_Guest(host3, "Fine", std::string(), 100);
	CnCNetRoomClass bad = Force_Guest(host3, "Bad", std::string(), 110, [](std::map<std::string, std::string> const &) { return(std::string("The host's relay is not on the tunnel list.")); });
	fine.Set_Ready(true);
	Deliver(fine, "Fine", {&host3}, 200);
	Deliver(host3, "Host", {&fine, &bad}, 200);
	Check(host3.Start({{"Seed", "5"}}, {"Bad"}), "force start: the host forces the guest that will refuse");
	for (CnCNetRoomSendType const & send : host3.Take_Outgoing()) {
		fine.Apply(Room_Event(IRCEventKind::CTCP, "Host", send.Target, send.Command, send.Text), 5000);
		bad.Apply(Room_Event(IRCEventKind::CTCP, "Host", send.Target, send.Command, send.Text), 5000);
	}
	Check(fine.Status() == CnCNetRoomStatus::STARTING && bad.Status() == CnCNetRoomStatus::IN_ROOM && !bad.Take_Problem().empty(),
		"force start: the guest whose check refuses the start stays in the room with the reason");
	std::vector<CnCNetRoomSendType> const declined = bad.Take_Outgoing();
	Check(Sent(declined, CnCNetRoomSendKind::CTCP, "OYRDECLINE"), "force start: the refusing guest tells the host");
	for (CnCNetRoomSendType const & send : declined) {
		host3.Apply(Room_Event(IRCEventKind::CTCP, "Bad", send.Target, send.Command, send.Text), 6000);
	}
	Check(host3.Match_Aborted() && host3.Abort_Reason().find("Bad cannot play this match") == 0, "force start: the host cancels the match and names the guest");
	for (CnCNetRoomSendType const & send : host3.Take_Outgoing()) {
		fine.Apply(Room_Event(IRCEventKind::CTCP, "Host", send.Target, send.Command, send.Text), 6100);
	}
	Check(fine.Match_Aborted() && fine.Abort_Reason() == host3.Abort_Reason(), "force start: the other guest is told to leave the match");
	host3.Return_To_Room();
	fine.Return_To_Room();
	Check(!host3.Match_Aborted() && !fine.Match_Aborted() && host3.Status() == CnCNetRoomStatus::IN_ROOM, "force start: back in the room the cancellation is forgotten");

	// A decline long after the start, or one nobody started, cancels nothing.
	CnCNetRoomClass host4 = CnCNetRoomClass::Host(Room_Config("Host", "b1"), {{"Map", "Lake"}}, 0);
	host4.Apply(Room_Event(IRCEventKind::JOINED, "Host", ROOM), 0);
	CnCNetRoomClass late = Force_Guest(host4, "Late", std::string(), 100);
	host4.Apply(Room_Event(IRCEventKind::CTCP, "Late", ROOM, "OYRDECLINE", "no"), 150);
	Check(!host4.Match_Aborted(), "force start: a decline when no match was started cancels nothing");
	host4.Start({{"Seed", "5"}}, {"Late"});
	host4.Take_Outgoing();
	host4.Tick(200000);
	host4.Apply(Room_Event(IRCEventKind::CTCP, "Late", ROOM, "OYRDECLINE", "no"), 200000);
	Check(!host4.Match_Aborted(), "force start: a decline long after the start cancels nothing");

	// A guest on another build is blocked, never forced.
	CnCNetRoomClass host5 = CnCNetRoomClass::Host(Room_Config("Host", "b1"), {{"Map", "Lake"}}, 0);
	host5.Apply(Room_Event(IRCEventKind::JOINED, "Host", ROOM), 0);
	CnCNetRoomConfigType old_config = Room_Config("Old", "b0");
	CnCNetRoomClass old_guest = CnCNetRoomClass::Guest(old_config, 100);
	old_guest.Apply(Room_Event(IRCEventKind::JOINED, "Old", ROOM), 100);
	host5.Apply(Room_Event(IRCEventKind::JOINED, "Old", ROOM), 100);
	Deliver(old_guest, "Old", {&host5}, 100);
	Check(host5.Not_Ready().empty() && host5.Force_Problem().find("Old is not on your OpenYR build") == 0 && !host5.Start({{"Seed", "5"}}, {"Old"}),
		"force start: a guest on an older build is blocked, not forced");

	// With everybody ready the plain start is unchanged: no list in the message.
	CnCNetRoomClass host6 = CnCNetRoomClass::Host(Room_Config("Host", "b1"), {{"Map", "Lake"}}, 0);
	host6.Apply(Room_Event(IRCEventKind::JOINED, "Host", ROOM), 0);
	CnCNetRoomClass ready = Force_Guest(host6, "Ready", std::string(), 100);
	ready.Set_Ready(true);
	Deliver(ready, "Ready", {&host6}, 200);
	Check(host6.Force_Problem() == "Everyone is ready." && host6.Start({{"Seed", "5"}}), "force start: with everybody ready the start is the ordinary one");
	Check(Sent_Text(host6.Take_Outgoing(), "OYRSTART").find("Forced") == std::string::npos, "force start: the ordinary start message has no list");
}


void Test_Room_Channel_And_Password(void)
{
	CnCNetLobbyClass lobby{CnCNetLobbyConfigType()};
	Check(lobby.Valid_Room_Channel("#cncnet-yr-game1234567") && lobby.Valid_Room_Channel("#CNCNET-YR-GAME0000001"),
		"room channel: a channel under the room prefix is valid");
	Check(!lobby.Valid_Room_Channel("#cncnet-yr") && !lobby.Valid_Room_Channel("0") && !lobby.Valid_Room_Channel(""),
		"room channel: the chat channel, a bare 0 and an empty name are refused");
	Check(!lobby.Valid_Room_Channel("#cncnet-yr-games") && !lobby.Valid_Room_Channel("#cncnet-yr-game"),
		"room channel: the broadcast channel and the bare prefix are refused");
	Check(!lobby.Valid_Room_Channel("#cncnet-yr-game1,#cncnet-yr") && !lobby.Valid_Room_Channel("#cncnet-yr-game1 2")
		&& !lobby.Valid_Room_Channel("#cncnet-yr-game1\x07") && !lobby.Valid_Room_Channel("#cncnet-yr-game1\r\nJOIN #x"),
		"room channel: a comma, a space or a control character is refused");
	Check(!lobby.Valid_Room_Channel("cncnet-yr-game1234567") && !lobby.Valid_Room_Channel("&cncnet-yr-game1234567"),
		"room channel: a name that does not start with # is refused");
	Check(!lobby.Valid_Room_Channel("#cncnet-yr-game" + std::string(60, '1')), "room channel: a name past the channel length is refused");

	CnCNetGameListingType bad = Sample_Listing();
	bad.RoomChannel = "#cncnet-yr";
	lobby.Apply(Make_Event(IRCEventKind::CTCP, "Host", "#cncnet-yr-games", CnCNet_Format_Game_Listing(bad), "GAME"), 1);
	bad.RoomChannel = "#a,#b";
	lobby.Apply(Make_Event(IRCEventKind::CTCP, "Host2", "#cncnet-yr-games", CnCNet_Format_Game_Listing(bad), "GAME"), 1);
	bad.RoomChannel = "0";
	lobby.Apply(Make_Event(IRCEventKind::CTCP, "Host3", "#cncnet-yr-games", CnCNet_Format_Game_Listing(bad), "GAME"), 1);
	Check(lobby.Games().empty(), "room channel: a listing with an unusable room channel is not listed");
	lobby.Apply(Make_Event(IRCEventKind::CTCP, "Host", "#cncnet-yr-games", CnCNet_Format_Game_Listing(Sample_Listing()), "GAME"), 2);
	Check(lobby.Games().size() == 1, "room channel: a listing with a good room channel is listed");

	Check(CnCNet_Room_Password_Problem("secret").empty() && CnCNet_Room_Password_Problem("p@ss:word!").empty(), "password: plain passwords pass");
	Check(!CnCNet_Room_Password_Problem("my game").empty() && !CnCNet_Room_Password_Problem("a,b").empty()
		&& !CnCNet_Room_Password_Problem("tab\there").empty() && !CnCNet_Room_Password_Problem("line\nbreak").empty(),
		"password: a space, a comma or a control character is refused");
	Check(!CnCNet_Room_Password_Problem(":secret").empty(), "password: a leading colon is refused");
	Check(CnCNet_Room_Password_Problem("my game") == "The password cannot contain spaces or commas.", "password: the refusal says why");
}


void Test_Option_Number(void)
{
	std::map<std::string, std::string> const options = {{"Speed", "-50"}, {"Level", "99"}, {"Credits", "5000"}, {"Text", "abc"},
		{"Huge", "99999999999999999999"}, {"Tiny", "-99999999999999999999"}, {"Mixed", "7x"}, {"Empty", ""}, {"Wide", "3000000000"}};
	Check(CnCNet_Option_Number(options, "Speed", 3, 0, 6) == 0, "option number: a negative number is held at the low limit");
	Check(CnCNet_Option_Number(options, "Level", 3, 0, 2) == 2, "option number: a number past the range is held at the high limit");
	Check(CnCNet_Option_Number(options, "Credits", 3, 2500, 10000) == 5000, "option number: a number in range is kept");
	Check(CnCNet_Option_Number(options, "Text", 3, 0, 6) == 3 && CnCNet_Option_Number(options, "Mixed", 4, 0, 9) == 4
		&& CnCNet_Option_Number(options, "Empty", 5, 0, 9) == 5, "option number: text that is not a whole number leaves the own value");
	Check(CnCNet_Option_Number(options, "Missing", 6, 0, 9) == 6, "option number: an absent option leaves the own value");
	Check(CnCNet_Option_Number(options, "Huge", 3, 0, 10) == 10 && CnCNet_Option_Number(options, "Tiny", 3, 1, 10) == 1
		&& CnCNet_Option_Number(options, "Wide", 3, 0, 10) == 10, "option number: a number too large for an int is held at the limit");
}


void Test_Room_Notice(void)
{
	CnCNetRoomConfigType config = Room_Config("Host", "b1");
	config.Notice = "This is an OpenYR test game.";
	CnCNetRoomClass host = CnCNetRoomClass::Host(config, {{"Map", "Lake"}}, 0);
	host.Apply(Room_Event(IRCEventKind::JOINED, "Host", ROOM), 0);
	host.Take_Outgoing();

	// Every joiner hears the notice once. A stock client never says hello: it is listed as not OpenYR and holds the start back.
	host.Apply(Room_Event(IRCEventKind::JOINED, "Stock", ROOM), 100);
	std::vector<CnCNetRoomSendType> sent = host.Take_Outgoing();
	Check(Said(sent, config.Notice), "room notice: a joiner is told the room is an OpenYR game");

	CnCNetRoomClass guest = CnCNetRoomClass::Guest(Room_Config("Guest", "b1"), 200);
	guest.Apply(Room_Event(IRCEventKind::JOINED, "Guest", ROOM), 200);
	host.Apply(Room_Event(IRCEventKind::JOINED, "Guest", ROOM), 200);
	host.Take_Outgoing();
	Deliver(guest, "Guest", {&host}, 300);
	Deliver(host, "Host", {&guest}, 300);
	guest.Set_Ready(true);
	Deliver(guest, "Guest", {&host}, 400);
	Deliver(host, "Host", {&guest}, 400);
	Check(!host.Can_Start(), "room notice: the host cannot start while a joiner has not said hello");
	host.Tick(100 + 20000);
	sent = host.Take_Outgoing();
	Check(Sent(sent, CnCNetRoomSendKind::KICK, "Stock") && !Sent(sent, CnCNetRoomSendKind::KICK, "Guest"),
		"room notice: the silent joiner is removed when its hello timeout ends; a joiner who said hello is not");
	CnCNetRoomPlayerType const * silent = host.Find_Player("Stock");
	Check(silent != nullptr && host.Build_Problem(*silent) == "not OpenYR" && !host.Can_Start(),
		"room notice: the silent joiner stays listed as not OpenYR until the server confirms the kick");
	host.Apply(Room_Event(IRCEventKind::KICKED, "Host", ROOM, std::string(), "Stock"), 20200);
	Check(host.Can_Start(), "room notice: the host can start once the silent joiner has left");

	CnCNetRoomClass busy = CnCNetRoomClass::Host(config, {{"Map", "Lake"}}, 0);
	busy.Apply(Room_Event(IRCEventKind::JOINED, "Host", ROOM), 0);
	int lines = 0;
	for (int guest = 0; guest < 5; guest++) {
		busy.Apply(Room_Event(IRCEventKind::JOINED, "Guest" + std::to_string(guest), ROOM), 1000 + guest * 500);
		lines += Said(busy.Take_Outgoing(), config.Notice) ? 1 : 0;
	}
	Check(lines == 1, "room notice: people who join one after another do not each bring a line");
	busy.Tick(1000 + 14000);
	Check(!Said(busy.Take_Outgoing(), config.Notice), "room notice: the next line waits");
	busy.Tick(1000 + 15000);
	Check(Said(busy.Take_Outgoing(), config.Notice), "room notice: those who joined since hear it before their hello timeout ends");
	busy.Tick(1000 + 40000);
	Check(!Said(busy.Take_Outgoing(), config.Notice), "room notice: nobody new, no line");

	CnCNetRoomConfigType tiny = Room_Config("Host", "b1");
	tiny.Limits.MaxPlayers = 2;
	CnCNetRoomClass crowded = CnCNetRoomClass::Host(tiny, {{"Map", "Lake"}, {"Spectators", "0"}}, 0);
	crowded.Apply(Room_Event(IRCEventKind::JOINED, "Host", ROOM), 0);
	crowded.Apply(Room_Event(IRCEventKind::JOINED, "Stock", ROOM), 100);
	crowded.Apply(Room_Event(IRCEventKind::JOINED, "Late", ROOM), 100);
	Check(crowded.Find_Player("Late") == nullptr && crowded.Players().size() == 2 && Sent(crowded.Take_Outgoing(), CnCNetRoomSendKind::KICK, "Late"),
		"room notice: a joiner to a full room is refused at once and not listed");

	CnCNetRoomClass watched = CnCNetRoomClass::Host(tiny, {{"Map", "Lake"}}, 0);
	watched.Apply(Room_Event(IRCEventKind::JOINED, "Host", ROOM), 0);
	watched.Apply(Room_Event(IRCEventKind::JOINED, "Stock", ROOM), 100);
	watched.Apply(Room_Event(IRCEventKind::JOINED, "Late", ROOM), 100);
	CnCNetRoomPlayerType const * late = watched.Find_Player("Late");
	Check(late != nullptr && late->Side == CNCNET_SPECTATOR_SIDE && late->Color == -1 && late->Start == -1 && late->Team == -1
		&& watched.Playing_Count() == 2 && watched.Watching_Count() == 1, "spectators: a joiner past the seats watches, with no colour, start or team");
	Check(watched.People_Cap() == MAX_ROOM_PEOPLE && !watched.Sides_Note().empty() == false, "spectators: the room holds 16 people; two players are two sides");
	watched.Request_Setup(-1, 1, -1, -1);
	for (char const * name : {"Stock", "Late"}) {
		watched.Apply(Room_Event(IRCEventKind::CTCP, name, ROOM, "OYRHELLO", "1;b1"), 150);
	}
	Check(watched.Find_Player("Host")->Side == -1 && watched.Playing_Count() == 2 && watched.Find_Player("Late")->Side == CNCNET_SPECTATOR_SIDE,
		"spectators: the host keeps a side while a watcher is in the room");
	for (int index = 0; index < 13; ++index) {
		std::string const name = "W" + std::to_string(index);
		watched.Apply(Room_Event(IRCEventKind::JOINED, name, ROOM), 200);
		watched.Apply(Room_Event(IRCEventKind::CTCP, name, ROOM, "OYRHELLO", "1;b1"), 210);
	}
	Check(watched.Players().size() == static_cast<std::size_t>(MAX_ROOM_PEOPLE), "spectators: people in all stop at 16");
	watched.Apply(Room_Event(IRCEventKind::JOINED, "Over", ROOM), 300);
	watched.Apply(Room_Event(IRCEventKind::CTCP, "Over", ROOM, "OYRHELLO", "1;b1"), 310);
	Check(watched.Find_Player("Over") == nullptr, "spectators: the seventeenth person is refused");
	std::map<std::string, std::string> off = watched.Options();
	off["Spectators"] = "0";
	watched.Set_Options(off);
	Check(watched.Watching_Count() == 0 && !watched.Spectators_On(), "spectators: switching them off puts each watcher back on a side");
	watched.Request_Setup(CNCNET_SPECTATOR_SIDE, -1, -1, -1);
	Check(watched.Find_Player("Host")->Side != CNCNET_SPECTATOR_SIDE, "spectators: a request to watch is refused while they are off");

	CnCNetRoomConfigType lone = Room_Config("Host", "b1");
	CnCNetRoomClass solo = CnCNetRoomClass::Host(lone, {{"Map", "Lake"}}, 0);
	solo.Apply(Room_Event(IRCEventKind::JOINED, "Host", ROOM), 0);
	solo.Apply(Room_Event(IRCEventKind::JOINED, "Guest", ROOM), 10);
	solo.Request_Setup(0, 0, -1, -1);
	Check(solo.Sides_Note().empty(), "spectators: two people who play are two sides");
	solo.Request_Setup(CNCNET_SPECTATOR_SIDE, 0, -1, -1);
	Check(solo.Sides_Note() == "A match needs at least two sides that can fight; there is only one. People who watch do not count: 1 is watching.",
		"spectators: one player and one watcher is not a match");
	std::map<std::string, std::string> with_ai = solo.Options();
	with_ai["AIPlayers"] = "1";
	solo.Set_Options(with_ai);
	Check(solo.Sides_Note().empty(), "spectators: a computer player is the second side");

	CnCNetRoomClass allied = CnCNetRoomClass::Host(Room_Config("Host", "b1"), {{"Map", "Lake"}}, 0);
	allied.Apply(Room_Event(IRCEventKind::JOINED, "Host", ROOM), 0);
	allied.Apply(Room_Event(IRCEventKind::JOINED, "Guest", ROOM), 10);
	allied.Apply(Room_Event(IRCEventKind::CTCP, "Guest", ROOM, "OYRHELLO", "1;b1"), 20);
	allied.Request_Setup(-1, 0, -1, 0);
	allied.Apply(Room_Event(IRCEventKind::CTCP, "Guest", ROOM, "OYRREQ", "-1,1,-1,0"), 30);
	Check(allied.Sides_Note() == "A match needs at least two sides that can fight; there is only one.", "teams: two people on one team are not a match");
	std::map<std::string, std::string> helper = allied.Options();
	helper["AIPlayers"] = "1";
	allied.Set_Options(helper);
	Check(allied.Sides_Note().empty(), "teams: a computer player is the second side");
	helper["AIPlayers"] = "0";
	allied.Set_Options(helper);
	CnCNetRoomLimitsType coop = Room_Config("Host", "b1").Limits;
	coop.Layout.Coop = true;
	allied.Set_Limits(coop);
	Check(allied.Find_Player("Guest")->Team == -1 && allied.Sides_Note().empty(), "teams: a co-op map clears the teams, so its people can start");

	CnCNetRoomClass quiet = CnCNetRoomClass::Host(Room_Config("Host", "b1"), {{"Map", "Lake"}}, 0);
	quiet.Apply(Room_Event(IRCEventKind::JOINED, "Host", ROOM), 0);
	quiet.Take_Outgoing();
	quiet.Apply(Room_Event(IRCEventKind::JOINED, "Other", ROOM), 10);
	Check(!Sent(quiet.Take_Outgoing(), CnCNetRoomSendKind::SAY, std::string()) , "room notice: an empty notice says nothing");
	Check(CnCNet_Room_Channel(42, "#test-game").starts_with("#test-game0000042"), "room channel: the prefix is a setting");
}


void Test_Build_Identity(void)
{
	Check(Build_Id("023533ea", false, "x86", 0x200) == "023533ea/x86/200", "build id: commit, architecture and packed version");
	Check(Build_Id("023533ea", true, "x64", 0x200) == "023533ea-modified/x64/200", "build id: a modified tree is marked");
	Check(Build_Id_Commit("023533ea-modified/x64/200") == "023533ea-modified", "build id: the room shows the commit and its marker");
	Check(Build_Id_Commit("0.2.0 (023533ea, x86)").empty() && Build_Id_Commit("").empty() && Build_Id_Commit("/x86/200").empty(),
		"build id: an older display text or an empty id shows no commit");
}


void Test_Build_Gate(void)
{
	std::string const mine = Build_Id("abc1234", false, "x86", 0x200);
	std::string const theirs = Build_Id("def5678", false, "x86", 0x200);

	// A hello from an older build carries display text, and one in another room protocol is read as no build id.
	CnCNetRoomClass parsed = CnCNetRoomClass::Host(Room_Config("Host", mine), {{"Map", "Lake"}}, 0);
	parsed.Apply(Room_Event(IRCEventKind::JOINED, "Host", ROOM), 0);
	parsed.Take_Outgoing();
	parsed.Apply(Room_Event(IRCEventKind::CTCP, "Older", ROOM, "OYRHELLO", "1;0.2.0 (abc1234, x86)"), 10);
	parsed.Apply(Room_Event(IRCEventKind::CTCP, "Newer", ROOM, "OYRHELLO", "2;" + mine), 10);
	CnCNetRoomPlayerType const * older = parsed.Find_Player("Older");
	CnCNetRoomPlayerType const * newer = parsed.Find_Player("Newer");
	Check(older != nullptr && older->OpenYR && parsed.Build_Problem(*older) == "different OpenYR build",
		"build gate: an older build's hello is a different build with no commit shown");
	Check(newer != nullptr && newer->Build.Id.empty() && parsed.Build_Problem(*newer) == "different OpenYR build",
		"build gate: a hello in another room protocol announces no build id");

	CnCNetRoomClass host = CnCNetRoomClass::Host(Room_Config("Host", mine), {{"Map", "Lake"}}, 0);
	host.Apply(Room_Event(IRCEventKind::JOINED, "Host", ROOM), 0);
	host.Take_Outgoing();
	CnCNetRoomClass guest = CnCNetRoomClass::Guest(Room_Config("Guest", mine), 0);
	guest.Apply(Room_Event(IRCEventKind::JOINED, "Guest", ROOM), 0);
	host.Apply(Room_Event(IRCEventKind::JOINED, "Guest", ROOM), 0);
	Deliver(guest, "Guest", {&host}, 10);
	Deliver(host, "Host", {&guest}, 10);
	CnCNetRoomClass stranger = CnCNetRoomClass::Guest(Room_Config("Stranger", theirs), 0);
	stranger.Apply(Room_Event(IRCEventKind::JOINED, "Stranger", ROOM), 0);
	host.Apply(Room_Event(IRCEventKind::JOINED, "Stranger", ROOM), 0);
	Deliver(stranger, "Stranger", {&host}, 10);
	Deliver(host, "Host", {&guest, &stranger}, 10);
	guest.Set_Ready(true);
	Deliver(guest, "Guest", {&host}, 20);
	stranger.Set_Ready(true);
	Deliver(stranger, "Stranger", {&host}, 20);

	CnCNetRoomPlayerType const * row = host.Find_Player("Stranger");
	Check(row != nullptr && host.Build_Problem(*row) == "different OpenYR build (def5678)", "build gate: the host names the other commit next to the player");
	Check(host.Find_Player("Guest") != nullptr && host.Build_Problem(*host.Find_Player("Guest")).empty(), "build gate: a matching guest has no mark");
	Check(!host.Can_Start(), "build gate: a ready player on another build holds the start back");
	Check(stranger.Find_Player("Stranger") != nullptr && stranger.Build_Problem(*stranger.Find_Player("Stranger")) == "different OpenYR build (def5678)"
		&& stranger.Build_Differs_From_Host() && !guest.Build_Differs_From_Host(),
		"build gate: the player on another build is marked with its own commit; the matching guest is not");
	host.Apply(Room_Event(IRCEventKind::PARTED, "Stranger", ROOM), 30);
	Check(host.Can_Start(), "build gate: the host can start once that player has left");

	// The same commit built for another platform computes a different game.
	CnCNetRoomClass wide = CnCNetRoomClass::Guest(Room_Config("Wide", Build_Id("abc1234", false, "x64", 0x200)), 40);
	wide.Apply(Room_Event(IRCEventKind::JOINED, "Wide", ROOM), 40);
	host.Apply(Room_Event(IRCEventKind::JOINED, "Wide", ROOM), 40);
	Deliver(wide, "Wide", {&host}, 40);
	Deliver(host, "Host", {&guest, &wide}, 40);
	wide.Set_Ready(true);
	Deliver(wide, "Wide", {&host}, 50);
	CnCNetRoomPlayerType const * wide_row = host.Find_Player("Wide");
	Check(wide_row != nullptr && host.Build_Problem(*wide_row) == "different OpenYR build (abc1234)" && !host.Can_Start()
		&& wide.Build_Differs_From_Host(), "build gate: the same commit on another platform is held back");
	host.Apply(Room_Event(IRCEventKind::PARTED, "Wide", ROOM), 60);

	// Two releases name each other and say which of them has to update.
	CnCNetRoomConfigType newer_config = Room_Config("Host", theirs);
	newer_config.Build.Name = "Beta 37.1";
	newer_config.Build.Time = 2000;
	CnCNetRoomConfigType older_config = Room_Config("Late", mine);
	older_config.Build.Name = "Beta 37";
	older_config.Build.Time = 1000;
	CnCNetRoomClass release = CnCNetRoomClass::Host(newer_config, {{"Map", "Lake"}}, 0);
	release.Apply(Room_Event(IRCEventKind::JOINED, "Host", ROOM), 0);
	release.Take_Outgoing();
	CnCNetRoomClass late = CnCNetRoomClass::Guest(older_config, 0);
	late.Apply(Room_Event(IRCEventKind::JOINED, "Late", ROOM), 0);
	release.Apply(Room_Event(IRCEventKind::JOINED, "Late", ROOM), 0);
	Deliver(late, "Late", {&release}, 10);
	Deliver(release, "Host", {&late}, 10);
	CnCNetRoomPlayerType const * late_row = release.Find_Player("Late");
	Check(late_row != nullptr && release.Build_Problem(*late_row) == "different OpenYR build (Beta 37)", "build gate: a release is noted by its name");
	Check(late_row != nullptr && release.Build_Difference(*late_row) == "Late has Beta 37. You have Beta 37.1. Late must update OpenYR.",
		"build gate: the host reads who has to update");
	Check(late.Build_Differs_From_Host() && late.Host_Build_Difference() == "The host has Beta 37.1. You have Beta 37. Update OpenYR to play together.",
		"build gate: the guest reads the host's build and that it has to update");

	// A Beta 37 host sends only its id, in its player row.
	newer_config.OwnNick = "Ahead";
	CnCNetRoomClass ahead = CnCNetRoomClass::Guest(newer_config, 0);
	ahead.Apply(Room_Event(IRCEventKind::JOINED, "Ahead", ROOM), 0);
	ahead.Apply(Room_Event(IRCEventKind::CTCP, "Host", ROOM, "OYRPLAYERS", "Host,-1,0,-1,-1,HO," + mine), 10);
	Check(ahead.Host_Build_Difference() == "The host has OpenYR (abc1234). You have Beta 37.1. The host must update OpenYR.",
		"build gate: a host that names only its id is the older one");

	std::vector<CnCNetRoomPlayerType> players(3);
	players[0].Name = "Host";
	players[0].Host = true;
	players[0].OpenYR = true;
	players[0].Build.Id = mine;
	players[1].Name = "Guest";
	players[1].OpenYR = true;
	players[1].Build.Id = theirs;
	players[2].Name = "Stock";
	std::vector<CnCNetRoomPlayerType> const decoded = CnCNetRoomClass::Decode_Players(CnCNetRoomClass::Encode_Players(players));
	Check(decoded.size() == 3 && decoded[1].OpenYR && decoded[1].Build.Id == theirs && !decoded[2].OpenYR && decoded[2].Build.Id.empty(),
		"build gate: the build id and the OpenYR mark survive the player list");
	std::vector<CnCNetRoomPlayerType> const older_row = CnCNetRoomClass::Decode_Players("Old,-1,0,-1,-1,H");
	Check(older_row.size() == 1 && older_row[0].Host && !older_row[0].OpenYR && older_row[0].Build.Id.empty(),
		"build gate: a player row from before the build id has no build id");
}


void Test_Tunnel_List(void)
{
	std::string const list =
		"address;country;countrycode;name;password;clients;maxclients;official;latitude;longitude;version;distance\r\n"
		"51.75.126.186:50001;France;FR;[EU]Hottwire.me;0;2;100;2;0;0;3;0\r\n"
		"51.75.126.186:50000;France;FR;[EU]Hottwire.me;0;5;100;2;0;0;2;0\r\n"
		"51.75.126.186:50002;France;FR;[EU]Hottwire.me (Matchmaking);0;0;250;2;0;0;4;0\r\n"
		"149.28.164.124:50001;Australia;AU;CnCNet Australia;0;249;250;2;0;0;3;0\r\n"
		"23.88.49.17:50001;Germany;DE;Locked server;1;0;200;1;0;0;3;0\r\n"
		"51.75.126.186:50001;France;FR;Duplicate;0;2;100;2;0;0;3;0\r\n"
		"broken row\r\n"
		"45.76.102.31:50001;Japan;JP;CnCNet Japan;0;4;250;0;0;0;3;0\r\n";
	std::vector<CnCNetTunnelEntryType> tunnels = CnCNet_Parse_Tunnel_List(list);
	Check(tunnels.size() == 3 && tunnels[0].Host == "51.75.126.186" && tunnels[0].Port == 50001 && tunnels[0].Name == "[EU]Hottwire.me"
		&& tunnels[0].Clients == 2 && tunnels[0].MaxClients == 100 && tunnels[0].Status == 2,
		"tunnel list: V3 rows without a password are kept once; V2, matchmaking, locked and broken rows are not");

	tunnels[0].PingMS = 80;
	tunnels[1].PingMS = 20;
	tunnels[2].PingMS = 10;
	Check(CnCNet_Pick_Tunnel(tunnels, 3) == std::optional<std::size_t>(2), "tunnel pick: the lowest ping wins");
	Check(CnCNet_Pick_Tunnel(tunnels, 2) == std::optional<std::size_t>(2) && CnCNet_Pick_Tunnel(tunnels, 1) == std::optional<std::size_t>(2),
		"tunnel pick: a tunnel with room is still chosen");
	tunnels[2].PingMS = -1;
	Check(CnCNet_Pick_Tunnel(tunnels, 3) == std::optional<std::size_t>(0), "tunnel pick: a tunnel with no room for the match or no answer is skipped");
	tunnels[0].PingMS = -1;
	Check(!CnCNet_Pick_Tunnel(tunnels, 3).has_value(), "tunnel pick: nothing when none answered with room");
}


uint32_t Address_Of(char const * text)
{
	in_addr address{};
	inet_pton(AF_INET, text, &address);
	return(static_cast<uint32_t>(address.s_addr));
}


void Test_Tunnel_Listed(void)
{
	std::string const list =
		"address;country;countrycode;name;password;clients;maxclients;official;latitude;longitude;version;distance\r\n"
		"51.75.126.186:50001;France;FR;[EU]Hottwire.me;0;2;100;2;0;0;3;0\r\n"
		"149.28.164.124:50001;Australia;AU;CnCNet Australia;0;4;250;2;0;0;3;0\r\n"
		"Relay.Example.org:50002;Japan;JP;CnCNet Japan;0;4;250;1;0;0;3;0\r\n";
	std::vector<CnCNetTunnelEntryType> const listed = CnCNet_Parse_Tunnel_List(list);
	Check(listed.size() == 3, "tunnel check: the fixture list has three tunnels");

	int lookups = 0;
	std::map<std::string, uint32_t> dns = {
		{"Relay.Example.org", Address_Of("203.0.113.9")},
		{"mirror.example.net", Address_Of("149.28.164.124")},
		{"evil.example.net", Address_Of("198.51.100.66")},
	};
	CnCNetResolveFunction const resolve = [&](std::string const & name) -> std::optional<uint32_t> {
		++lookups;
		auto const found = dns.find(name);
		return(found == dns.end() ? std::nullopt : std::optional<uint32_t>(found->second));
	};

	CnCNetTunnelCheckType check = CnCNet_Check_Tunnel(listed, "51.75.126.186", 50001, resolve);
	Check(check.Result == CnCNetTunnelListing::LISTED && check.Address == "51.75.126.186" && lookups == 0,
		"tunnel check: a listed address and port is accepted without a lookup");
	check = CnCNet_Check_Tunnel(listed, "198.51.100.7", 50001, resolve);
	Check(check.Result == CnCNetTunnelListing::NOT_LISTED, "tunnel check: an address that is not listed is refused");
	check = CnCNet_Check_Tunnel(listed, "51.75.126.186", 50009, resolve);
	Check(check.Result == CnCNetTunnelListing::NOT_LISTED, "tunnel check: an unlisted port on a listed address is refused");
	check = CnCNet_Check_Tunnel(listed, "51.75.126.186", 50002, resolve);
	Check(check.Result == CnCNetTunnelListing::NOT_LISTED, "tunnel check: another listed tunnel's port on this address is refused");
	check = CnCNet_Check_Tunnel({}, "51.75.126.186", 50001, resolve);
	Check(check.Result == CnCNetTunnelListing::NO_LIST, "tunnel check: no list refuses even an address that would have been listed");

	lookups = 0;
	check = CnCNet_Check_Tunnel(listed, "relay.example.ORG", 50002, resolve);
	Check(check.Result == CnCNetTunnelListing::LISTED && lookups == 0, "tunnel check: a listed host name matches without regard to case and without a lookup");
	check = CnCNet_Check_Tunnel(listed, "mirror.example.net", 50001, resolve);
	Check(check.Result == CnCNetTunnelListing::LISTED && check.Address == "149.28.164.124",
		"tunnel check: a host name that resolves to a listed address and port is accepted, and gives that address");
	check = CnCNet_Check_Tunnel(listed, "mirror.example.net", 50003, resolve);
	Check(check.Result == CnCNetTunnelListing::NOT_LISTED, "tunnel check: a host name that resolves to a listed address on an unlisted port is refused");
	check = CnCNet_Check_Tunnel(listed, "evil.example.net", 50001, resolve);
	Check(check.Result == CnCNetTunnelListing::NOT_LISTED && check.Address == "198.51.100.66",
		"tunnel check: a host name that resolves to an unlisted address is refused");
	check = CnCNet_Check_Tunnel(listed, "nowhere.example.net", 50001, resolve);
	Check(check.Result == CnCNetTunnelListing::UNRESOLVED, "tunnel check: a host name that does not resolve is refused");
	check = CnCNet_Check_Tunnel(listed, "203.0.113.9", 50002, resolve);
	Check(check.Result == CnCNetTunnelListing::LISTED, "tunnel check: an address matches a listed host name that resolves to it");
	check = CnCNet_Check_Tunnel(listed, "mirror.example.net", 50001, CnCNetResolveFunction());
	Check(check.Result == CnCNetTunnelListing::UNRESOLVED, "tunnel check: a host name is refused when nothing can look it up");
	check = CnCNet_Check_Tunnel(listed, "127.0.0.1", 50001, resolve);
	Check(check.Result == CnCNetTunnelListing::NOT_LISTED, "tunnel check: a loopback address is not on the list");

	Check(CnCNet_Is_Local_Relay("127.0.0.1:50000", "127.0.0.1", 50000) && CnCNet_Is_Local_Relay("localhost:50000", "LOCALHOST", 50000),
		"local relay: the loopback relay the settings name is accepted");
	Check(!CnCNet_Is_Local_Relay("127.0.0.1:50000", "127.0.0.1", 50001) && !CnCNet_Is_Local_Relay("127.0.0.1:50000", "198.51.100.7", 50000)
		&& !CnCNet_Is_Local_Relay("127.0.0.1:50000", "localhost", 50000),
		"local relay: another port, another address or another spelling is not");
	Check(!CnCNet_Is_Local_Relay("", "127.0.0.1", 50000) && !CnCNet_Is_Local_Relay("198.51.100.7:50000", "198.51.100.7", 50000)
		&& !CnCNet_Is_Local_Relay("51.75.126.186:50001", "51.75.126.186", 50001) && !CnCNet_Is_Local_Relay("127.0.0.1", "127.0.0.1", 50000),
		"local relay: without a loopback relay in the settings nothing is accepted, and a relay on another machine never is");

	std::optional<uint32_t> const own = CnCNet_Resolve_IPv4("127.0.0.1", 5000);
	Check(own.has_value() && *own == Address_Of("127.0.0.1"), "resolve: an address written as numbers resolves to itself without network access");
}


bool Has(std::string const & text, std::string const & part)
{
	return(text.find(part) != std::string::npos);
}


void Test_Spawn(void)
{
	// The rules' ceilings for a match with the default rules.
	CnCNetRuleLimitsType const rules{10000, 10};
	CnCNetRoomPlayerType host;
	host.Name = "Host";
	host.Side = 2;
	host.Color = 0;
	host.Host = true;
	CnCNetRoomPlayerType guest;
	guest.Name = "guest";
	guest.Start = 3;
	std::mt19937 random(12345);
	CnCNetMatchType const match = CnCNet_Settle_Match({host, guest}, {0, 1, 2}, 8, {0, 1, 2, 3}, "127.0.0.1", 50000, random);

	Check(match.Seats.size() == 2 && match.Seats[0].Name == "Host", "spawn: seats keep the room order");
	Check(match.Seats.size() == 2 && match.Seats[0].Side == 2 && match.Seats[1].Side >= 0 && match.Seats[1].Side <= 2, "spawn: random side drawn from the list");
	Check(match.Seats.size() == 2 && match.Seats[1].Color == 1, "spawn: random colour is the first free one");
	Check(match.Seats.size() == 2 && match.Seats[1].Start == 3 && match.Seats[0].Start >= 0 && match.Seats[0].Start < 3, "spawn: random start avoids a taken one");
	Check(match.Seats.size() == 2 && match.Seats[0].TunnelId != match.Seats[1].TunnelId
		&& match.Seats[0].TunnelId >= 1 && match.Seats[0].TunnelId <= 65535 && match.Seats[1].TunnelId >= 1 && match.Seats[1].TunnelId <= 65535,
		"spawn: tunnel numbers distinct and in range");

	CnCNetMatchType read;
	Check(CnCNet_Read_Match(CnCNet_Match_Info(match), read), "spawn: start info reads back");
	Check(read.Seed == match.Seed && read.TunnelHost == "127.0.0.1" && read.TunnelPort == 50000 && read.Seats.size() == 2
		&& read.Seats[1].Name == "guest" && read.Seats[1].Color == 1 && read.Seats[1].TunnelId == match.Seats[1].TunnelId,
		"spawn: start info round trip");

	std::map<std::string, std::string> info = CnCNet_Match_Info(match);
	info.erase("Ids");
	Check(!CnCNet_Read_Match(info, read), "spawn: start info without ids refused");
	info = CnCNet_Match_Info(match);
	info["Sides"] = "1";
	Check(!CnCNet_Read_Match(info, read), "spawn: start info with short seat list refused");
	info = CnCNet_Match_Info(match);
	info["Ids"] = "0,5";
	Check(!CnCNet_Read_Match(info, read), "spawn: start info with tunnel number 0 refused");

	CnCNetMatchType teams = match;
	teams.Seats[0].Team = 1;
	teams.Seats[1].Team = 1;
	std::map<std::string, std::string> const options = {{"Map", "lake.map"}, {"Credits", "5000"}, {"Crates", "1"}, {"Bases", "0"}};
	std::string const ini = CnCNet_Spawn_Ini(teams, options, "GUEST", 40000, rules);
	std::string const host_port = "Port=" + std::to_string(match.Seats[0].TunnelId) + "\n";
	Check(Has(ini, "[Settings]\nName=guest\n") && Has(ini, "Host=no\n") && Has(ini, "Scenario=lake.map\n"), "spawn: settings name the player and map");
	Check(Has(ini, "Port=" + std::to_string(match.Seats[1].TunnelId) + "\n"), "spawn: own tunnel number is the settings port");
	Check(Has(ini, "Credits=5000\n") && Has(ini, "Crates=yes\n") && Has(ini, "Bases=no\n") && Has(ini, "ShortGame=no\n"), "spawn: options written with defaults");
	Check(Has(ini, "[Other1]\nName=Host\nSide=2\nColor=0\n") && Has(ini, "Ip=0.0.0.0\n" + host_port), "spawn: other player reached through the tunnel");
	Check(Has(ini, "[Tunnel]\nIp=127.0.0.1\nPort=40000\n"), "spawn: tunnel section names the local bridge");
	Check(Has(ini, "SuperWeapons=yes\n") && Has(ini, "BuildOffAlly=no\n"), "spawn: a room without the two switches writes the defaults");
	std::string const switched = CnCNet_Spawn_Ini(teams, {{"Map", "lake.map"}, {"SuperWeapons", "0"}, {"BuildOffAlly", "1"}}, "GUEST", 40000, rules);
	Check(Has(ini, "ComputerAI=Classic\n") && Has(CnCNet_Spawn_Ini(teams, {{"ComputerAI", "9"}}, "GUEST", 40000, rules), "ComputerAI=Classic\n"),
		"spawn: a room without the Computer AI option, or with one this build does not know, plays Classic");
	Check(Has(CnCNet_Spawn_Ini(teams, {{"ComputerAI", "0/-1/1"}}, "GUEST", 40000, rules),
		"[HouseComputerAI]\nMulti" + std::to_string(match.Seats.size() + 2) + "=Improved\n"), "spawn: a seat's own Computer AI is written at its file position");
	std::string const styled = CnCNet_Spawn_Ini(teams, {{"ComputerAI", "2/-1:3/-1/-1:-1"}}, "GUEST", 40000, rules);
	Check(Has(styled, "[HouseComputerStyle]\nMulti" + std::to_string(match.Seats.size() + 1) + "=Raider\nMulti" + std::to_string(match.Seats.size() + 3) + "=Random\n")
		&& !Has(styled, "[HouseComputerAI]"), "spawn: a seat's playing style is written at its file position");
	Check(Has(CnCNet_Spawn_Ini(teams, {{"ComputerAI", "1"}}, "GUEST", 40000, rules), "ComputerAI=Improved\n"), "spawn: the Improved Computer AI reaches the launch file");
	Check(Has(switched, "SuperWeapons=no\n") && Has(switched, "BuildOffAlly=yes\n"), "spawn: the two switches reach the launch file");
	Check(Has(ini, "[SpawnLocations]\nMulti1=" + std::to_string(match.Seats[0].Start) + "\nMulti2=3\n"), "spawn: starts in colour order");
	Check(Has(ini, "[Multi1_Alliances]\nHouseAllyOne=1\n") && Has(ini, "[Multi2_Alliances]\nHouseAllyOne=0\n"), "spawn: team mates allied by sorted seat");
	Check(!Has(CnCNet_Spawn_Ini(match, options, "Guest", 40000, rules), "_Alliances"), "spawn: no alliances without teams");
	Check(Has(ini, "TimingPolicy=Adaptive\n"), "spawn: adaptive timing by default");
	Check(!Has(ini, "AutoSave"), "spawn: a room without timed saves writes no interval");
	std::map<std::string, std::string> saving = options;
	saving[CNCNET_OPTION_AUTOSAVE] = "36000";
	Check(Has(CnCNet_Spawn_Ini(match, saving, "Guest", 40000, rules), "AutoSaveInterval=36000\nAutoSaveKeep=5\n"), "spawn: every player saves at the host's interval");
	saving[CNCNET_OPTION_AUTOSAVE] = "3";
	Check(!Has(CnCNet_Spawn_Ini(match, saving, "Guest", 40000, rules), "AutoSave"), "spawn: an interval no host sends is dropped");
	Check(Has(CnCNet_Spawn_Ini(match, options, "Guest", 40000, rules, false), "TimingPolicy=Gamemd\n"), "spawn: gamemd timing when asked");
	Check(Has(CnCNet_Spawn_Ini(match, options, "Host", 40000, rules), "Host=yes\n"), "spawn: the first seat hosts");
	Check(Has(ini, "FrameSendRate=7\nProtocol=2\n") && !Has(ini, "HostTiming") && !Has(ini, "MaxAhead"), "spawn: no network choice writes the client's defaults");

	// A declared lobby's launch keys replace the room's own values of the same keys, and its choice is the match's [LobbyChoice].
	CnCNetLobbyLaunchType lobby;
	lobby.Keys = {{"credits", "30000"}, {"NoGarrisons", "True"}, {"UIGameMode", "Unholy Alliance"}};
	lobby.Mode = "Unholy Alliance";
	lobby.Values = {{"chkCrates", 1}, {"cmbCredits", 2}};
	std::string const lobby_ini = CnCNet_Spawn_Ini(match, options, "Guest", 40000, rules, true, lobby);
	Check(Has(lobby_ini, "Credits=30000\n") && !Has(lobby_ini, "Credits=5000\n") && !Has(lobby_ini, "credits=30000"), "spawn: a lobby key replaces the room's value of the same key, whatever its case");
	Check(Has(lobby_ini, "NoGarrisons=True\n") && Has(lobby_ini, "UIGameMode=Unholy Alliance\n") && !Has(lobby_ini, "UIGameMode=Standard"),
		"spawn: a lobby key the room lacks is added to the settings, and the game mode's name replaces Standard");
	Check(lobby_ini.find("NoGarrisons=True\n") < lobby_ini.find("[Other1]"), "spawn: the lobby's keys stay in the settings section");
	Check(Has(lobby_ini, "[LobbyChoice]\nMode=Unholy Alliance\nchkCrates=1\ncmbCredits=2\n"), "spawn: the lobby's choice is written as [LobbyChoice]");
	Check(!Has(ini, "LobbyChoice"), "spawn: no lobby, no [LobbyChoice]");

	// The computer players' own choices: a random person avoids their colors and starts, and the launch file seats them after the people.
	ComputerSeatType first;
	first.Level = 2;
	first.Country = 1;
	first.Color = 1;
	first.Team = 1;
	first.Start = 0;
	ComputerSeatType second;
	second.Level = 0;
	std::map<std::string, std::string> const seating = {{CNCNET_OPTION_COMPUTER_SEATS, Computer_Seats_Text({first, second})}, {CNCNET_OPTION_AI_PLAYERS, "2"}};
	CnCNetMatchType const mixed = CnCNet_Settle_Match({host, guest}, {0, 1, 2}, 8, {0, 1, 2, 3}, "127.0.0.1", 50000, random, {}, CnCNet_Computer_Seats(seating));
	Check(mixed.Seats[1].Color != 1 && mixed.Seats[0].Start != 0, "spawn: nobody draws the color or the start a computer player has");
	CnCNetLobbyLaunchType computers;
	computers.Computers = {first, second};
	teams.Seats[0].Team = 0;
	std::string const mixed_ini = CnCNet_Spawn_Ini(teams, seating, "Guest", 40000, rules, true, computers);
	Check(Has(mixed_ini, "ComputerAINames=yes\n"), "spawn: the launch file names the computer players after their AI");
	Check(Has(mixed_ini, "[HouseCountries]\nMulti3=1\n") && Has(mixed_ini, "[HouseColors]\nMulti3=1\n") && Has(mixed_ini, "[HouseHandicaps]\nMulti3=0\nMulti4=2\n"),
		"spawn: a computer player's country, color and level are written at its place");
	Check(Has(mixed_ini, "[Multi2_Alliances]\nHouseAllyOne=2\n") && Has(mixed_ini, "[Multi3_Alliances]\nHouseAllyOne=1\n") && !Has(mixed_ini, "[Multi1_Alliances]"),
		"spawn: a person and a computer player of one team are allied");

	std::map<std::string, std::string> chosen = options;
	chosen["FrameSendRate"] = "6";
	chosen["MaxAhead"] = "40";
	chosen["Protocol"] = "0";
	std::string const chosen_ini = CnCNet_Spawn_Ini(match, chosen, "Guest", 40000, rules);
	Check(Has(chosen_ini, "HostTiming=yes\nFrameSendRate=6\nMaxAhead=40\nProtocol=0\n"), "spawn: the host's network choices are written literally");
	Check(Has(chosen_ini, "TimingPolicy=Gamemd\n"), "spawn: a network choice plays gamemd's timing even when adaptive was asked");
	chosen.erase("FrameSendRate");
	chosen.erase("Protocol");
	Check(Has(CnCNet_Spawn_Ini(match, chosen, "Guest", 40000, rules), "HostTiming=yes\nMaxAhead=40\nProtocol=2\n"), "spawn: a look-ahead alone leaves the send period out");
	Check(!Has(chosen_ini, "MeasuredMaxAhead") && !Has(CnCNet_Spawn_Ini(match, chosen, "Guest", 40000, rules), "MeasuredMaxAhead"),
		"spawn: a chosen look-ahead or protocol 0 keeps gamemd's look-ahead");
	Check(!Has(ini, "MeasuredMaxAhead") && !Has(ini, "StartRoundTrip"), "spawn: no choice leaves the look-ahead to the timing policy");
	std::map<std::string, std::string> period_only = options;
	period_only["FrameSendRate"] = "3";
	std::string const period_ini = CnCNet_Spawn_Ini(match, period_only, "Guest", 40000, rules);
	Check(Has(period_ini, "HostTiming=yes\nFrameSendRate=3\nProtocol=2\nMeasuredMaxAhead=yes\nTimingPolicy=Gamemd\n"),
		"spawn: a send period alone sets the measured look-ahead");
	CnCNetMatchType pinged = match;
	pinged.RoundTripMS = 80;
	CnCNetMatchType pinged_read;
	Check(CnCNet_Read_Match(CnCNet_Match_Info(pinged), pinged_read) && pinged_read.RoundTripMS == 80, "spawn: the round-trip estimate reads back");
	Check(CnCNet_Match_Info(match).count("Ping") == 0 && read.RoundTripMS == 0, "spawn: no estimate sends no key");
	std::map<std::string, std::string> far_info = CnCNet_Match_Info(pinged);
	far_info["Ping"] = "99999";
	Check(CnCNet_Read_Match(far_info, pinged_read) && pinged_read.RoundTripMS == 0, "spawn: an estimate out of range is none");
	Check(Has(CnCNet_Spawn_Ini(pinged, period_only, "Guest", 40000, rules), "MeasuredMaxAhead=yes\nStartRoundTrip=80\n")
		&& Has(CnCNet_Spawn_Ini(pinged, period_only, "Host", 40000, rules), "MeasuredMaxAhead=yes\nStartRoundTrip=80\n"),
		"spawn: every machine writes the host's estimate");
	Check(!Has(CnCNet_Spawn_Ini(pinged, options, "Guest", 40000, rules), "StartRoundTrip"), "spawn: the estimate needs the measured look-ahead");
	std::map<std::string, std::string> bad = options;
	bad["FrameSendRate"] = "99";
	bad["MaxAhead"] = "2";
	bad["Protocol"] = "1";
	Check(Has(CnCNet_Spawn_Ini(match, bad, "Guest", 40000, rules), "FrameSendRate=7\nProtocol=2\n"), "spawn: network choices out of range are no choice");
	NetTiming::HostNetworkOptions round_trip;
	round_trip.Timing.FrameSendRate = 3;
	round_trip.Timing.MaxAhead = 24;
	round_trip.Protocol = 0;
	Check(CnCNet_Network_Options(CnCNet_Network_Option_Values(round_trip)) == round_trip, "spawn: network choices survive the room options");
	Check(CnCNet_Network_Option_Values(NetTiming::HostNetworkOptions()).empty(), "spawn: the defaults add no room options");
	Check(CnCNet_Spawn_Ini(match, options, "Stranger", 40000, rules).empty(), "spawn: no file for a player not in the match");

	std::map<std::string, std::string> const hostile = {{"Map", "x.map\nLoadSaveGame=yes\r\n[GlobalFlags]"}, {"MapName", "a\r\nSyncLog=yes"},
		{"Credits", "5000\nBindAddress=1.2.3.4"}, {"GameSpeed", std::string("2\0\nCampaignID=1", 15)}, {"Extra", "1"}};
	std::string const clean_ini = CnCNet_Spawn_Ini(match, hostile, "guest", 40000, rules);
	std::set<std::string> keys;
	std::size_t line_start = 0;
	bool lines_ok = true;
	while (line_start < clean_ini.size()) {
		std::size_t const end = clean_ini.find('\n', line_start);
		std::string const row = clean_ini.substr(line_start, end - line_start);
		line_start = end + 1;
		if (!row.empty() && row[0] != '[') {
			keys.insert(row.substr(0, row.find('=')));
		}
		lines_ok = lines_ok && row.find('\r') == std::string::npos && row.find('\0') == std::string::npos;
	}
	Check(lines_ok && keys.count("LoadSaveGame") == 0 && keys.count("SyncLog") == 0 && keys.count("BindAddress") == 0 && keys.count("CampaignID") == 0
		&& keys.count("Extra") == 0 && !Has(clean_ini, "\n[GlobalFlags]"), "spawn: values from a peer cannot add a line, a key or a section");
	Check(Has(clean_ini, "Credits=10000\n") && Has(clean_ini, "GameSpeed=0\n"),
		"spawn: a numeric option with text after the number is no choice, as on the lobby screen");
	std::map<std::string, std::string> const out_of_range = {{"Credits", "-50000"}, {"UnitCount", "9999"}, {"TechLevel", "0"},
		{"GameSpeed", "99"}, {"AIPlayers", "-3"}, {"AIDifficulty", "7"}};
	Check(Has(CnCNet_Spawn_Ini(match, out_of_range, "guest", 40000, rules), "Credits=2500\nUnitCount=10\nTechLevel=1\nGameSpeed=6\nAIPlayers=0\nAIDifficulty=2\n"),
		"spawn: numeric options are held to the lobby's ranges");
	std::map<std::string, std::string> const past_rules = {{"Credits", "99999"}, {"TechLevel", "11"}};
	Check(Has(CnCNet_Spawn_Ini(match, past_rules, "guest", 40000, CnCNetRuleLimitsType{5000, 8}), "Credits=5000\n")
		&& Has(CnCNet_Spawn_Ini(match, past_rules, "guest", 40000, CnCNetRuleLimitsType{5000, 8}), "TechLevel=8\n")
		&& Has(CnCNet_Spawn_Ini(match, past_rules, "guest", 40000, rules), "Credits=10000\nUnitCount=10\nTechLevel=10\n"),
		"spawn: credits and tech level stop at the rules' ceilings");
	Check(Has(CnCNet_Spawn_Ini(match, {{"Credits", "-1"}}, "guest", 40000, CnCNetRuleLimitsType{1000, 8}), "Credits=2500\n"),
		"spawn: credits below the lobby minimum are held to it even when the rules allow less");

	std::map<std::string, std::string> bad_info = CnCNet_Match_Info(match);
	bad_info["Names"] = "Host,gu\nest";
	Check(!CnCNet_Read_Match(bad_info, read), "spawn: a seat name with a line break is refused");
	bad_info["Names"] = "Host," + std::string(CNCNET_MAX_SEAT_NAME, 'g');
	Check(CnCNet_Read_Match(bad_info, read), "spawn: a seat name of the longest length the game keeps is read");
	bad_info["Names"] = "Host," + std::string(CNCNET_MAX_SEAT_NAME + 1, 'g');
	Check(!CnCNet_Read_Match(bad_info, read), "spawn: a longer seat name is refused");

	CnCNetRoomPlayerType watcher;
	watcher.Name = "Watcher";
	watcher.Side = CNCNET_SPECTATOR_SIDE;
	watcher.Team = 2;
	CnCNetMatchType const watched = CnCNet_Settle_Match({host, guest, watcher}, {0, 1, 2}, 8, {0, 1, 2, 3}, "127.0.0.1", 50000, random);
	Check(watched.Seats.size() == 3 && watched.Seats[2].Side == CNCNET_SPECTATOR_SIDE && watched.Seats[2].Start == -1 && watched.Seats[2].Team == -1,
		"spawn: a spectator keeps no start and no team");
	std::string const watcher_ini = CnCNet_Spawn_Ini(watched, options, "Watcher", 40000, rules);
	Check(Has(watcher_ini, "Side=0\nColor=" + std::to_string(watched.Seats[2].Color) + "\nIsSpectator=yes\n"), "spawn: a spectator's own seat watches");
	Check(Has(CnCNet_Spawn_Ini(watched, options, "Host", 40000, rules), "Name=Watcher\nSide=0\n"), "spawn: other machines see the spectator's seat");

	// A room of eight seats holds up to sixteen people, and the game refuses a match where two people share a colour.
	for (int playing : {8, 7}) {
		for (int watching = 1; playing + watching <= MAX_ROOM_PEOPLE; watching += 7) {
			std::vector<CnCNetRoomPlayerType> people;
			for (int index = 0; index < playing + watching; ++index) {
				CnCNetRoomPlayerType person;
				person.Name = "P" + std::to_string(index);
				person.Side = index < playing ? 0 : CNCNET_SPECTATOR_SIDE;
				person.Color = index < playing ? index : -1;
				people.push_back(person);
			}
			CnCNetMatchType const full = CnCNet_Settle_Match(people, {0, 1, 2}, 8, {0, 1, 2, 3, 4, 5, 6, 7}, "127.0.0.1", 50000, random);
			std::set<int> colors;
			for (CnCNetMatchSeatType const & seat : full.Seats) {
				colors.insert(seat.Color);
			}
			std::string const what = "spawn: " + std::to_string(playing) + " players and " + std::to_string(watching) + " watchers each have a colour of their own";
			Check(colors.size() == people.size() && *colors.begin() >= 0 && *colors.rbegin() < 16, what.c_str());
		}
	}
}


void Test_Tunnel_Envelope(void)
{
	uint8_t const payload[] = {'a', 'b'};
	std::vector<uint8_t> const envelope = CnCNetTunnelBridgeClass::Wrap(0x01020304, 5, payload, sizeof(payload));
	std::vector<uint8_t> const expected = {4, 3, 2, 1, 5, 0, 0, 0, 'a', 'b'};
	Check(envelope == expected, "tunnel: envelope is two little-endian ids then the datagram");

	uint8_t const packet[] = {0x00, 0x07, 0x12, 0x34, 0xFF};
	std::optional<uint32_t> const peer = CnCNetTunnelBridgeClass::Receiver(packet, sizeof(packet), {9, 0x1234});
	Check(peer.has_value() && *peer == 0x1234, "tunnel: receiver read from the game header");
	Check(!CnCNetTunnelBridgeClass::Receiver(packet, sizeof(packet), {9}).has_value(), "tunnel: unknown receiver dropped");
	Check(!CnCNetTunnelBridgeClass::Receiver(packet, 3, {0x1234}).has_value(), "tunnel: short datagram dropped");
}


#if defined(_WIN32)
using TestSocket = SOCKET;
void Close_Test_Socket(TestSocket handle) { closesocket(handle); }
#else
using TestSocket = int;
void Close_Test_Socket(TestSocket handle) { close(handle); }
#endif


TestSocket Loopback_Socket(uint16_t & port)
{
	TestSocket handle = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
	sockaddr_in address{};
	address.sin_family = AF_INET;
	address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	bind(handle, reinterpret_cast<sockaddr *>(&address), sizeof(address));
#if defined(_WIN32)
	int length = sizeof(address);
#else
	socklen_t length = sizeof(address);
#endif
	getsockname(handle, reinterpret_cast<sockaddr *>(&address), &length);
	port = ntohs(address.sin_port);
	return(handle);
}


void Send_To(TestSocket handle, sockaddr_in const & to, std::vector<uint8_t> const & data)
{
	sendto(handle, reinterpret_cast<char const *>(data.data()), static_cast<int>(data.size()), 0, reinterpret_cast<sockaddr const *>(&to), sizeof(to));
}


sockaddr_in Loopback(uint16_t port)
{
	sockaddr_in address{};
	address.sin_family = AF_INET;
	address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	address.sin_port = htons(port);
	return(address);
}


// The next datagram within wait_ms, or nothing.
std::optional<std::vector<uint8_t>> Receive(TestSocket handle, int wait_ms, sockaddr_in * from = nullptr)
{
	fd_set readable;
	FD_ZERO(&readable);
	FD_SET(handle, &readable);
	timeval wait{wait_ms / 1000, (wait_ms % 1000) * 1000};
	if (select(static_cast<int>(handle) + 1, &readable, nullptr, nullptr, &wait) <= 0) {
		return(std::nullopt);
	}
	uint8_t buffer[2048];
	sockaddr_in sender{};
#if defined(_WIN32)
	int length = sizeof(sender);
#else
	socklen_t length = sizeof(sender);
#endif
	int const read = recvfrom(handle, reinterpret_cast<char *>(buffer), sizeof(buffer), 0, reinterpret_cast<sockaddr *>(&sender), &length);
	if (read < 0) {
		return(std::nullopt);
	}
	if (from != nullptr) {
		*from = sender;
	}
	return(std::vector<uint8_t>(buffer, buffer + read));
}


void Test_Tunnel_Bridge(void)
{
#if defined(_WIN32)
	WSADATA data;
	WSAStartup(MAKEWORD(2, 2), &data);
#endif
	uint16_t relay_port = 0;
	uint16_t game_port = 0;
	uint16_t stranger_port = 0;
	TestSocket const relay = Loopback_Socket(relay_port);
	TestSocket const game = Loopback_Socket(game_port);
	TestSocket const stranger = Loopback_Socket(stranger_port);

	CnCNetTunnelBridgeClass bridge;
	std::string error;
	bool const started = bridge.Start("127.0.0.1", relay_port, 7, {9}, error);
	Check(started && bridge.Game_Port() != 0, "bridge: starts on a loopback port");

	if (started) {
		Send_To(game, Loopback(bridge.Game_Port()), {0, 7, 0, 9, 'x'});
		sockaddr_in bridge_relay{};
		std::optional<std::vector<uint8_t>> const wrapped = Receive(relay, 2000, &bridge_relay);
		std::vector<uint8_t> const expected = {7, 0, 0, 0, 9, 0, 0, 0, 0, 7, 0, 9, 'x'};
		Check(wrapped.has_value() && *wrapped == expected, "bridge: game datagram reaches the relay wrapped");

		Send_To(game, Loopback(bridge.Game_Port()), {0, 7, 0, 8, 'y'});
		Check(!Receive(relay, 300).has_value(), "bridge: datagram for an unknown player not sent");

		if (wrapped.has_value()) {
			Send_To(stranger, bridge_relay, {9, 0, 0, 0, 7, 0, 0, 0, 'n', 'o'});
			Check(!Receive(game, 300).has_value(), "bridge: datagram from another address ignored");
			Send_To(relay, bridge_relay, {9, 0, 0, 0, 7, 0, 0, 0, 'h', 'i'});
			std::optional<std::vector<uint8_t>> const unwrapped = Receive(game, 2000);
			Check(unwrapped.has_value() && *unwrapped == std::vector<uint8_t>{'h', 'i'}, "bridge: relay datagram reaches the game unwrapped");
		}
		bridge.Stop();
		Check(bridge.Sent() == 1 && bridge.Received() == 1 && !bridge.Is_Running(), "bridge: counts and stops");

		std::string named_error;
		bool const named = bridge.Start("localhost", relay_port, 7, {9}, named_error);
		Check(named && !bridge.Relay_Failed(), "bridge: a relay named by a host name starts without waiting for the lookup");
		for (int wait = 0; named && wait < 100 && !bridge.Relay_Resolved() && !bridge.Relay_Failed(); ++wait) {
			std::this_thread::sleep_for(std::chrono::milliseconds(50));
		}
		Check(bridge.Relay_Resolved() && !bridge.Relay_Failed(), "bridge: the host name is resolved by the bridge");
		if (named && bridge.Relay_Resolved()) {
			Send_To(game, Loopback(bridge.Game_Port()), {0, 7, 0, 9, 'z'});
			std::optional<std::vector<uint8_t>> const wrapped_by_name = Receive(relay, 2000);
			Check(wrapped_by_name.has_value(), "bridge: a datagram reaches a relay that was named");
		}
		bridge.Stop();
	}

	Close_Test_Socket(relay);
	Close_Test_Socket(game);
	Close_Test_Socket(stranger);
#if defined(_WIN32)
	WSACleanup();
#endif
}

}

// 8 players with the longest nicks the lobby allows, as the line limit is meant for.
CnCNetRoomClass Full_Host(std::vector<std::string> & names, bool ready)
{
	std::string const build = Build_Id("a48ea63", false, "x64", 0x20000);
	CnCNetRoomClass host = CnCNetRoomClass::Host(Room_Config(names[0], build), {{"Map", "Lake"}}, 0);
	host.Apply(Room_Event(IRCEventKind::JOINED, names[0], ROOM), 0);
	for (std::size_t index = 1; index < names.size(); ++index) {
		host.Apply(Room_Event(IRCEventKind::JOINED, names[index], ROOM), 100);
		host.Apply(Room_Event(IRCEventKind::CTCP, names[index], ROOM, "OYRHELLO", "1;" + build), 110);
		if (ready) {
			host.Apply(Room_Event(IRCEventKind::CTCP, names[index], ROOM, "OYRREADY", "1"), 120);
		}
	}
	return(host);
}


std::vector<std::string> Long_Names(std::size_t count, std::size_t length)
{
	std::vector<std::string> names;
	for (std::size_t index = 0; index < count; ++index) {
		std::string name = "P" + std::to_string(index);
		name.resize(length, 'x');
		names.push_back(name);
	}
	return(names);
}


bool Sent_Command(std::vector<CnCNetRoomSendType> const & sent, std::string const & command)
{
	return(Sent(sent, CnCNetRoomSendKind::CTCP, command));
}


void Test_Room_Line_Limit(void)
{
	std::vector<int> const sides{0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
	std::vector<std::string> names = Long_Names(8, 15);
	CnCNetRoomClass host = Full_Host(names, true);
	std::vector<CnCNetRoomSendType> sent = host.Take_Outgoing();
	Check(host.Players().size() == 8 && Sent_Command(sent, "OYRPLAYERS") && host.Take_Problem().empty(),
		"line limit: eight players with 15-character nicks list fit in one line");
	std::mt19937 random(7);
	CnCNetMatchType const match = CnCNet_Settle_Match(host.Players(), sides, 8, {0, 1, 2, 3, 4, 5, 6, 7}, "tunnel-eu.cncnet.example", 50001, random);
	std::map<std::string, std::string> const info = CnCNet_Match_Info(match);
	Check(CnCNet_Room_Line_Length(ROOM, "OYRSTART", CnCNetRoomClass::Encode_Map(info)) <= CNCNET_ROOM_LINE_LIMIT,
		"line limit: eight players with 15-character nicks make a start line within the limit");
	Check(host.Can_Start() && host.Start(info) && Sent_Command(host.Take_Outgoing(), "OYRSTART") && host.Take_Problem().empty(),
		"line limit: that start is sent");

	// Nicks of 30 characters push both lines past the limit, so the list and the start go out in pieces.
	std::vector<std::string> long_names = Long_Names(8, 30);
	CnCNetRoomClass crowded = Full_Host(long_names, true);
	sent = crowded.Take_Outgoing();
	Check(crowded.Players().size() == 8 && Sent_Command(sent, "OYRPLAYERP") && crowded.Take_Problem().empty(),
		"line limit: eight players with 30-character nicks are listed in pieces");
	CnCNetRoomConfigType config = Room_Config(long_names[3], Build_Id("a48ea63", false, "x64", 0x20000));
	config.HostNick = long_names[0];
	CnCNetRoomClass guest = CnCNetRoomClass::Guest(config, 0);
	guest.Apply(Room_Event(IRCEventKind::JOINED, long_names[3], ROOM), 0);
	auto const pass_on = [&](uint64_t now) {
		bool short_lines = true;
		for (CnCNetRoomSendType const & send : crowded.Take_Outgoing()) {
			short_lines = short_lines && CnCNet_Room_Line_Length(ROOM, send.Command, send.Text) <= CNCNET_ROOM_LINE_LIMIT;
			guest.Apply(Room_Event(IRCEventKind::CTCP, long_names[0], ROOM, send.Command, send.Text), now);
		}
		return(short_lines);
	};
	crowded.Set_Options({{"Map", "Lake"}});
	for (std::size_t index = 1; index < long_names.size(); ++index) {
		crowded.Apply(Room_Event(IRCEventKind::CTCP, long_names[index], ROOM, "OYRREADY", "1"), 210);
	}
	Check(pass_on(220) && guest.Status() == CnCNetRoomStatus::IN_ROOM && guest.Players().size() == 8 && guest.Players()[7].Name == long_names[7],
		"line limit: a guest puts the list together again");
	std::mt19937 random_long(7);
	CnCNetMatchType const long_match = CnCNet_Settle_Match(crowded.Players(), sides, 8, {0, 1, 2, 3, 4, 5, 6, 7}, "tunnel-eu.cncnet.example", 50001, random_long);
	std::map<std::string, std::string> const long_info = CnCNet_Match_Info(long_match);
	Check(CnCNet_Room_Line_Length(ROOM, "OYRSTART", CnCNetRoomClass::Encode_Map(long_info)) > CNCNET_ROOM_LINE_LIMIT
			&& crowded.Can_Start() && crowded.Start(long_info), "line limit: a start over the limit of one line goes ahead");
	Check(pass_on(230) && guest.Status() == CnCNetRoomStatus::STARTING && guest.Start_Info() == long_info,
		"line limit: the guest starts the same match");
}


// The options of a room with 14 computer players, each with a country, a color, a team and a start of its own.
void Test_Room_Many_Computers(void)
{
	CnCNetRoomClass host = CnCNetRoomClass::Host(Room_Config("Host", "b1"), {{"Map", "Lake"}}, 0);
	CnCNetRoomClass guest = CnCNetRoomClass::Guest(Room_Config("Guest", "b1"), 0);
	Seat_Guest(host, guest, true);

	std::map<std::string, std::string> options = {
		{"Map", "circuitboard.map"}, {"MapName", "(2-4) Circuit Board"}, {"MapSHA1", "0123456789abcdef0123456789abcdef01234567"},
		{"AIPlayers", "14"}, {"AIDifficulty", "1"}, {"FrameSendRate", "6"}, {"MaxAhead", "40"}, {"Protocol", "2"}};
	ComputerSeatListType seats(14);
	for (int seat = 0; seat < 14; seat++) {
		seats[seat] = ComputerSeatType{2, seat % 10, seat % 8, 3, seat % 8};
	}
	options[CNCNET_OPTION_COMPUTER_SEATS] = Computer_Seats_Text(seats);
	options["LobbyMode"] = "Tournament 2v2";
	options["LobbyValues"] = "1.1.2.0..3.1.2.0.0.1.2.0.1.0";
	for (char const * name : {"Bases", "Crates", "ShortGame", "Allies", "HarvTruce", "FogOfWar", "Bridges", "MultiEngineer", "MCVRedeploy", "Superweapons", "BuildOffAlly"}) {
		options[name] = "1";
	}
	Check(CnCNet_Room_Line_Length(ROOM, "OYROPTS", CnCNetRoomClass::Encode_Map(options)) > CNCNET_ROOM_LINE_LIMIT,
		"many computers: the options do not fit one line");
	host.Set_Options(options);
	std::vector<CnCNetRoomSendType> const sent = Deliver(host, "Host", {&guest}, 500);
	bool short_lines = true;
	for (CnCNetRoomSendType const & send : sent) {
		short_lines = short_lines && CnCNet_Room_Line_Length(ROOM, send.Command, send.Text) <= CNCNET_ROOM_LINE_LIMIT;
	}
	Check(short_lines && Sent_Command(sent, "OYROPTSP") && !Sent_Command(sent, "OYROPTS") && host.Take_Problem().empty(),
		"many computers: the options go out in pieces that each fit one line");
	Check(guest.Options() == options && !guest.Find_Player("Guest")->Ready, "many computers: the guest has all of them and accepts again");
	guest.Set_Ready(true);
	Deliver(guest, "Guest", {&host}, 510);
	Check(host.Can_Start(), "many computers: the host can start");
	options.erase(CNCNET_OPTION_COMPUTER_SEATS);
	host.Set_Options(options);
	Check(Sent_Command(Deliver(host, "Host", {&guest}, 520), "OYROPTS") && guest.Options() == options, "many computers: shorter options go out in one line again");
}


// An accept is for the options the guest had on its screen when it pressed the button.
void Test_Accept_Names_Options(void)
{
	CnCNetRoomClass host = CnCNetRoomClass::Host(Room_Config("Host", "b1"), {{"Map", "Lake"}}, 0);
	CnCNetRoomClass guest = CnCNetRoomClass::Guest(Room_Config("Guest", "b1"), 0);
	Seat_Guest(host, guest, false);

	// The host changes the options while the accept is on its way.
	guest.Set_Ready(true);
	host.Set_Options({{"Map", "Island"}});
	Deliver(guest, "Guest", {&host}, 500);
	Check(!host.Find_Player("Guest")->Ready && !host.Can_Start(), "accept: one for the old options does not count for the new ones");
	Deliver(host, "Host", {&guest}, 510);
	Check(!guest.Find_Player("Guest")->Ready && !guest.Ready_Asked(), "accept: the guest can press the button again");
	guest.Set_Ready(true);
	Deliver(guest, "Guest", {&host}, 520);
	Check(host.Can_Start(), "accept: one for the options in force counts");
	guest.Set_Ready(false);
	Deliver(guest, "Guest", {&host}, 530);
	Check(!host.Can_Start(), "accept: it can be taken back");

	// A guest on another build sends the number alone, and so does an older one.
	host.Apply(Room_Event(IRCEventKind::CTCP, "Guest", ROOM, "OYRREADY", "1"), 540);
	Check(host.Find_Player("Guest")->Ready, "accept: a number alone is read as before");
	CnCNetRoomClass strange_host = CnCNetRoomClass::Host(Room_Config("Host", "b1"), {{"Map", "Lake"}}, 0);
	CnCNetRoomClass other = CnCNetRoomClass::Guest(Room_Config("Guest", "b2"), 0);
	Seat_Guest(strange_host, other, false);
	other.Set_Ready(true);
	std::vector<CnCNetRoomSendType> const sent = other.Take_Outgoing();
	Check(sent.size() == 1 && sent[0].Text == "1", "accept: a host on another build gets the number alone");
}


void Test_Room_Options_Line_Limit(void)
{
	std::vector<std::string> names = Long_Names(2, 15);
	CnCNetRoomClass host = Full_Host(names, true);
	host.Take_Outgoing();
	host.Take_Problem();

	// The options of a room under a declared lobby: the map, the mode, the signature and a character per option.
	std::map<std::string, std::string> options = {
		{"Map", "circuitboard.map"}, {"MapName", "(2-4) Circuit Board"}, {"MapSHA1", "0123456789abcdef0123456789abcdef01234567"},
		{"AIPlayers", "2"}, {"AIDifficulty", "1"}, {"FrameSendRate", "6"}, {"MaxAhead", "40"}, {"Protocol", "2"},
		{"LobbyMode", "Tournament 2v2"}, {"LobbySig", "1a2b3c4d"}, {"LobbyValues", "1.1.2.0..3.1.2.0.0.1.2.0.1.0"}};
	host.Set_Options(options);
	Check(Sent_Command(host.Take_Outgoing(), "OYROPTS") && host.Take_Problem().empty(), "options line: a declared lobby's options fit in one line");

	options["MapName"] = std::string(400, 'x');
	host.Set_Options(options);
	Check(!Sent_Command(host.Take_Outgoing(), "OYROPTS") && host.Take_Problem().find("room options") != std::string::npos,
		"options line: options over the limit are not sent and the host is told");
	host.Set_Options(options);
	Check(host.Take_Problem().empty(), "options line: the host is told once");
	Check(host.Players().size() == 2 && !host.Can_Start() && !host.Start({{"Seed", "5"}}) && !Sent_Command(host.Take_Outgoing(), "OYRSTART")
			&& host.Take_Problem().find("too long") != std::string::npos,
		"options line: the host cannot start while the options are too long to send, and is told why");

	options["MapName"] = "Short";
	host.Set_Options(options);
	Check(Sent_Command(host.Take_Outgoing(), "OYROPTS"), "options line: options are sent again once they fit");
}


// A host whose room has opened and holds these players, each on the host's build, with the room widened to 16 seats.
CnCNetRoomClass Wide_Host(std::vector<std::string> const & names, std::string const & build, bool ready)
{
	CnCNetRoomClass host = CnCNetRoomClass::Host(Room_Config(names[0], build), {{"Map", "Lake"}}, 0);
	host.Apply(Room_Event(IRCEventKind::JOINED, names[0], ROOM), 0);
	CnCNetRoomLimitsType limits;
	limits.MaxPlayers = 16;
	limits.Colors = 16;
	limits.Starts = 16;
	host.Set_Limits(limits);
	for (std::size_t index = 1; index < names.size(); ++index) {
		host.Apply(Room_Event(IRCEventKind::JOINED, names[index], ROOM), 100);
		host.Apply(Room_Event(IRCEventKind::CTCP, names[index], ROOM, "OYRHELLO", "1;" + build), 110);
		if (ready) {
			host.Apply(Room_Event(IRCEventKind::CTCP, names[index], ROOM, "OYRREADY", "1"), 120);
		}
	}
	return(host);
}


// The pieces of the last roster the host queued, in the order they were queued, as the CTCP messages the guests get.
std::vector<CnCNetRoomSendType> Last_Roster(std::vector<CnCNetRoomSendType> const & sent, char const * command)
{
	std::vector<CnCNetRoomSendType> last;
	std::string set;
	for (CnCNetRoomSendType const & send : sent) {
		if (send.Kind == CnCNetRoomSendKind::CTCP && send.Command == command) {
			std::string const this_set = send.Text.substr(0, send.Text.find(';'));
			if (this_set != set) {
				set = this_set;
				last.clear();
			}
			last.push_back(send);
		}
	}
	return(last);
}


bool Sent_Mode(std::vector<CnCNetRoomSendType> const & sent, std::vector<std::string> const & modes)
{
	return(std::any_of(sent.begin(), sent.end(), [&](CnCNetRoomSendType const & send) { return(send.Kind == CnCNetRoomSendKind::MODE && send.Modes == modes); }));
}


// A guest's configuration in a room whose host has this nick.
CnCNetRoomConfigType Guest_Config(std::string const & nick, std::string const & host, std::string const & build)
{
	CnCNetRoomConfigType config = Room_Config(nick, build);
	config.HostNick = host;
	return(config);
}


// The teams and starts a game mode rules: Team Alliance gives everyone a team and spreads the people over two, Free For All takes them away.
void Test_Mode_Teams(void)
{
	std::string const build = "1234abcd";
	CnCNetRoomClass host = Wide_Host({"Host", "Guest"}, build, false);
	CnCNetRoomLimitsType limits;
	limits.MaxPlayers = 4;
	Check(host.Players()[0].Team == -1 && host.Players()[1].Team == -1, "mode teams: a room starts without teams");

	limits.Layout.Teams = LobbyTeamRule::REQUIRED;
	host.Set_Limits(limits);
	Check(host.Players()[0].Team == 0 && host.Players()[1].Team == 1, "mode teams: a mode that needs teams puts two people on two teams");

	limits.Layout.Teams = LobbyTeamRule::NONE;
	host.Set_Limits(limits);
	Check(host.Players()[0].Team == -1 && host.Players()[1].Team == -1, "mode teams: a mode without teams takes them away");

	limits.Layout = LobbyLayoutType();
	host.Set_Limits(limits);
	host.Request_Setup(-1, -1, 1, 2);
	Check(host.Players()[0].Start == 1 && host.Players()[0].Team == 2, "mode teams: an open mode takes the host's team and start");
	limits.Layout.NoTeams = true;
	limits.Layout.RandomStarts = true;
	host.Set_Limits(limits);
	Check(host.Players()[0].Start == -1 && host.Players()[0].Team == -1, "mode teams: a mod's mode without teams and with random starts takes both away");
	host.Request_Setup(-1, -1, 1, 2);
	Check(host.Players()[0].Start == -1 && host.Players()[0].Team == -1, "mode teams: and neither can be chosen again");
}


void Test_Wide_Room(void)
{
	std::string const build = Build_Id("a48ea63", false, "x64", 0x20000);

	// A room of eight or fewer sends the text it always has.
	std::vector<std::string> const few = Long_Names(8, 15);
	CnCNetRoomClass small = Full_Host(const_cast<std::vector<std::string> &>(few), true);
	std::vector<CnCNetRoomSendType> sent = small.Take_Outgoing();
	std::vector<CnCNetRoomSendType> roster = Last_Roster(sent, "OYRPLAYERS");
	Check(roster.size() == 1 && roster[0].Text == CnCNetRoomClass::Encode_Players(small.Players()) && roster[0].QueueKey == std::string("oyrplayers:") + ROOM + ":0",
		"wide room: eight players send one OYRPLAYERS line");
	std::string const small_key = roster.empty() ? std::string() : roster[0].QueueKey;
	Check(!Sent_Command(sent, "OYRPLAYERP") && !Sent_Command(sent, "OYRSTARTP"), "wide room: eight players send no pieces");
	std::vector<CnCNetRoomPlayerType> two(2);
	two[0].Name = "Host";
	two[0].Host = true;
	two[0].OpenYR = true;
	two[0].Build.Id = "b1";
	two[0].Color = 0;
	two[1].Name = "Gu,est";
	two[1].OpenYR = true;
	two[1].Build.Id = "b1";
	two[1].Color = 1;
	two[1].Ready = true;
	Check(CnCNetRoomClass::Encode_Players(two) == "Host,-1,0,-1,-1,HO,b1|Gu%2Cest,-1,1,-1,-1,RO,b1", "wide room: the roster row text is unchanged");
	std::mt19937 small_random(3);
	std::map<std::string, std::string> const small_info = CnCNet_Match_Info(CnCNet_Settle_Match(small.Players(), {0, 1, 2}, 8, {0, 1, 2, 3, 4, 5, 6, 7}, "t.example", 50000, small_random));
	Check(small.Start(small_info) && Sent_Command(small.Take_Outgoing(), "OYRSTART") && !Sent_Command(small.Take_Outgoing(), "OYRSTARTP"),
		"wide room: eight players start with one OYRSTART line");

	// The channel limit moves only when the seats pass eight.
	CnCNetRoomClass limits = CnCNetRoomClass::Host(Room_Config("Host", build), {{"Map", "Lake"}}, 0);
	limits.Apply(Room_Event(IRCEventKind::JOINED, "Host", ROOM), 0);
	limits.Take_Outgoing();
	CnCNetRoomLimitsType four;
	four.MaxPlayers = 4;
	limits.Set_Limits(four);
	Check(!Sent(limits.Take_Outgoing(), CnCNetRoomSendKind::MODE, std::string()), "wide room: fewer seats leave the channel limit alone");
	CnCNetRoomLimitsType twelve;
	twelve.MaxPlayers = 12;
	limits.Set_Limits(twelve);
	sent = limits.Take_Outgoing();
	Check(Sent_Mode(sent, {"+l", "12"}), "wide room: 12 seats raise the channel limit to 12");
	limits.Set_Limits(four);
	sent = limits.Take_Outgoing();
	Check(Sent_Mode(sent, {"+l", "8"}), "wide room: fewer seats again bring the channel limit back to eight");

	// Sixteen players with long nicks: the roster comes in pieces, each within the line limit.
	std::vector<std::string> const names = Long_Names(16, 15);
	CnCNetRoomClass host = Wide_Host(names, build, true);
	sent = host.Take_Outgoing();
	Check(host.Players().size() == 16, "wide room: 16 players on the host's build are seated");
	roster = Last_Roster(sent, "OYRPLAYERP");
	bool within = !roster.empty();
	for (CnCNetRoomSendType const & piece : roster) {
		within = within && CnCNet_Room_Line_Length(ROOM, piece.Command, piece.Text) <= CNCNET_ROOM_LINE_LIMIT;
	}
	// A list still waiting in the send queue is replaced by the line with the same key, so both forms have to share one. Without that,
	// a room that shrinks from nine players to eight and then sends the old pieces last leaves its guests with nine.
	Check(!roster.empty() && roster[0].QueueKey == small_key, "wide room: the single line and the first piece replace each other in the send queue");
	Check(roster.size() >= 2 && within && !Sent_Command(host.Take_Outgoing(), "OYRPLAYERS"), "wide room: 16 long nicks split into several lines within the limit");

	// A guest puts the roster together whatever order the pieces arrive in.
	CnCNetRoomClass guest = CnCNetRoomClass::Guest(Guest_Config(names[5], names[0], build), 0);
	guest.Apply(Room_Event(IRCEventKind::JOINED, names[5], ROOM), 0);
	for (auto it = roster.rbegin(); it != roster.rend(); ++it) {
		guest.Apply(Room_Event(IRCEventKind::CTCP, names[0], ROOM, it->Command, it->Text), 50);
	}
	Check(guest.Players().size() == 16 && CnCNetRoomClass::Encode_Players(guest.Players()) == CnCNetRoomClass::Encode_Players(host.Players()),
		"wide room: pieces that arrive in reverse order give the host's roster");

	// A set with a piece missing changes nothing, and a late piece of an older set is ignored.
	CnCNetRoomClass other = CnCNetRoomClass::Guest(Guest_Config(names[6], names[0], build), 0);
	other.Apply(Room_Event(IRCEventKind::JOINED, names[6], ROOM), 0);
	for (std::size_t index = 0; index + 1 < roster.size(); ++index) {
		other.Apply(Room_Event(IRCEventKind::CTCP, names[0], ROOM, roster[index].Command, roster[index].Text), 50);
	}
	Check(other.Players().empty(), "wide room: a roster with a piece missing is not taken");
	host.Apply(Room_Event(IRCEventKind::CTCP, names[3], ROOM, "OYRREADY", "0"), 200);
	std::vector<CnCNetRoomSendType> const newer = Last_Roster(host.Take_Outgoing(), "OYRPLAYERP");
	for (CnCNetRoomSendType const & piece : newer) {
		other.Apply(Room_Event(IRCEventKind::CTCP, names[0], ROOM, piece.Command, piece.Text), 210);
	}
	other.Apply(Room_Event(IRCEventKind::CTCP, names[0], ROOM, roster.back().Command, roster.back().Text), 220);
	Check(other.Players().size() == 16 && !other.Players()[3].Ready && CnCNetRoomClass::Encode_Players(other.Players()) == CnCNetRoomClass::Encode_Players(host.Players()),
		"wide room: the newer roster is taken and the late piece of the older one is ignored");

	// Every guest ready, the start goes out in pieces within the limit and a guest reads it in any order.
	std::vector<int> const sides{0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
	std::vector<int> starts;
	for (int start = 0; start < 16; ++start) {
		starts.push_back(start);
	}
	host.Apply(Room_Event(IRCEventKind::CTCP, names[3], ROOM, "OYRREADY", "1"), 230);
	host.Take_Outgoing();
	std::mt19937 random(11);
	std::map<std::string, std::string> const info = CnCNet_Match_Info(CnCNet_Settle_Match(host.Players(), sides, 16, starts, "tunnel-eu.cncnet.example", 50001, random));
	Check(host.Can_Start() && host.Start(info), "wide room: the host starts a room of 16");
	sent = host.Take_Outgoing();
	std::vector<CnCNetRoomSendType> const start_pieces = Last_Roster(sent, "OYRSTARTP");
	bool start_within = !start_pieces.empty();
	for (CnCNetRoomSendType const & piece : start_pieces) {
		start_within = start_within && CnCNet_Room_Line_Length(ROOM, piece.Command, piece.Text) <= CNCNET_ROOM_LINE_LIMIT;
	}
	Check(start_pieces.size() >= 2 && start_within && !Sent_Command(sent, "OYRSTART"), "wide room: the start of 16 long nicks splits into lines within the limit");

	// A guest in the room reads the roster, gets ready, and starts when the pieces have all arrived.
	CnCNetRoomClass ready = CnCNetRoomClass::Guest(Guest_Config(names[2], names[0], build), 0);
	ready.Apply(Room_Event(IRCEventKind::JOINED, names[2], ROOM), 0);
	ready.Apply(Room_Event(IRCEventKind::CTCP, names[0], ROOM, "OYROPTS", "Map=Lake"), 1);
	for (CnCNetRoomSendType const & piece : roster) {
		ready.Apply(Room_Event(IRCEventKind::CTCP, names[0], ROOM, piece.Command, piece.Text), 2);
	}
	Check(ready.Find_Player(names[2]) != nullptr && ready.Find_Player(names[2])->Ready, "wide room: the guest's row says ready");
	for (std::size_t index = start_pieces.size(); index-- > 0;) {
		if (index != 0) {
			ready.Apply(Room_Event(IRCEventKind::CTCP, names[0], ROOM, start_pieces[index].Command, start_pieces[index].Text), 300);
		}
	}
	Check(ready.Status() == CnCNetRoomStatus::IN_ROOM, "wide room: a start missing a piece does not start the guest");
	ready.Apply(Room_Event(IRCEventKind::CTCP, names[0], ROOM, start_pieces[0].Command, start_pieces[0].Text), 310);
	CnCNetMatchType match;
	Check(ready.Status() == CnCNetRoomStatus::STARTING && CnCNet_Read_Match(ready.Start_Info(), match) && match.Seats.size() == 16 && match.Seats[15].Name == names[15],
		"wide room: the guest starts once every piece has arrived and reads all 16 seats");

	// The ninth player: a build that differs, and a player that never says hello, are not seated in a room above eight.
	CnCNetRoomClass crowd = Wide_Host(Long_Names(8, 10), build, false);
	crowd.Take_Outgoing();
	crowd.Apply(Room_Event(IRCEventKind::JOINED, "Stock", ROOM), 200);
	Check(crowd.Players().size() == 8 && crowd.Pending_Count() == 1, "wide room: a ninth player that has not said hello is not listed yet");
	crowd.Apply(Room_Event(IRCEventKind::JOINED, "Other", ROOM), 205);
	crowd.Apply(Room_Event(IRCEventKind::CTCP, "Other", ROOM, "OYRHELLO", "1;" + Build_Id("def5678", false, "x64", 0x20000)), 210);
	sent = crowd.Take_Outgoing();
	Check(crowd.Players().size() == 8 && Sent(sent, CnCNetRoomSendKind::KICK, "Other"), "wide room: another build is refused the ninth place");
	crowd.Tick(200 + 30000);
	sent = crowd.Take_Outgoing();
	Check(crowd.Players().size() == 8 && Sent(sent, CnCNetRoomSendKind::KICK, "Stock") && crowd.Pending_Count() == 0,
		"wide room: a ninth player that never says hello is refused after the hello time");
	crowd.Apply(Room_Event(IRCEventKind::JOINED, "Nine", ROOM), 40000);
	crowd.Apply(Room_Event(IRCEventKind::CTCP, "Nine", ROOM, "OYRHELLO", "1;" + build), 40010);
	Check(crowd.Players().size() == 9 && crowd.Find_Player("Nine") != nullptr, "wide room: a ninth player on the host's build is seated");

	// A player listed that is not known to be on the host's build keeps the room at eight.
	CnCNetRoomClass mixed = CnCNetRoomClass::Host(Room_Config("Host", build), {{"Map", "Lake"}}, 0);
	mixed.Apply(Room_Event(IRCEventKind::JOINED, "Host", ROOM), 0);
	CnCNetRoomLimitsType sixteen;
	sixteen.MaxPlayers = 16;
	sixteen.Colors = 16;
	mixed.Set_Limits(sixteen);
	mixed.Apply(Room_Event(IRCEventKind::JOINED, "Stock", ROOM), 10);
	for (int index = 1; index < 7; ++index) {
		std::string const nick = "P" + std::to_string(index);
		mixed.Apply(Room_Event(IRCEventKind::JOINED, nick, ROOM), 20);
		mixed.Apply(Room_Event(IRCEventKind::CTCP, nick, ROOM, "OYRHELLO", "1;" + build), 21);
	}
	mixed.Take_Outgoing();
	mixed.Apply(Room_Event(IRCEventKind::JOINED, "Nine", ROOM), 30);
	mixed.Apply(Room_Event(IRCEventKind::CTCP, "Nine", ROOM, "OYRHELLO", "1;" + build), 31);
	Check(mixed.Players().size() == 8 && mixed.Pending_Count() == 2, "wide room: the ninth waits while somebody listed has not shown a build");
	mixed.Tick(31 + 20000);
	sent = mixed.Take_Outgoing();
	Check(mixed.Players().size() == 8 && Sent(sent, CnCNetRoomSendKind::KICK, "Nine") && Sent(sent, CnCNetRoomSendKind::KICK, "Stock"),
		"wide room: with a stock client in the room the ninth is refused, and the stock client is removed after its hello time");

	Check(CnCNet_Max_AI_Players(4) == 6 && CnCNet_Max_AI_Players(8) == 6 && CnCNet_Max_AI_Players(9) == 7 && CnCNet_Max_AI_Players(16) == 14,
		"wide room: a room of eight keeps six computer players and a room of 16 holds 14");

	// The launch file of 16 people on one team writes every alliance key but their own.
	std::vector<CnCNetRoomPlayerType> team = host.Players();
	for (CnCNetRoomPlayerType & player : team) {
		player.Team = 0;
	}
	std::mt19937 team_random(5);
	CnCNetMatchType const team_match = CnCNet_Settle_Match(team, sides, 16, starts, "127.0.0.1", 50000, team_random);
	std::string const ini = CnCNet_Spawn_Ini(team_match, {{"AIPlayers", "14"}}, names[0], 9000, CnCNetRuleLimitsType{10000, 10});
	Check(ini.find("PlayerCount=16") != std::string::npos && ini.find("[Other15]") != std::string::npos && ini.find("HouseAllyFifteen=") != std::string::npos
		&& ini.find("HouseAllySixteen=") == std::string::npos && ini.find("AIPlayers=14") != std::string::npos,
		"wide room: the launch file of 16 people holds 15 other seats, 15 allies each and 14 computer players");
}


void Test_Match_End_Marker(void)
{
	CnCNetRoomPlayerType host;
	host.Name = "Host";
	host.Host = true;
	CnCNetRoomPlayerType guest;
	guest.Name = "guest";
	std::mt19937 random(99);
	CnCNetMatchType const match = CnCNet_Settle_Match({host, guest}, {0, 1, 2}, 8, {0, 1, 2, 3}, "127.0.0.1", 50001, random);
	std::map<std::string, std::string> info = CnCNet_Match_Info(match);

	CnCNetMatchType read;
	Check(CnCNet_Read_Match(info, read), "end marker: a whole start message is read");
	std::map<std::string, std::string> without_end = info;
	without_end.erase("ZEnd");
	Check(!CnCNet_Read_Match(without_end, read), "end marker: a start without the end marker is refused");
	std::map<std::string, std::string> without_count = info;
	without_count.erase("Count");
	Check(!CnCNet_Read_Match(without_count, read), "end marker: a start without the seat count is refused");
	std::map<std::string, std::string> wrong_count = info;
	wrong_count["Count"] = "3";
	Check(!CnCNet_Read_Match(wrong_count, read), "end marker: a seat count that differs from the lists is refused");
	std::map<std::string, std::string> wrong_end = info;
	wrong_end["ZEnd"] = "";
	Check(!CnCNet_Read_Match(wrong_end, read), "end marker: an empty end marker is refused");

	// The message as the guest decodes it, cut at every length: only the whole text is accepted.
	std::string const text = CnCNetRoomClass::Encode_Map(info);
	Check(text.size() > 20 && text.rfind("ZEnd=1") == text.size() - 6, "end marker: the end marker comes last in the message");
	int accepted = 0;
	for (std::size_t length = 0; length <= text.size(); ++length) {
		CnCNetMatchType cut;
		if (CnCNet_Read_Match(CnCNetRoomClass::Decode_Map(text.substr(0, length)), cut)) {
			++accepted;
		}
	}
	Check(accepted == 1, "end marker: a start message cut at any point short of its end is refused");

	// A cut inside the port digits, the case that used to give a wrong relay port, is refused too.
	std::size_t const port_at = text.find("Tunnel=127.0.0.1:50001");
	Check(port_at != std::string::npos && !CnCNet_Read_Match(CnCNetRoomClass::Decode_Map(text.substr(0, port_at + 22 - 2)), read),
		"end marker: a start cut inside the relay port is refused");
}


struct TestListener
{
	uintptr_t Handle = ~static_cast<uintptr_t>(0);
	uint16_t Port = 0;
};


TestListener Loopback_Listener(void)
{
	TestListener listener;
	TestSocket const handle = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	sockaddr_in address{};
	address.sin_family = AF_INET;
	address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	bind(handle, reinterpret_cast<sockaddr *>(&address), sizeof(address));
	listen(handle, 4);
#if defined(_WIN32)
	int length = sizeof(address);
#else
	socklen_t length = sizeof(address);
#endif
	getsockname(handle, reinterpret_cast<sockaddr *>(&address), &length);
	listener.Handle = static_cast<uintptr_t>(handle);
	listener.Port = ntohs(address.sin_port);
	return(listener);
}


void Test_TCP_Stop(void)
{
	using Clock = std::chrono::steady_clock;
	auto const milliseconds = [](Clock::time_point since) { return(std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - since).count()); };

	// The sliced wait.
	std::vector<int> slices;
	auto const record_nothing = [&slices](int slice_ms) { slices.push_back(slice_ms); return(0); };
	Check(TCP_Wait_Sliced(250, 100, nullptr, record_nothing) == 0 && slices == std::vector<int>({100, 100, 50}),
		"tcp stop: a wait that runs out is cut into slices that add up to the time");
	slices.clear();
	Check(TCP_Wait_Sliced(250, 100, nullptr, [&slices](int slice_ms) { slices.push_back(slice_ms); return(slices.size() == 2 ? 1 : 0); }) == 1 && slices.size() == 2,
		"tcp stop: a wait ends when the socket is ready");
	slices.clear();
	Check(TCP_Wait_Sliced(250, 100, nullptr, [&slices](int slice_ms) { slices.push_back(slice_ms); return(-1); }) == -1 && slices.size() == 1,
		"tcp stop: a wait ends when the socket fails");
	std::atomic<bool> stopped{true};
	Check(TCP_Wait_Sliced(8000, 100, &stopped, record_nothing) == -2 && slices.size() == 1, "tcp stop: a wait that was stopped before it began does not wait");

	std::atomic<bool> stop{false};
	std::thread stopper([&stop]() {
		std::this_thread::sleep_for(std::chrono::milliseconds(250));
		stop = true;
	});
	Clock::time_point began = Clock::now();
	int const result = TCP_Wait_Sliced(8000, 100, &stop, [](int slice_ms) {
		std::this_thread::sleep_for(std::chrono::milliseconds(slice_ms));
		return(0);
	});
	long long const took = milliseconds(began);
	stopper.join();
	Check(result == -2 && took >= 200 && took < 1000, "tcp stop: stopping ends an 8 second wait within a slice or two");

#if defined(_WIN32)
	WSADATA data;
	WSAStartup(MAKEWORD(2, 2), &data);
#endif
	TestListener const listener = Loopback_Listener();
	{
		TCPStreamClass stream;
		std::string error;
		std::atomic<bool> never{false};
		Check(stream.Connect("127.0.0.1", listener.Port, 2000, error, &never) && stream.Is_Open() && error.empty(),
			"tcp stop: a connection to an address works with a stop flag that is not set");
	}
	{
		TCPStreamClass stream;
		std::string error;
		std::atomic<bool> never{false};
		Check(stream.Connect("localhost", listener.Port, 2000, error, &never) && stream.Is_Open(),
			"tcp stop: a connection to a host name works with a stop flag that is not set");
	}
	{
		TCPStreamClass stream;
		std::string error;
		Check(stream.Connect("127.0.0.1", listener.Port, 2000, error) && stream.Is_Open(), "tcp stop: a connection works without a stop flag");
	}
	{
		TCPStreamClass stream;
		std::string error;
		std::atomic<bool> already{true};
		began = Clock::now();
		Check(!stream.Connect("127.0.0.1", listener.Port, 8000, error, &already) && error == "stopped" && !stream.Is_Open() && milliseconds(began) < 500,
			"tcp stop: a stopped connect to an address returns at once");
		began = Clock::now();
		Check(!stream.Connect("localhost", listener.Port, 8000, error, &already) && error == "stopped" && !stream.Is_Open() && milliseconds(began) < 500,
			"tcp stop: a stopped connect to a host name returns at once");
	}
#if defined(_WIN32)
	closesocket(static_cast<SOCKET>(listener.Handle));
	WSACleanup();
#else
	close(static_cast<int>(listener.Handle));
#endif

	// A stopped connect leaves its host name lookup running on a thread of its own, and the last Winsock
	// reference used to go while that thread was still inside getaddrinfo, which freed memory it was reading.
	// The loop drops the last reference at different moments of the lookup; it fails by crashing, and only
	// some of the time without the thread holding a reference of its own.
	for (int round = 0; round < 150; ++round) {
#if defined(_WIN32)
		WSADATA again;
		WSAStartup(MAKEWORD(2, 2), &again);
#endif
		{
			TCPStreamClass stream;
			std::string error;
			std::atomic<bool> already{true};
			stream.Connect("localhost", 1, 8000, error, &already);
		}
		std::this_thread::sleep_for(std::chrono::microseconds(round % 40 * 50));
#if defined(_WIN32)
		WSACleanup();
#endif
	}
	Check(true, "tcp stop: dropping the last network reference while a stopped lookup runs does not crash");
}


// Seats a guest in a hosted room, the host ready to take more joins.
void Seat_Guest(CnCNetRoomClass & host, std::string const & nick, uint64_t now)
{
	CnCNetRoomClass guest = CnCNetRoomClass::Guest(Room_Config(nick, "b1"), now);
	guest.Apply(Room_Event(IRCEventKind::JOINED, nick, ROOM), now);
	host.Apply(Room_Event(IRCEventKind::JOINED, nick, ROOM), now);
	Deliver(guest, nick, {&host}, now);
	host.Take_Outgoing();
}


bool Mode_Sent(std::vector<CnCNetRoomSendType> const & sent, std::vector<std::string> const & modes)
{
	for (CnCNetRoomSendType const & send : sent) {
		if (send.Kind == CnCNetRoomSendKind::MODE && send.Modes == modes) {
			return(true);
		}
	}
	return(false);
}


void Test_Host_Controls(void)
{
	CnCNetRoomClass host = CnCNetRoomClass::Host(Room_Config("Host", "b1"), {{"Map", "Lake"}}, 0);
	host.Apply(Room_Event(IRCEventKind::JOINED, "Host", ROOM), 0);
	host.Take_Outgoing();
	Seat_Guest(host, "Rowdy", 100);
	Seat_Guest(host, "Pal", 100);
	Check(host.Players().size() == 3, "host controls: the host and two guests are seated");

	// Ban: the channel gets a ban on the nick, then the kick; the nick cannot come back in this session.
	host.Ban_Player("Rowdy", "The host banned you from this room.");
	std::vector<CnCNetRoomSendType> sent = host.Take_Outgoing();
	Check(Mode_Sent(sent, {"+b", "Rowdy!*@*"}) && Sent(sent, CnCNetRoomSendKind::KICK, "Rowdy") && Sent(sent, CnCNetRoomSendKind::CTCP, "OYRREFUSE"),
		"host controls: a ban sets +b on nick!*@*, tells the guest and kicks it");
	Check(sent.size() >= 2 && sent[0].Kind == CnCNetRoomSendKind::MODE, "host controls: the ban goes out before the kick");
	host.Apply(Room_Event(IRCEventKind::KICKED, "Host", ROOM, std::string(), "Rowdy"), 200);
	Check(host.Find_Player("Rowdy") == nullptr && host.Is_Banned("rowdy") && host.Banned().size() == 1, "host controls: the banned guest leaves the list and stays banned (any case)");
	host.Apply(Room_Event(IRCEventKind::JOINED, "ROWDY", ROOM), 300);
	sent = host.Take_Outgoing();
	Check(host.Find_Player("ROWDY") == nullptr && Sent(sent, CnCNetRoomSendKind::KICK, "ROWDY"), "host controls: a banned nick that gets in anyway is kicked again and not seated");
	host.Ban_Player("Host", "x");
	host.Ban_Player("Rowdy", "x");
	Check(host.Banned().size() == 1 && host.Take_Outgoing().empty(), "host controls: the host cannot ban itself, and a ban is set once");

	// Plain kick sets no ban.
	host.Remove_Player("Pal", "The host removed you from the room.");
	sent = host.Take_Outgoing();
	host.Apply(Room_Event(IRCEventKind::KICKED, "Host", ROOM, std::string(), "Pal"), 400);
	Check(Sent(sent, CnCNetRoomSendKind::KICK, "Pal") && !Mode_Sent(sent, {"+b", "Pal!*@*"}) && !host.Is_Banned("Pal"), "host controls: a kick keeps no ban");
	Seat_Guest(host, "Pal", 500);
	Check(host.Find_Player("Pal") != nullptr, "host controls: a kicked guest may join again");

	// Lock.
	host.Set_Locked(true);
	sent = host.Take_Outgoing();
	Check(host.Locked() && Mode_Sent(sent, {"+i"}), "host controls: locking sets +i, the invite-only mode");
	host.Set_Locked(true);
	Check(host.Take_Outgoing().empty(), "host controls: locking twice sends nothing more");
	host.Apply(Room_Event(IRCEventKind::JOINED, "Late", ROOM), 600);
	sent = host.Take_Outgoing();
	Check(host.Find_Player("Late") == nullptr && Sent(sent, CnCNetRoomSendKind::KICK, "Late") && host.Find_Player("Pal") != nullptr,
		"host controls: a locked room seats nobody new and keeps the players in it");
	host.Set_Locked(false);
	sent = host.Take_Outgoing();
	Check(!host.Locked() && Mode_Sent(sent, {"-i"}), "host controls: unlocking sets -i");
	Seat_Guest(host, "Late", 700);
	Check(host.Find_Player("Late") != nullptr, "host controls: an unlocked room takes joiners again");

	// A guest has none of the host's powers.
	CnCNetRoomClass guest = CnCNetRoomClass::Guest(Room_Config("Guest", "b1"), 0);
	guest.Apply(Room_Event(IRCEventKind::JOINED, "Guest", ROOM), 0);
	guest.Take_Outgoing();
	guest.Ban_Player("Host", "x");
	guest.Set_Locked(true);
	Check(guest.Take_Outgoing().empty() && !guest.Locked() && guest.Banned().empty(), "host controls: a guest cannot ban or lock");
}


void Test_Auto_Start(void)
{
	CnCNetRoomClass host = CnCNetRoomClass::Host(Room_Config("Host", "b1"), {{"Map", "Lake"}}, 0);
	host.Apply(Room_Event(IRCEventKind::JOINED, "Host", ROOM), 0);
	host.Take_Outgoing();
	CnCNetRoomClass guest = CnCNetRoomClass::Guest(Room_Config("Guest", "b1"), 100);
	guest.Apply(Room_Event(IRCEventKind::JOINED, "Guest", ROOM), 100);
	host.Apply(Room_Event(IRCEventKind::JOINED, "Guest", ROOM), 100);
	Deliver(guest, "Guest", {&host}, 200);
	Deliver(host, "Host", {&guest}, 200);

	Check(!host.Auto_Start() && !host.Auto_Start_Due(), "auto start: off by default");
	host.Set_Auto_Start(true);
	Check(host.Auto_Start() && !host.Auto_Start_Due(), "auto start: not due while a guest is not ready");
	guest.Set_Ready(true);
	Deliver(guest, "Guest", {&host}, 300);
	host.Take_Outgoing();
	Check(host.Auto_Start_Due(), "auto start: due once every guest is ready");
	host.Set_Auto_Start(false);
	Check(!host.Auto_Start_Due() && host.Can_Start(), "auto start: off again, the host can still start by hand");
	Check(host.Take_Outgoing().empty(), "auto start: the setting is never sent to anybody");
	CnCNetRoomClass alone = CnCNetRoomClass::Host(Room_Config("Host", "b1"), {{"Map", "Lake"}}, 0);
	alone.Apply(Room_Event(IRCEventKind::JOINED, "Host", ROOM), 0);
	alone.Set_Auto_Start(true);
	Check(!alone.Auto_Start_Due(), "auto start: a lone host never starts");
}


void Test_Ignore(void)
{
	CnCNetIgnoreListClass list;
	Check(list.Add("Pest") && !list.Add("pest") && list.Contains("PEST") && list.Names().size() == 1, "ignore list: a nick is listed once, without regard to case");
	Check(!list.Add("") && !list.Add("two words") && !list.Add("a,b"), "ignore list: empty and unsafe nicks are refused");
	Check(list.Add("Jo[1]") && list.Contains("jo{1}"), "ignore list: the chat network's folding of brackets applies");
	Check(list.Toggle("Pest") == false && !list.Contains("Pest") && list.Toggle("Pest") && list.Contains("Pest"), "ignore list: toggling flips it");
	Check(list.Remove("pest") && !list.Remove("pest"), "ignore list: remove says whether the nick was listed");
	CnCNetIgnoreListClass loaded;
	loaded.Assign({"A", "a", "", "B c", "Bob"});
	Check(loaded.Names() == std::vector<std::string>{"A", "Bob"}, "ignore list: assigning drops repeats and unusable nicks");

	CnCNetLobbyConfigType config;
	CnCNetLobbyClass lobby(config);
	lobby.Apply(Make_Event(IRCEventKind::WELCOME, "", "", "Me"), 0);
	lobby.Apply(Make_Event(IRCEventKind::JOINED, "Me", "#cncnet-yr", "yr.abc"), 1);
	lobby.Apply(Make_Event(IRCEventKind::MESSAGE, "Pest", "#cncnet-yr", "spam"), 2);
	lobby.Apply(Make_Event(IRCEventKind::MESSAGE, "Pal", "#cncnet-yr", "hello"), 3);
	lobby.Apply(Make_Event(IRCEventKind::MESSAGE, "Pest", "Me", "buy gold"), 4);
	CnCNetIgnoreListClass pest;
	pest.Add("pest");
	pest.Add("Me");
	lobby.Set_Ignored(pest);
	CnCNetChannelType const * chat = lobby.Find_Channel("#cncnet-yr");
	Check(chat != nullptr && chat->Lines.size() == 1 && chat->Lines[0].Nick == "Pal" && chat->Unread == 1, "ignore: lines already shown from an ignored nick are dropped, and not counted unread");
	Check(lobby.Find_Channel("Pest") == nullptr, "ignore: a private conversation with an ignored nick is dropped");
	lobby.Apply(Make_Event(IRCEventKind::MESSAGE, "PEST", "#cncnet-yr", "more spam"), 5);
	lobby.Apply(Make_Event(IRCEventKind::NOTICE, "Pest", "#cncnet-yr", "notice spam"), 6);
	lobby.Apply(Make_Event(IRCEventKind::CTCP, "Pest", "#cncnet-yr", "shouts", "ACTION"), 7);
	lobby.Apply(Make_Event(IRCEventKind::MESSAGE, "Pest", "Me", "buy gold"), 8);
	lobby.Add_Own_Line("#cncnet-yr", "me talking", 9);
	chat = lobby.Find_Channel("#cncnet-yr");
	Check(chat != nullptr && chat->Lines.size() == 2 && lobby.Find_Channel("pest") == nullptr, "ignore: new chat, notices, actions and whispers from an ignored nick are dropped");
	lobby.Apply(Make_Event(IRCEventKind::MESSAGE, "Me", "#cncnet-yr", "echo of mine"), 10);
	chat = lobby.Find_Channel("#cncnet-yr");
	Check(chat != nullptr && chat->Lines.size() == 3, "ignore: our own nick is never ignored");
	lobby.Apply(Make_Event(IRCEventKind::JOINED, "Pest", "#cncnet-yr", "yr.pest"), 11);
	chat = lobby.Find_Channel("#cncnet-yr");
	Check(chat != nullptr && std::any_of(chat->Users.begin(), chat->Users.end(), [](CnCNetUserType const & user) { return(user.Nick == "Pest"); }),
		"ignore: an ignored nick still shows in the user list");
	lobby.Set_Ignored(CnCNetIgnoreListClass());
	lobby.Apply(Make_Event(IRCEventKind::MESSAGE, "Pest", "#cncnet-yr", "hi again"), 12);
	chat = lobby.Find_Channel("#cncnet-yr");
	Check(chat != nullptr && chat->Lines.back().Text == "hi again", "ignore: taken off the list, their chat shows again");

	// The room's CTCP game messages are not chat, so an ignored host still runs the room.
	CnCNetLobbyClass room_lobby(config);
	room_lobby.Apply(Make_Event(IRCEventKind::WELCOME, "", "", "Me"), 0);
	room_lobby.Set_Ignored(pest);
	room_lobby.Apply(Make_Event(IRCEventKind::JOINED, "Me", "#cncnet-yr-game1", "yr.abc"), 1);
	room_lobby.Apply(Make_Event(IRCEventKind::CTCP, "Pest", "#cncnet-yr-game1", "1;b1", "OYRHELLO"), 2);
	Check(room_lobby.Take_Room_Messages().size() >= 1, "ignore: room messages from an ignored nick still reach the room");
}


int main(void)
{
	Test_Parse();
	Test_Format();
	Test_CTCP();
	Test_Line_Buffer();
	Test_Game_Listing();
	Test_Registration();
	Test_Rename();
	Test_Nick_Exhausted();
	Test_Keepalive();
	Test_Pacing();
	Test_Events();
	Test_Quit();
	Test_Lobby();
	Test_Lobby_Private_Cap();
	Test_Broadcast_Channel();
	Test_SHA1();
	Test_Room_Encoding();
	Test_Local_Map();
	Test_Room();
	Test_Room_Channel_And_Password();
	Test_Option_Number();
	Test_Room_Notice();
	Test_Host_Controls();
	Test_Auto_Start();
	Test_Ignore();
	Test_Guest_Start();
	Test_Guest_Start_Refusal();
	Test_Force_Start();
	Test_Force_Start_In_Match();
	Test_Room_Connection_Lost();
	Test_Build_Identity();
	Test_Build_Gate();
	Test_Tunnel_List();
	Test_Tunnel_Listed();
	Test_Spawn();
	Test_Room_Line_Limit();
	Test_Room_Options_Line_Limit();
	Test_Room_Many_Computers();
	Test_Accept_Names_Options();
	Test_Mode_Teams();
	Test_Wide_Room();
	Test_Match_End_Marker();
	Test_TCP_Stop();
	Test_Tunnel_Envelope();
	Test_Tunnel_Bridge();

	if (Failures != 0) {
		std::printf("%d check(s) FAILED\n", Failures);
		return(1);
	}
	std::printf("all checks passed\n");
	return(0);
}
