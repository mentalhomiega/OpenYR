/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "drawpure.h"

#include "abstract.h"
#include "cell.h"
#include "crc.h"
#include "dbgprint.h"
#include "ftimer.h"
#include "globals.h"
#include "object.h"
#include "objtype.h"
#include "saveload.h"
#include "savestream.h"

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace
{

struct StateSnapshot
{
	std::vector<unsigned char> Content;
	std::vector<SaveRecordMark> Records;

	// The sync checksum of each object, which also covers values a save leaves out.
	std::vector<unsigned int> Checksums;
};

// The most DRAW_PURE lines one run logs.
int const LOG_LIMIT = 400;

// The most bytes of a value a line shows.
std::size_t const VALUE_BYTES = 8;

int Interval = 0;
int Depth = 0;
int Draws = 0;
int CheckedDraws = 0;
int ImpureDraws = 0;
int LinesLogged = 0;
StateSnapshot Before;
StateSnapshot After;

// The record class and source line of each changed value already logged.
std::set<std::tuple<std::string, std::string, unsigned int>> LoggedValues;


int Environment_Interval(void)
{
	static int const interval = [] {
		char const * const value = std::getenv("OPENYR_DRAW_PURE_CHECK");
		return(value != NULL ? std::max(std::atoi(value), 0) : 0);
	}();
	return(interval);
}


int Active_Interval(void)
{
	return(Interval > 0 ? Interval : Environment_Interval());
}


bool Take(StateSnapshot & snapshot, std::vector<SaveTraceEntry> * trace = nullptr)
{
	snapshot.Checksums = Object_CRC_List();
	return(Snapshot_Game_State(snapshot.Content, snapshot.Records, trace, true));
}


// The record that holds the byte at the offset: the innermost object record around it, or the part it lies in.
SaveRecordMark const * Record_At(std::vector<SaveRecordMark> const & records, unsigned int offset)
{
	auto next = std::upper_bound(records.begin(), records.end(), offset,
		[](unsigned int value, SaveRecordMark const & mark) {return(value < mark.Offset);});
	while (next != records.begin()) {
		--next;
		if (next->Object == nullptr || offset < next->End) {
			return(&*next);
		}
	}
	return(nullptr);
}


std::string Describe(SaveRecordMark const * mark)
{
	if (mark == nullptr) {
		return("save header");
	}
	if (mark->Object == nullptr) {
		return(std::string("part ") + mark->Name);
	}

	std::string text = mark->Name;
	if (text.rfind("class ", 0) == 0) {
		text.erase(0, 6);
	}

	char buffer[96];
	if (CellClass const * cell = dynamic_cast<CellClass const *>(mark->Object)) {
		std::snprintf(buffer, sizeof(buffer), " %d,%d", cell->CellID.X, cell->CellID.Y);
		return(text + buffer);
	}
	if (ObjectClass const * object = dynamic_cast<ObjectClass const *>(mark->Object)) {
		ObjectTypeClass const * const type = object->Class_Of();
		Cell const cell = object->Get_Cell();
		std::snprintf(buffer, sizeof(buffer), " %s id %d at %d,%d", type != NULL ? type->Name() : "?", object->Fetch_ID(), cell.X, cell.Y);
		return(text + buffer);
	}
	if (AbstractClass const * abstract = dynamic_cast<AbstractClass const *>(mark->Object)) {
		std::snprintf(buffer, sizeof(buffer), " id %d", abstract->Fetch_ID());
		return(text + buffer);
	}
	return(text);
}


// The text of a source line without its indent, or nothing when the source is not on this computer.
std::string Source_Text(char const * file, unsigned int line)
{
	static std::map<std::string, std::vector<std::string>> _files;
	auto found = _files.find(file);
	if (found == _files.end()) {
		std::vector<std::string> lines;
		std::ifstream stream(file);
		std::string text;
		while (std::getline(stream, text)) {
			lines.push_back(text);
		}
		found = _files.emplace(file, std::move(lines)).first;
	}
	if (line == 0 || line > found->second.size()) {
		return("");
	}
	std::string text = found->second[line - 1];
	std::size_t const first = text.find_first_not_of(" \t");
	std::size_t const last = text.find_last_not_of(" \t\r");
	return(first == std::string::npos ? "" : text.substr(first, last - first + 1));
}


char const * File_Name(char const * path)
{
	char const * name = path;
	for (char const * at = path; *at != '\0'; at++) {
		if (*at == '\\' || *at == '/') {
			name = at + 1;
		}
	}
	return(name);
}


std::string Hex(unsigned char const * bytes, std::size_t count)
{
	std::string text;
	char buffer[4];
	for (std::size_t index = 0; index < std::min(count, VALUE_BYTES); index++) {
		std::snprintf(buffer, sizeof(buffer), "%02X", bytes[index]);
		text += buffer;
	}
	if (count > VALUE_BYTES) {
		text += "..";
	}
	return(text);
}


void Log_Line(char const * format, ...)
{
	if (LinesLogged >= LOG_LIMIT) {
		return;
	}
	LinesLogged++;

	char buffer[512];
	va_list arguments;
	va_start(arguments, format);
	std::vsnprintf(buffer, sizeof(buffer), format, arguments);
	va_end(arguments);
	DebugString("DRAW_PURE frame %d: %s\n", Frame, buffer);
}


// Logs each saved value that differs between two snapshots, once for each record class and source line. The trace
// names the source line that wrote each byte of the later snapshot.
void Log_Differences(StateSnapshot const & earlier, StateSnapshot const & later, std::vector<SaveTraceEntry> const & trace, char const * what)
{
	std::size_t const shared = std::min(earlier.Content.size(), later.Content.size());
	unsigned char const * const before = earlier.Content.data();
	unsigned char const * const after = later.Content.data();
	bool const resized = earlier.Content.size() != later.Content.size();

	std::size_t at = 0;
	while (at < shared) {
		if (before[at] == after[at]) {
			at++;
			continue;
		}

		auto next = std::upper_bound(trace.begin(), trace.end(), (unsigned int)at,
			[](unsigned int value, SaveTraceEntry const & entry) {return(value < entry.Offset);});
		std::size_t const end = std::min(next != trace.end() ? (std::size_t)next->Offset : later.Content.size(), shared);
		SaveRecordMark const * const mark = Record_At(later.Records, (unsigned int)at);

		if (next == trace.begin()) {
			Log_Line("%s%s changed at byte %u", what, Describe(mark).c_str(), (unsigned int)at);
		} else {
			SaveTraceEntry const & entry = *(next - 1);
			std::size_t const start = entry.Offset;
			std::string member;
			if (entry.MemberFile != nullptr) {
				member = std::string(File_Name(entry.MemberFile)) + ":" + std::to_string(entry.MemberLine) + " " + Source_Text(entry.MemberFile, entry.MemberLine) + " > ";
			}
			if (LoggedValues.emplace(std::string(mark != nullptr ? mark->Name : "") + (resized ? " resized " : " ") + member, entry.File, entry.Line).second) {
				Log_Line("%s%s: %s%s:%u %s: %s -> %s%s", what, Describe(mark).c_str(), member.c_str(), File_Name(entry.File), entry.Line,
					Source_Text(entry.File, entry.Line).c_str(), Hex(before + start, end - start).c_str(), Hex(after + start, end - start).c_str(),
					resized ? "; the saved state changed size here, so later values are not compared" : "");
			}
		}

		if (resized) {
			return;
		}
		at = std::max(end, at + 1);
	}

	if (resized) {
		Log_Line("%sthe saved state changed size from %u to %u bytes at its end", what, (unsigned int)earlier.Content.size(), (unsigned int)later.Content.size());
	}
}


// Logs the saved values the draw changed. The state is saved once more to learn which source line wrote each byte;
// a value that differs in that third snapshot changes by being saved, and is logged as such.
void Log_Changed_Values(void)
{
	static StateSnapshot traced;
	static std::vector<SaveTraceEntry> trace;
	trace.clear();
	if (!Take(traced, &trace)) {
		Log_Line("the state could not be saved again to name the changed values");
		return;
	}
	if (traced.Content != After.Content) {
		Log_Differences(After, traced, trace, "changed by saving: ");
		return;
	}
	Log_Differences(Before, After, trace, "");
}


void Compare(void)
{
	CheckedDraws++;
	bool const same_state = Before.Content == After.Content;
	if (same_state && Before.Checksums == After.Checksums) {
		return;
	}

	ImpureDraws++;
	if (!same_state) {
		Log_Changed_Values();
		return;
	}

	// The same objects are alive, since the saved state is the same.
	std::vector<std::string> names;
	Object_CRC_List(&names);
	for (std::size_t index = 0; index < Before.Checksums.size() && index < After.Checksums.size() && index < names.size(); index++) {
		if (Before.Checksums[index] != After.Checksums[index]) {
			std::string const heap = names[index].substr(0, names[index].find('['));
			if (LoggedValues.emplace(heap, "sync checksum", 0).second) {
				Log_Line("the sync checksum of %s changed from %08X to %08X but no saved value did", names[index].c_str(), Before.Checksums[index], After.Checksums[index]);
			}
		}
	}
}

}


bool DrawPure_Check_Is_On(void)
{
	return(Active_Interval() > 0);
}


void DrawPure_Set_Check(int interval)
{
	if (Interval > 0 && interval <= 0) {
		DebugString("DRAW_PURE checked %s, draws that changed the game state %d, changed values %d\n",
			CheckedDraws > 0 ? "yes" : "no", ImpureDraws, (int)LoggedValues.size());
	}
	if ((Interval > 0) != (interval > 0)) {
		Draws = 0;
		CheckedDraws = 0;
		ImpureDraws = 0;
		LinesLogged = 0;
		LoggedValues.clear();
	}
	Interval = std::max(interval, 0);
}


DrawPureScope::DrawPureScope(void) :
	Checking(false)
{
	int const interval = Active_Interval();
	if (Depth++ == 0 && interval > 0 && GameActive && Scen != NULL && PlayerPtr != NULL) {
		Checking = (Draws++ % interval) == 0 && Take(Before);
	}
}


DrawPureScope::~DrawPureScope(void)
{
	Depth--;
	if (Checking && Take(After)) {
		Compare();
	}
}
