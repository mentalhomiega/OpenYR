/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "netshare.h"

#include "_rules.h"
#include "_ui.h"
#include "conquer.h"
#include "data.h"
#include "dbgprint.h"
#include "globals.h"
#include "goptions.h"
#include "gameoptrules.h"
#include "ipxmgr.h"
#include "lanlobbymode.h"
#include "language/language.h"
#include "lzopipe.h"
#include "lzostraw.h"
#include "mapgen.h"
#include "mixfile.h"
#include "mods.h"
#include "msgbox.h"
#include "netdlg.h"
#include "netdlg2.h"
#include "netglobal.h"
#include "newmenu.h"
#include "playercolor.h"
#include "rules.h"
#include "scenario.h"
#include "sendfile.h"
#include "session.h"
#include "shellmap.h"
#include "stimer.h"
#include "strutil.h"
#include "ui/screens/msgbox/uimsgbox.h"
#include "ui/screens/scenario/uiscenario.h"
#include "utf8.h"
#include "watchlive.h"
#include "wdtnet.h"
#include "worlddom.h"
#include "startspots.h"
#include "wstring.h"
#include "xpipe.h"
#include "xstraw.h"

#include <algorithm>
#include <cstdio>
#include <ctime>
#include <map>
#include <string>
#include <vector>


const COLORREF ColorSystem     = RGB(255, 255, 255)|(255<<24);  /// 0xFFFFFFFF
const COLORREF ColorUser       = RGB(240, 240, 0);              /// 0x0000F0F0
const COLORREF ColorPriv       = RGB(128, 128, 255);            /// 0x00FF8080
const COLORREF ColorPrivAction = RGB(255, 0, 255);              /// 0x00FF00FF
const COLORREF ColorAction     = RGB(255, 80, 48);              /// 0x003050FF
const COLORREF ColorOp         = RGB(0, 255, 255);              /// 0x00FFFF00
const COLORREF ColorPaged      = RGB(255, 255, 255);            /// 0x00FFFFFF
const COLORREF ColorMe         = RGB(255, 255, 64);             /// 0x0040FFFF
const COLORREF ColorNoJoin     = RGB(128, 128, 128);            /// 0x00808080

/*
 * If the host is forcing a color reassignment, then this flag will be true. It is set when
 * the host accepts the game options and cleared once the assignment has been processed, and
 * it suppresses the "color in use" message that would otherwise appear.
 */
int IsColorChangePending;

COLORREF PlayerColorTable[PLAYER_COLOR_SEATS] = {
	RGB(255, 223, 94),	/// 0x005EDFFF
	RGB(255, 26, 20),	/// 0x00141AFF
	RGB(39, 60, 179),	/// 0x00B33C27
	RGB(11, 148, 11),	/// 0x000B940B
	RGB(218, 137, 26),	/// 0x001A89DA
	RGB(20, 177, 255),	/// 0x00FFB114
	RGB(185, 20, 255),	/// 0x00FF14B9
	RGB(255, 70, 173)	/// 0x00AD46FF
};


bool IsRandomMap = true;

MapPreviewClass *MultiplayerMapPreview;


/// <summary>
/// Computes a hash value for a string.
/// This routine supplies the bucket value for the dictionaries that the multiplayer dialogs
/// key by name.
/// </summary>
/// <param name="string">The string to hash.</param>
/// <returns>Returns with the hash value of the string.</returns>
unsigned int Wstring_Hash(Wstring & string)
{
	unsigned int hash = 0;

	hash = string.length();

	for (unsigned int i = 0; i < string.length(); i++) {
		hash += *(string.get() + i);
		hash += i;
		hash = (hash << 8) ^ (hash >> 24);
	}
	return(hash);
}


static std::vector<NetChatLineType> _ChatLog;


std::vector<NetChatLineType> const & Net2_Chat_Log(void)
{
	return(_ChatLog);
}


/// <summary>
/// Empties the lobby chat. The lobby screen calls this as it closes.
/// </summary>
void Net2_Clear_Chat_Log(void)
{
	_ChatLog.clear();
}


/// <summary>
/// Adds a formatted message to the lobby's chat log.
/// </summary>
/// <param name="color">Color to display the message in, or -1 for the default.</param>
/// <param name="fmt">Printf style format string for the message.</param>
void __cdecl PMessagePrintf(int color, const char * fmt, ...)
{
	va_list va;
	static char buffer[1024];
	memset(buffer, 0, sizeof(buffer));

	va_start(va, fmt);
	vsnprintf(buffer, sizeof(buffer), fmt, va);
	va_end(va);

	buffer[UTF8::Boundary_Before(buffer, sizeof(buffer) - 1)] = '\0';

	if (_ChatLog.size() >= 500) {
		_ChatLog.erase(_ChatLog.begin());
	}
	_ChatLog.push_back(NetChatLineType{color, buffer});
}


/// <summary>
/// Counts the human teams still in the game.
/// A group of allied players counts as one team. This routine is used to recognize the point
/// where only one side is left standing, which is why the house being examined is left out
/// of the tally.
/// </summary>
/// <param name="house">The house to leave out of the count.</param>
/// <returns>Returns with the number of opposing teams still alive.</returns>
int CountAliveTeams(HouseClass * house)
{
	int count = 0;
	for (int i = 0; i < Houses.Count(); i++) {
		HouseClass * house1 = Houses[i];
		if (house1 != NULL && !house1->IsDefeated && house1->IsHuman && house1 != house) {
			bool has_ally = false;
			for (int j = 0; j < Houses.Count(); j++) {
				if (j != i) {
					HouseClass * house2 = Houses[j];
					if (house2 != NULL && !house2->IsDefeated && house2->IsHuman) {
						if (house2 != house && house1->Is_Ally(Houses[j]) && house2->Is_Ally(house1)) {
							if (j > i && !has_ally) {
								count++;
							}
							has_ally = true;
						}
					}
				}
			}
			if (!has_ally) {
				count++;
			}
		}
	}
	return(count);
}


/// <summary>
/// Broadcasts the host's game options if they need broadcasting.
/// This routine is called from the game setup dialog's idle loop. It only puts a packet on
/// the wire when an option has actually changed or when the caller insists, so that dragging
/// a slider about does not flood the other players.
/// </summary>
/// <param name="force">Should the options be sent even though nothing has changed?</param>
/// <param name="now">Should the send happen immediately rather than waiting for the next
/// opportunity?</param>
void PumpGameopts(bool force, bool now)
{
	static int _last_pump_time = 0;
	static bool _need_to_pump = false;

	static int _last_unit_count = -1;
	static int _last_tech_level = -1;
	static int _last_credits = -1;
	static int _last_ai_players = -1;
	static int _last_ai_difficulty = 1;
	static int _last_game_speed = -1;
	static bool _last_mcv_redeploy = false;
	static bool _last_allies_allowed = false;
	static bool _last_harvester_truce = false;
	static bool _last_capture_the_flag = false;
	static bool _last_fog_of_war = false;
	static bool _last_bases = false;
	static bool _last_bridge_destruction = false;
	static bool _last_goodies = false;
	static bool _last_short_game = false;
	static bool _last_crap_engineers = false;
	static bool _last_super_weapons = false;
	static bool _last_build_off_ally = false;
	static ComputerAIChoiceType _last_computer_ai;
	static ComputerSeatListType _last_computer_seats;

	static char _last_scenario_description[DESCRIP_MAX];
	static std::string _last_scenario_file_name;
	static char _last_scenario_digest[33];
	static unsigned int _last_scenario_file_length = -1;
	static bool _last_scenario_is_official = true;

	bool do_pump = false;
	bool it_is_time = false;

	/// if we didn't pump this second, we can consider pumping
	if (time(NULL) - _last_pump_time != 0) {
		it_is_time = true;
	}

	/// if it isn't time to pump, but we were told to pump, remember to do
	/// so when time comes, regardless of if anything changed
	if (!it_is_time) {
		if (force) {
			_need_to_pump = true;
		}
	}

	/// if it is time to pump, or we were told to pump, do so
	if (it_is_time || now) {
		if (_need_to_pump) {
			force = true;
		}
		_need_to_pump = false;

		if (time(NULL) - _last_pump_time >= 2) {
			do_pump = true;
		}

		if (force == true) {
			do_pump = true;
		}

		if (_last_unit_count != Session.Options.UnitCount) do_pump = true;
		if (_last_tech_level != BuildLevel) do_pump = true;
		if (_last_credits != Session.Options.Credits) do_pump = true;
		if (_last_ai_players != Session.Options.AIPlayers) do_pump = true;
		if (_last_bases != Session.Options.Bases) do_pump = true;
		if (_last_bridge_destruction != Session.Options.BridgeDestruction) do_pump = true;
		if (_last_goodies != Session.Options.Goodies) do_pump = true;
		if (_last_short_game != Session.Options.ShortGame) do_pump = true;
		if (_last_game_speed != Session.Options.GameSpeed) do_pump = true;
		if (_last_crap_engineers != Session.Options.CrapEngineers) do_pump = true;
		if (_last_super_weapons != Session.Options.SWAllowed) do_pump = true;
		if (_last_build_off_ally != Session.Options.BuildOffAlly) do_pump = true;
		if (_last_computer_ai != Session.Options.ComputerAI) do_pump = true;
		if (_last_computer_seats != Session.ComputerSeats) do_pump = true;
		if (_last_mcv_redeploy != Session.Options.MCVRedeploy) do_pump = true;
		if (_last_allies_allowed != Session.Options.AlliesAllowed) do_pump = true;
		if (_last_harvester_truce != Session.Options.HarvTruce) do_pump = true;
		if (_last_capture_the_flag != Session.Options.CTF) do_pump = true;
		if (_last_fog_of_war != Session.Options.FogOfWar) do_pump = true;
		if (_last_ai_difficulty != Session.Options.AIDifficulty) do_pump = true;

		_last_scenario_description[43] = 0;
		if (stricmp(_last_scenario_description, Session.Options.ScenarioDescription)) do_pump = true;

		if (stricmp(_last_scenario_file_name.c_str(), Session.ScenarioFileName)) do_pump = true;

		_last_scenario_digest[32] = 0;
		if (stricmp(_last_scenario_digest, Session.ScenarioDigest)) do_pump = true;

		if (_last_scenario_file_length != Session.ScenarioFileLength) do_pump = true;
		if (_last_scenario_is_official != Session.ScenarioIsOfficial) do_pump = true;

		if (do_pump) {
			_last_pump_time = time(0);
			_last_unit_count = Session.Options.UnitCount;
			_last_tech_level = BuildLevel;
			_last_credits = Session.Options.Credits;
			_last_ai_players = Session.Options.AIPlayers;
			_last_ai_difficulty = Session.Options.AIDifficulty;
			_last_bases = Session.Options.Bases;
			_last_bridge_destruction = Session.Options.BridgeDestruction;
			_last_goodies = Session.Options.Goodies;
			_last_mcv_redeploy = Session.Options.MCVRedeploy;
			_last_short_game = Session.Options.ShortGame;
			_last_game_speed = Session.Options.GameSpeed;
			_last_crap_engineers = Session.Options.CrapEngineers;
			_last_super_weapons = Session.Options.SWAllowed;
			_last_build_off_ally = Session.Options.BuildOffAlly;
			_last_computer_ai = Session.Options.ComputerAI;
			_last_computer_seats = Session.ComputerSeats;
			_last_allies_allowed = Session.Options.AlliesAllowed;
			_last_harvester_truce = Session.Options.HarvTruce;
			_last_capture_the_flag = Session.Options.CTF;
			_last_fog_of_war = Session.Options.FogOfWar;
			strcpy(_last_scenario_description, Session.Options.ScenarioDescription);
			strcpy(_last_scenario_digest, Session.ScenarioDigest);
			_last_scenario_file_name = Session.ScenarioFileName;
			_last_scenario_file_length = Session.ScenarioFileLength;
			_last_scenario_is_official = Session.ScenarioIsOfficial;

			char buffer[MAX_GAMEOPT_LENGTH];
			memset(buffer, '\0', sizeof(buffer));

			std::string const more_players = Net2EncodeGameopt(buffer, sizeof(buffer));

			SendPublicGameopts(buffer);
			if (!more_players.empty()) {
				SendPublicGameopts(more_players.c_str());
			}
			SendPublicGameopts(NetGlobal::Room_Switch_Text(Net2Spectators_Allowed(), Session.Options.ComputerAI, Session.ExtraSeats).c_str());
			SendPublicGameopts(NetGlobal::Late_Spectator_Text(Watch_Live_Choice()).c_str());
			SendPublicGameopts(("C" + Computer_Seats_Text(Session.ComputerSeats)).c_str());
			Lan_Lobby_Send();
		}
	}
}


/// <summary>
/// Sends an encoded game options string to every player.
/// </summary>
/// <param name="options">The encoded option string to send.</param>
void SendPublicGameopts(char const * options)
{
	GlobalPacketType packet;
	memset(&packet, 0, sizeof(packet));
	packet.Command = NET_PUB_GAMEOPT;
	strcpy(packet.Name, Session.Handle);
	UTF8::Copy(packet.Options.Buf, sizeof(packet.Options.Buf), options);
	packet.Options.Color = Session.ColorIdx;
	packet.Options.NameCRC = Compute_Name_CRC(Session.GameName);
	for (int i = 1; i < Session.Players.Count(); i++) {
		DebugString("Sending public game options to %s\n", Session.Players[i]->Name);
		Ipx.Send_Global_Message(&packet, sizeof(packet), 1, &Session.Players[i]->Address);
		Call_Back();
	}
}


/// <summary>
/// Sends an encoded game options string to one player.
/// </summary>
/// <param name="player">Name of the player to send the options to.</param>
/// <param name="options">The encoded option string to send.</param>
void SendPrivateGameopts(char const * player, char const * options)
{
	memset(&Session.GPacket, 0, sizeof(Session.GPacket));
	Session.GPacket.Command = NET_PRIV_GAMEOPT;
	strcpy(Session.GPacket.Name, Session.Handle);
	UTF8::Copy(Session.GPacket.Options.Buf, sizeof(Session.GPacket.Options.Buf), options);
	Session.GPacket.Options.Color = Session.ColorIdx;
	Session.GPacket.Options.NameCRC = Compute_Name_CRC(Session.GameName);
	for (int i = 1; i < Session.Players.Count(); i++) {
		if (stricmp(Session.Players[i]->Name, player) == 0) {
			DebugString("Sending private game options to %s\n", Session.Players[i]->Name);
			Ipx.Send_Global_Message(&Session.GPacket, sizeof(Session.GPacket), 1, &Session.Players[i]->Address);
			Call_Back();
		}
	}
}


// Reads player rows from strtok's string up to its end and gives each player the seat its row names. Whether one changed is
// added to changed. A last field that starts with '+' is the tag of a roster with more rows in another packet.
static std::vector<std::string> Take_Player_Rows(bool & changed, std::string & tag)
{
	std::vector<std::string> names;
	for (int i = 0; i < MAX_NETWORK_PLAYERS; i++) {
		char * token = strtok(NULL, ",:");
		if (token == NULL) break;
		char * handle = token;

		token = strtok(NULL, ",:");
		if (token == NULL) {
			tag = handle[0] == '+' ? handle + 1 : "";
			break;
		}
		int house = atol(token);

		token = strtok(NULL, ",:");
		if (token == NULL) break;
		int color = 0;
		unsigned int custom = 0;
		Player_Color_Parse(token, color, custom);

		token = strtok(NULL, ",:");
		if (token == NULL) break;
		int team = atol(token);

		token = strtok(NULL, ",:");
		if (token == NULL) break;
		int start = atol(token);

		if (stricmp(handle, Session.Handle) == 0 && (color != Session.PrefColor || custom != Session.PrefCustomColor) && !IsColorChangePending) {
			PMessagePrintf(-1, Fetch_String(TXT_COLOR_IN_USE));
			Session.PrefColor = color;
			Session.PrefCustomColor = custom;
		}

		if (stricmp(handle, Session.Handle) == 0) {
			IsColorChangePending = false;
		}

		names.push_back(handle);
		if (Net2SetHouseAndColor(handle, house, color, custom, team, start)) {
			changed = true;
		}
	}
	return(names);
}


// A host that changes the match takes back every guest's accept, and each guest takes back its own.
static void Take_Back_Accept(void)
{
	if (Net2GetAccept(NULL) == 1) {
		Net2SetAccept(NULL, 0);
		PMessagePrintf(-1, Fetch_String(TXT_HOST_CHANGED_OPTIONS));
		SendPublicGameopts("A0");
	}
}


static_assert(DIFF_COUNT == NetGlobal::GAMEOPT_DIFFICULTY_COUNT, "the options text checks the difficulty range the game defines");


/// <summary>
/// Decodes a public game options string sent by the host.
/// This routine applies the host's settings to the local session and refreshes the game
/// options dialog to suit. When something material has changed, everybody's accept flag is
/// cleared so that the players have to agree to the new terms. A player whose preferred
/// color has been taken is quietly moved to the one the host assigned.
/// </summary>
/// <param name="options">The encoded option string as received.</param>
/// <param name="name">Name of the player the options came from.</param>
/// <returns>bool; Did the scenario change?</returns>
bool DecodePubGameopt(char * options, char * name)
{
	static int _last_unit_count = -1;
	static int _last_tech_level = -1;
	static int _last_credits = -1;
	static int _last_ai_players = -1;
	static int _last_ai_difficulty = 1;
	static int _last_game_speed = -1;
	static bool _last_mcv_redeploy = false;
	static bool _last_allies_allowed = false;
	static bool _last_harvester_truce = false;
	static bool _last_capture_the_flag = false;
	static bool _last_fog_of_war = false;
	static bool _last_bases = false;
	static bool _last_bridge_destruction = false;
	static bool _last_goodies = false;
	static bool _last_short_game = false;
	static bool _last_crap_engineers = false;
	static bool _last_super_weapons = false;
	static bool _last_build_off_ally = false;

	static GameoptRules::RosterReaderClass _roster;

	bool do_decode = false;

	// Every value is checked before any is applied, so a text that fails changes nothing.
	NetGlobal::DecodeError const text_error = NetGlobal::Validate_Gameopt_Text(options, MAX_GAMEOPT_LENGTH, HouseTypes.Count());
	if (text_error != NetGlobal::DecodeError::NONE) {
		static NetGlobal::RejectionCounters option_drops;
		if (option_drops.Record(text_error).Count == 1) {
			DebugString("Game options dropped [%s]\n", NetGlobal::Error_Name(text_error));
		}
		return(false);
	}

	char *string = strdup(options);
	if (string == NULL) {
		return(false);
	}
	char *token = string;
	if (token[0] == 'A') {
		int status = atol(&token[1]);
		Net2SetAccept(name, status);
		free(string);
		return(false);
	}

	if (token[0] == 'S') {
		bool spectators = false;
		ComputerAIChoiceType ai;
		NetGlobal::Read_Room_Switch_Text(token, spectators, ai, Session.ExtraSeats);
		Net2Take_Spectators(spectators);
		if (Session.Options.ComputerAI != ai) {
			Session.Options.ComputerAI = ai;
			Take_Back_Accept();
		}
		free(string);
		return(false);
	}

	if (token[0] == 'C') {
		ComputerSeatListType seats;
		if (Computer_Seats_From_Text(token + 1, seats) && seats != Session.ComputerSeats) {
			Session.ComputerSeats = seats;
			Take_Back_Accept();
		}
		free(string);
		return(false);
	}

	if (token[0] == 'W') {
		NetGlobal::LateSpectators choice;
		if (NetGlobal::Read_Late_Spectator_Text(options, choice) && Watch_Live_Hear(choice)) {
			Take_Back_Accept();
		}
		free(string);
		return(false);
	}

	if (token[0] == 'L') {
		if (Lan_Lobby_Take_Text(token)) {
			Take_Back_Accept();
		}
		free(string);
		return(false);
	}

	if (token[0] == 'P') {
		std::string const tag = strtok(token + 1, ",");
		std::string unused;
		if (_roster.Take_More(Take_Player_Rows(do_decode, unused), tag)) {
			Net2_Take_Room_Names(_roster.Names());
		}
		if (do_decode) {
			Take_Back_Accept();
		}
		free(string);
		return(false);
	}

	DebugString("Decoding game options %s\n", options);

	token = strtok(token, ",");
	if (token != NULL) {
		Session.Options.UnitCount = atol(token);
	}

	token = strtok(NULL, ",");
	if (token != NULL) {
		BuildLevel = atol(token);
	}

	token = strtok(NULL, ",");
	if (token != NULL) {
		Session.Options.Credits = atol(token);
	}

	token = strtok(NULL, ",");
	if (token != NULL) {
		Session.Options.FogOfWar = atol(token) != false;
	}

	token = strtok(NULL, ",");
	if (token != NULL) {
		Session.Options.BridgeDestruction = atoi(token) != false;
	}

	token = strtok(NULL, ",");
	if (token != NULL) {
		Session.Options.Goodies = atoi(token) != false;
	}

	token = strtok(NULL, ",");
	if (token != NULL) {
		Session.Options.MCVRedeploy = atoi(token) != false;
	}

	token = strtok(NULL, ",");
	if (token != NULL) {
		Session.Options.AlliesAllowed = atoi(token) != false;
	}

	token = strtok(NULL, ",");
	if (token != NULL) {
		Session.Options.HarvTruce = atoi(token) != false;
	}

	token = strtok(NULL, ",");
	if (token != NULL) {
		Session.Options.Bases = atoi(token) != false;
	}

	token = strtok(NULL, ",");
	if (token != NULL) {
		Session.Options.CTF = atoi(token) != false;
	}

	token = strtok(NULL, ",");
	if (token != NULL) {
		Seed = atol(token);
	}

	token = strtok(NULL, ",");
	if (token != NULL) {
		Options.GameSpeed = atol(token);
	}

	token = strtok(NULL, ",");
	if (token != NULL) {
		Session.Options.AIPlayers = atol(token);
	}

	token = strtok(NULL, ",");
	if (token != NULL) {
		Session.Options.AIDifficulty = (DiffType)atol(token);
	}

	token = strtok(NULL, ",");
	if (token != NULL) {
		Session.Options.ShortGame = atol(token) != false;;
	}

	token = strtok(NULL, ",");
	if (token != NULL) {
		Session.Options.CrapEngineers = atol(token) != false;;
	}

	token = strtok(NULL, ",");
	if (token != NULL) {
		Session.Options.GameSpeed = atol(token);
	}

	token = strtok(NULL, ",");
	if (token != NULL) {
		Session.Options.SWAllowed = atol(token) != false;
	}

	token = strtok(NULL, ",");
	if (token != NULL) {
		Session.Options.BuildOffAlly = atol(token) != false;
	}

	bool same_scenario = true;
	char * scenario_field = strtok(NULL, ",");
	std::string const scenario_description = scenario_field != NULL ? GameoptRules::Unescape_Description(scenario_field) : std::string();

	token = strtok(NULL, ",");
	bool old_official = Session.ScenarioIsOfficial;
	if (token != NULL) {
		Session.ScenarioIsOfficial = atoi(token) != false;;
	}

	token = strtok(NULL, ",");
	unsigned int old_scenario_file_length = Session.ScenarioFileLength;
	if (token != NULL) {
		Session.ScenarioFileLength = atoi(token);
	}

	token = strtok(NULL, ",");
	if (token != NULL) {
		if (stricmp(Session.ScenarioFileName, token) != 0) {
			same_scenario = false;
		}
		strncpy(Session.ScenarioFileName, token, sizeof(Session.ScenarioFileName));
		strcpy(Scen->ScenarioName, Session.ScenarioFileName);
	}

	char * digest = strtok(NULL, ":");
	if (digest != NULL) {
		char const * const value = GameoptRules::Field_Digest(digest);
		if (strcmp(Session.ScenarioDigest, value) != 0) {
			same_scenario = false;
		}
		strncpy(Session.ScenarioDigest, value, sizeof(Session.ScenarioDigest)-1);
		Session.ScenarioDigest[sizeof(Session.ScenarioDigest)-1] = '\0';
	}

	if (!same_scenario || strlen(Session.Options.ScenarioDescription) == 0) {
		same_scenario = false;
		bool found = false;
		for (int i = 0; i < Session.Scenarios.Count(); i++) {
			MultiMission * scenario = Session.Scenarios[i];
			if (stricmp(Session.ScenarioFileName, scenario->Get_Filename()) == 0 && stricmp(Session.ScenarioFileName, RANDOM_MAP_FILE_NAME) != 0) {
				strcpy(Session.Options.ScenarioDescription, scenario->Description());
				found = true;
				break;
			}
		}
		if (!found && scenario_field != NULL) {
			snprintf(Session.Options.ScenarioDescription, sizeof(Session.Options.ScenarioDescription), "%s", scenario_description.c_str());
		}
		if (stricmp(Session.ScenarioFileName, RANDOM_MAP_FILE_NAME) == 0) {
			strcpy(Session.Options.ScenarioDescription, Fetch_String(TXT_RANDOM_MAP_DESCRIPTION));
		}
	}

	// The game frame is left alone: until the match starts it is the clock of the battle behind the menus.
	Scen->Scenario = -1;
	Session.CommProtocol = DEFAULT_COMM_PROTOCOL;

	if (old_official != Session.ScenarioIsOfficial || old_scenario_file_length != Session.ScenarioFileLength) {
		same_scenario = false;
	}

	if (!same_scenario) {
		DebugString("Not same scenario...");
		Update_Network_Dialog_Preview();

		// The guest's own map of this file name has a title of its own; the room plays the host's.
		if (!Room_Map_Is_Here() && scenario_field != NULL && stricmp(Session.ScenarioFileName, RANDOM_MAP_FILE_NAME) != 0) {
			snprintf(Session.Options.ScenarioDescription, sizeof(Session.Options.ScenarioDescription), "%s", scenario_description.c_str());
		}
	}

	if (digest == NULL) {
		PMessagePrintf(-1, "Gameopt parse failed");
	}

	std::string roster_tag;
	std::vector<std::string> names = Take_Player_Rows(do_decode, roster_tag);
	if (_roster.Take_First(std::move(names), roster_tag)) {
		Net2_Take_Room_Names(_roster.Names());
	}

	free(string);

	if (_last_unit_count != Session.Options.UnitCount) do_decode = true;
	if (_last_tech_level != BuildLevel) do_decode = true;
	if (_last_credits != Session.Options.Credits) do_decode = true;
	if (_last_ai_players != Session.Options.AIPlayers) do_decode = true;
	if (_last_ai_difficulty != Session.Options.AIDifficulty) do_decode = true;
	if (_last_bases != Session.Options.Bases) do_decode = true;
	if (_last_bridge_destruction != Session.Options.BridgeDestruction) do_decode = true;
	if (_last_goodies != Session.Options.Goodies) do_decode = true;
	if (_last_mcv_redeploy != Session.Options.MCVRedeploy) do_decode = true;
	if (_last_allies_allowed != Session.Options.AlliesAllowed) do_decode = true;
	if (_last_harvester_truce != Session.Options.HarvTruce) do_decode = true;
	if (_last_capture_the_flag != Session.Options.CTF) do_decode = true;
	if (_last_fog_of_war != Session.Options.FogOfWar) do_decode = true;
	if (_last_short_game != Session.Options.ShortGame) do_decode = true;
	if (_last_game_speed != Session.Options.GameSpeed) do_decode = true;
	if (_last_crap_engineers != Session.Options.CrapEngineers) do_decode = true;
	if (_last_super_weapons != Session.Options.SWAllowed) do_decode = true;
	if (_last_build_off_ally != Session.Options.BuildOffAlly) do_decode = true;

	if (!same_scenario || do_decode) {
		int accept = Net2GetAccept(NULL);

		if (accept == 1) {
			Net2SetAccept(NULL, 0);

			PMessagePrintf(-1, Fetch_String(TXT_HOST_CHANGED_OPTIONS));

			char buffer[64];
			sprintf(buffer, "A0");
			SendPublicGameopts(buffer);
		}
	}


	_last_unit_count = Session.Options.UnitCount;
	_last_tech_level = BuildLevel;
	_last_credits = Session.Options.Credits;
	_last_ai_players = Session.Options.AIPlayers;
	_last_ai_difficulty = Session.Options.AIDifficulty;
	_last_allies_allowed = Session.Options.AlliesAllowed;
	_last_bridge_destruction = Session.Options.BridgeDestruction;
	_last_fog_of_war = Session.Options.FogOfWar;
	_last_goodies = Session.Options.Goodies;
	_last_bases = Session.Options.Bases;
	_last_crap_engineers = Session.Options.CrapEngineers;
	_last_super_weapons = Session.Options.SWAllowed;
	_last_build_off_ally = Session.Options.BuildOffAlly;
	_last_harvester_truce = Session.Options.HarvTruce;
	_last_mcv_redeploy = Session.Options.MCVRedeploy;
	_last_short_game = Session.Options.ShortGame;
	_last_game_speed = Session.Options.GameSpeed;
	_last_capture_the_flag = Session.Options.CTF;

	if (!same_scenario) {
		return(true);
	}
	return(false);
}


// Sets numbers to the waypoint numbers the scenario places, in ascending order, and declared_players
// to its RandomMap NumPlayers. Returns false when the scenario cannot be read; the outputs are then empty or zero.
static bool Read_Scenario_Waypoints(int index, std::vector<int> & numbers, int & declared_players, int limit = DEFAULT_START_WAYPOINTS)
{
	numbers.clear();
	declared_players = 0;
	if (index < 0 || index >= Session.Scenarios.Count()) {
		return(false);
	}

	CCFileClass file(Session.Scenarios[index]->Get_Filename());

	INIClass ini;
	if (!ini.Load(file)) {
		return(false);
	}

	// A lobby keeps to the default eight starts; a larger limit follows what the map declares.
	if (limit > DEFAULT_START_WAYPOINTS) {
		limit = std::min(limit, Start_Waypoint_Count(ini.Get_Int("Basic", "StartWaypoints", DEFAULT_START_WAYPOINTS)));
	}
	for (int i = 0; i < limit; i++) {
		char wp[32];
		sprintf(wp, "%d", i);
		if (ini.Get_Int("Waypoints", wp, -1) != -1) {
			numbers.push_back(i);
		}
	}
	declared_players = ini.Get_Int("RandomMap", "NumPlayers", 0);
	return(true);
}


/// <summary>
/// Fetches the number of starting positions a scenario offers.
/// This routine is used to check that there is somewhere to put every player before a map is
/// allowed into a multiplayer game.
/// </summary>
/// <param name="index">Index into the multiplayer scenario list.</param>
/// <returns>Returns with the number of start positions on the map. Zero is returned if the
/// scenario could not be read.</returns>
int RandomMapWaypointCount(int index)
{
	// A scenario file does not change while the game runs, and reading a large one takes a while, so the count
	// of each file is kept. The random map's file is written anew for every game and is read each time.
	static std::map<std::string, int> _known;
	bool const keep = index >= 0 && index < Session.Scenarios.Count() && stricmp(Session.Scenarios[index]->Get_Filename(), RANDOM_MAP_FILE_NAME) != 0;
	if (keep) {
		auto const found = _known.find(Session.Scenarios[index]->Get_Filename());
		if (found != _known.end()) {
			return(found->second);
		}
	}

	std::vector<int> numbers;
	int declared_players = 0;
	if (!Read_Scenario_Waypoints(index, numbers, declared_players, MAX_START_WAYPOINTS)) {
		return(0);
	}
	int const count = numbers.empty() ? std::min(declared_players, (int)MAX_START_WAYPOINTS) : static_cast<int>(numbers.size());
	if (keep) {
		_known[Session.Scenarios[index]->Get_Filename()] = count;
	}
	return(count);
}


/// <summary>
/// Lists the numbered starting positions a scenario offers, as the waypoint numbers it places.
/// A generated map declares only how many players it holds, so it offers the first that many.
/// </summary>
/// <param name="index">Index into the multiplayer scenario list.</param>
/// <returns>The waypoint numbers in ascending order; empty if the scenario could not be read.</returns>
std::vector<int> RandomMapStartPositions(int index, int limit)
{
	std::vector<int> positions;
	int declared_players = 0;
	if (!Read_Scenario_Waypoints(index, positions, declared_players, limit)) {
		return(positions);
	}

	if (positions.empty()) {
		int const count = std::min(declared_players, limit);
		for (int i = 0; i < count; i++) {
			positions.push_back(i);
		}
	}

	return(positions);
}


std::vector<UIMapPinSpot> Scenario_Start_Spots(int index, int limit)
{
	std::vector<UIMapPinSpot> spots;
	if (index < 0 || index >= Session.Scenarios.Count()) {
		return(spots);
	}

	CCFileClass file(Session.Scenarios[index]->Get_Filename());
	INIClass ini;
	if (!ini.Load(file)) {
		return(spots);
	}

	// "left,top,width,height" of a [Map] key.
	auto const read_rect = [&ini](char const * key, int (&values)[4]) {
		char text[64];
		ini.Get_String("Map", key, "", text, sizeof(text));
		return(std::sscanf(text, "%d,%d,%d,%d", &values[0], &values[1], &values[2], &values[3]) == 4);
	};
	int size[4];
	int local[4];
	if (!read_rect("Size", size) || !read_rect("LocalSize", local)) {
		return(spots);
	}

	if (limit > DEFAULT_START_WAYPOINTS) {
		limit = std::min(limit, Start_Waypoint_Count(ini.Get_Int("Basic", "StartWaypoints", DEFAULT_START_WAYPOINTS)));
	}
	for (int number = 0; number < limit; number++) {
		int const waypoint = ini.Get_Int("Waypoints", std::to_string(number).c_str(), -1);
		if (waypoint >= 0) {
			spots.push_back(UI_Map_Pin_Spot(number + 1, waypoint % 1000, waypoint / 1000, size[2], local[0], local[1], local[2], local[3]));
		}
	}
	return(spots);
}


std::vector<UIMapPinSpot> const & Scenario_Start_Spots_Named(char const * file_name)
{
	static std::string last_name;
	static std::vector<UIMapPinSpot> last_spots;
	if (file_name == nullptr) {
		file_name = "";
	}
	if (_stricmp(last_name.c_str(), file_name) != 0) {
		last_name = file_name;
		last_spots.clear();
		for (int index = 0; index < Session.Scenarios.Count() && !last_name.empty(); index++) {
			if (_stricmp(Session.Scenarios[index]->Get_Filename(), file_name) == 0) {
				last_spots = Scenario_Start_Spots(index);
				break;
			}
		}
	}
	return(last_spots);
}


/// <summary>
/// Lets the host choose the scenario for the game.
/// </summary>
/// <returns>True when the player settled on a map.</returns>
bool Scenario_Dialog(void)
{
	return(UI_Scenario_Dialog());
}


/// <summary>
/// Puts the options every machine agreed on into the globals the simulation reads, so a match
/// against other machines is played under one set of rules however it was set up.
/// </summary>
void Commit_Session_Specials(void)
{
	Special.IsHarvesterImmune = Session.Options.HarvTruce;
	Special.IsDestroyBridges = Session.Options.BridgeDestruction;
	Special.IsScrapMetal = Session.Options.ScrapMetal;
	Special.IsTGrowth = true;
	Special.IsTSpread = true;
	Special.Apply_To_Game();
}


/// <summary>
/// Performs the last setup step before a multiplayer game begins.
/// This routine copies the agreed session options into the globals the game logic actually
/// reads, so that every machine starts the scenario with the same rules in force.
/// </summary>
void PregameSetup(void)
{
	Scen->Scenario = Session.Options.ScenarioIndex;
	Frame = 0;
	Session.NumPlayers = Session.Players.Count();
	DebugString("Pregame setup for %d players.\n", Session.NumPlayers);
	Options.GameSpeed = Session.Options.GameSpeed;
	Session.CommProtocol = DEFAULT_COMM_PROTOCOL;
	Commit_Session_Specials();
}


void Show_Random_Map_Preview(void)
{
	delete MultiplayerMapPreview;
	MultiplayerMapPreview = new MapPreviewClass;
	MultiplayerMapPreview->Read_PCX_Preview("RandMap.img");
	if (MultiplayerMapPreview->Get_Preview_Surface() == NULL) {
		Update_Network_Dialog_Preview();
	}
}


// Does this machine hold the very map the room plays? A guest may have another of the same name, or none.
static bool HasRoomMap = true;

bool Room_Map_Is_Here(void)
{
	return(HasRoomMap);
}


/// <summary>
/// Updates the map preview shown in a network game dialog.
/// This routine is called whenever the selected scenario changes. A guest that does not have
/// the scenario locally asks the host for a preview instead of building one, so the picture
/// may not appear until that download arrives.
/// </summary>
/// <returns>bool; Was a preview built? None is built for a scenario this machine does not
/// hold, or for a guest whose preview has not arrived from the host yet.</returns>
bool Update_Network_Dialog_Preview(void)
{
	delete MultiplayerMapPreview;
	MultiplayerMapPreview = NULL;
	HasRoomMap = true;

	switch (Session.Type) {
		case GAME_IPX:
			if (Net2LobbyPhase == NET2_LOBBY_GUEST && !Find_Local_Scenario(Session.ScenarioFileName, Session.ScenarioFileLength, Session.ScenarioDigest, Session.ScenarioIsOfficial)) {
				HasRoomMap = false;
				GlobalPacketType packet;
				memset(&packet, 0, sizeof(packet));
				packet.Command = NET_REQ_PREVIEW;
				while (true) {
					if (Ipx.Send_Global_Message(&packet, sizeof(packet), 1, &Session.HostAddress)) {
						break;
					}
					Call_Back();
				}
				while (Ipx.Global_Num_Send() != 0) {
					Call_Back();
				}
				return(false);
			}
			break;
	}

	bool unavailable = CCFileClass(Session.ScenarioFileName).Is_Available() == false;
	if (unavailable) {
		if (MultiplayerMapPreview != NULL) {
			delete MultiplayerMapPreview;
			MultiplayerMapPreview = NULL;
		}
		return(false);
	}

	if (MultiplayerMapPreview != NULL) {
		delete MultiplayerMapPreview;
		MultiplayerMapPreview = NULL;
	}
	MultiplayerMapPreview = new MapPreviewClass;
	if (MultiplayerMapPreview == NULL) {
		return(false);
	}

	MultiplayerMapPreview->Read_INI_Preview(Session.ScenarioFileName);
	return(true);
}



/// <summary>
/// Receives the random map preview image from the host.
/// This is the guest side of the preview handshake. The host is told that this machine is
/// ready, the compressed preview file is downloaded, and the decompressed image becomes the
/// preview shown in the multiplayer dialog.
/// </summary>
void Receive_Random_Map_Preview(void)
{
	Ipx.Set_Timing(50, -1, 5000);
	DebugString("Starting map preview download\n");

	GlobalPacketType packet;
	memset(&packet, 0, sizeof(packet));
	packet.Command = NET_PREVIEW_ACK;
	DebugString("Sending preview mode acks\n");
	while (true) {
		if (Ipx.Send_Global_Message(&packet, sizeof(packet), 1, &Session.HostAddress)) {
			break;
		}
		Call_Back();
	}
	while (Ipx.Global_Num_Send() != 0) {
		Call_Back();
	}
	DebugString("Preview mode acks sent\n");

	Session.GAddress = Session.HostAddress;
	DebugString("Calling Get_File_From_Host to receive the file download\n");
	bool other_file = false;
	bool got_file = Get_File_From_Host(NetGlobal::Expected_Preview(), false, other_file);
	if (!got_file) {
		DebugString("got_file is false. Download failed\n");
		Ipx.Set_Timing(TIMER_SECOND / 2, -1, 10 * TIMER_SECOND);
		return;
	}

	DebugString("Loading the compressed preview image\n");
	CDFileClass file(PREVIEW_FILE_NAME);
	int const size = file.Size();
	if (size <= 0 || size > NetGlobal::MAX_PREVIEW_BYTES) {
		DebugString("The preview file has an unusable size; ignoring it\n");
		Ipx.Set_Timing(TIMER_SECOND / 2, -1, 10 * TIMER_SECOND);
		return;
	}
	std::vector<char> buffer(size);
	int preview_size = 0;
	if (file.Read(buffer.data(), size) != size
		|| NetGlobal::Validate_Preview_File(buffer.data(), buffer.size(), preview_size) != NetGlobal::DecodeError::NONE) {
		DebugString("The preview file is unreadable or has an invalid header; ignoring it\n");
		Ipx.Set_Timing(TIMER_SECOND / 2, -1, 10 * TIMER_SECOND);
		return;
	}

	DebugString("Decompressing the preview image\n");

	BufferStraw bstraw(buffer.data() + sizeof(int), size - static_cast<int>(sizeof(int)));
	LZOStraw lzostraw(LZOStraw::DECOMPRESS);
	lzostraw.Get_From(&bstraw);
	std::vector<char> preview(preview_size);
	int const produced = lzostraw.Get(preview.data(), preview_size);
	if (produced != preview_size || NetGlobal::Validate_Preview_Image(preview.data(), preview.size()) != NetGlobal::DecodeError::NONE) {
		DebugString("The preview image is invalid; ignoring it\n");
		Ipx.Set_Timing(TIMER_SECOND / 2, -1, 10 * TIMER_SECOND);
		return;
	}

	DebugString("Creating the new preview surface\n");
	if (MultiplayerMapPreview) {
		delete MultiplayerMapPreview;
	}
	MultiplayerMapPreview = new MapPreviewClass;
	MultiplayerMapPreview->Create_Preview_Surface(preview.data());

	Ipx.Set_Timing(TIMER_SECOND / 2, -1, 10 * TIMER_SECOND);
}


/// <summary>
/// Sets the session's scenario information from the scenario list.
/// This routine is used whenever the host picks a different map. If the scenario file is not
/// on the hard drive, the player is asked for the disk that holds it, and the selection
/// fails if that disk cannot be made available.
/// </summary>
/// <param name="index">Index into the multiplayer scenario list, or -1 to clear the
/// selection.</param>
/// <returns>bool; Was the scenario information set?</returns>
bool Set_Scenario_Info_From_Index(int index)
{
	if (index == -1) {
		Select_Scenario_Session(-1);
		return(false);
	}

	bool unavailable = CCFileClass(Session.Scenarios[index]->Get_Filename()).Is_Available() == false;

	if (unavailable) {
		DebugString("Error - the file of scenario %s is not found\n", Session.Scenarios[index]->Get_Filename());
		WWMessageBox().Process(TXT_UNABLE_READ_SCENARIO, TXT_OK);
		return(false);
	}

	Select_Scenario_Session(index);
	strcpy(Scen->ScenarioName, Session.ScenarioFileName);
	return(true);
}


/// <summary>
/// Copies a scenario's description, digest, file name and size into the session. The loaded
/// scenario is not touched, and nothing is shown, so a lobby can use it while a game is not running.
/// </summary>
/// <param name="index">Index into the multiplayer scenario list, or -1 to clear the session's fields.</param>
/// <remarks>The caller checks that the file is on hand and sets Session.Options.ScenarioIndex.</remarks>
void Select_Scenario_Session(int index)
{
	if (index == -1) {
		Session.ScenarioFileName[0] = '\0';
		Session.ScenarioDigest[0] = '\0';
		Session.ScenarioFileLength = 0;
		Session.ScenarioIsOfficial = 0;
		Session.Options.ScenarioDescription[0] = '\0';
		return;
	}

	strcpy(Session.Options.ScenarioDescription, Session.Scenarios[index]->Description());
	strcpy(Session.ScenarioDigest, (Session.Scenarios[index])->Get_Digest());
	strcpy(Session.ScenarioFileName, (Session.Scenarios[index])->Get_Filename());
	Session.ScenarioIsOfficial = Session.Scenarios[index]->Get_Official();
	Session.ScenarioFileLength = CCFileClass(Session.ScenarioFileName).Size();
}


/// <summary>
/// Finds the first multiplayer scenario whose file is on hand.
/// </summary>
/// <returns>The index into the scenario list, or -1 when none is on hand.</returns>
int First_Available_Scenario(void)
{
	for (int index = 0; index < Session.Scenarios.Count(); index++) {
		if (CCFileClass(Session.Scenarios[index]->Get_Filename()).Is_Available()) {
			return(index);
		}
	}
	return(-1);
}


bool Map_Is_Shipped(char const * filename)
{
	if (stricmp(filename, RANDOM_MAP_FILE_NAME) == 0) {
		return(false);
	}
	// A loose file is the one the game opens, also when an archive holds the name.
	CCFileClass file(filename);
	if (file.CDFileClass::Is_Available()) {
		std::string const path = file.File_Name();
		std::vector<ModClass> const & mods = Active_Mods();
		return(std::any_of(mods.begin(), mods.end(), [&path](ModClass const & mod) { return(Starts_With_No_Case(path, mod.Folder)); }));
	}
	return(MFCD::Offset(filename));
}


/// <summary>
/// Finds the multiplayer scenario with a file name, if its file is on hand. The name is compared
/// without regard to case.
/// </summary>
/// <param name="filename">The scenario's file name; an empty name finds nothing.</param>
/// <returns>The index into the scenario list, or -1 when no scenario with that name is on hand.</returns>
int Find_Available_Scenario(char const * filename)
{
	if (filename == NULL || filename[0] == '\0') {
		return(-1);
	}

	for (int index = 0; index < Session.Scenarios.Count(); index++) {
		if (stricmp(Session.Scenarios[index]->Get_Filename(), filename) == 0 && CCFileClass(Session.Scenarios[index]->Get_Filename()).Is_Available()) {
			return(index);
		}
	}
	return(-1);
}


/// <summary>
/// Sends the random map preview image to the guests.
/// Only a generated map needs this -- an ordinary scenario's preview is built from the map
/// file the guest already holds. The guests are put into preview receive mode and, once they
/// have all answered, the compressed image is handed to the remote file sender.
/// </summary>
/// <remarks>Only the game host should call this routine.</remarks>
void Send_Preview_To_Guests(void)
{
	CDTimerClass<SystemTimerClass> response_timer;

	if (MultiplayerMapPreview != NULL && stricmp(Session.ScenarioFileName, RANDOM_MAP_FILE_NAME) == 0 && Session.Players.Count() > 1) {
		DebugString("Starting map preview upload\n");

		GlobalPacketType packet;
		memset(&packet, 0, sizeof(packet));
		packet.Command = NET_PREVIEW_MODE;
		strcpy(packet.Name, Session.Handle);

		Ipx.Set_Timing(50, -1, 5000);
		response_timer = TIMER_SECOND * 20;

		for (int i = 1; i < Session.Players.Count(); i++) {
			Ipx.Send_Global_Message(&packet, sizeof(packet), 1, &Session.Players[i]->Address);
			Call_Back();
		}

		while (Ipx.Global_Num_Send() != 0 && response_timer) {
			Call_Back();
		}

		if (response_timer) {
			IPXAddressClass sender_address;
			bool responses[MAX_NETWORK_PLAYERS];
			memset(responses, 0, sizeof(responses));
			int num_responses = 0;

			response_timer = TIMER_SECOND * 30;
			DebugString("Waiting for %d players to signal ready to receive\n", Session.Players.Count() - 1);

			while (num_responses < Session.Players.Count() - 1 && response_timer) {

				Call_Back();

				GlobalPacketType response = {};
				int length = 455;
				unsigned short product_id;

				if (Ipx.Get_Global_Message(&response, sizeof(response), &length, &sender_address, &product_id)) {
					if (response.Command == NET_PREVIEW_ACK) {
						for (int j = 1; j < Session.Players.Count(); j++) {
							if (sender_address == Session.Players[j]->Address) {
								if (!responses[j]) {
									responses[j] = true;
									num_responses++;
								}
								break;
							}
						}
					}
				}
			}

			if (num_responses == Session.Players.Count() - 1) {
				if (MultiplayerMapPreview != NULL) {
					DebugString("Creating low-res preview image\n");

					int size = 0;
					unsigned * preview = MultiplayerMapPreview->Create_Paletted_Preview(64, size);
					DebugString("Preview size is %d bytes\n", size);

					unsigned * buffer = new unsigned[size];
					BufferPipe bpipe(buffer, size * sizeof(unsigned));

					LZOPipe lzopipe(LZOPipe::COMPRESS);
					lzopipe.Put_To(&bpipe);
					int comp_size = lzopipe.Put(preview, size);
					comp_size += lzopipe.End();

					DebugString("Compressed preview image is %d bytes\n", comp_size);

					CDFileClass file(PREVIEW_FILE_NAME);
					if (file.Is_Available()) {
						file.Delete();
					}

					file.Open(RawFileClass::WRITE);
					file.Write(&size, sizeof(size));
					file.Write(buffer, comp_size);
					file.Close();
					delete [] buffer;

					DebugString("Calling Send_Remote_File to send the preview\n");
					Send_Remote_File(PREVIEW_FILE_NAME, true, false);
					Ipx.Set_Timing(TIMER_SECOND / 2, -1, 10 * TIMER_SECOND);
				}
			}
		}
	}
}


/// <summary>
/// Fetches a digest string for the current random map seed.
/// A generated map has no file to checksum, so this routine builds the identity string that
/// stands in for one. It is what lets the multiplayer scenario checks tell one generated map
/// from another. The map description is deliberately left out -- renaming a map does not
/// make it a different map.
/// </summary>
/// <param name="digest">Buffer to fill in with the digest string.</param>
/// <param name="bufsize">Size of the destination buffer.</param>
void CalcRandomMapDigest(char * digest, int bufsize)
{
	unsigned char * data;
	char description[sizeof(RandomMapGen.SeedData.MapDescription)];
	int size;
	unsigned char *bytes;
	unsigned int val;
	unsigned int hibit;
	unsigned int checksum = 0;

	memcpy(description, RandomMapGen.SeedData.MapDescription, sizeof(description));

	/// Hash all of SeedData except UseTransitions
	data = (unsigned char *)&RandomMapGen.SeedData.Biome;
	size = (sizeof(RandomMapGen.SeedData) - offsetof(MapSeedClass, Biome) - sizeof(RandomMapGen.SeedData.UseTransitions));
	memset(RandomMapGen.SeedData.MapDescription, '\0', sizeof(description));

	while (size > 0) {
		hibit = checksum >> 31;
		if (size >= 4) {
			val = (*(unsigned int *)data);
			checksum <<= 1;
			checksum += val;
			checksum += hibit;
			data += sizeof(unsigned int);
			size -= sizeof(unsigned int);
		} else {
			val = 0;
			bytes = data;
			while (size) {
				val <<= 8;
				val |= (*bytes++);
				size--;
			}
			checksum <<= 1;
			checksum += val;
			checksum += hibit;
		}
	}

	// The RMGMD.INI settings shape the map as well, so a preview cached under other settings is not reused.
	checksum += (unsigned int)Load_RMG_Settings().Unique_ID();

	snprintf(digest, bufsize, "%08X", checksum);
	memcpy(RandomMapGen.SeedData.MapDescription, description, sizeof(description));
}


/// <summary>
/// Creates a new random map for a multiplayer game.
/// This routine prompts the host with the random map generator, saves the resulting seed out
/// under the random map file name, and makes sure the map has an entry in the scenario list
/// so that it can be picked like any other map.
/// </summary>
/// <returns>Returns with the scenario list index of the random map. Zero is returned if the
/// player backed out of the generator.</returns>
int CreateRandomMap(void)
{
	bool const battle = Shellmap_Running();
	int result;
	if (Session.Type == GAME_IPX || Session.Type == GAME_INTERNET) {
		result = Do_Random_Map_Dialog(Net2Callback);
	} else {
		result = Do_Random_Map_Dialog(MapGen_Call_Back);
	}
	if (battle) {
		Shellmap_Start();
	}

	if (result != IDOK) {
		return(0);
	}

	IsRandomMap = true;
	RandomMapGen.SeedData.Save(RANDOM_MAP_FILE_NAME);

	delete MultiplayerMapPreview;
	MultiplayerMapPreview = new MapPreviewClass;
	MultiplayerMapPreview->Read_PCX_Preview("RandMap.img");

	int index;
	bool found = false;
	for (index = 0; index < Session.Scenarios.Count(); index++) {
		if (stricmp(Session.Scenarios[index]->Get_Filename(), RANDOM_MAP_FILE_NAME) == 0) {
			found = true;
			break;
		}
	}

	if (!found) {
		char digest[RANDOM_MAP_DIGEST_SIZE];
		CalcRandomMapDigest(digest, sizeof(digest));
		MultiMission * scenario = new MultiMission(RANDOM_MAP_FILE_NAME, RandomMapGen.SeedData.MapDescription, digest);
		Session.Scenarios.Add(scenario);
	} else {
		Session.Scenarios[index]->Set_Description(RandomMapGen.SeedData.MapDescription);
	}

	return(index);
}
