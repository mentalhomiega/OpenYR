/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "agentprotocol.h"

#include <cstdio>
#include <string>

using namespace AgentProtocol;

namespace {

int Failures = 0;

void Check(bool condition, char const * what)
{
	std::printf("%-64s %s\n", what, condition ? "ok" : "FAILED");
	if (!condition) {
		Failures++;
	}
}

bool Refused(char const * line, char const * fragment)
{
	Command command;
	std::string error;
	return(!Parse_Command(line, command, error) && error.find(fragment) != std::string::npos);
}

}


int main()
{
	// JSON values.
	JsonValue value;
	std::string error;
	Check(Json_Parse(" {\"a\":[1,2.5,-3e2,true,null,\"x\\n\\u00e9\\ud83d\\ude00\"],\"b\":{}} ", value, error), "parses nested values");
	Check(value.Find("a") != nullptr && value.Find("a")->Items.size() == 6 && value.Find("a")->Items[2].Number == -300.0, "reads numbers");
	Check(value.Find("a")->Items[5].String == "x\n\xC3\xA9\xF0\x9F\x98\x80", "decodes escapes and surrogate pairs to UTF-8");
	Check(!Json_Parse("{\"a\":1,}", value, error), "refuses a trailing comma");
	Check(!Json_Parse("{\"a\":1} x", value, error), "refuses text after the value");
	Check(!Json_Parse("[1,2", value, error), "refuses an unterminated array");
	Check(!Json_Parse("\"a\nb\"", value, error), "refuses a raw newline in a string");
	Check(!Json_Parse(std::string(40, '[') + std::string(40, ']'), value, error), "refuses nesting past 32 levels");
	Check(!Json_Parse("", value, error), "refuses empty text");
	Check(Json_Quote("a\"b\\c\n\x01") == "\"a\\\"b\\\\c\\n\\u0001\"", "quotes control characters");

	// The writer.
	JsonWriter w;
	w.Begin_Object().Field("a", 1).Key("b").Begin_Array().Int(1).Str("x").Null().Bool(true).Begin_Object().End_Object().End_Array().Field("c", "q").End_Object();
	Check(w.Text() == "{\"a\":1,\"b\":[1,\"x\",null,true,{}],\"c\":\"q\"}", "writes commas and nesting");

	// Commands.
	Command command;
	Check(Parse_Command("{\"cmd\":\"observe\",\"tag\":\"t1\",\"full\":true,\"grid\":4}", command, error)
		&& command.Kind == CommandKind::OBSERVE && command.Tag == "t1" && command.FullTriggers && command.Grid == 4, "reads observe");
	Check(Parse_Command("{\"cmd\":\"observe\",\"render\":false}", command, error) && command.Render == 0, "reads render off");
	Check(Parse_Command("{\"cmd\":\"observe\"}", command, error) && command.Render == -1, "leaves render unset");
	Check(Parse_Command("{\"cmd\":\"quit\"}", command, error) && command.Kind == CommandKind::QUIT, "reads quit");
	Check(Parse_Command("{\"cmd\":\"reset\",\"mod\":\"MentalOmega\",\"map\":\"EMIGDAL.MAP\",\"campaign\":true,\"difficulty\":2,\"seed\":7}", command, error)
		&& command.Kind == CommandKind::RESET && command.Reset.Mod == "MentalOmega" && command.Reset.Campaign && command.Reset.Difficulty == 2 && command.Reset.Seed == 7, "reads reset");
	Check(Parse_Command("{\"cmd\":\"coverage\",\"invulnerable\":true,\"credits\":20000,\"reveal\":true}", command, error)
		&& command.Kind == CommandKind::COVERAGE && command.Coverage.Invulnerable && command.Coverage.Credits == 20000 && command.Coverage.Reveal, "reads coverage");
	Check(Refused("{\"cmd\":\"coverage\",\"credits\":-5}", "credits"), "coverage checks the credits");
	Check(Parse_Command("{\"cmd\":\"save\",\"name\":\"mid-01\"}", command, error) && command.Kind == CommandKind::SAVE && command.SaveName == "mid-01", "reads save");
	Check(Parse_Command("{\"cmd\":\"script\",\"line\":\"move E1 10 12\"}", command, error) && command.Kind == CommandKind::SCRIPT && command.ScriptLine == "move E1 10 12", "reads script");
	Check(Refused("{\"cmd\":\"script\"}", "needs a line"), "script needs a line");
	Check(Refused("{\"cmd\":\"save\",\"name\":\"..\\\\x\"}", "save name"), "save refuses a path");
	Check(Parse_Command("{\"cmd\":\"seat\",\"house\":1}", command, error) && command.Kind == CommandKind::SEAT && command.Seat == 1, "reads seat");
	Check(Refused("{\"cmd\":\"reset\"}", "needs a map"), "reset needs a map");
	Check(Refused("{\"cmd\":\"reset\",\"map\":\"A.MAP\",\"difficulty\":3}", "difficulty"), "reset checks the difficulty");

	char const * step = "{\"cmd\":\"step\",\"frames\":30,\"tag\":7,\"actions\":["
		"{\"type\":\"produce\",\"name\":\"HTNK\"},"
		"{\"type\":\"place\",\"name\":\"GAPOWR\",\"x\":10,\"y\":12},"
		"{\"type\":\"move\",\"ids\":[5,6],\"x\":1,\"y\":2},"
		"{\"type\":\"attack\",\"ids\":[5],\"target\":99}]}";
	Check(Parse_Command(step, command, error) && command.Kind == CommandKind::STEP && command.Frames == 30 && command.Tag == "7"
		&& command.Actions.size() == 4, "reads a step with actions");
	Check(command.Actions[1].HasCell && command.Actions[1].X == 10 && command.Actions[1].Y == 12 && command.Actions[2].Ids.size() == 2
		&& command.Actions[3].Target == 99, "keeps each action's fields");
	Check(Parse_Command("{\"cmd\":\"step\"}", command, error) && command.Frames == 1 && command.Actions.empty(), "a step defaults to one frame");
	Check(Refused("{\"cmd\":\"step\",\"frames\":0}", "frames"), "refuses zero frames");
	Check(Refused("{\"cmd\":\"step\",\"frames\":100001}", "frames"), "refuses too many frames");
	Check(Refused("{\"cmd\":\"step\",\"frames\":1.5}", "whole"), "refuses a fractional frame count");
	Check(Refused("{\"cmd\":\"step\",\"actions\":[{\"type\":\"nuke\"}]}", "unknown"), "refuses an unknown action");
	Check(Refused("{\"cmd\":\"step\",\"actions\":[{\"type\":\"move\",\"ids\":[1]}]}", "x and y"), "move needs a cell");
	Check(Refused("{\"cmd\":\"step\",\"actions\":[{\"type\":\"move\",\"ids\":[1],\"x\":3}]}", "go together"), "a cell needs both coordinates");
	Check(Refused("{\"cmd\":\"step\",\"actions\":[{\"type\":\"produce\"}]}", "name"), "produce needs a name");
	Check(Refused("{\"cmd\":\"step\",\"actions\":[{\"type\":\"sell\",\"ids\":[]}]}", "ids"), "sell needs ids");
	Check(Refused("{\"cmd\":\"step\",\"actions\":[{\"type\":\"attack\",\"ids\":[1]}]}", "target"), "attack needs a target");
	Check(Parse_Command("{\"cmd\":\"step\",\"actions\":[{\"type\":\"harvest\",\"ids\":[4]},{\"type\":\"select\",\"name\":\"MDUMMY1\",\"x\":3,\"y\":4}]}", command, error)
		&& command.Actions.size() == 2 && command.Actions[0].Type == "harvest" && command.Actions[1].Ids.empty() && command.Actions[1].Name == "MDUMMY1", "reads harvest and select by type");
	Check(Refused("{\"cmd\":\"step\",\"actions\":[{\"type\":\"select\"}]}", "ids"), "select needs ids or a type name");
	Check(Refused("{\"cmd\":\"step\",\"actions\":[{\"type\":\"harvest\",\"ids\":[]}]}", "ids"), "harvest needs ids");
	Check(Refused("{\"cmd\":\"step\",\"actions\":[{\"type\":\"interact\",\"ids\":[1]}]}", "target"), "interact needs a target");
	Check(Parse_Command("{\"cmd\":\"step\",\"actions\":[{\"type\":\"superweapon\",\"name\":\"CarSuper\"},{\"type\":\"superweapon\",\"name\":\"NukeSW\",\"x\":5,\"y\":6},{\"type\":\"ability\",\"ids\":[8],\"target\":21}]}", command, error)
		&& command.Actions.size() == 3 && command.Actions[0].Name == "CarSuper" && !command.Actions[0].HasCell && command.Actions[1].HasCell && command.Actions[1].X == 5
		&& command.Actions[2].Type == "ability" && command.Actions[2].Target == 21, "reads superweapon with and without a cell, and ability");
	Check(Refused("{\"cmd\":\"step\",\"actions\":[{\"type\":\"superweapon\"}]}", "name"), "superweapon needs a name");
	Check(Refused("{\"cmd\":\"step\",\"actions\":[{\"type\":\"superweapon\",\"name\":\"X\",\"x\":3}]}", "go together"), "superweapon's cell needs both coordinates");
	Check(Refused("{\"cmd\":\"step\",\"actions\":[{\"type\":\"ability\",\"ids\":[8]}]}", "target"), "ability needs a target");
	Check(Refused("{\"cmd\":\"step\",\"actions\":[{\"type\":\"ability\",\"target\":8}]}", "ids"), "ability needs ids");
	Check(Refused("{\"cmd\":\"step\",\"actions\":3}", "array"), "actions must be an array");
	Check(Refused("{\"cmd\":\"dance\"}", "unknown cmd"), "refuses an unknown command");
	Check(Refused("[1]", "object"), "a command is an object");
	Check(Refused("{\"cmd\":\"observe\",\"grid\":99}", "grid"), "refuses a grid over 64");
	Check(Refused("not json", ""), "refuses text that is not JSON");

	// The observation.
	Observation o;
	o.Frame = 120;
	o.Scenario = "TEST.MAP";
	o.House = "Americans";
	o.Credits = 5000;
	o.PowerOutput = 200;
	o.PowerDrain = 150;
	o.Own.push_back({1234, "GAPILE", 'B', 40, 41, 500, 600, "Guard", "barracks", false, false});
	o.Own.push_back({77, "E1\"x", 'I', 10, 11, 125, 125, "Hunt", "combat", true, false});
	o.Enemies.push_back({9, "NAHAND", 'B', "Soviet", 60, 61, 80});
	o.Own[1].MindControl = true;
	o.Supers.push_back({"CarSuper", true, false, 100});
	o.Supers.push_back({"NukeSW", false, true, 37});
	o.Allies.push_back({31, "CADEFN", 'U', "Allies", 20, 21, 55});
	o.Options.push_back({"GAPOWR", "structure", 800, "power", 40, false, true});
	o.Options.push_back({"NASAM", "structure", 500, "defense", -1, false, false, true});
	TriggerState trigger;
	trigger.Name = "01000001";
	trigger.Fired = 2;
	trigger.FirstFrame = 10;
	trigger.LastFrame = 90;
	trigger.Events = {13, 8};
	trigger.Actions = {1};
	o.NewTriggers.push_back(trigger);
	o.AllTriggers.push_back(trigger);
	o.HasAllTriggers = true;
	o.TriggerTotal = 5;
	o.TriggersSprung = 1;
	o.Timers.push_back({"mission", 900, "Time left"});
	o.Messages.push_back("100: Hello \"commander\"");
	o.LocalsSet = {3};
	o.GameOver = true;
	o.Won = true;
	o.GameOverFrame = 119;
	o.StateHash = 0xDEADBEEF;
	o.TargetHash = 0x1234;
	o.HasMap = true;
	o.Map.Width = 100;
	o.Map.Height = 100;
	o.Map.Grid = 2;
	o.Map.Explored = {10, 20, 30, 40};
	o.Map.Own = {1, 0, 0, 1};
	o.Map.Enemy = {0, 0, 0, 1};
	o.Map.Centers = {5, 6, -1, -1, 7, 8, 9, 10};

	std::string const reply = Write_Reply("abc", o, nullptr);
	Check(Json_Parse(reply, value, error), "an observation reply is valid JSON");
	JsonValue const * obs = value.Find("obs");
	Check(value.Find("ok") != nullptr && value.Find("ok")->Boolean && value.Find("tag")->String == "abc" && obs != nullptr, "wraps the observation with ok and the tag");
	Check(obs->Find("frame")->Number == 120 && obs->Find("credits")->Number == 5000 && obs->Find("power")->Find("drain")->Number == 150, "reports frame, credits and power");
	Check(obs->Find("own")->Items.size() == 2 && obs->Find("own")->Items[0].Find("kind")->String == "building" && obs->Find("own")->Items[0].Find("id")->Number == 1234 && obs->Find("own")->Items[0].Find("role")->String == "barracks" && obs->Find("own")->Items[1].Find("can_deploy") != nullptr, "lists own objects");
	Check(obs->Find("own")->Items[1].Find("type")->String == "E1\"x", "escapes names");
	Check(obs->Find("own")->Items[1].Find("mind_control") != nullptr && obs->Find("own")->Items[0].Find("mind_control") == nullptr, "marks a mind controller");
	Check(obs->Find("supers")->Items.size() == 2 && obs->Find("supers")->Items[0].Find("ready")->Boolean && !obs->Find("supers")->Items[0].Find("needs_target")->Boolean
		&& obs->Find("supers")->Items[1].Find("charge")->Number == 37, "lists superweapons with their charge");
	Check(obs->Find("allies")->Items.size() == 1 && obs->Find("allies")->Items[0].Find("type")->String == "CADEFN" && obs->Find("allies")->Items[0].Find("hp_percent")->Number == 55, "lists allied objects");
	Check(obs->Find("options")->Items[1].Find("anti_air") != nullptr && obs->Find("options")->Items[0].Find("anti_air") == nullptr, "marks a type that hits aircraft");
	Check(obs->Find("enemies")->Items[0].Find("house")->String == "Soviet" && obs->Find("options")->Items[0].Find("progress")->Number == 40, "lists enemies and build options");
	Check(obs->Find("triggers")->Find("new")->Items[0].Find("name")->String == "01000001" && obs->Find("triggers")->Find("all")->Items[0].Find("events")->Items.size() == 2, "reports triggers");
	Check(obs->Find("timers")->Items[0].Find("left")->Number == 900 && obs->Find("messages")->Items[0].String == "100: Hello \"commander\"", "reports timers and messages");
	Check(obs->Find("game_over")->Find("won")->Boolean && obs->Find("state_hash")->String == "DEADBEEF00001234", "reports the end and the state hash");
	Check(obs->Find("map")->Find("explored")->Items.size() == 4 && obs->Find("map")->Find("centers")->Items.size() == 8 && obs->Find("variables")->Find("locals")->Items[0].Number == 3, "reports the map and variables");

	o.GameOver = false;
	o.HasMap = false;
	o.HasAllTriggers = false;
	std::vector<std::string> results = {"ok", "refused: x"};
	Check(Json_Parse(Write_Reply("", o, &results), value, error) && value.Find("results")->Items.size() == 2 && value.Find("tag") == nullptr
		&& value.Find("obs")->Find("game_over")->Type == JsonValue::Kind::NUL && value.Find("obs")->Find("map") == nullptr, "a step reply holds the results and a null game_over");

	Check(Json_Parse(Write_Error("t", "bad \"thing\""), value, error) && !value.Find("ok")->Boolean && value.Find("error")->String == "bad \"thing\"", "writes an error reply");
	Check(Json_Parse(Write_Hello("openyr", "A.MAP"), value, error) && value.Find("protocol")->Number == REVISION && value.Find("hello")->Boolean, "writes the hello");

	std::printf("%d failure(s)\n", Failures);
	return(Failures == 0 ? 0 : 1);
}
