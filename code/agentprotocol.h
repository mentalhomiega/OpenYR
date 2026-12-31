/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <string>
#include <string_view>
#include <utility>
#include <vector>

/*
 * The messages of the agent bridge (docs/PLAYTEST.md). Each message is one line holding one JSON
 * object. This file holds only what reads and writes those lines, so a harness can test it without
 * the game: a small JSON value with a parser, a writer, the commands a client sends and the
 * observation the game answers with.
 */
namespace AgentProtocol {

// The protocol revision the game announces in its first reply.
constexpr int REVISION = 1;

// The longest line the game reads, and the most frames and actions one step may hold.
constexpr std::size_t MAX_LINE = 1 << 20;
constexpr int MAX_STEP_FRAMES = 100000;
constexpr std::size_t MAX_ACTIONS = 2000;


/*
 * One JSON value. Numbers are held as doubles, which hold every whole number the protocol uses.
 */
struct JsonValue
{
	enum class Kind {NUL, BOOLEAN, NUMBER, STRING, ARRAY, OBJECT};

	Kind Type = Kind::NUL;
	bool Boolean = false;
	double Number = 0;
	std::string String;
	std::vector<JsonValue> Items;
	std::vector<std::pair<std::string, JsonValue>> Members;

	// The member of that name, or null when this is not an object or has no such member.
	JsonValue const * Find(std::string_view name) const;
	bool Is_Number(void) const {return(Type == Kind::NUMBER);}
	bool Is_String(void) const {return(Type == Kind::STRING);}
	bool Is_Array(void) const {return(Type == Kind::ARRAY);}
	bool Is_Object(void) const {return(Type == Kind::OBJECT);}
};

// Reads one JSON value that fills the text, with white space around it allowed. On a fault it
// returns false and says what and where in error. A nesting deeper than 32 levels is refused.
bool Json_Parse(std::string_view text, JsonValue & value, std::string & error);

// The text as a quoted JSON string: quotes, back slashes and control characters escaped, and bytes
// above 127 kept as they are, as the engine's text is UTF-8.
std::string Json_Quote(std::string_view text);


/*
 * Writes JSON text with no white space. Commas are placed by the writer. A key is written before
 * each value inside an object.
 */
class JsonWriter
{
	public:
		JsonWriter & Begin_Object(void);
		JsonWriter & End_Object(void);
		JsonWriter & Begin_Array(void);
		JsonWriter & End_Array(void);
		JsonWriter & Key(std::string_view name);
		JsonWriter & Int(long long value);
		JsonWriter & Bool(bool value);
		JsonWriter & Str(std::string_view value);
		JsonWriter & Null(void);

		// Convenience for a key and its value.
		JsonWriter & Field(std::string_view name, long long value) {return(Key(name).Int(value));}
		JsonWriter & Field(std::string_view name, int value) {return(Key(name).Int(value));}
		JsonWriter & Field(std::string_view name, bool value) {return(Key(name).Bool(value));}
		JsonWriter & Field(std::string_view name, std::string_view value) {return(Key(name).Str(value));}
		JsonWriter & Field(std::string_view name, char const * value) {return(Key(name).Str(value));}

		std::string const & Text(void) const {return(Out);}

	private:
		void Before_Value(void);

		std::string Out;
		// One entry per open container: whether it already holds a value.
		std::vector<bool> Filled;
		bool AfterKey = false;
};


/*
 * What a client can ask for.
 */
enum class CommandKind {OBSERVE, STEP, RESET, QUIT, COVERAGE, SAVE, SEAT, SCRIPT};

// One order given through the paths a player's input takes. Which fields apply depends on Type:
//
//   produce   Name                 start or resume building a type (a queued PRODUCE event)
//   abandon   Name                 cancel its production and refund what was spent
//   place     Name, X, Y           put a finished structure on a cell; without X and Y, near the construction yard
//   deploy    Ids                  deploy each object, as the Deploy command does
//   sell      Ids                  sell each structure
//   move      Ids, X, Y            move to a cell
//   attack_move Ids, X, Y          move to a cell and attack what is met on the way
//   attack    Ids, Target          attack that object
//   guard     Ids                  guard where they stand
//   stop      Ids                  stop and go idle
//   scatter   Ids                  scatter
//   select    Ids                  select exactly those objects (for the view; orders carry their own ids)
struct Action
{
	std::string Type;
	std::string Name;
	std::vector<int> Ids;
	int X = -1;
	int Y = -1;
	int Target = 0;
	bool HasCell = false;
};

// What a reset asks for. The game cannot start another scenario in the same process, so the runner
// that launched it reads these and starts a new one; the game itself answers a reset with an error.
struct ResetRequest
{
	std::string Mod;
	std::string Map;
	bool Campaign = false;
	int Difficulty = 1;
	int Seed = 1;
};

// The test-only logic coverage mode: it lets a run walk a mission's trigger chain that a fair fight would lose. The
// player's objects take no damage from unforced hits, the player's money is kept at or above Credits, and the whole map
// stays revealed. Each part is off unless asked for.
struct CoverageRequest
{
	bool Invulnerable = false;
	int Credits = 0;
	bool Reveal = false;
};

struct Command
{
	CommandKind Kind = CommandKind::OBSERVE;
	// Echoed back in the reply so a client can match replies to requests; may be empty.
	std::string Tag;
	int Frames = 1;
	std::vector<Action> Actions;
	ResetRequest Reset;
	CoverageRequest Coverage;
	// The file name a save command writes (letters, digits, - _ and ., at most 64).
	std::string SaveName;
	std::string ScriptLine;
	// The number of the house a seat command turns to.
	int Seat = 0;
	// What an observe or a step reply holds beyond the usual: the full trigger inventory, and the
	// size of the coarse map grid (0 leaves the map out).
	bool FullTriggers = false;
	int Grid = 12;
	// "render" in a command: 1 draws every frame, 0 skips the draw, -1 (absent) leaves the setting as it is.
	int Render = -1;
};

// Reads one line as a command. On a fault it returns false and error says why.
bool Parse_Command(std::string_view line, Command & command, std::string & error);

// Whether the action's type is one the bridge carries out.
bool Is_Known_Action(std::string_view type);


/*
 * What the game reports. The game fills these from the running match and Write_Observation turns
 * them into the reply, so the format is the same in a harness.
 */
struct OwnObject
{
	int Id = 0;
	std::string Type;
	// B structure, U vehicle, I soldier, A aircraft.
	char Kind = 'U';
	int X = 0;
	int Y = 0;
	int Health = 0;
	int MaxHealth = 0;
	std::string Mission;
	// What the object is for, as BuildOption::Role says, and whether a Deploy order would take effect now.
	std::string Role;
	bool CanDeploy = false;
	bool Selected = false;
	// The object's weapon takes its target over (a mind controller): the "ability" action uses it.
	bool MindControl = false;
};

// A superweapon or special-action cameo the player has: fire it with the "superweapon" action.
struct SuperState
{
	std::string Name;
	// Charged, and not suspended: a "superweapon" action fires it now.
	bool Ready = false;
	// It must be aimed at a cell; false when a press on the cameo fires it.
	bool NeedsTarget = true;
	// How far it has charged, 0 to 100.
	int ChargePercent = 0;
};

struct EnemyObject
{
	int Id = 0;
	std::string Type;
	char Kind = 'U';
	std::string House;
	int X = 0;
	int Y = 0;
	int HealthPercent = 100;
};

struct BuildOption
{
	std::string Type;
	// structure, vehicle, soldier or aircraft.
	std::string Class;
	int Cost = 0;
	// A short description of what a structure or object is for: power, refinery, factory, barracks, radar, defense,
	// harvester, builder, combat, support, other.
	std::string Role;
	// The percent of production done for the type, or -1 when it is not being built.
	int Progress = -1;
	// A finished structure waits to be placed, or a finished object waits to leave.
	bool Ready = false;
	// This type is held in its factory, queued, or on hold.
	bool Producing = false;
	// One of its weapons can hit aircraft.
	bool AntiAir = false;
};

struct TriggerState
{
	std::string Name;
	std::string Given;
	std::string House;
	int Fired = 0;
	int FirstFrame = -1;
	int LastFrame = -1;
	bool Persistent = false;
	bool Enabled = true;
	std::vector<int> Events;
	std::vector<int> Actions;
};

struct TimerState
{
	std::string Name;
	// Frames left, or -1 when it is not running.
	int Left = -1;
	std::string Text;
};

struct MapSummary
{
	int Width = 0;
	int Height = 0;
	// The playable region in playfield space: the corner and the size. The map is a diamond of cells, so the region is
	// not a rectangle of cells.
	int LocalX = 0;
	int LocalY = 0;
	int LocalWidth = 0;
	int LocalHeight = 0;
	// The coarse grid is Grid by Grid blocks over the playable region, row by row. Explored is the percent of its
	// cells the player has seen, Own and Enemy count objects.
	int Grid = 0;
	std::vector<int> Explored;
	std::vector<int> Own;
	std::vector<int> Enemy;
	// The cell at the middle of each block as x, y pairs, or -1, -1 when that cell is off the playable map. Orders
	// take cells, and the blocks are laid out in playfield space, so an agent reads a block's cell from here.
	std::vector<int> Centers;
	int ExploredPercent = 0;
};

struct Observation
{
	int Frame = 0;
	std::string Scenario;
	std::string House;
	int Credits = 0;
	int PowerOutput = 0;
	int PowerDrain = 0;
	std::vector<OwnObject> Own;
	std::vector<EnemyObject> Enemies;
	// Objects of houses allied with the player (a mission's allied computer houses) that the player sees clearly now. Missions often
	// fail when one of these is destroyed, so an agent that protects them needs to know where they are. The player's own objects are not listed.
	std::vector<EnemyObject> Allies;
	std::vector<BuildOption> Options;
	std::vector<SuperState> Supers;
	// Structures, soldiers, vehicles and aircraft the player has lost or destroyed, and a score made from them.
	int Kills = 0;
	int Losses = 0;
	int Score = 0;
	int TriggerTotal = 0;
	int TriggersSprung = 0;
	// Triggers that sprang since the last observation, or all of them with FullTriggers.
	std::vector<TriggerState> NewTriggers;
	std::vector<TriggerState> AllTriggers;
	bool HasAllTriggers = false;
	std::vector<TimerState> Timers;
	std::vector<std::string> Messages;
	std::vector<int> LocalsSet;
	std::vector<int> GlobalsSet;
	// The mission has locked the player's input, as a cutscene does; a player's clicks do nothing until it unlocks.
	bool InputLocked = false;
	bool GameOver = false;
	bool Won = false;
	int GameOverFrame = -1;
	// A hash of the game state that decides play, as the replay and the network sync read it, so two runs of the same
	// actions can be compared.
	unsigned StateHash = 0;
	unsigned TargetHash = 0;
	MapSummary Map;
	bool HasMap = false;
};

// One reply line: ok with the observation, with each action's result when the command was a step, or a refusal.
std::string Write_Reply(std::string_view tag, Observation const & observation, std::vector<std::string> const * action_results);
std::string Write_Error(std::string_view tag, std::string_view message);

// The first reply, sent when a client connects: the protocol revision, the build and the scenario.
std::string Write_Hello(std::string_view build, std::string_view scenario);

// The observation alone as an object, for Write_Reply and for tests.
void Write_Observation(JsonWriter & writer, Observation const & observation);

}	// namespace AgentProtocol
