/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "cinematic.h"

namespace
{

int Requested = -1;
bool Active = false;
bool EndRequested = false;
bool Reopen = false;

}


bool Cinematic_Active(void)
{
	return(Active);
}


void Cinematic_Request(int campaign)
{
	Requested = campaign;
}


bool Cinematic_Take_Request(int & campaign)
{
	if (Requested < 0) {
		return(false);
	}
	campaign = Requested;
	Requested = -1;
	Active = true;
	EndRequested = false;
	return(true);
}


void Cinematic_Request_End(void)
{
	if (Active) {
		EndRequested = true;
	}
}


bool Cinematic_End_Requested(void)
{
	return(Active && EndRequested);
}


void Cinematic_Finished(void)
{
	Active = false;
	EndRequested = false;
	Reopen = true;
}


void Cinematic_Reset(void)
{
	Active = false;
	EndRequested = false;
}


bool Cinematic_Take_Reopen(void)
{
	bool const reopen = Reopen;
	Reopen = false;
	return(reopen);
}
