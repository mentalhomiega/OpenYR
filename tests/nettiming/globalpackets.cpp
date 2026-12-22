/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The LAN lobby's packets: a player who leaves the lobby and comes back opens a new connection at the same address, and
// the host must not take its first packets for the ones it already had.

#include "ipxgconn.h"

#include <iostream>


namespace
{
	int Failures = 0;


	void Expect(char const * name, bool condition)
	{
		if (!condition) {
			std::cerr << "FAIL: " << name << "\n";
			Failures++;
		}
	}


	// Queues a packet that wants an acknowledgement and hands it to the host as if it had arrived from the address.
	void Send_To_Host(IPXGlobalConnClass & visit, IPXGlobalConnClass & host, IPXAddressClass address, int payload)
	{
		IPXAddressClass destination(0x0200007f, 0x0102);
		Expect("the packet is queued", visit.Send_Packet(&payload, sizeof(payload), &destination, 1) != 0);
		SendQueueType const * const entry = visit.Queue->Get_Send(visit.Queue->Num_Send() - 1);
		host.Receive_Packet(entry->Buffer, entry->BufLen, &address);
		host.Receive_Packet(entry->Buffer, entry->BufLen, &address);
	}
}


int main(void)
{
	int const packets = 8;
	IPXAddressClass const guest(0x0100007f, 0x0304);
	IPXGlobalConnClass host(64, 128, 64, IPXGlobalConnClass::COMMAND_AND_CONQUER2);
	host.Init();

	for (int visit_number = 1; visit_number <= 2; visit_number++) {
		IPXGlobalConnClass visit(64, 128, 64, IPXGlobalConnClass::COMMAND_AND_CONQUER2);
		visit.Init();
		for (int packet = 0; packet < packets; packet++) {
			Send_To_Host(visit, host, guest, packet);
		}
		Expect(visit_number == 1 ? "each packet of the first visit is taken once" : "each packet of the second visit is taken once",
			host.Queue->Num_Receive() == visit_number * packets);
	}

	if (Failures != 0) {
		return(1);
	}
	std::cout << "All global packet checks passed\n";
	return(0);
}
