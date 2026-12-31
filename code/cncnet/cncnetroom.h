/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The state of one CnCNet game room and the OpenYR room protocol. The host
// owns the options and the player list; guests ask for changes and the host
// sends back what it accepted. The protocol travels as CTCP messages inside
// the keyed room channel, so the room looks like any private YR game from
// outside it.

#pragma once

#include "buildidentity.h"
#include "cncnet/ircclient.h"
#include "lobbymodes.h"
#include "playerlimits.h"
#include "spectators.h"

#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <string_view>
#include <cstddef>
#include <vector>


// Raised when the room messages change in a way older builds cannot read.
inline constexpr int CNCNET_ROOM_PROTOCOL = 1;


// The longest room message line, in bytes, the host sends. A chat server cuts a relayed line at 512 bytes
// after it adds the sender's prefix (60 to 80 bytes) and the line end, so a longer line arrives cut.
inline constexpr std::size_t CNCNET_ROOM_LINE_LIMIT = 430;


// The options, the roster and the start message of a room travel in pieces when they do not fit one line. The last two
// always do in a room above MAX_CNCNET_PLAYERS people. A piece is "<set>;<index>;<count>;<text>"; the texts of one set's pieces, joined by the
// separator, are the whole text.
// A set number grows with each message, so a piece of an older set that arrives late is ignored.
struct CnCNetRoomPiecesType
{
	std::vector<std::string> Pieces;
	std::string Problem;        // Why the text could not be split, such as one item longer than a line; empty on success.
};

CnCNetRoomPiecesType CnCNet_Split_Room_Text(std::string const & channel, std::string_view command, std::string_view text,
	char separator, uint32_t set);


// Puts the pieces of one kind of room message back together, whatever order they arrive in. It follows the newest set it
// has seen and drops pieces of older sets; a set with a piece missing stays incomplete until a newer set replaces it.
class CnCNetRoomPiecesReaderClass
{
	public:
		// True when this piece completed its set; the whole text is then in text.
		bool Add(std::string_view arguments, char separator, std::string & text);

	private:
		uint32_t Set = 0;
		bool Seen = false;
		bool Done = false;
		std::vector<std::string> Parts;
		std::vector<bool> Have;
};


enum class CnCNetRoomStatus
{
	JOINING,        // The room channel is not joined yet.
	WAITING_HOST,   // Joined; the host has not answered the hello yet.
	IN_ROOM,        // The host has sent the options and the player list.
	STARTING,       // The host has started the game.
	CLOSED          // The room ended; the status text says why.
};


// The side of a player who watches the match; such a player has no start and no team.
constexpr int CNCNET_SPECTATOR_SIDE = LOBBY_SPECTATOR_SIDE;


struct CnCNetRoomPlayerType
{
	std::string Name;
	int Side = -1;      // -1 is random; CNCNET_SPECTATOR_SIDE watches.
	int Color = -1;     // -1 is random.
	int Start = -1;     // -1 is random.
	int Team = -1;      // -1 is no team.
	bool Ready = false;
	bool Host = false;
	bool OpenYR = false;    // Said hello, so it runs OpenYR whatever its build.
	// The build it announced; empty for an older build that announced none. Only the id is in the player list, so a
	// guest knows no names but its own and the host's.
	BuildIdentity Build;
	// Host only, never on the wire: what the player last reported about its copy of the room's options (OYRFILES). The
	// digest says which options the report is about; the problem is empty when the player has the map and files.
	std::string FilesDigest;
	std::string FilesProblem;
};


// Limits the host checks a guest's requests against.
struct CnCNetRoomLimitsType
{
	int Sides = 10;
	int Colors = 8;
	int Starts = 8;
	int Teams = 4;
	// The seats of the match, people and computer players together. A room holds more than MAX_CNCNET_PLAYERS people
	// only while every player listed runs the host's build; see CnCNetRoomClass::Wide_Admission.
	int MaxPlayers = 8;
	// What a co-op or challenge map fixes: the countries, colors and starts a person may not take, and no teams.
	LobbyLayoutType Layout;
	// The countries in the order the lobby lists them, from which a person on a barred one is given another.
	std::vector<int> Countries;
};


struct CnCNetRoomConfigType
{
	std::string OwnNick;
	std::string Channel;
	std::string Key;            // Room password; empty uses CnCNet_Room_Key(Channel).
	std::string HostNick;       // Guests only.
	BuildIdentity Build;        // The build this machine announces.
	std::string Notice;         // Host only: said in the channel once for every player who joins; empty says nothing.
	CnCNetRoomLimitsType Limits;
	uint64_t HelloTimeoutMS = 20000;
	// Guest only: whether this machine can play a match with the host's current options. A start is
	// ignored while it returns false. Empty accepts every start.
	std::function<bool(std::map<std::string, std::string> const &)> Options_Playable;
	// Guest only: why this machine will not play the match a start message describes, in plain words, or
	// empty to play it. It gets the start message's fields. A refused start leaves the guest in the room,
	// which shows the reason through Take_Problem. Empty accepts every start.
	std::function<std::string(std::map<std::string, std::string> const &)> Start_Refusal;
	// Guest only: why this machine lacks something the room's options need, such as the map or a mod's files, in plain
	// words, or empty when it has it all. The guest reports it to the host so the host knows whether it can force a start.
	std::function<std::string(std::map<std::string, std::string> const &)> Files_Problem;
};


enum class CnCNetRoomSendKind
{
	CTCP,
	MODE,
	KICK,
	PART,
	SAY                         // Chat text to the channel; Text is the line.
};


struct CnCNetRoomSendType
{
	CnCNetRoomSendKind Kind;
	std::string Target;
	std::string Command;        // CTCP command, or the kicked nick.
	std::string Text;           // CTCP arguments or the kick reason.
	std::string QueueKey;       // A queued send with the same key is replaced.
	std::vector<std::string> Modes;     // MODE only: the mode change and its parameters, one entry each.
};


class CnCNetRoomClass
{
	public:
		static CnCNetRoomClass Host(CnCNetRoomConfigType config, std::map<std::string, std::string> options, uint64_t now);
		static CnCNetRoomClass Guest(CnCNetRoomConfigType config, uint64_t now);

		bool Is_Host(void) const { return(IsHost); }
		CnCNetRoomStatus Status(void) const { return(CurrentStatus); }
		std::string const & Status_Text(void) const { return(StatusText); }
		std::string const & Channel(void) const { return(Config.Channel); }
		std::string const & Key(void) const { return(Config.Key); }
		std::vector<CnCNetRoomPlayerType> const & Players(void) const { return(PlayerList); }
		std::map<std::string, std::string> const & Options(void) const { return(OptionList); }
		std::map<std::string, std::string> const & Start_Info(void) const { return(StartList); }

		// The options as they were when the match started; later changes do not touch it.
		std::map<std::string, std::string> const & Start_Options(void) const { return(StartOptions); }
		CnCNetRoomPlayerType const * Find_Player(std::string const & name) const;

		// People in the room who play and who watch, and whether the host lets people watch (Options key "Spectators").
		int Playing_Count(void) const;
		int Watching_Count(void) const;
		bool Spectators_On(void) const;
		// The people the room admits, players and spectators together.
		int People_Cap(void) const { return(Room_People_Cap(Config.Limits.MaxPlayers, Spectators_On())); }
		// Host only: whether the players and the computer players the options name make two sides that can fight.
		std::string Sides_Note(void) const;
		uint64_t Revision(void) const { return(Changes); }

		// Why a listed player cannot play with this room's build, in plain words; empty when it can.
		// The host compares each player with its own build; a guest compares with the host's row.
		std::string Build_Problem(CnCNetRoomPlayerType const & player) const;

		// Guest only: the host's row names a different build than ours.
		bool Build_Differs_From_Host(void) const;

		// Which builds this machine and a listed player, or the host, have and who has to update.
		std::string Build_Difference(CnCNetRoomPlayerType const & player) const;
		std::string Host_Build_Difference(void) const;

		// A guest acts on a start only when it is ready (or the host names it as forced), the start comes from the host,
		// its build matches the host's and Options_Playable accepts the host's options. A start for a guest that is
		// neither ready nor named is ignored. A start the guest cannot play, such as one that Start_Refusal refuses, is
		// declined: the reason becomes the room's problem text and goes to the host (OYRDECLINE).
		// The host then cancels the match (OYRABORT) while it is still starting, see Match_Aborted.
		void Apply(IRCEventType const & event, uint64_t now);
		void Tick(uint64_t now);

		// Our own setup. A guest sends it to the host as a request; the host
		// checks its own choices against the same limits. The host starts on
		// the first colour and gives each guest the first free one.
		void Request_Setup(int side, int color, int start, int team);
		void Set_Ready(bool ready);

		// Guest only: we asked to be ready and the host has not confirmed it yet. It ends with the host's answer, with changed
		// options or a changed setup of our own, or after 15 seconds without an answer.
		bool Ready_Asked(void) const;

		// Host only.
		void Set_Options(std::map<std::string, std::string> options);
		void Set_Limits(CnCNetRoomLimitsType const & limits);
		void Remove_Player(std::string const & name, std::string const & reason);
		bool Can_Start(void) const;

		// Host only: the guests who are not ready, in list order. A guest on another build is not counted: it is blocked,
		// not waited for.
		std::vector<std::string> Not_Ready(void) const;

		// Host only: why Start cannot go ahead with the guests who are not ready, in plain words, or empty when it can.
		// It says "Everyone is ready." when there is nobody to force. A guest can be forced when it has said hello on the
		// host's build, has reported that it holds the room's map and files, and shares no colour with another player.
		std::string Force_Problem(void) const;

		// Host only: removes the player as Remove_Player does and refuses the nick for the rest of this room's session.
		// The channel gets a ban on "<nick>!*@*" first (MODE +b), so the chat network keeps the nick out as well, and
		// Admit refuses the nick should it get in anyway. A ban is never written to a file.
		void Ban_Player(std::string const & name, std::string const & reason);
		bool Is_Banned(std::string const & name) const;
		std::vector<std::string> const & Banned(void) const { return(BanList); }

		// Host only: locks the room, so nobody new gets in (MODE +i, the channel's invite-only mode, with the players
		// already in staying), or unlocks it again (MODE -i). The game list shows a locked room with its padlock.
		void Set_Locked(bool locked);
		bool Locked(void) const { return(IsLocked); }

		// Host only, and never sent to anybody: whether the host's screen starts the match by itself the moment
		// Can_Start holds, which is when every guest is ready.
		void Set_Auto_Start(bool on) { AutoStart = on; }
		bool Auto_Start(void) const { return(AutoStart); }
		bool Auto_Start_Due(void) const { return(IsHost && AutoStart && Can_Start()); }

		// Host only: how many people have joined the channel but not said hello yet; they hold the start back.
		std::size_t Pending_Count(void) const { return(Pending.size() + Waiting.size()); }

		// False when the room cannot start or a part of the start message would pass CNCNET_ROOM_LINE_LIMIT; Take_Problem
		// then says why in the second case. With guests who are not ready the start goes ahead only when Force_Problem is
		// empty and named holds every one of them, so it never starts with a player the host was not asked about. The
		// start message lists them (Forced), which is how a guest that is not ready knows it may play.
		bool Start(std::map<std::string, std::string> info, std::vector<std::string> const & named = {});

		// Whether our own copy started without us being ready: the host forced it. Cleared when the room is back.
		bool Started_Forced(void) const { return(ForcedSelf); }

		// While a started match has not run long, it can be cancelled: a guest that cannot play it declines (OYRDECLINE)
		// and the host tells everybody (OYRABORT). The service ends the match copy and returns to the room when this holds.
		bool Match_Aborted(void) const { return(Aborted); }
		std::string const & Abort_Reason(void) const { return(AbortText); }

		// Tells the room why this machine will not play a match it was started into: a guest tells the host, and the host
		// tells the guests. The service calls it for a failure that comes after the room accepted the start, such as a map
		// that cannot be opened.
		void Decline_Start(std::string const & reason);

		// A problem the player should be told about, in plain words, such as a message that was too long to send
		// or a start a guest refused.
		// Empty when there is none; reading it clears it.
		std::string Take_Problem(void);

		// After our copy of a started match has ended: back in the room with every
		// guest unready, so the same players can set up another match.
		void Return_To_Room(void);

		void Leave(void);

		std::vector<CnCNetRoomSendType> Take_Outgoing(void);

		static std::string Encode_Map(std::map<std::string, std::string> const & values);
		static std::string Options_Digest(std::map<std::string, std::string> const & options);
		static std::map<std::string, std::string> Decode_Map(std::string_view text);
		static std::string Encode_Players(std::vector<CnCNetRoomPlayerType> const & players);
		static std::vector<CnCNetRoomPlayerType> Decode_Players(std::string_view text);

	private:
		struct PendingType
		{
			std::string Nick;
			uint64_t JoinedAt;
		};

		// A player that said hello on the host's build while the room held MAX_CNCNET_PLAYERS and could grow; it is
		// seated once every player listed has proved to be on the host's build.
		struct WaitingType
		{
			CnCNetRoomPlayerType Player;
			uint64_t HelloAt;
		};

		CnCNetRoomClass(void) = default;

		void Apply_Joined(IRCEventType const & event, bool here, bool own, uint64_t now);
		void Apply_Parted(IRCEventType const & event, bool here, bool own);
		void Apply_Kicked(IRCEventType const & event, bool here);
		void Apply_Nick_Changed(IRCEventType const & event, bool own);
		void Apply_CTCP(IRCEventType const & event, bool here, bool own);
		void Host_Message(IRCEventType const & event);
		void Host_Hello(IRCEventType const & event);
		void Host_Request(CnCNetRoomPlayerType & player, IRCEventType const & event);
		void Host_Ready(CnCNetRoomPlayerType & player, IRCEventType const & event);
		void Guest_Message(IRCEventType const & event);
		void Guest_Options(std::string const & text);
		void Guest_Options_Piece(IRCEventType const & event);
		void Guest_Players(IRCEventType const & event);
		void Guest_Player_Piece(IRCEventType const & event);
		void Guest_Start_Piece(IRCEventType const & event);
		void Guest_Build(IRCEventType const & event);
		void Guest_Refuse(IRCEventType const & event);
		void Guest_Start(std::string const & text);
		void Guest_Abort(IRCEventType const & event);
		void Host_Files(CnCNetRoomPlayerType & player, IRCEventType const & event);
		void Host_Decline(CnCNetRoomPlayerType & player, IRCEventType const & event);
		void Report_Files(void);
		void Decline(std::string const & reason);
		void Forget_Start(void);
		void Seat_Waiting(uint64_t now);
		bool Everyone_On_Host_Build(void) const;
		// A room whose seats are all taken, or that has a spectator, lets more people in than it has seats.
		bool Spectator_Room(void) const { return(Spectators_On() && People_Cap() > MAX_CNCNET_PLAYERS && (Playing_Count() >= Config.Limits.MaxPlayers || Watching_Count() > 0)); }
		bool Wide_Room(void) const { return(Config.Limits.MaxPlayers > MAX_CNCNET_PLAYERS || Spectator_Room()); }
		bool Wide_List(void) const { return(PlayerList.size() > static_cast<std::size_t>(MAX_CNCNET_PLAYERS)); }
		void Send_Channel_Limit(void);
		void Player_Left(std::string const & nick);
		void Forget_Pending(std::string const & nick);
		void Say_Notice(uint64_t now);
		void Refuse(std::string const & nick, std::string const & reason);
		void Seat_Joiner(CnCNetRoomPlayerType player);
		bool Admit(CnCNetRoomPlayerType const & player);
		CnCNetRoomPlayerType const * Host_Player(void) const;
		bool Setup_Allowed(CnCNetRoomPlayerType const & player, int side, int color, int start, int team) const;
		void Apply_Setup(CnCNetRoomPlayerType & player, int side, int color, int start, int team);
		// Moves a person off a country, color, team or start that the layout does not let them take.
		void Settle_Player(CnCNetRoomPlayerType & player) const;
		void Clear_Ready(void);
		void Take_Players(std::vector<CnCNetRoomPlayerType> players);
		void Send_Part(void);
		void Send_CTCP(std::string const & command, std::string const & arguments, std::string const & key = std::string());
		bool Send_Whole(char const * command, char const * piece_command, std::string const & arguments, char separator,
			std::string const & key, bool in_pieces, std::string & problem);
		void Send_Options(void);
		void Send_Players(void);
		void Close(std::string const & reason);
		void Changed(void) { ++Changes; }
		CnCNetRoomPlayerType * Player(std::string const & name);

		CnCNetRoomConfigType Config;
		bool IsHost = false;
		CnCNetRoomStatus CurrentStatus = CnCNetRoomStatus::JOINING;
		std::string StatusText;
		uint64_t JoinedAt = 0;
		std::vector<CnCNetRoomPlayerType> PlayerList;
		std::vector<PendingType> Pending;
		bool IsNoticeDue = false;       // Someone joined whom the notice has not reached.
		uint64_t NextNotice = 0;
		std::vector<WaitingType> Waiting;
		uint64_t Now = 0;
		uint32_t PieceSet = 0;
		int ChannelLimit = 0;
		CnCNetRoomPiecesReaderClass OptionPieces;
		CnCNetRoomPiecesReaderClass PlayerPieces;
		CnCNetRoomPiecesReaderClass StartPieces;
		std::vector<std::string> BanList;
		bool IsLocked = false;
		bool AutoStart = false;
		// A start can be cancelled for this long after it began, in the clock's milliseconds (see Match_Aborted).
		uint64_t StartedAt = 0;
		bool ForcedSelf = false;
		bool Aborted = false;
		std::string AbortText;
		// Guest only: what was last reported to the host about the files, and when it is looked at again.
		std::string FilesSent;
		bool FilesDirty = true;
		uint64_t NextFilesCheck = 0;
		bool ReadyAsked = false;
		uint64_t ReadyAskedAt = 0;
		// Guest only: the build a host on another one named to us. Beta 37 and older hosts name none.
		BuildIdentity HostBuild;
		std::map<std::string, std::string> OptionList;
		std::map<std::string, std::string> StartList;
		std::map<std::string, std::string> StartOptions;
		std::vector<CnCNetRoomSendType> Outgoing;
		uint64_t Changes = 0;
		std::string ProblemText;
		bool PlayersTooLong = false;
		bool OptionsTooLong = false;
};


// The length in bytes of the chat line a room message becomes, with its line end.
std::size_t CnCNet_Room_Line_Length(std::string const & channel, std::string_view command, std::string_view arguments);


// The index in local_files of the map file a host's Map option names, matched without regard to case by plain
// file name. -1 when the name has a path, a drive, a stream or a parent reference, or is not in local_files.
int CnCNet_Find_Local_Map(std::string_view named, std::vector<std::string> const & local_files);


// The ranges a room's numeric game options are held to. The lobby screen and the spawn file clamp with the same
// ranges, so a guest's screen and its game show the same value.
inline constexpr int CNCNET_MIN_CREDITS = 2500;
inline constexpr int CNCNET_MIN_UNIT_COUNT = 1;
inline constexpr int CNCNET_MAX_UNIT_COUNT = 10;
inline constexpr int CNCNET_MIN_TECH_LEVEL = 1;
inline constexpr int CNCNET_MAX_GAME_SPEED = 6;
inline constexpr int CNCNET_MAX_AI_PLAYERS = MAX_MATCH_HOUSES - 2;
inline constexpr int CNCNET_MAX_AI_DIFFICULTY = 2;


// The computer players a room of this many seats may hold: up to six when it holds MAX_CNCNET_PLAYERS or fewer, as it
// always has, and every seat but two above that.
int CnCNet_Max_AI_Players(int seats);


// The rules' ceilings for credits and tech level, which the room options are held to.
struct CnCNetRuleLimitsType
{
	int MaxCredits;
	int MaxTechLevel;
};


// The whole number a host sent for an option, held between low and high. fallback when the option is absent or
// is not a whole number; a number too large for an int counts as its sign's limit.
int CnCNet_Option_Number(std::map<std::string, std::string> const & options, std::string const & key, int fallback, int low, int high);


// Why a password cannot key a room, in plain words; empty when it can. A space, a comma or a control character
// would split the channel mode or the join into more parameters, and a leading colon would make the join read the rest as text.
std::string CnCNet_Room_Password_Problem(std::string_view password);


// A room channel name from a random number: the prefix, "#cncnet-yr-game" by default, and seven digits.
std::string CnCNet_Room_Channel(uint32_t random, std::string const & prefix = "#cncnet-yr-game");
