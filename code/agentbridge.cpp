/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "agentbridge.h"

#include "always.h"
#include "agentprotocol.h"
#include "aircraft.h"
#include "autotest.h"
#include "building.h"
#include "builtype.h"
#include "bullettype.h"
#include "cell.h"
#include "dbgprint.h"
#include "event.h"
#include "factory.h"
#include "globals.h"
#include "hangwatch.h"
#include "house.h"
#include "houstype.h"
#include "airctype.h"
#include "infantry.h"
#include "infatype.h"
#include "mission.h"
#include "queue.h"
#include "savemgr.h"
#include "scenario.h"
#include "session.h"
#include "statehash.h"
#include "super.h"
#include "suprtype.h"
#include "warhead.h"
#include "weapon.h"
#include "tracker.h"
#include "trigger.h"
#include "trigtype.h"
#include "tevent.h"
#include "taction.h"
#include "unit.h"
#include "unittype.h"
#include "_map.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <deque>
#include <map>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace AgentProtocol;

extern void Unselect_All(void);

namespace {

constexpr int CONNECT_TIMEOUT_MS = 180000;
constexpr int IDLE_TIMEOUT_MS = 20 * 60 * 1000;
constexpr std::size_t MAX_ENEMIES = 4000;

#ifdef _WIN32

/*
 * A named pipe that only this computer can open. The game creates the single instance when the
 * switch is read, so a client can connect before the match has loaded.
 */
class PipeServer
{
	public:
		bool Create(std::string const & name)
		{
			std::string const path = "\\\\.\\pipe\\" + name;
			Handle = CreateNamedPipeA(path.c_str(), PIPE_ACCESS_DUPLEX | FILE_FLAG_OVERLAPPED | FILE_FLAG_FIRST_PIPE_INSTANCE,
				PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT | PIPE_REJECT_REMOTE_CLIENTS, 1, 1 << 20, 1 << 20, 0, NULL);
			return(Handle != INVALID_HANDLE_VALUE);
		}

		// Waits for the client. Returns false after the time passes.
		bool Wait_For_Client(int milliseconds)
		{
			OVERLAPPED overlapped = {};
			overlapped.hEvent = CreateEventA(NULL, TRUE, FALSE, NULL);
			bool connected = false;
			if (ConnectNamedPipe(Handle, &overlapped)) {
				connected = true;
			} else {
				DWORD const error = GetLastError();
				if (error == ERROR_PIPE_CONNECTED) {
					connected = true;
				} else if (error == ERROR_IO_PENDING) {
					int waited = 0;
					while (waited < milliseconds) {
						Hang_Watchdog_Beat();
						if (WaitForSingleObject(overlapped.hEvent, 200) == WAIT_OBJECT_0) {
							connected = true;
							break;
						}
						waited += 200;
					}
					if (!connected) {
						CancelIo(Handle);
					}
				}
			}
			CloseHandle(overlapped.hEvent);
			return(connected);
		}

		// Returns 1 with a line, 0 when nothing came within the time, and -1 when the client is gone.
		int Read_Line(std::string & line, int milliseconds)
		{
			for (;;) {
				std::size_t const end = Buffer.find('\n');
				if (end != std::string::npos) {
					line = Buffer.substr(0, end);
					Buffer.erase(0, end + 1);
					if (!line.empty() && line.back() == '\r') {
						line.pop_back();
					}
					return(1);
				}
				if (Buffer.size() > MAX_LINE) {
					return(-1);
				}
				char chunk[65536];
				OVERLAPPED overlapped = {};
				overlapped.hEvent = CreateEventA(NULL, TRUE, FALSE, NULL);
				DWORD got = 0;
				int result = 0;
				if (!ReadFile(Handle, chunk, sizeof(chunk), &got, &overlapped)) {
					if (GetLastError() != ERROR_IO_PENDING) {
						result = -1;
					} else if (WaitForSingleObject(overlapped.hEvent, (DWORD)milliseconds) != WAIT_OBJECT_0) {
						CancelIo(Handle);
						GetOverlappedResult(Handle, &overlapped, &got, TRUE);
						result = got > 0 ? 2 : 0;
					} else if (!GetOverlappedResult(Handle, &overlapped, &got, FALSE)) {
						result = -1;
					} else {
						result = 2;
					}
				} else {
					result = 2;
				}
				CloseHandle(overlapped.hEvent);
				if (result == 2 && got > 0) {
					Buffer.append(chunk, got);
					continue;
				}
				return(result == 2 ? -1 : result);
			}
		}

		bool Write_Line(std::string const & line)
		{
			std::string const text = line + "\n";
			OVERLAPPED overlapped = {};
			overlapped.hEvent = CreateEventA(NULL, TRUE, FALSE, NULL);
			DWORD wrote = 0;
			bool ok = WriteFile(Handle, text.data(), (DWORD)text.size(), &wrote, &overlapped) != FALSE;
			if (!ok && GetLastError() == ERROR_IO_PENDING) {
				ok = WaitForSingleObject(overlapped.hEvent, 60000) == WAIT_OBJECT_0 && GetOverlappedResult(Handle, &overlapped, &wrote, FALSE);
			}
			CloseHandle(overlapped.hEvent);
			return(ok && wrote == text.size());
		}

	private:
		HANDLE Handle = INVALID_HANDLE_VALUE;
		std::string Buffer;
};

#else

// The bridge needs a Windows named pipe; elsewhere the switch is read and refused.
class PipeServer
{
	public:
		bool Create(std::string const &) {return(false);}
		bool Wait_For_Client(int) {return(false);}
		int Read_Line(std::string &, int) {return(-1);}
		bool Write_Line(std::string const &) {return(false);}
};

#endif


struct TriggerRecord
{
	int Fired = 0;
	int First = -1;
	int Last = -1;
};

bool Enabled = false;
std::string PipeName;
PipeServer Link;
bool Connected = false;
bool Over = false;
bool SkipRender = false;
// The logic coverage mode (agentprotocol.h, CoverageRequest). Nothing here is set unless a client asks for it.
CoverageRequest Coverage;
bool CoverageOn = false;
constexpr int COVERAGE_REVEAL_EVERY = 450;
constexpr int COVERAGE_MONEY_EVERY = 15;
bool Won = false;
int OverFrame = -1;
int StepRemaining = 0;
bool StepActive = false;
std::string StepTag;
std::vector<std::string> StepResults;
std::map<TriggerTypeClass const *, TriggerRecord> Records;
std::vector<TriggerTypeClass const *> NewlySprung;
std::vector<std::string> NewMessages;


bool Valid_Pipe_Name(std::string const & name)
{
	if (name.empty() || name.size() > 64) {
		return(false);
	}
	for (char const c : name) {
		if (!std::isalnum((unsigned char)c) && c != '_' && c != '-' && c != '.') {
			return(false);
		}
	}
	return(true);
}


bool Network_Match(void)
{
	return(Session.Type != GAME_NORMAL && Session.Type != GAME_SKIRMISH);
}


// The house whose view the bridge reports and whose orders it gives; NULL is the player's own.
HouseClass * Seat = NULL;

// Makes the bridge's house the player for as long as it lives, so that views and orders are that house's own.
struct SeatView
{
	SeatView(void) : Player(PlayerPtr) {if (Seat != NULL) PlayerPtr = Seat;}
	~SeatView(void) {PlayerPtr = Player;}
	HouseClass * const Player;
};


// Turns the bridge to a house of a skirmish. A computer seat becomes a person's from then on, as in a game two people play:
// a co-op map has a second human seat that a skirmish fills with a computer.
bool Take_Seat(int house)
{
	if (Session.Type != GAME_SKIRMISH || house < 0 || house >= Houses.Count() || Houses[house]->Class->IsMultiplayPassive) {
		return(false);
	}
	Seat = Houses[house];
	if (!Seat->IsHuman) {
		Seat->IsHuman = true;
		Seat->IQ = PlayerPtr->IQ;
		Seat->Assign_Handicap(DIFF_NORMAL);
		if (Frame == 0) {
			Seat->Credits = Session.Options.Credits;	// a computer starts with a multiple of it
		}
		DebugString("AGENTBRIDGE house %d is played by a person\n", house);
	}
	return(true);
}


char Kind_Of(RTTIType rtti)
{
	switch (rtti) {
		case RTTI_BUILDING: return('B');
		case RTTI_INFANTRY: return('I');
		case RTTI_AIRCRAFT: return('A');
		default: return('U');
	}
}


int Id_Of(AbstractClass const * object)
{
	TargetClass target(object);
	return(target.Encode());
}


TechnoClass * Player_Techno(int id)
{
	TargetClass target;
	target.Decode(id);
	TechnoClass * techno = target.As_Techno();
	if (techno == NULL || !techno->IsActive || techno->IsInLimbo || !techno->House->Is_Player_Control()) {
		return(NULL);
	}
	return(techno);
}


std::string Building_Role(BuildingTypeClass const * type);
std::string Unit_Role(TechnoTypeClass const * type);

// True when a predicate holds for the warhead or the projectile of one of the type's two weapons.
template<class Test>
bool Any_Weapon(TechnoTypeClass const * type, Test test)
{
	for (int slot = 0; slot < 2; slot++) {
		WeaponTypeClass const * weapon = type->Weapons[slot].Weapon;
		if (weapon != NULL && test(*weapon)) {
			return(true);
		}
	}
	return(false);
}


// True when one of the type's weapons takes its target over (a mind controller, as the Yuri Prime and the Yuri clone are).
bool Takes_Over_Target(TechnoTypeClass const * type)
{
	return(Any_Weapon(type, [](WeaponTypeClass const & weapon) {return(weapon.WarheadPtr != NULL && weapon.WarheadPtr->IsMindControl);}));
}


// True when one of the type's weapons can hit aircraft.
bool Hits_Aircraft(TechnoTypeClass const * type)
{
	return(Any_Weapon(type, [](WeaponTypeClass const & weapon) {return(weapon.Bullet != NULL && weapon.Bullet->IsAntiAircraft);}));
}


// The house's superweapon and special-action cameos, with their charge.
void Add_Supers(Observation & observation)
{
	for (int index = 0; index < PlayerPtr->SuperWeapon.Count(); index++) {
		SuperClass const * super = PlayerPtr->SuperWeapon[index];
		if (super == NULL || !super->Is_Present()) continue;
		SuperState state;
		state.Name = super->Class->Name();
		state.Ready = super->Can_Place();
		state.NeedsTarget = super->Class->Needs_Target();
		int const total = super->Get_Recharge_Time();
		state.ChargePercent = super->Is_Ready() ? 100 : (total > 0 ? std::clamp(100 - super->Control.Value() * 100 / total, 0, 100) : 0);
		observation.Supers.push_back(std::move(state));
	}
}


template<class T>
void Add_Own(DynamicVectorClass<T *> & list, Observation & observation)
{
	for (int index = 0; index < list.Count(); index++) {
		T * object = list[index];
		if (!object->House->Is_Player_Control() || object->IsInLimbo || !object->IsActive) continue;
		OwnObject own;
		own.Id = Id_Of(object);
		own.Type = object->Class->Name();
		own.Kind = Kind_Of(object->RTTI);
		Cell const cell = object->Get_Cell();
		own.X = cell.X;
		own.Y = cell.Y;
		own.Health = object->Strength;
		own.MaxHealth = object->Class->MaxStrength;
		own.Mission = MissionClass::Mission_Name(object->Get_Mission());
		if constexpr (std::is_same_v<T, BuildingClass>) {
			own.Role = Building_Role(object->Class);
		} else {
			own.Role = Unit_Role(object->Class);
		}
		own.CanDeploy = object->Can_Deploy_Now();
		own.MindControl = Takes_Over_Target(object->Class);
		observation.Own.push_back(std::move(own));
	}
}


std::string Building_Role(BuildingTypeClass const * type)
{
	if (type->IsConstructionYard) return("builder");
	if (type->IsRefinery) return("refinery");
	if (type->Power > 0) return("power");
	if (type->Is_Factory()) {
		return(type->ToBuild == RTTI_INFANTRYTYPE ? "barracks" : type->ToBuild == RTTI_UNITTYPE ? "factory" : type->ToBuild == RTTI_AIRCRAFTTYPE ? "airfield" : "factory");
	}
	if (type->IsRadar) return("radar");
	if (type->IsWall) return("wall");
	if (type->Weapons[0].Weapon != NULL) return("defense");
	return("other");
}


std::string Unit_Role(TechnoTypeClass const * type)
{
	if (type->Fetch_RTTI() == RTTI_UNITTYPE) {
		UnitTypeClass const * unit = static_cast<UnitTypeClass const *>(type);
		if (unit->DeploysInto != NULL) return("builder");
		if (unit->IsToHarvest) return("harvester");
	}
	return(type->Weapons[0].Weapon != NULL ? "combat" : "support");
}


// The sidebar's test for a cameo (BuildingClass::Update_Buildables): the player may build the type and a factory can.
bool Is_Offered(TechnoTypeClass const * type)
{
	return(PlayerPtr->Can_Build(type, false, true) != 0 && type->Who_Can_Build_Me(true, false, false, PlayerPtr) != NULL);
}


template<class T>
void Add_Options(DynamicVectorClass<T *> & types, char const * class_name, bool structure, Observation & observation)
{
	for (int index = 0; index < types.Count(); index++) {
		T * type = types[index];
		if (!Is_Offered(type)) continue;
		BuildOption option;
		option.Type = type->Name();
		option.Class = class_name;
		option.Cost = type->Cost_Of(PlayerPtr);
		option.Role = structure ? Building_Role(reinterpret_cast<BuildingTypeClass const *>(type)) : Unit_Role(type);
		option.AntiAir = Hits_Aircraft(type);
		if (FactoryClass * factory = PlayerPtr->Fetch_Factory(type->Fetch_RTTI(), type->Fetch_Heap_ID())) {
			option.Producing = true;
			option.Progress = factory->Completion() * 100 / FactoryClass::STEP_COUNT;
			option.Ready = factory->Has_Completed();
		}
		observation.Options.push_back(std::move(option));
	}
}


TriggerState Describe_Trigger(TriggerTypeClass const * type, bool detail)
{
	TriggerState state;
	state.Name = (char const *)type->IniName;
	state.Given = (char const *)type->GivenName;
	auto const found = Records.find(type);
	if (found != Records.end()) {
		state.Fired = found->second.Fired;
		state.FirstFrame = found->second.First;
		state.LastFrame = found->second.Last;
	}
	if (detail) {
		state.House = type->House != NULL ? type->House->Class->Name() : "";
		// A type without a trigger in play has ended or never began, whatever its own flag says.
		state.Enabled = false;
		for (int index = 0; index < Triggers.Count(); index++) {
			state.Enabled |= Triggers[index]->Class == type && Triggers[index]->Is_Enabled();
		}
		for (TEventClass const * event = type->FirstEvent; event != NULL; event = event->Next) {
			state.Events.push_back((int)event->Event);
		}
		for (TActionClass const * action = type->FirstAction; action != NULL; action = action->Next) {
			state.Actions.push_back((int)action->Action);
		}
	}
	return(state);
}


void Fill_Map(Observation & observation, int grid)
{
	MapSummary & summary = observation.Map;
	summary.Width = Map.PlayRect.Width;
	summary.Height = Map.PlayRect.Height;
	summary.LocalX = Map.LocalRect.X;
	summary.LocalY = Map.LocalRect.Y;
	summary.LocalWidth = Map.LocalRect.Width;
	summary.LocalHeight = Map.LocalRect.Height;
	summary.Grid = grid;
	int const width = std::max(summary.LocalWidth, 1);
	int const height = std::max(summary.LocalHeight, 1);
	auto block_of = [&](int lx, int ly) {
		if (lx < 0 || ly < 0 || lx >= width || ly >= height) return(-1);
		return((ly * grid / height) * grid + lx * grid / width);
	};
	std::vector<int> cells(std::max(grid, 1) * std::max(grid, 1), 0);
	std::vector<int> seen_cells(cells.size(), 0);
	int total = 0;
	int seen = 0;
	for (int ly = 0; ly < summary.LocalHeight; ly++) {
		for (int lx = 0; lx < summary.LocalWidth; lx++) {
			Cell const cell = Map.LocalRect_To_Cell(Cell(lx, ly));
			if (!Map.In_Local_Radar(cell)) continue;
			bool const mapped = Map[cell].IsMapped[PlayerPtr];
			total++;
			seen += mapped ? 1 : 0;
			if (grid > 0) {
				int const block = block_of(lx, ly);
				cells[block]++;
				seen_cells[block] += mapped ? 1 : 0;
			}
		}
	}
	summary.ExploredPercent = total > 0 ? seen * 100 / total : 0;
	if (grid > 0) {
		summary.Explored.assign(cells.size(), 0);
		summary.Own.assign(cells.size(), 0);
		summary.Enemy.assign(cells.size(), 0);
		for (std::size_t block = 0; block < cells.size(); block++) {
			summary.Explored[block] = cells[block] > 0 ? seen_cells[block] * 100 / cells[block] : 0;
			int const bx = (int)block % grid;
			int const by = (int)block / grid;
			Cell const middle = Map.LocalRect_To_Cell(Cell((bx * 2 + 1) * width / (grid * 2), (by * 2 + 1) * height / (grid * 2)));
			bool const valid = Map.In_Local_Radar(middle);
			summary.Centers.push_back(valid ? middle.X : -1);
			summary.Centers.push_back(valid ? middle.Y : -1);
		}
		auto place = [&](std::vector<int> & counts, int x, int y) {
			Cell const local = Map.Cell_To_LocalRect(Cell(x, y));
			int const block = block_of(local.X, local.Y);
			if (block >= 0) counts[block]++;
		};
		for (OwnObject const & own : observation.Own) place(summary.Own, own.X, own.Y);
		for (EnemyObject const & enemy : observation.Enemies) place(summary.Enemy, enemy.X, enemy.Y);
	}
	observation.HasMap = true;
}


Observation Build_Observation(bool full_triggers, int grid)
{
	SeatView const view;
	Observation o;
	o.Frame = Frame;
	o.Scenario = Scen != NULL ? Scen->ScenarioName : "";
	o.House = PlayerPtr->Class->Name();
	o.Credits = PlayerPtr->Available_Money();
	o.PowerOutput = PlayerPtr->Power;
	o.PowerDrain = PlayerPtr->Drain;

	Add_Own(Buildings, o);
	Add_Own(Units, o);
	Add_Own(Infantry, o);
	Add_Own(Aircraft, o);

	for (int index = 0; index < Technos.Count() && o.Enemies.size() < MAX_ENEMIES && o.Allies.size() < MAX_ENEMIES; index++) {
		TechnoClass * techno = Technos[index];
		if (techno->IsInLimbo || !techno->IsActive || techno->Strength <= 0 || techno->House->Is_Player_Control()) continue;
		bool const allied = techno->House->Is_Ally(PlayerPtr);
		Cell const cell = techno->Get_Cell();
		if (!Map.In_Local_Radar(cell) || Map.Is_Shrouded(techno->Center_Coord()) || techno->Visual_Character(false) == 5) continue;
		EnemyObject object;
		object.Id = Id_Of(techno);
		object.Type = techno->TClass->Name();
		object.Kind = Kind_Of(techno->RTTI);
		object.House = techno->House->Class->Name();
		object.X = cell.X;
		object.Y = cell.Y;
		object.HealthPercent = techno->TClass->MaxStrength > 0 ? techno->Strength * 100 / techno->TClass->MaxStrength : 100;
		(allied ? o.Allies : o.Enemies).push_back(std::move(object));
	}

	Add_Supers(o);
	Add_Options(BuildingTypes, "structure", true, o);
	Add_Options(UnitTypes, "vehicle", false, o);
	Add_Options(InfantryTypes, "soldier", false, o);
	Add_Options(AircraftTypes, "aircraft", false, o);

	for (int house = 0; house < HOUSE_MAX; house++) {
		o.Kills += PlayerPtr->UnitsKilled[house] + PlayerPtr->BuildingsKilled[house];
	}
	o.Losses = PlayerPtr->UnitsLost + PlayerPtr->BuildingsLost;
	o.Score = o.Kills + o.Losses;

	o.TriggerTotal = TriggerTypes.Count();
	o.TriggersSprung = (int)Records.size();
	for (TriggerTypeClass const * type : NewlySprung) {
		o.NewTriggers.push_back(Describe_Trigger(type, false));
	}
	NewlySprung.clear();
	if (full_triggers) {
		o.HasAllTriggers = true;
		for (int index = 0; index < TriggerTypes.Count(); index++) {
			o.AllTriggers.push_back(Describe_Trigger(TriggerTypes[index], true));
		}
	}

	if (Scen != NULL) {
		TimerState timer;
		timer.Name = "mission";
		if (Scen->MissionTimer.Is_Active()) {
			timer.Left = Scen->MissionTimer.Value();
		}
		timer.Text = Scen->MissionTimerText;
		o.Timers.push_back(std::move(timer));
		for (int index = 0; index < 100; index++) {
			bool value = false;
			if (Scen->Fetch_Local_Value(index, value) && value) o.LocalsSet.push_back(index);
		}
		for (int index = 0; index < 256; index++) {
			bool value = false;
			if (Scen->Fetch_Global_Value(index, value) && value) o.GlobalsSet.push_back(index);
		}
	}
	o.Messages = std::move(NewMessages);
	NewMessages.clear();

	o.InputLocked = Scen != NULL && Scen->IsInputLocked;
	o.GameOver = Over;
	o.Won = Won;
	o.GameOverFrame = OverFrame;
	SimStateHash const hash = Compute_Sim_State_Hash();
	o.StateHash = hash.State;
	o.TargetHash = hash.Targets;

	if (grid > 0) {
		Fill_Map(o, grid);
	}
	return(o);
}


// Sends the object to the cell a click there would send it to: the nearest cell it can reach when it cannot stand on that one.
bool Order_To_Cell(TechnoClass * techno, MissionType mission, Cell const & cell)
{
	if (!techno->Is_Foot()) {
		return(false);
	}
	Cell const reached = static_cast<FootClass *>(techno)->Move_Order(cell, false);
	if (reached == CELL_NONE) {
		return(false);
	}
	techno->Player_Assign_Mission(mission, NULL, &Map[reached]);
	return(true);
}


std::string Do_Action(Action const & action)
{
	SeatView const view;
	if (Over) {
		return("refused: game over");
	}
	if (action.Type == "produce" || action.Type == "abandon") {
		TechnoTypeClass const * type = AutoTest_Find_Type(action.Name);
		if (type == NULL) return("refused: no such type");
		if (action.Type == "produce") {
			if (!Is_Offered(type)) return("refused: cannot build it");
			OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::PRODUCE, type->Fetch_RTTI(), type->Fetch_Heap_ID()));
		} else {
			OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::ABANDON, type->Fetch_RTTI(), type->Fetch_Heap_ID()));
		}
		return("ok");
	}
	if (action.Type == "place") {
		std::string const result = AutoTest_Place_For_Agent(action.Name, action.HasCell, action.X, action.Y);
		return(result == "ok" ? result : "refused: " + result);
	}

	if (action.Type == "superweapon") {
		// What a press on the cameo does (SidebarClass::Press_Super_Weapon), then a click on the cell for a weapon that needs one.
		SuperWeaponType const id = SuperWeaponTypeClass::From_Name(action.Name.c_str());
		if (id == SUPER_NONE || (unsigned)id >= (unsigned)PlayerPtr->SuperWeapon.Count() || !PlayerPtr->SuperWeapon[id]->Is_Present()) return("refused: no such superweapon");
		SuperClass const * super = PlayerPtr->SuperWeapon[id];
		if (!super->Can_Place()) return("refused: not ready");
		bool const needs_target = super->Class->Needs_Target();
		if (needs_target && !action.HasCell) return("refused: it needs a cell");
		Cell const where = needs_target ? Cell(action.X, action.Y) : Cell(0, 0);
		if (needs_target && !Map.In_Local_Radar(where)) return("refused: cell off the map");
		OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::SPECIAL_PLACE, super->Class->HeapID, where));
		return("ok");
	}

	if (action.Type == "select" && action.Ids.empty()) {
		// The click a player makes on a marked object that is not theirs (a mission that asks the player to pick one of two task forces tags such an object):
		// the object of the type nearest the cell, of any house, is selected, which springs a trigger tagged to it as a click does.
		TechnoTypeClass const * type = AutoTest_Find_Type(action.Name);
		if (type == NULL) return("refused: no such type");
		TechnoClass * best = NULL;
		int best_distance = 0;
		for (int index = 0; index < Technos.Count(); index++) {
			TechnoClass * techno = Technos[index];
			if (techno->TClass != type || techno->IsInLimbo || !techno->IsActive) continue;
			Cell const at = techno->Get_Cell();
			int const distance = action.HasCell ? std::abs(at.X - action.X) + std::abs(at.Y - action.Y) : 0;
			if (best == NULL || distance < best_distance) {
				best = techno;
				best_distance = distance;
			}
		}
		if (best == NULL) return("refused: no such object");
		Unselect_All();
		return(best->Select() ? "ok 1" : "refused: it cannot be selected");
	}

	std::vector<TechnoClass *> subjects;
	for (int const id : action.Ids) {
		if (TechnoClass * techno = Player_Techno(id)) {
			subjects.push_back(techno);
		}
	}
	if (subjects.empty()) {
		return("refused: no such object of ours");
	}
	int queued = 0;
	Cell const cell(action.X, action.Y);
	if (action.HasCell && !Map.In_Local_Radar(cell)) {
		return("refused: cell off the map");
	}
	TargetClass target_id;
	TechnoClass * target = NULL;
	if (action.Type == "attack" || action.Type == "interact" || action.Type == "capture" || action.Type == "ability") {
		target_id.Decode(action.Target);
		target = target_id.As_Techno();
		if (target == NULL || !target->IsActive || target->IsInLimbo) return("refused: no such target");
	}
	if (action.Type == "select") {
		Unselect_All();
	}
	for (TechnoClass * techno : subjects) {
		bool ok = true;
		if (action.Type == "deploy") {
			ok = techno->Can_Deploy_Now();
			if (ok) OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::DEPLOY, TargetClass(techno)));
		} else if (action.Type == "sell") {
			ok = techno->RTTI == RTTI_BUILDING;
			if (ok) OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::SELL, TargetClass(techno)));
		} else if (action.Type == "repair") {
			// The repair wrench of the sidebar: a damaged structure that is not repairing starts to. The wrench toggles, so a structure that
			// already repairs is left alone (the order is then a no-op, not a stop).
			ok = techno->RTTI == RTTI_BUILDING && techno->Can_Repair();
			if (ok && !static_cast<BuildingClass *>(techno)->IsRepairing) {
				OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::REPAIR, TargetClass(techno)));
			}
		} else if (action.Type == "move") {
			ok = Order_To_Cell(techno, MISSION_MOVE, cell);
		} else if (action.Type == "attack_move") {
			ok = techno->Can_Attack_Move() && Order_To_Cell(techno, MISSION_ATTACK_MOVE, cell);
		} else if (action.Type == "attack") {
			ok = techno->Is_Weapon_Equipped();
			if (ok) techno->Player_Assign_Mission(MISSION_ATTACK, target);
		} else if (action.Type == "capture") {
			// What a capturing infantryman does on a click on an enemy building.
			ok = techno->RTTI == RTTI_INFANTRY && static_cast<InfantryClass *>(techno)->Class->IsCapture && target->RTTI == RTTI_BUILDING;
			if (ok) techno->Player_Assign_Mission(MISSION_CAPTURE, NULL, target);
		} else if (action.Type == "interact") {
			// The click a player makes on the object: enter, capture, board or attack, whichever the game offers.
			ActionType const click = techno->What_Action(target);
			ok = click != ACTION_NONE && click != ACTION_NO_ENTER && click != ACTION_NO_ENTER_TUNNEL && techno->Active_Click_With(click, target, false);
		} else if (action.Type == "ability") {
			// The special weapon of a mind controller, aimed at the target (even an object the game would not offer an attack on).
			ok = Takes_Over_Target(techno->TClass) && techno->Is_Weapon_Equipped();
			if (ok) techno->Player_Assign_Mission(MISSION_ATTACK, target);
		} else if (action.Type == "guard") {
			ok = techno->Is_Foot();
			if (ok) techno->Player_Assign_Mission(MISSION_GUARD);
		} else if (action.Type == "stop") {
			ok = techno->Can_Player_Move() || techno->Can_Player_Fire();
			if (ok) OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::IDLE, TargetClass(techno)));
		} else if (action.Type == "harvest") {
			// What a player does to an idle harvester: send it to work. Only a harvester takes the order.
			ok = techno->RTTI == RTTI_UNIT && static_cast<UnitClass *>(techno)->Class->IsToHarvest;
			if (ok) techno->Player_Assign_Mission(MISSION_HARVEST);
		} else if (action.Type == "scatter") {
			ok = techno->Is_Foot();
			if (ok) OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::SCATTER, TargetClass(techno)));
		} else if (action.Type == "select") {
			techno->Select();
		}
		queued += ok ? 1 : 0;
	}
	return(queued > 0 ? "ok " + std::to_string(queued) : "refused: not possible for those objects");
}


[[noreturn]] void Shut_Down(char const * why, int code)
{
	DebugString("AGENTBRIDGE %s\n", why);
	std::exit(code);
}


void Reply_Observation(std::string const & tag, bool with_results, bool full_triggers, int grid)
{
	Observation const o = Build_Observation(full_triggers, grid);
	if (!Link.Write_Line(Write_Reply(tag, o, with_results ? &StepResults : NULL))) {
		Shut_Down("client gone while writing", 4);
	}
}


// Applies the coverage mode's standing parts: the money floor and the revealed map. A first call reveals at once.
void Apply_Coverage(bool first)
{
	if (!CoverageOn || PlayerPtr == NULL) {
		return;
	}
	if (Coverage.Credits > 0 && (first || Frame % COVERAGE_MONEY_EVERY == 0) && PlayerPtr->Credits < Coverage.Credits) {
		PlayerPtr->Credits = Coverage.Credits;
	}
	if (Coverage.Reveal && (first || Frame % COVERAGE_REVEAL_EVERY == 0)) {
		Map.Reveal_The_Map(PlayerPtr, true);
	}
}


void Write_Simple_Reply(std::string const & tag, char const * key, bool value)
{
	JsonWriter w;
	w.Begin_Object().Field("ok", true).Field(key, value);
	if (!tag.empty()) {
		w.Field("tag", tag);
	}
	w.End_Object();
	if (!Link.Write_Line(w.Text())) {
		Shut_Down("client gone while writing", 4);
	}
}


// Serves one command. Returns true when it started a step.
bool Serve_Command(Command const & command)
{
	if (command.Render >= 0) {
		SkipRender = command.Render == 0;
	}
	switch (command.Kind) {
		case CommandKind::OBSERVE:
			Reply_Observation(command.Tag, false, command.FullTriggers, command.Grid);
			return(false);
		case CommandKind::QUIT:
			Link.Write_Line("{\"ok\":true,\"bye\":true}");
			Shut_Down("client quit", 0);
		case CommandKind::RESET:
			Link.Write_Line(Write_Error(command.Tag, "reset needs a new process; the runner starts it"));
			return(false);
		case CommandKind::COVERAGE:
			Coverage = command.Coverage;
			CoverageOn = Coverage.Invulnerable || Coverage.Credits > 0 || Coverage.Reveal;
			DebugString("AGENTBRIDGE coverage invulnerable %d credits %d reveal %d\n", (int)Coverage.Invulnerable, Coverage.Credits, (int)Coverage.Reveal);
			Apply_Coverage(true);
			Write_Simple_Reply(command.Tag, "coverage", CoverageOn);
			return(false);
		case CommandKind::SEAT:
			Write_Simple_Reply(command.Tag, "seat", Take_Seat(command.Seat));
			return(false);
		case CommandKind::SCRIPT:
			Write_Simple_Reply(command.Tag, "script", AutoTest_Run_Line(command.ScriptLine));
			return(false);
		case CommandKind::SAVE: {
			std::string file = command.SaveName;
			if (file.find('.') == std::string::npos) {
				file += ".SAV";
			}
			// The bridge runs before the frame retires its dead objects. Saved with them, a particle would name a system
			// that is gone by the next save, and that save could not be loaded.
			Process_Deferred_Deletion();
			bool const saved = (Session.Type == GAME_NORMAL || Session.Type == GAME_SKIRMISH)
				&& SaveManager.Request_Save_Game(file.c_str(), "Agent bridge save", true, SaveManagerClass::NoticeType::None);
			DebugString("AGENTBRIDGE save %s %s at frame %d\n", file.c_str(), saved ? "written" : "failed", Frame);
			Write_Simple_Reply(command.Tag, "saved", saved);
			return(false);
		}
		case CommandKind::STEP:
			break;
	}
	if (Over) {
		Link.Write_Line(Write_Error(command.Tag, "the match is over"));
		return(false);
	}
	StepResults.clear();
	for (Action const & action : command.Actions) {
		StepResults.push_back(Do_Action(action));
	}
	StepRemaining = command.Frames;
	StepActive = true;
	StepTag = command.Tag;
	return(true);
}


// Waits for commands until one starts a step. A client that stays silent for too long, or goes away, ends the game.
void Serve_Until_Step(void)
{
	int idle = 0;
	for (;;) {
		Hang_Watchdog_Beat();
		std::string line;
		int const got = Link.Read_Line(line, 500);
		if (got < 0) {
			Shut_Down("client closed the pipe", 4);
		}
		if (got == 0) {
			idle += 500;
			if (idle > IDLE_TIMEOUT_MS) {
				Shut_Down("no command for 20 minutes", 5);
			}
			continue;
		}
		idle = 0;
		Command command;
		std::string error;
		if (!Parse_Command(line, command, error)) {
			if (!Link.Write_Line(Write_Error("", error))) {
				Shut_Down("client gone while writing", 4);
			}
			continue;
		}
		if (Serve_Command(command)) {
			return;
		}
	}
}

}	// namespace


// The autotest step bridgeoptions: writes the types an observation lists as options.
void AutoTest_Log_Bridge_Options(void)
{
	Observation observation;
	Add_Options(BuildingTypes, "structure", true, observation);
	Add_Options(UnitTypes, "vehicle", false, observation);
	Add_Options(InfantryTypes, "soldier", false, observation);
	Add_Options(AircraftTypes, "aircraft", false, observation);
	for (BuildOption const & option : observation.Options) {
		DebugString("AUTOTEST   bridgeoption %s %s\n", option.Class.c_str(), option.Type.c_str());
	}
}


bool AgentBridge_Parse_Option(char const * option)
{
	static char const prefix[] = "-AGENTBRIDGE=";
	if (_strnicmp(option, prefix, sizeof(prefix) - 1) != 0) {
		return(false);
	}
	PipeName = option + sizeof(prefix) - 1;
	if (!Valid_Pipe_Name(PipeName)) {
		DebugString("AGENTBRIDGE refused: the pipe name must be 1 to 64 letters, digits, - _ or .\n");
		std::exit(2);
	}
	if (!Link.Create(PipeName)) {
		DebugString("AGENTBRIDGE refused: cannot create the pipe %s\n", PipeName.c_str());
		std::exit(2);
	}
	Enabled = true;
	DebugString("AGENTBRIDGE listening on pipe %s\n", PipeName.c_str());
	return(true);
}


bool AgentBridge_Protects(HouseClass const * house)
{
	return(Enabled && CoverageOn && Coverage.Invulnerable && house != NULL && house == PlayerPtr);
}


bool AgentBridge_Skip_Render(void)
{
	return(Enabled && SkipRender);
}


void AgentBridge_Frame(void)
{
	if (!Enabled) {
		return;
	}
	if (Network_Match()) {
		if (Connected) {
			Link.Write_Line(Write_Error("", "the bridge does not run in a network game"));
		}
		Shut_Down("refused: a network game", 3);
	}
	if (!Connected) {
		if (!Link.Wait_For_Client(CONNECT_TIMEOUT_MS)) {
			Shut_Down("no client connected", 5);
		}
		Connected = true;
		DebugString("AGENTBRIDGE client connected at frame %d\n", Frame);
		Link.Write_Line(Write_Hello("openyr", Scen != NULL ? Scen->ScenarioName : ""));
		Reply_Observation("ready", false, true, 12);
		Serve_Until_Step();
		return;
	}
	Apply_Coverage(false);
	if (StepActive) {
		if (--StepRemaining > 0) {
			return;
		}
		StepActive = false;
		Reply_Observation(StepTag, true, false, 12);
	}
	Serve_Until_Step();
}


void AgentBridge_Trigger_Sprung(TriggerTypeClass const * type)
{
	if (!Enabled) {
		return;
	}
	TriggerRecord & record = Records[type];
	if (record.Fired == 0) {
		NewlySprung.push_back(type);
	}
	record.Fired++;
	if (record.First < 0) {
		record.First = Frame;
	}
	record.Last = Frame;
}


void AgentBridge_Note_Message(char const * text)
{
	if (Enabled && text != NULL && NewMessages.size() < 50) {
		NewMessages.push_back(std::to_string(Frame) + ": " + text);
	}
}


void AgentBridge_Scenario_Cleared(void)
{
	Records.clear();
	NewlySprung.clear();
	Seat = NULL;
}


void AgentBridge_Game_Over(bool won)
{
	if (!Enabled) {
		return;
	}
	Over = true;
	Won = won;
	OverFrame = Frame;
	if (!Connected) {
		Shut_Down("the match ended before a client connected", 5);
	}
	if (StepActive) {
		StepActive = false;
		Reply_Observation(StepTag, true, true, 12);
	}
	Serve_Until_Step();
	Shut_Down("match over", 0);
}
