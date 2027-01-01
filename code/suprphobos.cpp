/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Adapted from Phobos (https://github.com/Phobos-developers/Phobos), src/Ext/SWType, GPL-3.0-only.

#include "always.h"

#include "suprphobos.h"

#include "_map.h"
#include "_rules.h"
#include "autotest.h"
#include "building.h"
#include "builtype.h"
#include "bullet.h"
#include "ccini.h"
#include "ccrand.h"
#include "cell.h"
#include "combat.h"
#include "crc.h"
#include "csf.h"
#include "dbgprint.h"
#include "globals.h"
#include "house.h"
#include "limbobuilding.h"
#include "mouse.h"
#include "phobostarget.h"
#include "playerdisplay.h"
#include "rules.h"
#include "savestream.h"
#include "session.h"
#include "strutil.h"
#include "super.h"
#include "suprkeys.h"
#include "suprtype.h"
#include "techtype.h"
#include "vox.h"
#include "warhead.h"
#include "weapon.h"

#include <algorithm>
#include <cstdio>


namespace {

// The weapons one shot may set off in turn through SW.Next. Two weapons that launch each other for free would never stop.
int const MOST_NESTED_LAUNCHES = 16;
int NestedLaunches = 0;


// The type numbers of a list of superweapon names; names that are no superweapon are left out.
std::vector<int> Get_Super_List(CCINIClass const & ini, char const * section, char const * entry, std::vector<int> const & fallback)
{
	std::string const text = ini.Get_String(section, entry);
	if (text.empty()) {
		return(fallback);
	}
	std::vector<int> types;
	for (std::string const & name : Split_List(text, ',', TRIM_SPACE_TAB, true)) {
		SuperWeaponType const type = SuperWeaponTypeClass::From_Name(name.c_str());
		if (type != SUPER_NONE) {
			types.push_back((int)type);
		} else {
			DebugString("[%s] %s names no such superweapon: %s; skipped.\n", section, entry, name.c_str());
		}
	}
	return(types);
}


bool Owns(HouseClass const & house, TechnoTypeClass const * type)
{
	return(type != NULL && house.Owned_Count(type) > 0);
}


void Print_Label(std::string const & label, HouseClass const & color)
{
	if (!label.empty() && !SuperRules::Same(label, "none")) {
		std::string const text = Fetch_String_UTF8(label.c_str());
		Session.Messages.Add_Message(NULL, 0, text.c_str(), House_Display_Scheme(&color), TextPrintType(TPF_USE_GRAD_PAL | TPF_FULLSHADOW | TPF_6PT_GRAD), int(Rule->MessageDelay * TICKS_PER_MINUTE));
	}
}


void Speak_Label(std::string const & line)
{
	if (!line.empty() && !SuperRules::Same(line, "none")) {
		Speak_Eva(line.c_str());
	}
}


bool Grants(BuildingClass const & building, int type)
{
	if (building.Grants_Super_Weapon(type)) {
		return(true);
	}
	for (BuildingTypeClass const * upgrade : building.Upgrades) {
		if (upgrade != NULL && upgrade->Grants_Super_Weapon(type)) {
			return(true);
		}
	}
	return(false);
}


// The structure a shot at the cell counts as fired from: the house's first powered one that grants the weapon and has the
// cell inside SW.RangeMinimum and SW.RangeMaximum.
BuildingClass * Launch_Site(SuperClass const & super, Cell const & cell)
{
	SuperWeaponKeys const & keys = super.Class->Keys;
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass * const building = Buildings[index];
		if (building->House != super.House || !building->IsActive || building->IsInLimbo || building->Strength <= 0 || !building->Is_Powered_On()
				|| !Grants(*building, super.Class->HeapID)) {
			continue;
		}
		Cell const place = building->Center_Coord().As_Cell();
		double const dx = place.X - cell.X;
		double const dy = place.Y - cell.Y;
		double const squared = dx * dx + dy * dy;
		if ((keys.RangeMinimum < 0.0f || squared >= (double)keys.RangeMinimum * keys.RangeMinimum)
				&& (keys.RangeMaximum < 0.0f || squared <= (double)keys.RangeMaximum * keys.RangeMaximum)) {
			return(building);
		}
	}
	return(NULL);
}

}


std::vector<int> PhobosSuperKeys::RandomPick::Choose(size_t count) const
{
	if (!Weights.empty()) {
		return(PhobosRules::Weighted_Rolls(Chances, Weights, count, [] {return(Random_Double(0.0, 1.0));}));
	}
	std::vector<int> all(count);
	for (size_t index = 0; index < count; index++) {
		all[index] = (int)index;
	}
	return(all);
}


void PhobosSuperKeys::Read(CCINIClass const & ini, char const * section)
{
	SuperKeyParse::Techno_List(ini.Get_String(section, "SW.AuxTechnos"), AuxTechnos);
	SuperKeyParse::Techno_List(ini.Get_String(section, "SW.NegTechnos"), NegTechnos);
	TechLevel = ini.Get_Int(section, "SW.TechLevel", TechLevel);

	IsWeedUsed = ini.Get_Bool(section, "UseWeeds", IsWeedUsed);
	WeedAmount = ini.Get_Int(section, "UseWeeds.Amount", WeedAmount);
	IsWeedTimer = ini.Get_Bool(section, "UseWeeds.StorageTimer", IsWeedTimer);
	WeedReadyShare = ini.Get_Float(section, "UseWeeds.ReadinessAnimationPercentage", WeedReadyShare);

	if (ini.Is_Present(section, "TabIndex")) {
		TabIndex = ini.Get_Int(section, "TabIndex", 1);
		if (TabIndex < 0 || TabIndex > 3) {
			DebugString("[%s] TabIndex=%d is no sidebar tab; 1 is used.\n", section, TabIndex);
			TabIndex = 1;
		}
	}

	SuperKeyParse::Building_List(ini.Get_String(section, "LimboDelivery.Types"), LimboTypes);
	LimboIDs = Get_Int_Vector(ini, section, "LimboDelivery.IDs", LimboIDs);
	LimboPick.Chances = Get_Percent_List(ini, section, "LimboDelivery.RollChances", LimboPick.Chances);
	LimboPick.Weights = Get_Random_Weights(ini, section, "LimboDelivery.RandomWeights", "LimboDelivery.RandomWeights%d", LimboPick.Weights);
	LimboKillIDs = Get_Int_Vector(ini, section, "LimboKill.IDs", LimboKillIDs);
	LimboKillCounts = Get_Int_Vector(ini, section, "LimboKill.Counts", LimboKillCounts);
	// Affected is the key's former name, which AffectsHouse overrides.
	LimboKillHouses = Get_Affected_Houses(ini, section, "LimboKill.Affected", LimboKillHouses);
	LimboKillHouses = Get_Affected_Houses(ini, section, "LimboKill.AffectsHouse", LimboKillHouses);

	DetonateWarhead = SuperKeyParse::Warhead_Made(ini.Get_String(section, "Detonate.Warhead"), DetonateWarhead);
	DetonateWeapon = SuperKeyParse::Weapon_Made(ini.Get_String(section, "Detonate.Weapon"), DetonateWeapon);
	DetonateDamage = ini.Get_Int(section, "Detonate.Damage", DetonateDamage);
	IsDetonateFull = ini.Get_Bool(section, "Detonate.Warhead.Full", IsDetonateFull);
	IsDetonateAtFirer = ini.Get_Bool(section, "Detonate.AtFirer", IsDetonateAtFirer);

	Next = Get_Super_List(ini, section, "SW.Next", Next);
	NextPick.Chances = Get_Percent_List(ini, section, "SW.Next.RollChances", NextPick.Chances);
	NextPick.Weights = Get_Random_Weights(ini, section, "SW.Next.RandomWeights", "SW.Next.RandomWeights%d", NextPick.Weights);
	IsNextRealLaunch = ini.Get_Bool(section, "SW.Next.RealLaunch", IsNextRealLaunch);
	IsNextIgnoreInhibitors = ini.Get_Bool(section, "SW.Next.IgnoreInhibitors", IsNextIgnoreInhibitors);
	IsNextIgnoreDesignators = ini.Get_Bool(section, "SW.Next.IgnoreDesignators", IsNextIgnoreDesignators);

	Link = Get_Super_List(ini, section, "SW.Link", Link);
	LinkPick.Chances = Get_Percent_List(ini, section, "SW.Link.RollChances", LinkPick.Chances);
	LinkPick.Weights = Get_Random_Weights(ini, section, "SW.Link.RandomWeights", "SW.Link.RandomWeights%d", LinkPick.Weights);
	IsLinkGrant = ini.Get_Bool(section, "SW.Link.Grant", IsLinkGrant);
	IsLinkReady = ini.Get_Bool(section, "SW.Link.Ready", IsLinkReady);
	IsLinkReset = ini.Get_Bool(section, "SW.Link.Reset", IsLinkReset);
	MessageLinked = SuperKeyParse::Text_Or(ini.Get_String(section, "Message.LinkedSWAcquired"), MessageLinked);
	EvaLinked = SuperKeyParse::Text_Or(ini.Get_String(section, "EVA.LinkedSWAcquired"), EvaLinked);

	Convert.Read(ini, section, PhobosRules::HOUSE_OWNER);

	MessageActivated[AUDIENCE_OWNER] = SuperKeyParse::Text_Or(ini.Get_String(section, "Message.Activated.Owner"), MessageActivated[AUDIENCE_OWNER]);
	MessageActivated[AUDIENCE_ALLIES] = SuperKeyParse::Text_Or(ini.Get_String(section, "Message.Activated.Allies"), MessageActivated[AUDIENCE_ALLIES]);
	MessageActivated[AUDIENCE_ENEMIES] = SuperKeyParse::Text_Or(ini.Get_String(section, "Message.Activated.Enemies"), MessageActivated[AUDIENCE_ENEMIES]);
	EvaActivated[AUDIENCE_OWNER] = SuperKeyParse::Text_Or(ini.Get_String(section, "EVA.Activated.Owner"), EvaActivated[AUDIENCE_OWNER]);
	EvaActivated[AUDIENCE_ALLIES] = SuperKeyParse::Text_Or(ini.Get_String(section, "EVA.Activated.Allies"), EvaActivated[AUDIENCE_ALLIES]);
	EvaActivated[AUDIENCE_ENEMIES] = SuperKeyParse::Text_Or(ini.Get_String(section, "EVA.Activated.Enemies"), EvaActivated[AUDIENCE_ENEMIES]);

	PulseWeaponIndex = ini.Get_Int(section, "EMPulse.WeaponIndex", PulseWeaponIndex);
	IsPulseSuspendOthers = ini.Get_Bool(section, "EMPulse.SuspendOthers", IsPulseSuspendOthers);
}


bool PhobosSuperKeys::Has_Effects(void) const
{
	return(LimboTypes.Count() > 0 || !LimboKillIDs.empty() || DetonateWarhead != NULL || DetonateWeapon != NULL || !Next.empty() || !Link.empty() || Convert.Is_Set());
}


bool PhobosSuperKeys::Is_Available_To(HouseClass const & house) const
{
	if (house.Control.TechLevel < TechLevel) {
		return(false);
	}
	bool owned = AuxTechnos.Count() == 0;
	for (int index = 0; index < AuxTechnos.Count() && !owned; index++) {
		owned = Owns(house, AuxTechnos[index]);
	}
	for (int index = 0; index < NegTechnos.Count() && owned; index++) {
		owned = !Owns(house, NegTechnos[index]);
	}
	return(owned);
}


bool PhobosSuperKeys::Counts_For_Weapons(TechnoTypeClass const * type)
{
	for (int index = 0; index < SuperWeaponTypes.Count(); index++) {
		PhobosSuperKeys const & keys = SuperWeaponTypes[index]->PhobosKeys;
		if ((keys.AuxTechnos.Count() > 0 && keys.AuxTechnos.Is_In_List(type)) || (keys.NegTechnos.Count() > 0 && keys.NegTechnos.Is_In_List(type))) {
			return(true);
		}
	}
	return(false);
}


/// <summary>
/// Runs what the shot does by these keys, in the order Phobos has them: deliver and remove structures off the map,
/// detonate, launch the next weapons, convert objects, set the linked weapons, then tell the players.
/// </summary>
void PhobosSuperKeys::Apply(SuperClass & super, Cell const & cell) const
{
	HouseClass & house = *super.House;
	Deliver_And_Kill(house);
	if (DetonateWarhead != NULL || DetonateWeapon != NULL) {
		Detonate(super, cell);
	}
	if (!Next.empty()) {
		Launch_Next(super, cell);
	}
	if (Convert.Is_Set()) {
		Convert.Apply_To_All(&house);
	}
	if (!Link.empty()) {
		Launch_Linked(super);
	}
	Announce(house);
}


void PhobosSuperKeys::Deliver_And_Kill(HouseClass & house) const
{
	if (LimboTypes.Count() > 0) {
		// An entry past the end of the IDs takes the last ID used before it.
		int id = -1;
		for (int const entry : LimboPick.Choose((size_t)LimboTypes.Count())) {
			if ((size_t)entry < LimboIDs.size()) {
				id = LimboIDs[entry];
			}
			Limbo_Deliver(*LimboTypes[entry], house, id);
		}
	}

	if (LimboKillIDs.empty()) {
		return;
	}
	for (int index = 0; index < Houses.Count(); index++) {
		if (!Phobos_House_Allowed(LimboKillHouses, &house, Houses[index])) {
			continue;
		}
		for (size_t which = 0; which < LimboKillIDs.size(); which++) {
			// An ID listed twice counts once, with the number given for its first place.
			if (std::find(LimboKillIDs.begin(), LimboKillIDs.begin() + which, LimboKillIDs[which]) == LimboKillIDs.begin() + which) {
				Limbo_Kill(*Houses[index], LimboKillIDs[which], which < LimboKillCounts.size() ? LimboKillCounts[which] : INT_MAX);
			}
		}
	}
}


void PhobosSuperKeys::Detonate(SuperClass & super, Cell const & cell) const
{
	BuildingClass * const firer = Launch_Site(super, cell);
	if (IsDetonateAtFirer && firer == NULL) {
		return;
	}
	Cell const where = IsDetonateAtFirer ? firer->Center_Coord().As_Cell() : cell;
	if (!Map.In_Radar(where)) {
		return;
	}
	Coord coord = IsDetonateAtFirer ? firer->Center_Coord() : Map[where].As_Coord();

	if (DetonateWeapon != NULL) {
		if (DetonateWeapon->Bullet == NULL) {
			return;
		}
		int const damage = DetonateDamage != INT_MIN ? DetonateDamage : DetonateWeapon->Attack;
		AUTOTEST_LOG("super detonates %s weapon %s damage %d at %d,%d firer %d\n", super.Class->Name(), DetonateWeapon->Name(), damage, (int)where.X, (int)where.Y, (int)(firer != NULL));
		BulletClass * const bullet = Create_Bullet(DetonateWeapon->Bullet, &Map[where], firer, damage, DetonateWeapon->WarheadPtr, 0, DetonateWeapon->IsBright);
		if (bullet != NULL) {
			bullet->Weapon = DetonateWeapon;
			bullet->CreditedHouse = super.House;
			bullet->Detonate_Placed(coord);
			delete bullet;
		}
		return;
	}
	int const damage = DetonateDamage != INT_MIN ? DetonateDamage : 0;
	AUTOTEST_LOG("super detonates %s warhead %s damage %d full %d at %d,%d firer %d\n", super.Class->Name(), DetonateWarhead->Name(), damage, (int)IsDetonateFull, (int)where.X, (int)where.Y, (int)(firer != NULL));
	Detonate_Warhead_At(coord, &Map[where], DetonateWarhead, damage, firer, super.House, IsDetonateFull, DetonateWarhead->IsBright, NULL);
}


void PhobosSuperKeys::Launch_Next(SuperClass & super, Cell const & cell) const
{
	if (NestedLaunches >= MOST_NESTED_LAUNCHES) {
		DebugString("SUPER %s: SW.Next has launched %d weapons inside each other; the chain stops here.\n", super.Class->Name(), NestedLaunches);
		return;
	}
	NestedLaunches++;
	for (int const entry : NextPick.Choose(Next.size())) {
		int const type = Next[entry];
		if (type < super.House->SuperWeapon.Count()) {
			super.House->SuperWeapon[type]->Launch_From_Warhead(cell, IsNextRealLaunch, IsNextIgnoreInhibitors, IsNextIgnoreDesignators);
		}
	}
	NestedLaunches--;
}


/// <summary>
/// Grants the linked weapons for one shot, or restarts or completes their charge, and tells the firer when any of them
/// changed.
/// </summary>
void PhobosSuperKeys::Launch_Linked(SuperClass & super) const
{
	HouseClass & house = *super.House;
	if (house.IsDefeated || house.IsObserver) {
		return;
	}
	bool changed = false;
	for (int const entry : LinkPick.Choose(Link.size())) {
		int const type = Link[entry];
		if (type >= house.SuperWeapon.Count()) {
			continue;
		}
		SuperClass & linked = *house.SuperWeapon[type];
		bool const granted = IsLinkGrant && !linked.Is_Present();
		if (granted) {
			linked.Enable(true, false, false);
		}
		if (!linked.Is_Present()) {
			continue;
		}
		if (IsLinkReset) {
			linked.Reset();
			changed = true;
		} else if (IsLinkReady || (granted && linked.Class->Keys.InitialReady)) {
			linked.Forced_Charge(false);
			changed = true;
		} else if (granted) {
			linked.Reset();
			changed = true;
		}
		AUTOTEST_LOG("super link %s to %s granted %d ready %d left %d\n", super.Class->Name(), linked.Class->Name(), (int)granted, (int)linked.Is_Charged(), (int)linked.Control.Value());
		if (granted && &house == PlayerPtr && linked.Class->Keys.ShowCameo) {
			house.Add_Super_Cameo(type);
		}
	}
	if (changed && &house == PlayerPtr) {
		Speak_Label(EvaLinked);
		Print_Label(MessageLinked, house);
		Map.Flag_Strips_To_Redraw();
	}
}


void PhobosSuperKeys::Announce(HouseClass const & house) const
{
	if (PlayerPtr == NULL) {
		return;
	}
	int const audience = &house == PlayerPtr ? AUDIENCE_OWNER : (house.Is_Ally(PlayerPtr) ? AUDIENCE_ALLIES : AUDIENCE_ENEMIES);
	if (!MessageActivated[audience].empty() || !EvaActivated[audience].empty()) {
		AUTOTEST_LOG("super announced to audience %d message %s eva %s\n", audience, MessageActivated[audience].c_str(), EvaActivated[audience].c_str());
	}
	Print_Label(MessageActivated[audience], house);
	Speak_Label(EvaActivated[audience]);
}


int Pulse_Weapon_Slot(BuildingClass const & cannon, Cell const & target)
{
	if (cannon.LastSuperWeaponIndex == -1 || SuperWeaponTypes[cannon.LastSuperWeaponIndex]->Type != SUPER_EM_PULSE) {
		return(0);
	}
	int slot = SuperWeaponTypes[cannon.LastSuperWeaponIndex]->PhobosKeys.PulseWeaponIndex;
	if (slot < 0) {
		CellClass & cellptr = Map[target];
		ObjectClass * const object = cellptr.Cell_Occupier(cellptr.IsUnderBridge);
		slot = cannon.What_Weapon_Should_I_Use(object != NULL ? static_cast<AbstractClass *>(object) : &cellptr);
	}
	return(cannon.Get_Class_Weapon_Data(slot)->Weapon != NULL ? slot : 0);
}


void Suspend_Other_Pulses(SuperClass const & super)
{
	if (!super.Class->PhobosKeys.IsPulseSuspendOthers) {
		return;
	}
	TypeList<BuildingTypeClass const *> const & cannons = super.Class->Keys.EMPulseCannons;
	for (int index = 0; index < super.House->SuperWeapon.Count(); index++) {
		SuperClass & other = *super.House->SuperWeapon[index];
		if (&other == &super || other.Class->Type != SUPER_EM_PULSE) {
			continue;
		}
		TypeList<BuildingTypeClass const *> const & others = other.Class->Keys.EMPulseCannons;
		bool shared = cannons.Count() == 0 && others.Count() == 0;
		for (int which = 0; which < cannons.Count() && !shared; which++) {
			shared = others.Is_In_List(cannons[which]);
		}
		if (shared) {
			other.Hold_For_Pulse(super.Class->HeapID);
		}
	}
}


void Release_Other_Pulses(HouseClass & house, int type)
{
	for (int index = 0; index < house.SuperWeapon.Count(); index++) {
		if (house.SuperWeapon[index]->Pulse_Holder() == type) {
			house.SuperWeapon[index]->Hold_For_Pulse(-1);
		}
	}
}


void PhobosSuperKeys::RandomPick::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(Chances);
	stream.Serialize(Weights);
}


int PhobosSuperKeys::Weeds_Needed(void) const
{
	return(WeedAmount >= 0 ? WeedAmount : Rule->WeedCapacity);
}


void PhobosSuperKeys::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(AuxTechnos);
	stream.Serialize(NegTechnos);
	stream.Serialize(TechLevel);
	stream.Serialize(IsWeedUsed);
	stream.Serialize(WeedAmount);
	stream.Serialize(IsWeedTimer);
	stream.Serialize(WeedReadyShare);
	stream.Serialize(TabIndex);
	stream.Serialize(LimboTypes);
	stream.Serialize(LimboIDs);
	stream.Serialize(LimboPick);
	stream.Serialize(LimboKillIDs);
	stream.Serialize(LimboKillCounts);
	stream.Serialize(LimboKillHouses);
	stream.Serialize(DetonateWarhead);
	stream.Serialize(DetonateWeapon);
	stream.Serialize(DetonateDamage);
	stream.Serialize(IsDetonateFull);
	stream.Serialize(IsDetonateAtFirer);
	stream.Serialize(Next);
	stream.Serialize(NextPick);
	stream.Serialize(IsNextRealLaunch);
	stream.Serialize(IsNextIgnoreInhibitors);
	stream.Serialize(IsNextIgnoreDesignators);
	stream.Serialize(Link);
	stream.Serialize(LinkPick);
	stream.Serialize(IsLinkGrant);
	stream.Serialize(IsLinkReady);
	stream.Serialize(IsLinkReset);
	stream.Serialize(MessageLinked);
	stream.Serialize(EvaLinked);
	stream.Serialize(Convert);
	for (int audience = 0; audience < AUDIENCE_COUNT; audience++) {
		stream.Serialize(MessageActivated[audience]);
		stream.Serialize(EvaActivated[audience]);
	}
	stream.Serialize(PulseWeaponIndex);
	stream.Serialize(IsPulseSuspendOthers);
}


void PhobosSuperKeys::Compute_CRC(CRCEngine & crc) const
{
	crc(AuxTechnos.Count());
	crc(NegTechnos.Count());
	crc(TechLevel);
	// Only where the keys are used, so the checksums of a game without them stay as they were.
	if (IsWeedUsed || WeedAmount != -1) {
		crc(IsWeedUsed);
		crc(WeedAmount);
	}
	crc(LimboTypes.Count());
	crc((int)LimboKillIDs.size());
	crc(DetonateWarhead != NULL ? DetonateWarhead->Fetch_Heap_ID() : -1);
	crc(DetonateWeapon != NULL ? DetonateWeapon->Fetch_Heap_ID() : -1);
	crc(DetonateDamage);
	crc(IsDetonateFull);
	crc(IsDetonateAtFirer);
	crc((int)Next.size());
	crc(IsNextRealLaunch);
	crc((int)Link.size());
	crc(IsLinkGrant);
	crc(IsLinkReady);
	crc(IsLinkReset);
	Convert.Compute_CRC(crc);
	crc(PulseWeaponIndex);
	crc(IsPulseSuspendOthers);
}
