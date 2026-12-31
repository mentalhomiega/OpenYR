/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "agentprotocol.h"

#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace AgentProtocol {

JsonValue const * JsonValue::Find(std::string_view name) const
{
	if (Type != Kind::OBJECT) {
		return(nullptr);
	}
	for (auto const & member : Members) {
		if (member.first == name) {
			return(&member.second);
		}
	}
	return(nullptr);
}


namespace {

class Parser
{
	public:
		Parser(std::string_view text) : Text(text) {}

		bool Parse(JsonValue & value, std::string & error)
		{
			Skip_Space();
			if (!Parse_Value(value, 0)) {
				error = Fault;
				return(false);
			}
			Skip_Space();
			if (Position != Text.size()) {
				Fail("extra text after the value");
				error = Fault;
				return(false);
			}
			return(true);
		}

	private:
		bool Fail(char const * what)
		{
			if (Fault.empty()) {
				Fault = std::string(what) + " at byte " + std::to_string(Position);
			}
			return(false);
		}

		void Skip_Space(void)
		{
			while (Position < Text.size() && (Text[Position] == ' ' || Text[Position] == '\t' || Text[Position] == '\r' || Text[Position] == '\n')) {
				Position++;
			}
		}

		bool Match(char const * word)
		{
			std::size_t const length = std::strlen(word);
			if (Text.compare(Position, length, word) != 0) {
				return(false);
			}
			Position += length;
			return(true);
		}

		bool Parse_Value(JsonValue & value, int depth)
		{
			if (depth > 32) {
				return(Fail("nesting too deep"));
			}
			if (Position >= Text.size()) {
				return(Fail("unexpected end"));
			}
			char const c = Text[Position];
			if (c == '{') {
				return(Parse_Object(value, depth));
			}
			if (c == '[') {
				return(Parse_Array(value, depth));
			}
			if (c == '"') {
				value.Type = JsonValue::Kind::STRING;
				return(Parse_String(value.String));
			}
			if (Match("true")) {
				value.Type = JsonValue::Kind::BOOLEAN;
				value.Boolean = true;
				return(true);
			}
			if (Match("false")) {
				value.Type = JsonValue::Kind::BOOLEAN;
				value.Boolean = false;
				return(true);
			}
			if (Match("null")) {
				value.Type = JsonValue::Kind::NUL;
				return(true);
			}
			return(Parse_Number(value));
		}

		bool Parse_Number(JsonValue & value)
		{
			std::size_t const start = Position;
			if (Position < Text.size() && Text[Position] == '-') {
				Position++;
			}
			while (Position < Text.size() && (std::isdigit((unsigned char)Text[Position]) || Text[Position] == '.' || Text[Position] == 'e'
				|| Text[Position] == 'E' || Text[Position] == '+' || Text[Position] == '-')) {
				Position++;
			}
			if (Position == start) {
				return(Fail("unexpected character"));
			}
			std::string const number(Text.substr(start, Position - start));
			char * end = nullptr;
			double const parsed = std::strtod(number.c_str(), &end);
			if (end == nullptr || *end != '\0' || !std::isfinite(parsed)) {
				Position = start;
				return(Fail("bad number"));
			}
			value.Type = JsonValue::Kind::NUMBER;
			value.Number = parsed;
			return(true);
		}

		static void Append_Utf8(std::string & out, unsigned code)
		{
			if (code < 0x80) {
				out += (char)code;
			} else if (code < 0x800) {
				out += (char)(0xC0 | (code >> 6));
				out += (char)(0x80 | (code & 0x3F));
			} else if (code < 0x10000) {
				out += (char)(0xE0 | (code >> 12));
				out += (char)(0x80 | ((code >> 6) & 0x3F));
				out += (char)(0x80 | (code & 0x3F));
			} else {
				out += (char)(0xF0 | (code >> 18));
				out += (char)(0x80 | ((code >> 12) & 0x3F));
				out += (char)(0x80 | ((code >> 6) & 0x3F));
				out += (char)(0x80 | (code & 0x3F));
			}
		}

		bool Parse_Hex4(unsigned & code)
		{
			if (Position + 4 > Text.size()) {
				return(Fail("short \\u escape"));
			}
			code = 0;
			for (int i = 0; i < 4; i++) {
				char const h = Text[Position++];
				code <<= 4;
				if (h >= '0' && h <= '9') code |= h - '0';
				else if (h >= 'a' && h <= 'f') code |= h - 'a' + 10;
				else if (h >= 'A' && h <= 'F') code |= h - 'A' + 10;
				else return(Fail("bad \\u escape"));
			}
			return(true);
		}

		bool Parse_String(std::string & out)
		{
			Position++;
			while (Position < Text.size()) {
				char const c = Text[Position++];
				if (c == '"') {
					return(true);
				}
				if ((unsigned char)c < 0x20) {
					return(Fail("control character in a string"));
				}
				if (c != '\\') {
					out += c;
					continue;
				}
				if (Position >= Text.size()) {
					break;
				}
				char const e = Text[Position++];
				switch (e) {
					case '"': out += '"'; break;
					case '\\': out += '\\'; break;
					case '/': out += '/'; break;
					case 'b': out += '\b'; break;
					case 'f': out += '\f'; break;
					case 'n': out += '\n'; break;
					case 'r': out += '\r'; break;
					case 't': out += '\t'; break;
					case 'u': {
						unsigned code = 0;
						if (!Parse_Hex4(code)) {
							return(false);
						}
						if (code >= 0xD800 && code < 0xDC00 && Text.compare(Position, 2, "\\u") == 0) {
							Position += 2;
							unsigned low = 0;
							if (!Parse_Hex4(low)) {
								return(false);
							}
							code = 0x10000 + ((code - 0xD800) << 10) + (low - 0xDC00);
						}
						Append_Utf8(out, code);
						break;
					}
					default: return(Fail("bad escape"));
				}
			}
			return(Fail("unterminated string"));
		}

		bool Parse_Array(JsonValue & value, int depth)
		{
			value.Type = JsonValue::Kind::ARRAY;
			Position++;
			Skip_Space();
			if (Position < Text.size() && Text[Position] == ']') {
				Position++;
				return(true);
			}
			for (;;) {
				Skip_Space();
				value.Items.emplace_back();
				if (!Parse_Value(value.Items.back(), depth + 1)) {
					return(false);
				}
				Skip_Space();
				if (Position < Text.size() && Text[Position] == ',') {
					Position++;
					continue;
				}
				if (Position < Text.size() && Text[Position] == ']') {
					Position++;
					return(true);
				}
				return(Fail("expected , or ]"));
			}
		}

		bool Parse_Object(JsonValue & value, int depth)
		{
			value.Type = JsonValue::Kind::OBJECT;
			Position++;
			Skip_Space();
			if (Position < Text.size() && Text[Position] == '}') {
				Position++;
				return(true);
			}
			for (;;) {
				Skip_Space();
				if (Position >= Text.size() || Text[Position] != '"') {
					return(Fail("expected a key"));
				}
				std::string key;
				if (!Parse_String(key)) {
					return(false);
				}
				Skip_Space();
				if (Position >= Text.size() || Text[Position] != ':') {
					return(Fail("expected :"));
				}
				Position++;
				Skip_Space();
				value.Members.emplace_back(std::move(key), JsonValue());
				if (!Parse_Value(value.Members.back().second, depth + 1)) {
					return(false);
				}
				Skip_Space();
				if (Position < Text.size() && Text[Position] == ',') {
					Position++;
					continue;
				}
				if (Position < Text.size() && Text[Position] == '}') {
					Position++;
					return(true);
				}
				return(Fail("expected , or }"));
			}
		}

		std::string_view Text;
		std::size_t Position = 0;
		std::string Fault;
};

}	// namespace


bool Json_Parse(std::string_view text, JsonValue & value, std::string & error)
{
	value = JsonValue();
	return(Parser(text).Parse(value, error));
}


std::string Json_Quote(std::string_view text)
{
	std::string out = "\"";
	for (char const c : text) {
		switch (c) {
			case '"': out += "\\\""; break;
			case '\\': out += "\\\\"; break;
			case '\n': out += "\\n"; break;
			case '\r': out += "\\r"; break;
			case '\t': out += "\\t"; break;
			default:
				if ((unsigned char)c < 0x20) {
					char buffer[8];
					std::snprintf(buffer, sizeof(buffer), "\\u%04x", (unsigned)(unsigned char)c);
					out += buffer;
				} else {
					out += c;
				}
		}
	}
	out += '"';
	return(out);
}


void JsonWriter::Before_Value(void)
{
	if (AfterKey) {
		AfterKey = false;
		return;
	}
	if (!Filled.empty()) {
		if (Filled.back()) {
			Out += ',';
		}
		Filled.back() = true;
	}
}

JsonWriter & JsonWriter::Begin_Object(void)
{
	Before_Value();
	Out += '{';
	Filled.push_back(false);
	return(*this);
}

JsonWriter & JsonWriter::End_Object(void)
{
	Out += '}';
	Filled.pop_back();
	return(*this);
}

JsonWriter & JsonWriter::Begin_Array(void)
{
	Before_Value();
	Out += '[';
	Filled.push_back(false);
	return(*this);
}

JsonWriter & JsonWriter::End_Array(void)
{
	Out += ']';
	Filled.pop_back();
	return(*this);
}

JsonWriter & JsonWriter::Key(std::string_view name)
{
	Before_Value();
	Out += Json_Quote(name);
	Out += ':';
	AfterKey = true;
	return(*this);
}

JsonWriter & JsonWriter::Int(long long value)
{
	Before_Value();
	Out += std::to_string(value);
	return(*this);
}

JsonWriter & JsonWriter::Bool(bool value)
{
	Before_Value();
	Out += value ? "true" : "false";
	return(*this);
}

JsonWriter & JsonWriter::Str(std::string_view value)
{
	Before_Value();
	Out += Json_Quote(value);
	return(*this);
}

JsonWriter & JsonWriter::Null(void)
{
	Before_Value();
	Out += "null";
	return(*this);
}


bool Is_Known_Action(std::string_view type)
{
	static char const * const known[] = {"produce", "abandon", "place", "deploy", "sell", "repair", "move", "attack_move", "attack", "guard", "stop", "scatter", "select", "interact", "capture", "harvest", "superweapon", "ability"};
	for (char const * name : known) {
		if (type == name) {
			return(true);
		}
	}
	return(false);
}


namespace {

// A member that holds a whole number inside the range of an int, or the fallback when it is absent.
bool Read_Int(JsonValue const & object, char const * name, int & out, std::string & error)
{
	JsonValue const * member = object.Find(name);
	if (member == nullptr || member->Type == JsonValue::Kind::NUL) {
		return(true);
	}
	if (!member->Is_Number() || member->Number != std::floor(member->Number) || std::fabs(member->Number) > 2147483647.0) {
		error = std::string(name) + " must be a whole number";
		return(false);
	}
	out = (int)member->Number;
	return(true);
}

bool Read_Action(JsonValue const & value, Action & action, std::string & error)
{
	if (!value.Is_Object()) {
		error = "an action must be an object";
		return(false);
	}
	JsonValue const * type = value.Find("type");
	if (type == nullptr || !type->Is_String() || !Is_Known_Action(type->String)) {
		error = "unknown or missing action type";
		return(false);
	}
	action.Type = type->String;
	if (JsonValue const * name = value.Find("name")) {
		if (!name->Is_String()) {
			error = "name must be a string";
			return(false);
		}
		action.Name = name->String;
	}
	bool const has_x = value.Find("x") != nullptr;
	bool const has_y = value.Find("y") != nullptr;
	if (has_x != has_y) {
		error = "x and y go together";
		return(false);
	}
	if (!Read_Int(value, "x", action.X, error) || !Read_Int(value, "y", action.Y, error) || !Read_Int(value, "target", action.Target, error)) {
		return(false);
	}
	action.HasCell = has_x;
	if (JsonValue const * ids = value.Find("ids")) {
		if (!ids->Is_Array()) {
			error = "ids must be an array";
			return(false);
		}
		for (JsonValue const & id : ids->Items) {
			if (!id.Is_Number() || id.Number != std::floor(id.Number) || std::fabs(id.Number) > 2147483647.0) {
				error = "ids must be whole numbers";
				return(false);
			}
			action.Ids.push_back((int)id.Number);
		}
	}
	bool const needs_name = action.Type == "produce" || action.Type == "abandon";
	bool const needs_ids = action.Type == "deploy" || action.Type == "sell" || action.Type == "repair" || action.Type == "move" || action.Type == "attack_move"
		|| action.Type == "attack" || action.Type == "interact" || action.Type == "capture" || action.Type == "guard" || action.Type == "stop" || action.Type == "scatter" || action.Type == "select" || action.Type == "harvest" || action.Type == "ability";
	bool const needs_cell = action.Type == "move" || action.Type == "attack_move";
	if ((needs_name || action.Type == "place" || action.Type == "superweapon") && action.Name.empty()) {
		error = action.Type + " needs a name";
		return(false);
	}
	// A select may name a type instead: the click on a marked object of any house (see Do_Action).
	if (needs_ids && action.Ids.empty() && !(action.Type == "select" && !action.Name.empty())) {
		error = action.Type + " needs ids";
		return(false);
	}
	if (needs_cell && !action.HasCell) {
		error = action.Type + " needs x and y";
		return(false);
	}
	if ((action.Type == "attack" || action.Type == "interact" || action.Type == "capture" || action.Type == "ability") && action.Target == 0) {
		error = action.Type + " needs a target";
		return(false);
	}
	return(true);
}

}	// namespace


bool Parse_Command(std::string_view line, Command & command, std::string & error)
{
	command = Command();
	JsonValue root;
	if (!Json_Parse(line, root, error)) {
		return(false);
	}
	if (!root.Is_Object()) {
		error = "a command must be an object";
		return(false);
	}
	JsonValue const * cmd = root.Find("cmd");
	if (cmd == nullptr || !cmd->Is_String()) {
		error = "missing cmd";
		return(false);
	}
	if (JsonValue const * tag = root.Find("tag")) {
		if (tag->Is_String()) {
			command.Tag = tag->String;
		} else if (tag->Is_Number()) {
			command.Tag = std::to_string((long long)tag->Number);
		}
	}
	if (JsonValue const * detail = root.Find("full")) {
		command.FullTriggers = detail->Type == JsonValue::Kind::BOOLEAN && detail->Boolean;
	}
	if (JsonValue const * render = root.Find("render"); render != nullptr && render->Type == JsonValue::Kind::BOOLEAN) {
		command.Render = render->Boolean ? 1 : 0;
	}
	if (!Read_Int(root, "grid", command.Grid, error)) {
		return(false);
	}
	if (command.Grid < 0 || command.Grid > 64) {
		error = "grid must be 0 to 64";
		return(false);
	}

	if (cmd->String == "observe") {
		command.Kind = CommandKind::OBSERVE;
		return(true);
	}
	if (cmd->String == "quit") {
		command.Kind = CommandKind::QUIT;
		return(true);
	}
	if (cmd->String == "coverage") {
		command.Kind = CommandKind::COVERAGE;
		CoverageRequest & coverage = command.Coverage;
		if (JsonValue const * item = root.Find("invulnerable")) {
			coverage.Invulnerable = item->Type == JsonValue::Kind::BOOLEAN && item->Boolean;
		}
		if (JsonValue const * item = root.Find("reveal")) {
			coverage.Reveal = item->Type == JsonValue::Kind::BOOLEAN && item->Boolean;
		}
		if (!Read_Int(root, "credits", coverage.Credits, error)) {
			return(false);
		}
		if (coverage.Credits < 0 || coverage.Credits > 1000000) {
			error = "credits must be 0 to 1000000";
			return(false);
		}
		return(true);
	}
	if (cmd->String == "seat") {
		command.Kind = CommandKind::SEAT;
		return(Read_Int(root, "house", command.Seat, error));
	}
	if (cmd->String == "script") {
		command.Kind = CommandKind::SCRIPT;
		JsonValue const * line = root.Find("line");
		if (line == nullptr || !line->Is_String() || line->String.empty() || line->String.size() > 500
			|| line->String.find_first_of("\r\n") != std::string::npos) {
			error = "script needs a line of 1 to 500 characters";
			return(false);
		}
		command.ScriptLine = line->String;
		return(true);
	}
	if (cmd->String == "save") {
		command.Kind = CommandKind::SAVE;
		JsonValue const * name = root.Find("name");
		if (name == nullptr || !name->Is_String() || name->String.empty() || name->String.size() > 64) {
			error = "save needs a name of 1 to 64 characters";
			return(false);
		}
		for (char const letter : name->String) {
			if (!(std::isalnum((unsigned char)letter) || letter == '-' || letter == '_' || letter == '.')) {
				error = "a save name holds letters, digits, - _ and . only";
				return(false);
			}
		}
		command.SaveName = name->String;
		return(true);
	}
	if (cmd->String == "reset") {
		command.Kind = CommandKind::RESET;
		ResetRequest & reset = command.Reset;
		if (JsonValue const * mod = root.Find("mod"); mod != nullptr && mod->Is_String()) {
			reset.Mod = mod->String;
		}
		if (JsonValue const * map = root.Find("map"); map != nullptr && map->Is_String()) {
			reset.Map = map->String;
		}
		if (JsonValue const * campaign = root.Find("campaign")) {
			reset.Campaign = campaign->Type == JsonValue::Kind::BOOLEAN && campaign->Boolean;
		}
		if (!Read_Int(root, "difficulty", reset.Difficulty, error) || !Read_Int(root, "seed", reset.Seed, error)) {
			return(false);
		}
		if (reset.Difficulty < 0 || reset.Difficulty > 2) {
			error = "difficulty must be 0, 1 or 2";
			return(false);
		}
		if (reset.Map.empty()) {
			error = "reset needs a map";
			return(false);
		}
		return(true);
	}
	if (cmd->String == "step") {
		command.Kind = CommandKind::STEP;
		if (!Read_Int(root, "frames", command.Frames, error)) {
			return(false);
		}
		if (command.Frames < 1 || command.Frames > MAX_STEP_FRAMES) {
			error = "frames must be 1 to " + std::to_string(MAX_STEP_FRAMES);
			return(false);
		}
		if (JsonValue const * actions = root.Find("actions")) {
			if (!actions->Is_Array()) {
				error = "actions must be an array";
				return(false);
			}
			if (actions->Items.size() > MAX_ACTIONS) {
				error = "too many actions";
				return(false);
			}
			for (JsonValue const & item : actions->Items) {
				command.Actions.emplace_back();
				if (!Read_Action(item, command.Actions.back(), error)) {
					return(false);
				}
			}
		}
		return(true);
	}
	error = "unknown cmd " + cmd->String;
	return(false);
}


namespace {

void Write_Ints(JsonWriter & w, char const * name, std::vector<int> const & values)
{
	w.Key(name).Begin_Array();
	for (int const value : values) {
		w.Int(value);
	}
	w.End_Array();
}

void Write_Trigger(JsonWriter & w, TriggerState const & trigger, bool detail)
{
	w.Begin_Object().Field("name", trigger.Name).Field("given", trigger.Given).Field("fired", trigger.Fired).Field("first", trigger.FirstFrame).Field("last", trigger.LastFrame);
	if (detail) {
		w.Field("house", trigger.House).Field("persistent", trigger.Persistent).Field("enabled", trigger.Enabled);
		Write_Ints(w, "events", trigger.Events);
		Write_Ints(w, "actions", trigger.Actions);
	}
	w.End_Object();
}

char const * Kind_Name(char kind)
{
	switch (kind) {
		case 'B': return("building");
		case 'I': return("infantry");
		case 'A': return("aircraft");
		default: return("unit");
	}
}

}	// namespace


void Write_Observation(JsonWriter & w, Observation const & o)
{
	w.Begin_Object();
	w.Field("frame", o.Frame).Field("scenario", o.Scenario).Field("house", o.House);
	w.Field("credits", o.Credits);
	w.Key("power").Begin_Object().Field("output", o.PowerOutput).Field("drain", o.PowerDrain).End_Object();
	w.Key("score").Begin_Object().Field("kills", o.Kills).Field("losses", o.Losses).Field("value", o.Score).End_Object();

	w.Key("own").Begin_Array();
	for (OwnObject const & object : o.Own) {
		w.Begin_Object().Field("id", object.Id).Field("type", object.Type).Field("kind", Kind_Name(object.Kind));
		w.Field("x", object.X).Field("y", object.Y).Field("hp", object.Health).Field("max_hp", object.MaxHealth).Field("mission", object.Mission).Field("role", object.Role);
		if (object.CanDeploy) {
			w.Field("can_deploy", true);
		}
		if (object.Selected) {
			w.Field("selected", true);
		}
		if (object.MindControl) {
			w.Field("mind_control", true);
		}
		w.End_Object();
	}
	w.End_Array();

	w.Key("supers").Begin_Array();
	for (SuperState const & super : o.Supers) {
		w.Begin_Object().Field("name", super.Name).Field("ready", super.Ready).Field("needs_target", super.NeedsTarget).Field("charge", super.ChargePercent).End_Object();
	}
	w.End_Array();

	w.Key("enemies").Begin_Array();
	for (EnemyObject const & enemy : o.Enemies) {
		w.Begin_Object().Field("id", enemy.Id).Field("type", enemy.Type).Field("kind", Kind_Name(enemy.Kind)).Field("house", enemy.House);
		w.Field("x", enemy.X).Field("y", enemy.Y).Field("hp_percent", enemy.HealthPercent).End_Object();
	}
	w.End_Array();

	w.Key("allies").Begin_Array();
	for (EnemyObject const & ally : o.Allies) {
		w.Begin_Object().Field("id", ally.Id).Field("type", ally.Type).Field("kind", Kind_Name(ally.Kind)).Field("house", ally.House);
		w.Field("x", ally.X).Field("y", ally.Y).Field("hp_percent", ally.HealthPercent).End_Object();
	}
	w.End_Array();

	w.Key("options").Begin_Array();
	for (BuildOption const & option : o.Options) {
		w.Begin_Object().Field("type", option.Type).Field("class", option.Class).Field("cost", option.Cost).Field("role", option.Role);
		w.Field("progress", option.Progress).Field("ready", option.Ready).Field("producing", option.Producing);
		if (option.AntiAir) {
			w.Field("anti_air", true);
		}
		w.End_Object();
	}
	w.End_Array();

	w.Key("triggers").Begin_Object().Field("total", o.TriggerTotal).Field("sprung", o.TriggersSprung);
	w.Key("new").Begin_Array();
	for (TriggerState const & trigger : o.NewTriggers) {
		Write_Trigger(w, trigger, false);
	}
	w.End_Array();
	if (o.HasAllTriggers) {
		w.Key("all").Begin_Array();
		for (TriggerState const & trigger : o.AllTriggers) {
			Write_Trigger(w, trigger, true);
		}
		w.End_Array();
	}
	w.End_Object();

	w.Key("timers").Begin_Array();
	for (TimerState const & timer : o.Timers) {
		w.Begin_Object().Field("name", timer.Name).Field("left", timer.Left).Field("text", timer.Text).End_Object();
	}
	w.End_Array();

	w.Key("messages").Begin_Array();
	for (std::string const & message : o.Messages) {
		w.Str(message);
	}
	w.End_Array();

	w.Key("variables").Begin_Object();
	Write_Ints(w, "locals", o.LocalsSet);
	Write_Ints(w, "globals", o.GlobalsSet);
	w.End_Object();

	w.Field("input_locked", o.InputLocked);
	w.Key("game_over");
	if (o.GameOver) {
		w.Begin_Object().Field("won", o.Won).Field("frame", o.GameOverFrame).End_Object();
	} else {
		w.Null();
	}

	char hash[32];
	std::snprintf(hash, sizeof(hash), "%08X%08X", o.StateHash, o.TargetHash);
	w.Field("state_hash", hash);

	if (o.HasMap) {
		MapSummary const & m = o.Map;
		w.Key("map").Begin_Object().Field("width", m.Width).Field("height", m.Height);
		w.Field("local_x", m.LocalX).Field("local_y", m.LocalY).Field("local_width", m.LocalWidth).Field("local_height", m.LocalHeight);
		w.Field("explored_percent", m.ExploredPercent).Field("grid", m.Grid);
		Write_Ints(w, "explored", m.Explored);
		Write_Ints(w, "own", m.Own);
		Write_Ints(w, "enemy", m.Enemy);
		Write_Ints(w, "centers", m.Centers);
		w.End_Object();
	}
	w.End_Object();
}


std::string Write_Reply(std::string_view tag, Observation const & observation, std::vector<std::string> const * action_results)
{
	JsonWriter w;
	w.Begin_Object().Field("ok", true);
	if (!tag.empty()) {
		w.Field("tag", tag);
	}
	if (action_results != nullptr) {
		w.Key("results").Begin_Array();
		for (std::string const & result : *action_results) {
			w.Str(result);
		}
		w.End_Array();
	}
	w.Key("obs");
	Write_Observation(w, observation);
	w.End_Object();
	return(w.Text());
}


std::string Write_Error(std::string_view tag, std::string_view message)
{
	JsonWriter w;
	w.Begin_Object().Field("ok", false).Field("error", message);
	if (!tag.empty()) {
		w.Field("tag", tag);
	}
	w.End_Object();
	return(w.Text());
}


std::string Write_Hello(std::string_view build, std::string_view scenario)
{
	JsonWriter w;
	w.Begin_Object().Field("ok", true).Field("hello", true).Field("protocol", REVISION).Field("build", build).Field("scenario", scenario).End_Object();
	return(w.Text());
}

}	// namespace AgentProtocol
