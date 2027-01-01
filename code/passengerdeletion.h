/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "phobosrules.h"
#include "typelist.h"

class AnimTypeClass;
class CRCEngine;
class TechnoClass;


// The PassengerDeletion.* keys of a techno type (Phobos): a transport that erases its passengers one at a time.
struct PassengerDeletionRules
{
	int Rate = 0;
	bool IsRateSizeMultiply = true;
	bool IsUseCostAsRate = false;
	double CostMultiplier = 1.0;
	// A cap on the cost-based time, or -1 for none.
	int CostRateCap = -1;
	unsigned AllowedHouses = PhobosRules::HOUSE_ALL;
	bool IsDontScore = false;
	bool IsSoylent = false;
	double SoylentMultiplier = 1.0;
	unsigned SoylentAllowedHouses = PhobosRules::HOUSE_ENEMIES;
	bool IsDisplaySoylent = false;
	unsigned DisplaySoylentToHouses = PhobosRules::HOUSE_ALL;
	int DisplaySoylentOffsetX = 0;
	int DisplaySoylentOffsetY = 0;
	int ReportSound = -1;
	TypeList<AnimTypeClass const *> Anims;
	bool IsUnderEMP = false;

	bool Is_Active(void) const {return(Rate > 0 || IsUseCostAsRate);}

	template<class STREAM>
	void Serialize(STREAM & stream)
	{
		stream.Serialize(Rate);
		stream.Serialize(IsRateSizeMultiply);
		stream.Serialize(IsUseCostAsRate);
		stream.Serialize(CostMultiplier);
		stream.Serialize(CostRateCap);
		stream.Serialize(AllowedHouses);
		stream.Serialize(IsDontScore);
		stream.Serialize(IsSoylent);
		stream.Serialize(SoylentMultiplier);
		stream.Serialize(SoylentAllowedHouses);
		stream.Serialize(IsDisplaySoylent);
		stream.Serialize(DisplaySoylentToHouses);
		stream.Serialize(DisplaySoylentOffsetX);
		stream.Serialize(DisplaySoylentOffsetY);
		stream.Serialize(ReportSound);
		stream.Serialize(Anims);
		stream.Serialize(IsUnderEMP);
	}
};


// The countdown of a transport erasing its next passenger; not running when it is not counting down.
struct PassengerDeletionTimer
{
	bool IsRunning = false;
	int Left = 0;

	void Compute_CRC(CRCEngine & crc) const;

	template<class STREAM>
	void Serialize(STREAM & stream)
	{
		stream.Serialize(IsRunning);
		stream.Serialize(Left);
	}
};


void Passenger_Deletion_AI(TechnoClass * transport);

// The frames the countdown takes for the passenger that is next, or 0 without one.
int Passenger_Deletion_Time(TechnoClass const * transport);
