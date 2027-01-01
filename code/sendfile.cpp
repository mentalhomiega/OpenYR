/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2025 Electronic Arts Inc.
 * Copyright 2026 OpenTS contributors
 *
 * Contains material derived from Electronic Arts source code.
 * Modified by OpenTS contributors, 2026.
 * EA's GPLv3 Section 7 additional terms and supplemental warranty
 * disclaimers apply; see LICENSE.md.
 ******************************************************************************/

/*************************************************************************************
 **   C O N F I D E N T I A L --- W E S T W O O D    S T U D I O S                  **
 *************************************************************************************
 *                                                                                   *
 *                 Project Name : Command & Conquer - Red Alert                      *
 *                                                                                   *
 *                    File Name : SENDFILE.CPP                                       *
 *                                                                                   *
 *                   Programmer : Steve Tall                                         *
 *                                                                                   *
 *                   Start Date : Audust 20th, 1996                                  *
 *                                                                                   *
 *                  Last Update : August 20th, 1996 [ST]                             *
 *                                                                                   *
 *-----------------------------------------------------------------------------------*
 * Overview:                                                                         *
 *                                                                                   *
 *  Functions for scenario file transfer between machines                            *
 *                                                                                   *
 *-----------------------------------------------------------------------------------*
 * Functions:                                                                        *
 *                                                                                   *
 *                                                                                   *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "always.h"

#include "conquer.h"
#include "cdfile.h"
#include "dbgprint.h"
#include "globals.h"
#include "ini.h"
#include "ipxmgr.h"
#include "msgloop.h"
#include "netglobal.h"
#include "progress.h"
#include "session.h"
#include "stimer.h"
#include "xstraw.h"

#include <algorithm>
#include <string>
#include <vector>

static bool Receive_Remote_File(NetGlobal::ExpectedFile const & expected, unsigned int file_length, bool show_progress, bool & other_file);

#define RESPONSE_TIMEOUT	TIMER_MINUTE


/// <summary>Counts a dropped file-transfer packet and logs the first of each kind.</summary>
static void Record_Transfer_Drop(NetGlobal::DecodeError error)
{
	static NetGlobal::RejectionCounters transfer_drops;
	if (transfer_drops.Record(error).Count == 1) {
		DebugString("File transfer packet dropped [%s]\n", NetGlobal::Error_Name(error));
	}
}


/// <summary>
/// Asks the host for a file, checks it against what the guest expects and stores it. A file that is not the expected one is not
/// stored.
/// </summary>
/// <param name="other_file">Set when the host sent another file than the expected one.</param>
/// <returns>bool; Was the file stored?</returns>
bool Get_File_From_Host(NetGlobal::ExpectedFile const & expected, bool show_progress, bool & other_file)
{
	other_file = false;

	//DebugString ("RA95 - In Get_Scenario_From_Host\n");

	unsigned int file_length = 0;

	GlobalPacketType	net_send_packet = {};
	GlobalPacketType	net_receive_packet = {};
	unsigned short		product_id;

	IPXAddressClass	sender_address;

	DebugString("Getting file from host\n");

	CDTimerClass<SystemTimerClass> response_timer;		// timeout timer for waiting for responses

	DebugString("Requesting file download\n");

	response_timer = RESPONSE_TIMEOUT;

	/*
	**	Send the scenario request using guaranteed delivery.
	*/
	memset ((void*)&net_send_packet, 0, sizeof (net_send_packet));
	net_send_packet.Command = NET_REQ_SCENARIO;
	Ipx.Send_Global_Message (&net_send_packet, sizeof (net_send_packet),
		1, &(Session.HostAddress) );
	while (Ipx.Global_Num_Send() > 0 && response_timer) {
		Call_Back();
	}

	//DebugString ("RA95 - Waiting for response from host\n");

	if (!response_timer) {
		DebugString("Timeout waiting for REQ_SCENARIO packet send\n");
		return(false);
	}

	/*
	**	Wait for host to respond with a file info packet
	*/
	response_timer = RESPONSE_TIMEOUT;
	do {
		Call_Back();
		int receive_packet_length = sizeof (net_receive_packet);
		if (Ipx.Get_Global_Message (&net_receive_packet, sizeof(net_receive_packet), &receive_packet_length, &sender_address, &product_id)){

			//DebugString ("RA95 - Got packet from host\n");
			if (net_receive_packet.Command == NET_FILE_INFO && sender_address == Session.HostAddress) {
				char offered_name[13];
				std::uint32_t offered_length = 0;
				NetGlobal::DecodeError const offer = NetGlobal::Validate_File_Info(&net_receive_packet, static_cast<std::size_t>(receive_packet_length),
					offered_name, sizeof(offered_name), offered_length);
				if (offer != NetGlobal::DecodeError::NONE) {
					Record_Transfer_Drop(offer);
					continue;
				}

				DebugString("Host offers the file %s of %u bytes\n", offered_name, offered_length);
				if (!expected.Fits_Offer(offered_name, offered_length)) {
					DebugString("Refused: the room's file is %s of %u bytes\n", expected.Name.c_str(), expected.Length.value_or(0));
					other_file = true;
				}
				file_length = offered_length;
				break;
			}
		}
	} while ( response_timer );


	/*
	**	If we timed out then something horrible has happened to the other player so just
	**	return failure.
	*/
	if (!response_timer) {
		DebugString("Timeout waiting for host to respond to file info request\n");
		return(false);
	}

	// Also for a file that is refused, because the host waits for the answer of every guest that asked.
	DebugString("Sending file info received ack\n");

	response_timer = RESPONSE_TIMEOUT;
	memset ((void*)&net_send_packet, 0, sizeof (net_send_packet));
	net_send_packet.Command = NET_FILE_INFO_ACK;
	Ipx.Send_Global_Message (&net_send_packet, sizeof (net_send_packet),
		1, &(Session.HostAddress) );
	while (Ipx.Global_Num_Send() > 0 && response_timer) {
		Call_Back();
	}

	if (!response_timer) {
		DebugString("Timeout waiting for FILE_INFO_ACK send\n");
		return(false);
	}

	if (other_file) {
		return(false);
	}

	/*
	**	Receive the file from the host
	*/
	bool res = Receive_Remote_File(expected, file_length, show_progress, other_file);
	DebugString("Receive_Remote_File returned %s\n", res != 0 ? "true" : "false");
	return(res);
}


static std::string Received_Map_Path(char const * file_name)
{
	char const * const own = CDFileClass::User_Path();
	return(std::string(own != NULL ? own : "") + "Received Maps\\" + file_name);
}


bool Store_Received_File(char const * file_name, void const * data, unsigned int length)
{
	CDFileClass::Use_Received_File("", "");

	bool const keep_own = !NetGlobal::Is_Lobby_Scratch_File(file_name) && CCFileClass(file_name).Is_Available();
	std::string const path = keep_own ? Received_Map_Path(file_name) : CDFileClass::Write_Path_For(file_name);
	if (keep_own) {
		CreateDirectoryA(path.substr(0, path.find_last_of('\\')).c_str(), NULL);
	}

	// Only a file that was written whole takes the place of an older one.
	std::string const partial = path + ".PART";
	RawFileClass file(partial.c_str());
	bool stored = file.Open(FileClass::WRITE) != 0 && file.Write(data, length) == (int)length;
	file.Close();
	stored = stored && MoveFileExA(partial.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING) != FALSE;
	if (!stored) {
		DeleteFileA(partial.c_str());
		return(false);
	}
	if (keep_own) {
		DebugString("The player has a map %s of their own; this match uses %s\n", file_name, path.c_str());
		CDFileClass::Use_Received_File(file_name, path);
	}
	return(true);
}


// The digest a map names in its own text, or NO_DIGEST. Load is given an empty INI to fill with the map.
template<class LoadFunction>
static std::string Map_Digest(LoadFunction load)
{
	INIClass ini;
	load(ini);
	char digest[32];
	ini.Get_String("Digest", "1", NO_DIGEST, digest, sizeof(digest));
	return(digest);
}


bool Is_Expected_File(NetGlobal::ExpectedFile const & expected, void const * data, unsigned int length)
{
	if (!expected.Fits_Offer(expected.Name.c_str(), length)) {
		return(false);
	}
	// A file without a digest to compare may be no text at all.
	return(expected.Digest.empty() || expected.Fits_Digest(Map_Digest([&](INIClass & ini) {
		BufferStraw straw(data, static_cast<int>(length));
		ini.Load(straw);
	}).c_str()));
}


/// <summary>
/// Collects the blocks of a file the host sends and stores the file if it is the expected one.
/// </summary>
/// <param name="other_file">Set when the whole file came and is another one.</param>
/// <returns>bool; Was the file stored?</returns>
static bool Receive_Remote_File(NetGlobal::ExpectedFile const & expected, unsigned int file_length, bool show_progress, bool & other_file)
{
	char const * const file_name = expected.Name.c_str();
	CDTimerClass<SystemTimerClass> response_timer;		// timeout timer for waiting for responses
	unsigned short		product_id;
	IPXAddressClass	sender_address;
	bool			return_code = 0;
	int 				received_count; /// number of blocks received so far
	int 				progress;      /// running progress accumulator (100 per block)

	RemoteFileTransferType * receive_packet = new RemoteFileTransferType;

	DebugString("Receiving download of file %s\n", file_name);

	/*
	 * Work out how many blocks make up the whole file and allocate a flag array so we can
	 * keep track of which blocks have already arrived (blocks may arrive out of order).
	 */
	int total_blocks = file_length / (MAX_SEND_FILE_PACKET_SIZE);
	if (file_length % (MAX_SEND_FILE_PACKET_SIZE)) {
		total_blocks++;
	}

	char *block_received = new char [total_blocks];
	memset (block_received, 0, total_blocks);
	received_count = 0;

	/*
	 * Allocate a buffer big enough to hold the whole file. Blocks are reassembled into this
	 * buffer and the entire buffer is written to disk once the transfer is complete.
	 */
	char *file_buffer = new char [file_length]();

	if (show_progress) {
		Progress.Initialize(100, 1, true);		// Max is 100%
		Progress.Set_Graphic_Data("PROGBAR2.SHP");
		Progress.Display_Progress();
		Progress.Set_Progress_Percent(0, 0);			// Current is 0%
	}

	/*
	**	Wait for all the blocks to arrive
	*/
	response_timer = RESPONSE_TIMEOUT;
	progress = 0;
	while ( true ) {

		Windows_Message_Handler();
		Call_Back();

		int receive_packet_length = sizeof (RemoteFileTransferType);
		if (Ipx.Get_Global_Message (receive_packet, sizeof(*receive_packet), &receive_packet_length, &sender_address, &product_id)) {

			// The command is read only once the packet is known to hold it.
			if (receive_packet_length >= (int)sizeof(NetCommandType) && receive_packet->Command == NET_FILE_CHUNK && sender_address == Session.HostAddress){

				NetGlobal::DecodeError const chunk_error = NetGlobal::Validate_File_Chunk(receive_packet, static_cast<std::size_t>(receive_packet_length), file_length);
				if (chunk_error != NetGlobal::DecodeError::NONE) {
					Record_Transfer_Drop(chunk_error);
				} else if (!block_received[receive_packet->BlockNumber]) {
					block_received[receive_packet->BlockNumber] = true;
					received_count++;
					progress += 100;
					response_timer = RESPONSE_TIMEOUT/2;
					DebugString("Received file chunk %d\n", receive_packet->BlockNumber);
					memcpy (file_buffer + (MAX_SEND_FILE_PACKET_SIZE) * receive_packet->BlockNumber,
						receive_packet->RawData, receive_packet->BlockLength);

					if (show_progress){
						Progress.Set_Progress_Percent(0, progress / total_blocks);
					}

					if (received_count == total_blocks) {
						return_code = true;
						if (show_progress){
							Progress.Set_Progress_Percent(0, 100);
						}
						break;
					}
				}
			}
		}
		if (!response_timer) {
			break;
		}
	}

	if (return_code) {
		other_file = !Is_Expected_File(expected, file_buffer, file_length);
		if (other_file) {
			DebugString("Refused: the digest of %s is not [%s], as the host gave it\n", file_name, expected.Digest.c_str());
		}
		return_code = !other_file && Store_Received_File(file_name, file_buffer, file_length);
	}
	delete [] file_buffer;
	delete [] block_received;

	DebugString("File download %s\n", return_code ? "completed OK" : "failed");

	if (show_progress) {
		Progress.End_Dialog();
	}

	delete receive_packet;

	return(return_code);
}


// A guest the host sends a file to.
struct FileGuestType {
	IPXAddressClass Address;
	std::string Name;
	int NextBlock = 0;
	bool Answered = false;	// It has said that it waits for the file.
	bool Gone = false;		// A packet to it was given up, so it can no longer get the whole file.
};


// Takes the guests that stopped answering out of the transfer, and returns whether any is left.
static bool Drop_Silent_Guests(std::vector<FileGuestType> & guests)
{
	bool any = false;
	for (FileGuestType & guest : guests) {
		if (!guest.Gone && Ipx.Global_Gave_Up(guest.Address)) {
			DebugString("%s stopped answering, so the file no longer goes to it\n", guest.Name.c_str());
			guest.Gone = true;
		}
		any = any || !guest.Gone;
	}
	return(any);
}


/// <summary>
/// Sends a file to the guests that asked for it, or to all of them. Each guest has blocks of its own on the way, so a slow or
/// lost guest does not hold up the others. The transfer has no time limit as a whole: it goes on while the guests answer,
/// and a guest that leaves a packet unanswered for the global channel's timeout is dropped.
/// </summary>
/// <returns>bool; Did every guest get the whole file?</returns>
bool Send_Remote_File ( char const *file_name, bool send_to_all, bool show_progress )
{
	static constexpr int GUEST_WINDOW = 10;		// blocks on the way to one guest
	static constexpr int CHANNEL_WINDOW = 120;	// and to all of them, which leaves room in the global channel's queue
	static constexpr int BLOCK_SIZE = static_cast<int>(NetGlobal::TRANSFER_CHUNK_SIZE);

	DebugString("Send file %s to clients\n", file_name);

	CCFileClass send_file(file_name);
	if (!send_file.Is_Available()) {
		return(false);
	}

	GlobalPacketType net_file_info = {};
	net_file_info.Command = NET_FILE_INFO;
	if (strlen(file_name) >= sizeof(net_file_info.ScenarioInfo.ShortFileName)) {
		DebugString("File name %s does not fit the 8.3 name field, not sending it\n", file_name);
		return(false);
	}
	strcpy(net_file_info.ScenarioInfo.ShortFileName, file_name);

	std::vector<char> data(send_file.Size());
	if (send_file.Read(data.data(), static_cast<int>(data.size())) != static_cast<int>(data.size())) {
		return(false);
	}
	net_file_info.ScenarioInfo.FileLength = static_cast<int>(data.size());

	std::vector<FileGuestType> guests;
	int const count = send_to_all ? Session.Players.Count() - 1 : Session.RequestCount;
	for (int i = 0; i < count; i++) {
		NodeNameType const & player = *Session.Players[send_to_all ? i + 1 : Session.ScenarioRequests[i]];
		if (!player.Player.IsAway) {
			guests.push_back(FileGuestType{player.Address, player.Name});
		}
	}

	Ipx.Global_Forget_Given_Up();
	CDTimerClass<SystemTimerClass> response_timer;		// timeout timer for waiting for responses
	response_timer = RESPONSE_TIMEOUT;
	for (FileGuestType & guest : guests) {
		DebugString("Sending file info packet to player %s\n", guest.Name.c_str());
		do {
			Call_Back();
		} while (Ipx.Send_Global_Message(&net_file_info, sizeof(net_file_info), 1, &guest.Address) == 0 && response_timer);
	}

	// A guest sends its answer when it is ready for the blocks. One that has not by the end of the minute gets them anyway.
	while (response_timer && Drop_Silent_Guests(guests)
			&& std::any_of(guests.begin(), guests.end(), [](FileGuestType const & guest) { return(!guest.Gone && !guest.Answered); })) {
		Call_Back();
		GlobalPacketType packet = {};
		int length = sizeof(packet);
		IPXAddressClass sender;
		unsigned short product_id;
		if (Ipx.Get_Global_Message(&packet, sizeof(packet), &length, &sender, &product_id) && packet.Command == NET_FILE_INFO_ACK) {
			for (FileGuestType & guest : guests) {
				guest.Answered = guest.Answered || guest.Address == sender;
			}
		}
	}

	if (show_progress) {
		Progress.Initialize(100, 1, true);		// Max is 100%
		Progress.Set_Graphic_Data("PROGBAR2.SHP");
		Progress.Display_Progress();
		Progress.Set_Progress_Percent(0, 0);			// Current is 0%
	}

	/// Sized to one header plus one BLOCK_SIZE chunk. The full
	/// RemoteFileTransferType would overrun a packet, so the buffer stays raw
	/// and is written through a reference.
	char send_packet[200] = {};
	RemoteFileTransferType & chunk = reinterpret_cast<RemoteFileTransferType &>(send_packet);
	int const total_blocks = (static_cast<int>(data.size()) + BLOCK_SIZE - 1) / BLOCK_SIZE;
	int const window = std::clamp(CHANNEL_WINDOW / std::max(count, 1), 1, GUEST_WINDOW);
	bool sending = true;
	while (sending && Drop_Silent_Guests(guests)) {
		Windows_Message_Handler();
		Call_Back();

		sending = false;
		int slowest = total_blocks;
		for (FileGuestType & guest : guests) {
			if (guest.Gone) {
				continue;
			}
			int waiting = Ipx.Global_Num_Send(guest.Address);
			while (guest.NextBlock < total_blocks && waiting < window) {
				int const offset = guest.NextBlock * BLOCK_SIZE;
				chunk.Command = NET_FILE_CHUNK;
				chunk.BlockNumber = guest.NextBlock;
				chunk.BlockLength = std::min(static_cast<int>(data.size()) - offset, BLOCK_SIZE);
				memcpy(chunk.RawData, data.data() + offset, chunk.BlockLength);
				if (Ipx.Send_Global_Message(send_packet, sizeof(send_packet), 1, &guest.Address) == 0) {
					break;
				}
				guest.NextBlock++;
				waiting++;
			}
			sending = sending || guest.NextBlock < total_blocks || waiting > 0;
			slowest = std::min(slowest, guest.NextBlock);
		}
		if (show_progress && total_blocks > 0) {
			Progress.Set_Progress_Percent(0, (slowest * 100) / total_blocks);
		}
	}

	response_timer = TIMER_SECOND;
	while (response_timer != 0) {
		Windows_Message_Handler();
		Call_Back();
	}

	if (show_progress) {
		Progress.End_Dialog();
	}

	bool const all = std::none_of(guests.begin(), guests.end(), [](FileGuestType const & guest) { return(guest.Gone); });
	DebugString("File upload completed%s\n", all ? "" : ", but not to every guest");
	return(all);
}


// Whether the file has the size and the digest the host gave. A host that gives no digest is taken on the size.
static bool Is_Same_Map(char const * file_name, unsigned int length, char const * digest)
{
	CCFileClass file(file_name);
	if (!file.Is_Available() || (unsigned int)file.Size() != length) {
		return(false);
	}
	return(digest == NULL || *digest == '\0' || Map_Digest([&file](INIClass & ini) { ini.Load(file); }) == digest);
}


/***********************************************************************************************
 * Find_Local_Scenario -- finds the file name of the scenario with matching attributes         *
 *                                                                                             *
 *                                                                                             *
 *                                                                                             *
 * INPUT:    ptr to Scenario description                                                       *
 *           ptr to Scenario filename to fix up                                                *
 *           length of file for trivial rejection of scenario files                            *
 *           ptr to digest. Digests must match.                                                *
 *                                                                                             *
 *                                                                                             *
 * OUTPUT:   true if scenario is available locally                                             *
 *                                                                                             *
 * WARNINGS: We need to reject files that don't match exactly because scenarios with the same  *
 *           description can exist on both machines but have different contents. For example   *
 *           there will be lots of scenarios called 'my map' and 'crap' and 'aaaaaa'.          *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *    8/23/96 12:36PM ST : Created                                                             *
 *=============================================================================================*/
bool Find_Local_Scenario (char *filename, unsigned int length, char *digest, bool official)
{
	CDFileClass::Use_Received_File("", "");
	if (strcmpi(filename, "RandMap.Sed") == 0) {
		return(false);
	}

	for (int index = 0; index < Session.Scenarios.Count(); index++) {
		if (strcmp(Session.Scenarios[index]->Get_Filename(), filename) == 0 && Is_Same_Map(filename, length, digest)) {
			return(true);
		}
	}

	// A map an earlier host sent, which the player's own map of that name kept out of the list.
	std::string const received = Received_Map_Path(filename);
	if (NetGlobal::Is_Transfer_File_Name(filename) && Is_Same_Map(received.c_str(), length, digest)) {
		CDFileClass::Use_Received_File(filename, received);
		return(true);
	}
	return(false);
}
