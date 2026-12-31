/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "ui/screens/cncnetlobby/uicncnetlobby.h"

#include "_deploymentconfig.h"
#include "_rules.h"
#include "ccfile.h"
#include "ccini.h"
#include "cncnet/cncnetroom.h"
#include "cncnet/cncnetsession.h"
#include "cncnet/cncnettext.h"
#include "cncnet/cncnettunnelchoice.h"
#include "data.h"
#include "deploymentconfig.h"
#include "gamedirs.h"
#include "globals.h"
#include "language/language.h"
#include "session.h"
#include "ui/uicncnetignore.h"
#include "ui/uienginehost.h"
#include "ui/screens/cncnetlobby/uicncnetroom.h"
#include "ui/uiview.h"
#include "strutil.h"
#include "utf8.h"

#include <cstdlib>
#include <random>
#include <string>


namespace
{

char const * const SECTION = "CnCNet";

// The CnCNet admins let OpenYR testers use the live network as an ordinary Yuri's Revenge lobby, on
// condition that the host of each game tells players who join that it is an OpenYR game. So the game
// id, the channels and the version are the stock Yuri's Revenge ones, and every one is a setting that
// can change without a new build.
char const * const DEFAULT_NOTICE =
	"This is an OpenYR test game (an open-source Yuri's Revenge remake). A stock Yuri's Revenge client cannot play in it.";

// The chat network the CnCNet client lists. It is the default; AllowLiveServers=no
// holds the build to the loopback address, where scripts/cncnet_irc_standin.py answers.
char const * const LIVE_SERVERS =
	"irc.gamesurge.net:6667;LAN-Team.DE.EU.GameSurge.net:6660,6666,6667,6668,6669;"
	"Stockholm.SE.EU.GameSurge.net:6666,6669,7000,8080;NuclearFallout.WA.US.GameSurge.net:6667,5960;"
	"Prothid.NY.US.GameSurge.Net:5960,6660,6666,6667,6668,6669";


std::string Setting(char const * key, char const * fallback)
{
	return(ConfigINI.Get_String(SECTION, key, fallback));
}


bool Is_Loopback(std::string const & host)
{
	return(host == "127.0.0.1" || host == "localhost" || host == "::1");
}


// Reads "host:port,port;host:port" into a server list.
std::vector<CnCNetServerType> Parse_Servers(std::string const & text, bool live)
{
	std::vector<CnCNetServerType> servers;
	for (std::string_view const entry : Split_Views(text, ';')) {
		std::optional<HostPortText> const address = Split_Host_Port(entry);
		if (address && !address->Host.empty()) {
			CnCNetServerType server;
			server.Host = std::string(address->Host);
			server.Name = server.Host;
			for (std::string_view const port_text : Split_Views(address->Port, ',')) {
				int const port = std::atoi(std::string(port_text).c_str());
				if (port > 0 && port < 65536) {
					server.Ports.push_back(static_cast<uint16_t>(port));
				}
			}
			if (!server.Ports.empty() && (live || Is_Loopback(server.Host))) {
				servers.push_back(std::move(server));
			}
		}
	}
	return(servers);
}


// Makes the name the player's in every multiplayer screen, as the LAN screen does.
void Keep_Name(std::string const & name)
{
	UTF8::Copy(Session.Handle, sizeof(Session.Handle), name.c_str());
	ConfigINI.Put_String("MultiPlayer", "Handle", Session.Handle);
	// Nick= would otherwise bring the old name back.
	if (!Setting("Nick", "").empty()) {
		ConfigINI.Put_String(SECTION, "Nick", Session.Handle);
	}
	ConfigINI.Save_Replacing(DeploymentConfig.SettingsFile.c_str(), false);
}


// A random hexadecimal id kept in the settings, so the ident stays the same
// between sessions as the CnCNet client's does.
std::string Client_ID(void)
{
	std::string id = Setting("ClientID", "");
	bool valid = id.size() == 6;
	for (char c : id) {
		valid = valid && ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'));
	}
	if (valid) {
		return(id);
	}

	std::random_device seed;
	std::uniform_int_distribution<int> digit(0, 15);
	id.clear();
	for (int index = 0; index < 6; ++index) {
		id.push_back("0123456789abcdef"[digit(seed)]);
	}
	ConfigINI.Put_String(SECTION, "ClientID", id.c_str());
	CCFileClass file(DeploymentConfig.SettingsFile.c_str());
	ConfigINI.Save(file, false);
	return(id);
}

}


bool UI_CnCNet_Lobby_Enabled(void)
{
	return(ConfigINI.Get_Bool(SECTION, "NativeLobby", true));
}


bool UI_CnCNet_Lobby_Dialog(void)
{
	bool const live = ConfigINI.Get_Bool(SECTION, "AllowLiveServers", true);
	std::vector<CnCNetServerType> servers = Parse_Servers(Setting("Servers", live ? LIVE_SERVERS : "127.0.0.1:6667"), live);
	if (servers.empty()) {
		return(false);
	}

	// As for a LAN game, a map added since the program started is offered.
	Session.Read_Scenario_Descriptions();

	std::string const version = Setting("ClientVersion", "9.3.5");
	std::string const game = Setting("GameID", "yr");

	CnCNetSessionConfigType config;
	config.Servers = std::move(servers);
	// The multiplayer handle is read from the settings only when a game setup opens, which may not have happened yet.
	std::string name = Setting("Nick", "");
	if (name.empty()) {
		name = Session.Handle[0] != '\0' ? std::string(Session.Handle) : ConfigINI.Get_String("MultiPlayer", "Handle", Fetch_String(TXT_NONAME));
	}
	int const nick_length = config.IRC.MaxNickLength;
	config.IRC.Nick = CnCNet_Nick_From_Name(name, nick_length);
	config.IRC.Ident = game + "." + Client_ID();
	config.IRC.RealName = version + " " + Setting("GameName", "YR") + " CnCNet";
	config.Lobby.BroadcastChannel = Setting("BroadcastChannel", ("#cncnet-" + game + "-games").c_str());
	config.Lobby.RoomPrefix = Setting("RoomPrefix", ("#cncnet-" + game + "-game").c_str());
	config.Lobby.GameVersion = version;
	std::string const chat = Setting("ChatChannel", ("#cncnet-" + game).c_str());
	config.Channels = {chat, config.Lobby.BroadcastChannel};

	CnCNetSessionClass session(config);
	session.Set_Ignored(UI_CnCNet_Ignored());
	session.Start();

	UICnCNetLobbyPresenterClass presenter(session, chat, name.empty() ? config.IRC.Nick : name, [&session, nick_length](std::string const & typed) {
		Keep_Name(typed);
		session.Set_Nick(CnCNet_Nick_From_Name(typed, nick_length));
	});
	std::unique_ptr<UIViewClass> view = UI_CnCNet_Lobby_View(presenter);
	// Matches play through the relay Tunnel= names, or else the nearest one on the master list. Like the
	// servers, a named relay must be on this machine unless live servers are allowed.
	std::string tunnel = Setting("Tunnel", "");
	std::optional<HostPortText> relay = Split_Host_Port(tunnel);
	if (!live && (tunnel.empty() || !Is_Loopback(std::string(relay ? relay->Host : std::string_view(tunnel))))) {
		if (!tunnel.empty()) {
			session.Note(chat, "Tunnel=" + tunnel + " is not on this machine, so matches use 127.0.0.1:50000.");
		}
		tunnel = "127.0.0.1:50000";
		relay = Split_Host_Port(tunnel);
	}
	bool const local_relay = relay
		&& CnCNet_Is_Local_Relay(tunnel, relay->Host, static_cast<uint16_t>(std::atoi(std::string(relay->Port).c_str())));
	CnCNetTunnelChoiceClass tunnels;

	std::mt19937 random{std::random_device{}()};
	for (;;) {
		UI_Run_Modal(*view);
		if (presenter.Choice == UICnCNetLobbyChoice::NONE) {
			break;
		}

		CnCNetLobbyClass lobby;
		session.Read(lobby, 0);
		UICnCNetRoomSetupType setup;
		setup.Host = presenter.Choice == UICnCNetLobbyChoice::HOST;
		setup.Nick = lobby.Own_Nick();
		setup.Channel = setup.Host ? CnCNet_Room_Channel(random(), config.Lobby.RoomPrefix) : presenter.JoinChannel;
		setup.HostNick = setup.Host ? setup.Nick : presenter.JoinHost;
		setup.Password = presenter.State.Password;
		setup.RoomName = setup.Host || presenter.JoinName.empty() ? setup.Nick + "'s game" : presenter.JoinName;
		setup.GameVersion = version;
		setup.BroadcastChannel = config.Lobby.BroadcastChannel;
		setup.Tunnel = tunnel;
		setup.Choice = &tunnels;
		setup.Map = Setting("HostMap", "");
		setup.Notice = Setting("RoomNotice", DEFAULT_NOTICE);
		// A relay on this machine needs no list; every other relay must be on it, for guests as well as hosts.
		if (!local_relay) {
			tunnels = CnCNetTunnelChoiceClass();
			tunnels.Start(Setting("TunnelListURL", "https://cncnet.org/master-list"), User_Directory() + "cncnet_tunnels.txt");
		}
		setup.MatchArguments = Setting("MatchArguments", "");

		std::string const outcome = presenter.Choice == UICnCNetLobbyChoice::WATCH ? UI_CnCNet_Watch(session, setup) : UI_CnCNet_Room_Dialog(session, setup).Reason;
		if (!outcome.empty()) {
			session.Note(chat, outcome);
		}
		presenter.Reopen();
	}

	session.Stop();
	return(true);
}
