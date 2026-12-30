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

	// The host tells the guests of a file transfer apart by their addresses, and drops one whose packet it gave up.
	IPXAddressClass one(0x0200007f, 0x0102);
	IPXAddressClass two(0x0300007f, 0x0102);
	IPXGlobalConnClass sender(64, 128, 64, IPXGlobalConnClass::COMMAND_AND_CONQUER2);
	sender.Init();
	int payload = 0;
	sender.Send_Packet(&payload, sizeof(payload), &one, 1);
	sender.Send_Packet(&payload, sizeof(payload), &two, 1);
	sender.Send_Packet(&payload, sizeof(payload), &two, 1);
	Expect("each address has its own packets on the way", sender.Num_Send_To(one) == 1 && sender.Num_Send_To(two) == 2);
	sender.Queue->Get_Send(1)->IsACK = 1;
	Expect("an acknowledged packet is not on the way", sender.Num_Send_To(two) == 1);
	sender.Queue->Get_Send(2)->IsUndeliverable = 1;
	sender.Discard_Undeliverable_Packets();
	Expect("an address that did not answer is remembered, the other is not", sender.Has_Given_Up(two) && !sender.Has_Given_Up(one));
	Expect("and nothing is on the way to it", sender.Num_Send_To(two) == 0 && sender.Num_Send_To(one) == 1);
	sender.Forget_Given_Up();
	Expect("a new transfer starts afresh", !sender.Has_Given_Up(two));

	if (Failures != 0) {
		return(1);
	}
	std::cout << "All global packet checks passed\n";
	return(0);
}
