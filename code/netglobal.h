/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "session.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>


// The picture of a random map that a LAN host sends.
inline constexpr char PREVIEW_FILE_NAME[] = "Preview.bin";


namespace NetGlobal
{
	enum class DecodeError
	{
		NONE,
		INVALID_LENGTH,
		INVALID_COMMAND,
		SENDER_NOT_MEMBER,
		UNTERMINATED_NAME,
		UNTERMINATED_MESSAGE,
		INVALID_COLOR,
		INVALID_PROGRESS,
		INVALID_KICK_PLAYER,
		SELF_KICK,
		DUPLICATE_KICK_PROPOSAL,
		KICK_PROPOSAL_QUEUE_FULL,
		AMBIGUOUS_SENDER,
		SENDER_NOT_MASTER,
		INVALID_SAVE_SLOT,
		UNTERMINATED_OPTIONS,
		INVALID_GAMEOPT,
		INVALID_HOUSE,
		INVALID_FILE_INFO,
		INVALID_FILE_CHUNK,
		INVALID_ROOM_WORD,
		UNTERMINATED_MODS,
		INVALID_PREVIEW,
		COUNT,
	};


	// The number of lobby colors a packet may name. It is the eight stock colors until a UI file
	// lists more, which the engine reports here when it reads the file.
	int Color_Limit(void);
	void Set_Color_Limit(int limit);

	// Limits the receiver applies to a scenario file offered by the host. A chunk's index is
	// 16 bits wide, so a file of more than 65536 chunks cannot be addressed.
	constexpr std::size_t TRANSFER_CHUNK_SIZE = MAX_SEND_FILE_PACKET_SIZE;
	constexpr std::uint32_t MAX_TRANSFER_FILE_LENGTH = 65536u * static_cast<std::uint32_t>(TRANSFER_CHUNK_SIZE);

	// Scenario name and digest room in the game options text. Scen->ScenarioName holds _MAX_PATH bytes;
	// ScenarioDigest holds 33 characters and a terminator.
	constexpr std::size_t MAX_GAMEOPT_SCENARIO_NAME = 259;
	constexpr std::size_t MAX_GAMEOPT_DIGEST = 33;
	// The longest game mode line, which starts with 'L', a LAN host sends.
	constexpr std::size_t MAX_GAMEOPT_LOBBY_TEXT = 400;

	// Values the options text may carry. Each matches the range its consumer indexes with.
	constexpr long GAMEOPT_MAX_GAME_SPEED = 6;
	constexpr long GAMEOPT_DIFFICULTY_COUNT = 3;
	constexpr long GAMEOPT_MAX_UNIT_COUNT = 100;
	constexpr long GAMEOPT_MAX_CREDITS = 100000000;
	// Teams a seat may name, from 0; -1 is none.
	constexpr long GAMEOPT_TEAM_COUNT = MAX_ROOM_TEAMS;

	// Limits on the map preview a host sends: the compressed file's decompressed size, and the
	// preview picture's sides. The picture holds one palette index per pixel.
	constexpr int MAX_PREVIEW_BYTES = 16 * 1024 * 1024;
	constexpr int MAX_PREVIEW_SIDE = 4096;


	struct Endpoint
	{
		std::uint32_t IP = 0;
		std::uint16_t Port = 0;
	};


	enum class EndpointMatch
	{
		NONE,
		EXACT,
		ZERO_PORT,
	};


	struct EndpointResolution
	{
		DecodeError Error = DecodeError::SENDER_NOT_MEMBER;
		EndpointMatch Match = EndpointMatch::NONE;
		int RosterIndex = -1;
	};


	struct ValidationContext
	{
		bool SenderIsMember = false;
		int SenderPlayerID = -1;
		int SenderPlayerColor = -1;
		int MasterPlayerID = -1;
		std::array<bool, MAX_NETWORK_PLAYERS> ActivePlayers = {};
	};


	struct RejectionRecord
	{
		std::uint32_t Count = 0;
		bool ShouldLog = false;
	};


	class RejectionCounters
	{
		public:
			RejectionRecord Record(DecodeError error) noexcept;
			std::uint32_t Count(DecodeError error) const noexcept;

		private:
			std::array<std::uint32_t, static_cast<std::size_t>(DecodeError::COUNT)> Counts = {};
	};


	// Bytes the command reads, counted from the packet's first byte. Only the first `available`
	// bytes are meaningful; a command with no known layout needs the whole packet.
	std::size_t Required_Length(void const * packet, std::size_t available) noexcept;

	// Bytes to send for a Global Channel packet of `length` bytes: the command's requirement,
	// never more than the caller's length.
	std::size_t Send_Length(void const * packet, std::size_t length) noexcept;

	// Checks a received Global Channel packet before any handler reads its fields. Reads only the
	// first `packet_length` bytes. A file chunk is checked by Validate_File_Chunk instead.
	DecodeError Validate_Received_Packet(void const * packet, std::size_t packet_length) noexcept;

	// Checks the game options text of a NET_PUB_GAMEOPT packet, as Net2DecodeGameopt reads it.
	// `capacity` is the size of the text buffer and `house_count` the number of house types.
	// Values are checked before any are applied, so a rejected text changes nothing.
	DecodeError Validate_Gameopt_Text(char const * text, std::size_t capacity, int house_count);

	// The host's word on late spectators. Unlimited lifts the limit on their number, and Delay is the seconds they are behind.
	struct LateSpectators
	{
		bool Allowed = false;
		bool Unlimited = false;
		int Delay = 0;

		bool operator==(LateSpectators const &) const = default;
	};

	// The host's word on spectators, on how the computer players think and on the seats added past the map's numbered starts:
	// "S1" or "S0", with "," and the number of the setting after it for one that is not Classic, and "," and the number of
	// seats after that when there are any. Beta 37 reads the first number and skips the rest.
	std::string Room_Switch_Text(bool spectators, ComputerAIChoiceType const & ai, int extra_seats);

	// Reads it back, giving Classic when the text does not say or names a setting this build does not know, and no seats
	// when it does not say.
	void Read_Room_Switch_Text(char const * text, bool & spectators, ComputerAIChoiceType & ai, int & extra_seats);

	// How the options text carries it: "W0", or "W1," and the delay, and ",1" after that without a limit.
	std::string Late_Spectator_Text(LateSpectators const & choice);

	// Reads it back. False for a text that says anything else. More fields after the known ones are skipped, so that a later build
	// can add its own.
	bool Read_Late_Spectator_Text(char const * text, LateSpectators & choice);

	// Checks a NET_FILE_INFO packet. On success `name` holds the file's short name, NUL-terminated;
	// it must have room for 13 bytes.
	DecodeError Validate_File_Info(void const * packet, std::size_t packet_length, char * name, std::size_t name_capacity, std::uint32_t & file_length) noexcept;

	// Checks a NET_FILE_CHUNK packet against the length of the file being assembled.
	DecodeError Validate_File_Chunk(void const * packet, std::size_t packet_length, std::uint32_t file_length) noexcept;

	// Checks a file name a host offers: a short name that names no path or device, with an
	// extension of a file type the lobby transfers (maps, the random map seed, the preview).
	bool Is_Transfer_File_Name(char const * name) noexcept;

	// Whether a host can send a guest the map it plays: a map of the player's own with such a name, or the random map.
	bool Map_Can_Be_Sent(char const * name, bool official) noexcept;

	// What a guest knows of a file before the host sends it.
	struct ExpectedFile
	{
		std::string Name;
		std::optional<std::uint32_t> Length;	// Empty when the host did not say.
		std::string Digest;						// Empty when there is none to compare.

		bool Fits_Offer(char const * name, std::uint32_t length) const;
		bool Fits_Digest(char const * digest) const {return(Digest.empty() || Digest == digest);}
	};

	// The map of the room, as the host's options describe it. The digest of the random map is left out: it stands for the
	// generator's settings on the host's machine, not for the file.
	ExpectedFile Expected_Map(char const * name, std::uint32_t length, char const * digest);

	// The picture of a random map, which no option describes.
	ExpectedFile Expected_Preview(void);

	// Whether the lobby writes a file of this name anew each time: the random map's settings and its picture.
	bool Is_Lobby_Scratch_File(char const * name) noexcept;

	// Checks the downloaded preview file: a 32-bit decompressed size, then the compressed bytes.
	// On success `decompressed_size` is the size the compressed data must expand to.
	DecodeError Validate_Preview_File(void const * data, std::size_t size, int & decompressed_size) noexcept;

	// Checks a decompressed preview image of `size` bytes before it is drawn: two 32-bit sides, a
	// 32-bit palette count, the 16-bit palette and one palette index per pixel.
	DecodeError Validate_Preview_Image(void const * image, std::size_t size) noexcept;

	// Whether a lobby roster of `count` players can take one more, given the seats the map offers.
	bool Roster_Has_Room(int count, int seats) noexcept;

	// What the lobby knows about the sender of a packet when it decides whether to act on it.
	struct LobbySender
	{
		bool WeAreHost = false;			// this machine runs the game
		bool IsHost = false;			// the packet came from the address of the host we joined
		bool InRoom = false;			// this machine is in a room, its own or another host's
		bool IsMember = false;			// a roster player with the packet's address, and its name where the command carries one
		bool AcceptOnly = false;		// the packet is an accept status, which every player sends
	};

	// Whether a lobby packet of this command may change our lobby, given who sent it. Commands
	// the lobby does not gate are allowed.
	bool Lobby_Sender_Allowed(NetCommandType command, LobbySender const & sender) noexcept;

	void Initialize_Packet(GlobalPacketType & packet, NetCommandType command) noexcept;
	EndpointResolution Resolve_Sender(Endpoint const & sender, std::span<Endpoint const> roster) noexcept;
	DecodeError Validate_In_Game_Packet(GlobalPacketType const & packet, std::size_t packet_length, ValidationContext const & context);
	char const * Error_Name(DecodeError error) noexcept;
}
