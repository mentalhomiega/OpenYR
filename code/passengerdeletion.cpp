/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "passengerdeletion.h"

#include "autodeath.h"
#include "autotest.h"
#include "building.h"
#include "builtype.h"
#include "cell.h"
#include "crc.h"
#include "dbgprint.h"
#include "flyingtext.h"
#include "foot.h"
#include "globals.h"
#include "house.h"
#include "_map.h"
#include "parasite.h"
#include "phobosobject.h"
#include "phobostarget.h"
#include "playerdisplay.h"
#include "techno.h"
#include "techtype.h"
#include "voc.h"

#include <cstdio>


namespace {

int Deletion_Time(PassengerDeletionRules const & rules, FootClass const * passenger)
{
	return(PhobosRules::Passenger_Deletion_Time(rules.IsUseCostAsRate, passenger->TClass->Raw_Cost(), rules.CostMultiplier, rules.CostRateCap,
		rules.Rate, rules.IsRateSizeMultiply, passenger->TClass->Size));
}


// The refund PassengerDeletion.Soylent gives for one object, at its owner's prices, times the multiplier.
int Soylent_Value(TechnoClass const * techno, double multiplier)
{
	return((int)(techno->TClass->Refund(techno->House, true) * multiplier));
}


// Lets a parasite out of the passenger before it is erased, and returns its Soylent value.
int Release_Parasite(FootClass * passenger, double multiplier)
{
	TechnoClass * const parasite = passenger->ParasiteEatingMe;
	if (parasite == NULL || !parasite->ParasiteImUsing.has_value()) {
		return(0);
	}
	int const value = Soylent_Value(parasite, multiplier);
	parasite->ParasiteImUsing->Exit_Unit();
	return(value);
}


void Show_Refund(TechnoClass const * transport, PassengerDeletionRules const & rules, int money)
{
	if (rules.IsDisplaySoylent) {
		Add_Flying_Money(money, transport, transport->House, rules.DisplaySoylentToHouses, transport->Center_Coord(), Point2D(rules.DisplaySoylentOffsetX, rules.DisplaySoylentOffsetY));
	}
}


void Erase(TechnoClass * transport, FootClass * passenger, PassengerDeletionRules const & rules)
{
	passenger->Remove_From_Team();
	Set_Ref(passenger, passenger->Transporter, transport);
	Leave_Transport(passenger);

	if (rules.ReportSound >= 0) {
		Sound_Effect((VocType)rules.ReportSound, transport->Center_Coord());
	}
	Play_Random_Anim(rules.Anims, transport);

	int money = 0;
	if (rules.IsSoylent && Phobos_House_Allowed(rules.SoylentAllowedHouses, transport->House, passenger->House)) {
		money = Soylent_Value(passenger, rules.SoylentMultiplier);
		passenger->Cargo.For_Each_Attached([&](FootClass const * inner) {
			money += Soylent_Value(inner, rules.SoylentMultiplier);
		});
		money += Release_Parasite(passenger, rules.SoylentMultiplier);
		if (money > 0) {
			transport->House->Earn_Money(money);
			Show_Refund(transport, rules, money);
		}
	} else {
		Release_Parasite(passenger, rules.SoylentMultiplier);
	}

	AUTOTEST_LOG("passenger deletion %s erases %s, %d credits\n", transport->TClass->Name(), passenger->TClass->Name(), money);

	TechnoClass * const source = rules.IsDontScore ? NULL : transport;
	passenger->Kill_Cargo(source);
	passenger->Record_The_Kill(source);
	passenger->Delete_Me();

	BuildingClass const * const building = transport->As_BuildingClass();
	if (building != NULL && (building->Class->ExtraPowerBonus != 0 || building->Class->ExtraPowerDrain != 0)) {
		transport->House->RecalcPower = true;
	}
}

}


// The passenger that entered first among those the transport may erase, or NULL.
static FootClass * Next_Victim(TechnoClass const * transport, PassengerDeletionRules const & rules)
{
	FootClass * victim = NULL;
	transport->Cargo.For_Each_Attached([&](FootClass * passenger) {
		if (Phobos_House_Allowed(rules.AllowedHouses, transport->House, passenger->House)) {
			victim = passenger;
		}
	});
	return(victim);
}


int Passenger_Deletion_Time(TechnoClass const * transport)
{
	PassengerDeletionRules const & rules = transport->TClass->PassengerDeletion;
	FootClass const * const victim = Next_Victim(transport, rules);
	return(victim != NULL ? Deletion_Time(rules, victim) : 0);
}


/// <summary>
/// Counts down and erases the transport's passengers when its type sets PassengerDeletion.Rate or
/// PassengerDeletion.UseCostAsRate (Phobos). The passenger that entered first among those PassengerDeletion.AllowedHouses
/// allows is erased when the countdown started for it runs out. The countdown waits while the transport is in limbo,
/// and while it is deactivated or disabled by an EMP unless PassengerDeletion.UnderEMP is set; it stops when no
/// passenger is allowed.
/// </summary>
void Passenger_Deletion_AI(TechnoClass * transport)
{
	PassengerDeletionRules const & rules = transport->TClass->PassengerDeletion;
	if (!rules.Is_Active()) {
		return;
	}
	if (transport->IsInLimbo || (!rules.IsUnderEMP && (transport->IsDeactivated || transport->StunDuration > 0))) {
		return;
	}

	PassengerDeletionTimer & timer = transport->PassengerDeletion;
	FootClass * const victim = Next_Victim(transport, rules);
	if (victim == NULL) {
		timer.IsRunning = false;
		return;
	}
	if (!timer.IsRunning) {
		timer.IsRunning = true;
		timer.Left = Deletion_Time(rules, victim);
		return;
	}
	if (--timer.Left > 0) {
		return;
	}
	timer.IsRunning = false;
	Erase(transport, victim, rules);
}


// Adds the countdown to the sync check only while it runs, so a transport that erases nothing adds nothing.
void PassengerDeletionTimer::Compute_CRC(CRCEngine & crc) const
{
	if (IsRunning) {
		crc(Left);
	}
}
