/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "ui/uiscript.h"

#include "_ui.h"
#include "autotest.h"
#include "bgfxbackend.h"
#include "ui/dialogpreview.h"
#include "ui/uilobbysounds.h"
#include "ui/uimapfavs.h"
#include "ui/uimissionprogress.h"
#include "ui/uishell.h"
#include "ui/uistats.h"
#include "ui/uitheme.h"
#include "ui/rml/rmlkeys.h"
#include "ui/rml/rmlsystem.h"
#include "dbgprint.h"
#include "gamedirs.h"
#include "movie.h"
#include "strutil.h"
#include "modinstall.h"
#include "updatecheck.h"
#include "video.h"
#include "windowevent.hh"

#include <RmlUi/Core.h>
#include <RmlUi/Core/Elements/ElementFormControl.h>

#include "globals.h"
#include "goptions.h"
#include "optionsettings.h"
#include "hangwatch.h"
#include "hud.h"
#include "hudlayout.h"
#include "_deploymentconfig.h"
#include "ccfile.h"
#include "deploymentconfig.h"
#include "droppedfile.h"
#include "ini.h"
#include "init.h"
#include "monotonic.h"
#include "shellmap.h"
#include "win.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <sstream>
#include <filesystem>
#include <string>
#include <vector>
#include "swizzle.h"

namespace {

struct UIStepType {
	std::string Command;
	std::string Argument;
};

std::vector<UIStepType> Steps;
std::size_t Next = 0;
long long WaitUntil = 0;
long long WaitForSince = 0;

// The ticks of the interface a wait step still needs, so that a slow machine draws as much in it as a fast one.
int WaitTicks = 0;

// When the last pass of the interface began, and the longest time between two passes since a longestpass step.
long long LastPass = 0;
long long LongestPass = 0;
constexpr int WAIT_TICK_MILLISECONDS = 50;

// Whether a waitgame step may end: the match had not come to its frame when the step began, or another has begun since.
bool WaitGameFresh = false;
int WaitGameFrame = 0;

// The capture request keeps the path's address until the next frame is shown.
std::string ShotPath;


// Moves the pointer to the element's centre, then presses and releases the button there through the shell's window
// events, which is the path a player's mouse takes.
void Window_Click(Rml::Element * element, WindowMouseButton button)
{
	Rml::Vector2f const origin = element->GetAbsoluteOffset(Rml::BoxArea::Border);
	Rml::Vector2f const size = element->GetBox().GetSize(Rml::BoxArea::Border);
	WindowEvent event;
	event.X = (int)(origin.x + size.x * 0.5f);
	event.Y = (int)(origin.y + size.y * 0.5f);
	event.Button = button;
	event.Clicks = 1;
	event.Type = WINDOW_EVENT_MOUSE_MOVE;
	UIShell.Handle_Window_Event(event);
	event.Type = WINDOW_EVENT_MOUSE_DOWN;
	UIShell.Handle_Window_Event(event);
	event.Type = WINDOW_EVENT_MOUSE_UP;
	UIShell.Handle_Window_Event(event);
}


// Calls find for each visible document, the topmost first, and returns the first element it finds.
template <typename Find>
Rml::Element * First_Visible(Rml::Context * context, Find find)
{
	for (int index = context->GetNumDocuments() - 1; index >= 0; index--) {
		Rml::ElementDocument * document = context->GetDocument(index);
		if (document != nullptr && document->IsVisible()) {
			if (Rml::Element * found = find(document)) {
				return(found);
			}
		}
	}
	return(nullptr);
}


Rml::Element * Find_Element(Rml::Context * context, std::string const & id)
{
	return(First_Visible(context, [&id](Rml::ElementDocument * document) { return document->GetElementById(id); }));
}


std::string Plain_Text(Rml::Element * element)
{
	std::string text;
	bool tag = false;
	for (char ch : element->GetInnerRML()) {
		if (ch == '<') {
			tag = true;
		} else if (ch == '>') {
			tag = false;
		} else if (!tag) {
			text += ch;
		}
	}
	return(Rml::StringUtilities::DecodeRml(Trimmed(text, TRIM_SPACE_TAB_EOL)));
}


// The text a button holds outside its inner elements, such as a line of hint text under its name.
std::string Own_Text(Rml::Element * element)
{
	std::string text;
	int depth = 0;
	bool tag = false;
	bool closing = false;
	std::string name;
	for (char ch : element->GetInnerRML()) {
		if (ch == '<') {
			tag = true;
			closing = false;
			name.clear();
		} else if (ch == '>') {
			tag = false;
			depth += closing ? -1 : 1;
		} else if (tag) {
			if (ch == '/' && name.empty()) {
				closing = true;
			} else {
				name += ch;
			}
		} else if (depth == 0) {
			text += ch;
		}
	}
	return(Rml::StringUtilities::DecodeRml(Trimmed(text, TRIM_SPACE_TAB_EOL)));
}


// The label "#3" names the third visible button of the document, for a menu whose texts the mod's strings change,
// such as Mental Omega's, which are Chinese.
Rml::Element * Find_Button(Rml::Element * element, std::string const & label, int & place)
{
	if (element->IsVisible() && element->GetTagName() == "button") {
		bool const by_place = label.size() > 1 && label[0] == '#';
		if (by_place ? ++place == std::atoi(label.c_str() + 1) : Equals_No_Case(Plain_Text(element), label) || Equals_No_Case(Own_Text(element), label)) {
			return(element);
		}
	}
	for (int child = 0; child < element->GetNumChildren(); child++) {
		if (Rml::Element * found = Find_Button(element->GetChild(child), label, place)) {
			return(found);
		}
	}
	return(nullptr);
}


Rml::Element * Find_Button(Rml::Context * context, std::string const & label)
{
	return(First_Visible(context, [&label](Rml::ElementDocument * document) { int place = 0; return Find_Button(document, label, place); }));
}


// A label ending in * matches any text that starts with the rest of it, for a row whose count changes with saved progress.
bool Text_Matches(std::string const & text, std::string const & label)
{
	if (!label.empty() && label.back() == '*') {
		return(strnicmp(text.c_str(), label.c_str(), label.size() - 1) == 0);
	}
	return(Equals_No_Case(text, label));
}


// The innermost visible element whose text is the label, such as one row of a list.
Rml::Element * Find_Text(Rml::Element * element, std::string const & label)
{
	if (!element->IsVisible() || element->GetTagName() == "#text") {
		return(nullptr);
	}
	// A drop-down's open list is not an ordinary child, so those are counted too.
	for (int child = 0; child < element->GetNumChildren(true); child++) {
		if (Rml::Element * found = Find_Text(element->GetChild(child), label)) {
			return(found);
		}
	}
	if (Text_Matches(Plain_Text(element), label) || Text_Matches(Own_Text(element), label)) {
		return(element);
	}
	return(nullptr);
}


Rml::Element * Find_Text(Rml::Context * context, std::string const & label)
{
	return(First_Visible(context, [&label](Rml::ElementDocument * document) { return Find_Text(document, label); }));
}


void Log_Buttons(Rml::Element * element)
{
	if (element->IsVisible() && element->GetTagName() == "button") {
		DebugString("UISCRIPT   button \"%s\"%s\n", Plain_Text(element).c_str(), element->IsClassSet("disabled") ? " (disabled)" : "");
	}
	for (int child = 0; child < element->GetNumChildren(); child++) {
		Log_Buttons(element->GetChild(child));
	}
}


void Log_Ids(Rml::Element * element, int depth)
{
	if (!element->GetId().empty()) {
		std::string text = element->GetInnerRML();
		if (text.find('<') != std::string::npos || text.size() > 40) {
			text.clear();
		}
		DebugString("UISCRIPT   %*s#%s <%s> %s\n", depth * 2, "", element->GetId().c_str(), element->GetTagName().c_str(), text.c_str());
	}
	for (int child = 0; child < element->GetNumChildren(); child++) {
		Log_Ids(element->GetChild(child), depth + 1);
	}
}


// The modifiers that keydown steps have pressed and keyup steps have not released.
int ScriptHeldModifiers = 0;


bool Key_From_Name(std::string const & name, Rml::Input::KeyIdentifier & key)
{
	static struct { char const * Name; Rml::Input::KeyIdentifier Key; } const keys[] = {
		{"escape", Rml::Input::KI_ESCAPE},
		{"return", Rml::Input::KI_RETURN},
		{"tab", Rml::Input::KI_TAB},
		{"space", Rml::Input::KI_SPACE},
		{"up", Rml::Input::KI_UP},
		{"down", Rml::Input::KI_DOWN},
		{"left", Rml::Input::KI_LEFT},
		{"right", Rml::Input::KI_RIGHT},
		{"pageup", Rml::Input::KI_PRIOR},
		{"pagedown", Rml::Input::KI_NEXT},
		{"home", Rml::Input::KI_HOME},
		{"end", Rml::Input::KI_END},
		{"shift", Rml::Input::KI_LSHIFT},
		{"ctrl", Rml::Input::KI_LCONTROL},
		{"alt", Rml::Input::KI_LMENU},
		{"plus", Rml::Input::KI_OEM_PLUS},
		{"minus", Rml::Input::KI_OEM_MINUS},
	};
	for (auto const & entry : keys) {
		if (name == entry.Name) {
			key = entry.Key;
			return(true);
		}
	}
	if (name.size() == 1 && std::isalpha((unsigned char)name[0])) {
		key = (Rml::Input::KeyIdentifier)(Rml::Input::KI_A + (std::tolower((unsigned char)name[0]) - 'a'));
		return(true);
	}
	if (name.size() == 1 && std::isdigit((unsigned char)name[0])) {
		key = (Rml::Input::KeyIdentifier)(Rml::Input::KI_0 + (name[0] - '0'));
		return(true);
	}
	return(false);
}

// A step handler returns true when the tick must end, because the step waits or opened a screen.
typedef bool (*StepHandler)(Rml::Context * context, UIStepType const & step, long long now);


bool Settle(long long now)
{
	WaitUntil = now + 300;
	return(true);
}


// Logs a step that found no visible element; tail adds what else the step needed.
void Log_No_Element(UIStepType const & step, char const * tail)
{
	DebugString("UISCRIPT   %s %s: no such visible element%s\n", step.Command.c_str(), step.Argument.c_str(), tail);
}


// Clicks the element, or logs that no visible one was found; what names the kind of element in the log.
bool Click_Visible(Rml::Element * element, UIStepType const & step, long long now, char const * what)
{
	if (element == nullptr) {
		DebugString("UISCRIPT   %s %s: no such visible %s\n", step.Command.c_str(), step.Argument.c_str(), what);
		return(false);
	}
	element->Click();
	return(Settle(now));
}


// The argument of a waitfor, waitbutton or waittext is a target, then optionally a number of seconds. A label or text may hold spaces, so a last
// word of digits after at least one other word is the seconds.
void Split_Seconds(std::string & target, int & seconds)
{
	std::size_t const space = target.find_last_of(' ');
	if (space == std::string::npos || space + 1 >= target.size()) {
		return;
	}
	std::string const last = target.substr(space + 1);
	if (last.find_first_not_of("0123456789") == std::string::npos) {
		seconds = std::atoi(last.c_str());
		target.erase(space);
	}
}


bool Step_Wait(Rml::Context *, UIStepType const & step, long long now)
{
	WaitUntil = now + std::atoi(step.Argument.c_str());
	WaitTicks = std::atoi(step.Argument.c_str()) / WAIT_TICK_MILLISECONDS;
	return(true);
}


// Whether the match has come to that frame. A match already past it when the step began does not count, so a script can wait for the next one.
bool Game_Reached(int frame)
{
	WaitGameFresh = WaitGameFresh || Frame < frame || Frame < WaitGameFrame;
	WaitGameFrame = Frame;
	return(WaitGameFresh && GameActive && ScenarioActive && ScenarioInit == 0 && !Shellmap_Running() && Frame >= frame);
}


bool Step_Shot(Rml::Context *, UIStepType const & step, long long now)
{
	ShotPath = Screenshot_Name((step.Argument + ".tga").c_str());
	Backend_Request_Window_Capture(ShotPath.c_str());
	// A still screen is not shown again until something changes, so one is asked for.
	Video_Mark_Overlay_Dirty();
	WaitUntil = now + 500;
	return(true);
}


// "measure <name> <x> <y> <w> <h>" asks for the mean and the darkest value of a window rectangle, as the game script's windowdark step does, and the
// result is logged as an AUTOTEST windowdark line. With the maskprobe step on, the window shows the emissive mask, so the menu's pixels read zero.
bool Step_Measure(Rml::Context *, UIStepType const & step, long long now)
{
	char label[128] = {};
	int x = 0;
	int y = 0;
	int width = 0;
	int height = 0;
	if (std::sscanf(step.Argument.c_str(), "%127s %d %d %d %d", label, &x, &y, &width, &height) != 5) {
		DebugString("UISCRIPT measure needs a name and a rectangle: %s\n", step.Argument.c_str());
		return(false);
	}
	Backend_Request_Window_Measure(Rect(x, y, width, height), label, false);
	Video_Mark_Overlay_Dirty();
	WaitUntil = now + 500;
	return(true);
}


// Logs the game frame count and the clock, so two lines give the frame rate of the menu battle.
bool Step_Frames(Rml::Context *, UIStepType const &, long long now)
{
	DebugString("UISCRIPT frames %d at %lld ms\n", Frame, now);
	return(false);
}


// "battlerate start" marks the menu battle's frame count and the clock; "battlerate MIN MAX" logs PASS when the frames a second since the
// mark lie within MIN to MAX, and FAIL with the rate when they do not. A passing line leaves the rate out and gives whole seconds, since the
// clock's reading differs from run to run and a recorded log must not.
bool Step_Battlerate(Rml::Context *, UIStepType const & step, long long now)
{
	static std::uint64_t startFrames = 0;
	static long long startTime = 0;
	std::uint64_t const frames = Shellmap_Frame_Count();
	if (step.Argument == "start") {
		startFrames = frames;
		startTime = now;
		return(false);
	}

	std::istringstream fields(step.Argument);
	double low = 0.0;
	double high = 0.0;
	fields >> low >> high;
	double const seconds = std::max(1, (int)(now - startTime)) / 1000.0;
	double const rate = (frames - startFrames) / seconds;
	if (rate >= low && rate <= high) {
		DebugString("UISCRIPT battle rate within %.1f to %.1f frames a second over %d seconds: PASS\n", low, high, (int)(seconds + 0.5));
	} else {
		DebugString("UISCRIPT battle rate %.2f frames a second over %.1f seconds, expected %.1f to %.1f: FAIL\n", rate, seconds, low, high);
	}
	return(false);
}


// "battleoutcome defeat" defeats one house of the menu battle; either form logs the houses flagged to win or lose.
bool Step_Battleoutcome(Rml::Context *, UIStepType const & step, long long)
{
	Shellmap_Log_Outcome(step.Argument == "defeat");
	return(false);
}


bool Step_Ids(Rml::Context * context, UIStepType const &, long long)
{
	for (int index = 0; index < context->GetNumDocuments(); index++) {
		Rml::ElementDocument * document = context->GetDocument(index);
		if (document != nullptr && document->IsVisible()) {
			DebugString("UISCRIPT   document %s\n", document->GetSourceURL().c_str());
			Log_Ids(document, 1);
			Log_Buttons(document);
		}
	}
	return(false);
}


// Logs one AUTOTEST audit line for each button, heading, label, form control and scroll bar of a visible screen: its tag, id and classes, its font size
// and box in dp, its text colour and the space around it, so a screen can be compared with the others.
void Log_Audit_Element(Rml::Element * element, float dp)
{
	if (!element->IsVisible()) {
		return;
	}
	std::string const tag = element->GetTagName();
	bool const wanted = tag == "button" || tag == "h1" || tag == "h2" || tag == "h3" || tag == "label" || tag == "input" || tag == "select" ||
		tag == "textarea" || tag == "scrollbarvertical" || tag == "sliderbar" || element->IsClassSet("title") || element->IsClassSet("heading") ||
		element->IsClassSet("hint") || element->IsClassSet("row") || element->IsClassSet("panel");
	if (wanted) {
		Rml::Vector2f const offset = element->GetAbsoluteOffset(Rml::BoxArea::Border);
		Rml::Vector2f const size = element->GetBox().GetSize(Rml::BoxArea::Border);
		Rml::Colourb const colour = element->GetComputedValues().color();
		Rml::Colourb const back = element->GetComputedValues().background_color();
		Rml::Box const & box = element->GetBox();
		// RmlUi keeps an element's classes in no fixed order, so they are sorted for stable logs.
		std::vector<std::string> class_list = Split_List(element->GetClassNames(), ' ', TRIM_SPACE_TAB, true);
		std::sort(class_list.begin(), class_list.end());
		std::string classes;
		for (std::string const & name : class_list) {
			classes += (classes.empty() ? "" : ".") + name;
		}
		DebugString("AUTOTEST audit <%s>%s%s%s font %.1f at %.1f,%.1f size %.1fx%.1f pad %.1f,%.1f color #%02x%02x%02x back #%02x%02x%02x%02x radius %.1f weight %d \"%s\"\n",
			tag.c_str(), element->GetId().empty() ? "" : "#", element->GetId().c_str(), classes.empty() ? "" : (" ." + classes).c_str(),
			element->GetComputedValues().font_size() / dp, offset.x / dp, offset.y / dp, size.x / dp, size.y / dp,
			box.GetEdge(Rml::BoxArea::Padding, Rml::BoxEdge::Top) / dp, box.GetEdge(Rml::BoxArea::Padding, Rml::BoxEdge::Left) / dp,
			colour.red, colour.green, colour.blue, back.red, back.green, back.blue, back.alpha,
			element->GetComputedValues().border_top_left_radius() / dp, (int)element->GetComputedValues().font_weight(),
			tag == "button" || tag == "h1" || tag == "h2" || tag == "label" || element->IsClassSet("title") ? Plain_Text(element).substr(0, 40).c_str() : "");
	}
	for (int child = 0; child < element->GetNumChildren(); child++) {
		Log_Audit_Element(element->GetChild(child), dp);
	}
}


// "audit" logs the AUTOTEST audit lines of every visible screen, under an AUTOTEST audit screen line with the window's size.
bool Step_Audit(Rml::Context * context, UIStepType const & step, long long)
{
	float const dp = context->GetDensityIndependentPixelRatio();
	for (int index = 0; index < context->GetNumDocuments(); index++) {
		Rml::ElementDocument * document = context->GetDocument(index);
		if (document != nullptr && document->IsVisible()) {
			DebugString("AUTOTEST audit screen %s %s dp %.2f\n", step.Argument.c_str(), document->GetSourceURL().c_str(), dp);
			Log_Audit_Element(document, dp);
		}
	}
	return(false);
}



// Tells whether an element holds text of its own, as opposed to only holding other elements.
bool Has_Own_Text(Rml::Element * element)
{
	for (int child = 0; child < element->GetNumChildren(); child++) {
		if (element->GetChild(child)->GetTagName() == "#text") {
			return(true);
		}
	}
	return(false);
}


// Logs an AUTOTEST overflow line for each visible element with text of its own whose content reaches outside its box, and returns how many
// there were. Scroll bars, sliders and boxes that scroll or clip their own text are left out, since they overflow by design.
int Log_Overflow_Element(Rml::Element * element, float dp, std::string const & screen)
{
	if (!element->IsVisible()) {
		return(0);
	}
	std::string const tag = element->GetTagName();
	if (tag.find("scrollbar") == 0 || tag.find("slider") == 0 || tag.find("select") == 0) {
		return(0);
	}

	Rml::Style::Overflow const overflow = element->GetComputedValues().overflow_x();
	int count = 0;
	if (overflow == Rml::Style::Overflow::Visible && Has_Own_Text(element)) {
		float const wide = element->GetScrollWidth() - element->GetClientWidth();
		float const high = element->GetScrollHeight() - element->GetClientHeight();
		if (wide > 1.0f || high > 1.0f) {
			Rml::Vector2f const size = element->GetBox().GetSize(Rml::BoxArea::Border);
			DebugString("AUTOTEST overflow %s <%s>%s%s box %.1fx%.1f over %.1f,%.1f \"%s\"\n", screen.c_str(), tag.c_str(),
				element->GetId().empty() ? "" : "#", element->GetId().c_str(), size.x / dp, size.y / dp, std::max(wide, 0.0f) / dp,
				std::max(high, 0.0f) / dp, Plain_Text(element).substr(0, 40).c_str());
			count++;
		}
	}
	for (int child = 0; child < element->GetNumChildren(); child++) {
		count += Log_Overflow_Element(element->GetChild(child), dp, screen);
	}
	return(count);
}


// "overflow <name>" logs an AUTOTEST overflow line for each element of the visible screens whose text reaches outside its box, then
// AUTOTEST overflow total <count> with the name.
bool Step_Overflow(Rml::Context * context, UIStepType const & step, long long)
{
	float const dp = context->GetDensityIndependentPixelRatio();
	int count = 0;
	for (int index = 0; index < context->GetNumDocuments(); index++) {
		Rml::ElementDocument * document = context->GetDocument(index);
		if (document != nullptr && document->IsVisible()) {
			count += Log_Overflow_Element(document, dp, step.Argument);
		}
	}
	DebugString("AUTOTEST overflow total %s %d\n", step.Argument.c_str(), count);
	return(false);
}



bool Step_Box(Rml::Context * context, UIStepType const & step, long long)
{
	Rml::Element * element = Find_Element(context, step.Argument);
	if (element == nullptr) {
		Log_No_Element(step, "");
	}
	for (Rml::Element * at = element; at != nullptr; at = at->GetParentNode()) {
		Rml::Vector2f const offset = at->GetAbsoluteOffset(Rml::BoxArea::Border);
		Rml::Vector2f const size = at->GetBox().GetSize(Rml::BoxArea::Border);
		DebugString("UISCRIPT   box #%s <%s> at %.1f,%.1f size %.1fx%.1f position %d\n", at->GetId().c_str(), at->GetTagName().c_str(),
			offset.x, offset.y, size.x, size.y, (int)at->GetComputedValues().position());
	}
	return(false);
}


bool Step_Click(Rml::Context * context, UIStepType const & step, long long now)
{
	return(Click_Visible(Find_Element(context, step.Argument), step, now, "element"));
}


bool Step_Press(Rml::Context * context, UIStepType const & step, long long now)
{
	return(Click_Visible(Find_Button(context, step.Argument), step, now, "button"));
}


// "id value" sets the value of a slider, as dragging it would, the text of a text
// box, as typing it and leaving the box would, or the chosen item of a drop-down, by its value.
bool Step_Set(Rml::Context * context, UIStepType const & step, long long now)
{
	std::size_t const space = step.Argument.find(' ');
	Rml::Element * element = Find_Element(context, step.Argument.substr(0, space));
	bool const text_box = element != nullptr && element->GetAttribute<Rml::String>("type", "") == "text";
	if (element == nullptr || (space == std::string::npos && !text_box)) {
		Log_No_Element(step, " or no value");
		return(false);
	}

	// A text box given no value is emptied.
	std::string const value = space == std::string::npos ? std::string() : step.Argument.substr(space + 1);
	element->SetAttribute("value", value);
	if (element->GetAttribute<Rml::String>("type", "") == "text" || element->GetTagName() == "select") {
		Rml::Dictionary parameters;
		parameters["value"] = Rml::Variant(value);
		element->DispatchEvent(Rml::EventId::Change, parameters);
	}
	return(Settle(now));
}


// "id fx fy [down|up]" presses and releases the mouse at a point given as fractions of the element's box. "down" leaves the
// button held and "up" lets it go.
bool Step_Pointer(Rml::Context * context, UIStepType const & step, long long now)
{
	std::istringstream fields(step.Argument);
	std::string id;
	float fx = 0.0f;
	float fy = 0.0f;
	fields >> id >> fx >> fy;
	Rml::Element * element = Find_Element(context, id);
	if (element == nullptr || fields.fail()) {
		Log_No_Element(step, " or no point");
		return(false);
	}
	std::string part;
	fields >> part;

	Rml::Vector2f const origin = element->GetAbsoluteOffset(Rml::BoxArea::Border);
	Rml::Vector2f const size = element->GetBox().GetSize(Rml::BoxArea::Border);
	context->ProcessMouseMove((int)(origin.x + fx * size.x), (int)(origin.y + fy * size.y), 0);
	if (part != "up") {
		context->ProcessMouseButtonDown(0, 0);
	}
	if (part != "down") {
		context->ProcessMouseButtonUp(0, 0);
	}
	return(Settle(now));
}


// "id 1|2" presses a side button (1 is Mouse 4, 2 is Mouse 5) at the centre of the element.
bool Step_Xbutton(Rml::Context * context, UIStepType const & step, long long now)
{
	std::istringstream fields(step.Argument);
	std::string id;
	int side = 0;
	fields >> id >> side;
	Rml::Element * element = Find_Element(context, id);
	if (element == nullptr || fields.fail() || (side != 1 && side != 2)) {
		Log_No_Element(step, " or no button");
		return(false);
	}

	Window_Click(element, (side == 2) ? WINDOW_BUTTON_X2 : WINDOW_BUTTON_X1);
	return(Settle(now));
}


// "id" makes a left click at the centre of the element, as a player's click arrives.
bool Step_Wclick(Rml::Context * context, UIStepType const & step, long long now)
{
	Rml::Element * element = Find_Element(context, step.Argument);
	if (element == nullptr) {
		Log_No_Element(step, "");
		return(false);
	}

	Window_Click(element, WINDOW_BUTTON_LEFT);
	return(Settle(now));
}


// "id|text" looks only inside the element with that id, such as one drop-down.
Rml::Element * Find_Named_Text(Rml::Context * context, std::string const & argument)
{
	std::size_t const bar = argument.find('|');
	if (bar == std::string::npos) {
		return(Find_Text(context, argument));
	}
	Rml::Element * within = Find_Element(context, argument.substr(0, bar));
	return(within != nullptr ? Find_Text(within, argument.substr(bar + 1)) : nullptr);
}


bool Step_Choose(Rml::Context * context, UIStepType const & step, long long now)
{
	Rml::Element * element = Find_Named_Text(context, step.Argument);
	if (element == nullptr) {
		DebugString("UISCRIPT   choose %s: no such visible text\n", step.Argument.c_str());
		return(false);
	}

	element->ScrollIntoView();
	element->Click();
	return(Settle(now));
}


// A "ctrl+" or "shift+" in front of the name holds that key down.
bool Step_Key(Rml::Context * context, UIStepType const & step, long long now)
{
	static struct { std::string_view Prefix; int Modifier; } const modifier_prefixes[] = {
		{"ctrl+", Rml::Input::KM_CTRL},
		{"shift+", Rml::Input::KM_SHIFT},
		{"alt+", Rml::Input::KM_ALT},
	};
	std::string name = step.Argument;
	int modifiers = 0;
	for (bool more = true; more; ) {
		more = false;
		for (auto const & entry : modifier_prefixes) {
			if (name.starts_with(entry.Prefix)) {
				modifiers |= entry.Modifier;
				name.erase(0, entry.Prefix.size());
				more = true;
				break;
			}
		}
	}

	Rml::Input::KeyIdentifier key;
	if (!Key_From_Name(name, key)) {
		DebugString("UISCRIPT   key %s: unknown key\n", step.Argument.c_str());
		return(false);
	}

	context->ProcessKeyDown(key, modifiers);
	context->ProcessKeyUp(key, modifiers);
	return(Settle(now));
}


// Presses and releases a key through the shell's window events, which is the path a player's keyboard takes: the key
// goes to the screen's focused element and its handlers, as `key` does not guarantee for a drop-down.
bool Step_Wkey(Rml::Context *, UIStepType const & step, long long now)
{
	Rml::Input::KeyIdentifier key;
	if (!Key_From_Name(step.Argument, key)) {
		DebugString("UISCRIPT   wkey %s: unknown key\n", step.Argument.c_str());
		return(false);
	}

	int virtualkey = 0;
	for (int code = 1; code < 256 && virtualkey == 0; code++) {
		if (UI_Key_Identifier(code) == key) {
			virtualkey = code;
		}
	}

	WindowEvent event;
	event.VirtualKey = virtualkey;
	event.Type = WINDOW_EVENT_KEY_DOWN;
	UIShell.Handle_Window_Event(event);
	event.Type = WINDOW_EVENT_KEY_UP;
	UIShell.Handle_Window_Event(event);
	return(Settle(now));
}


// Presses or releases one key, passing the shift, ctrl and alt keys that keydown steps hold, so a
// capture sees each modifier go down and come up as a player's would.
bool Step_Keydown_Or_Keyup(Rml::Context * context, UIStepType const & step, long long now)
{
	Rml::Input::KeyIdentifier key;
	if (!Key_From_Name(step.Argument, key)) {
		DebugString("UISCRIPT   %s %s: unknown key\n", step.Command.c_str(), step.Argument.c_str());
		return(false);
	}

	int const bit = (key == Rml::Input::KI_LSHIFT) ? Rml::Input::KM_SHIFT : (key == Rml::Input::KI_LCONTROL) ? Rml::Input::KM_CTRL
		: (key == Rml::Input::KI_LMENU) ? Rml::Input::KM_ALT : 0;
	if (step.Command == "keydown") {
		ScriptHeldModifiers |= bit;
		context->ProcessKeyDown(key, ScriptHeldModifiers);
	} else {
		context->ProcessKeyUp(key, ScriptHeldModifiers);
		ScriptHeldModifiers &= ~bit;
	}
	return(Settle(now));
}


// Sets the MenuTheme setting in memory, so the menus shown next take that tint.
bool Step_Theme(Rml::Context *, UIStepType const & step, long long now)
{
	// A tint's name, or anything else for Random.
	int const tint = UI_Theme_Tint_Find(step.Argument);
	Options.MenuTheme = (tint >= 0) ? UI_Theme_Tint_Info(tint).Id : std::string();
	return(Settle(now));
}


// Holds the main thread without pumping messages, so the hang watchdog reports it.
bool Step_Stall(Rml::Context *, UIStepType const & step, long long)
{
	Hang_Watchdog_Test_Stall((unsigned int)std::max(0, std::atoi(step.Argument.c_str())));
	return(false);
}


// longestpass: starts to time the passes of the interface. longestpass <ms>: logs whether each one since then took less than that long,
// so a test can tell that a screen opened without freezing the menu.
bool Step_Longestpass(Rml::Context *, UIStepType const & step, long long)
{
	int const limit = std::atoi(step.Argument.c_str());
	if (limit > 0) {
		DebugString("AUTOTEST longestpass under %d ms: %s\n", limit, LongestPass < limit ? "yes" : "no");
		DebugString("UISCRIPT   longest pass %d ms\n", static_cast<int>(LongestPass));
	}
	LongestPass = 0;
	return(false);
}


bool Step_Command(Rml::Context *, UIStepType const & step, long long now)
{
	Execute_Command(step.Argument.c_str());
	return(Settle(now));
}


bool Step_Movie(Rml::Context *, UIStepType const & step, long long)
{
	Play_Movie(step.Argument.c_str());
	return(Settle(Monotonic_Milliseconds()));
}


bool Step_Checked(Rml::Context * context, UIStepType const & step, long long)
{
	Rml::Element * element = Find_Element(context, step.Argument);
	if (element == nullptr) {
		Log_No_Element(step, "");
	} else {
		DebugString("AUTOTEST checked %s %d\n", step.Argument.c_str(), element->HasAttribute("checked") ? 1 : 0);
	}
	return(false);
}


// Logs AUTOTEST disabled <id> 1 when the element is disabled, by its disabled class or its disabled attribute.
bool Step_Disabled(Rml::Context * context, UIStepType const & step, long long)
{
	Rml::Element * element = Find_Element(context, step.Argument);
	if (element == nullptr) {
		Log_No_Element(step, "");
	} else {
		DebugString("AUTOTEST disabled %s %d\n", step.Argument.c_str(), (element->IsClassSet("disabled") || element->HasAttribute("disabled")) ? 1 : 0);
	}
	return(false);
}


// Logs AUTOTEST shown <id> 1 when the element and its ancestors are displayed (a data-if that is false hides one), else 0.
bool Step_Shown(Rml::Context * context, UIStepType const & step, long long)
{
	Rml::Element * element = Find_Element(context, step.Argument);
	if (element == nullptr) {
		Log_No_Element(step, "");
	} else {
		DebugString("AUTOTEST shown %s %d\n", step.Argument.c_str(), element->IsVisible(true) ? 1 : 0);
	}
	return(false);
}


// Logs each text of a HUD document: the text, the content box of its element in window pixels (where the glyphs start, not the
// plate's padding), its color and the height of
// its glyphs (the font size) in window pixels.
void Log_Hud_Texts(Rml::Element * element, int & texts)
{
	if (element->IsClassSet("plate")) {
		return;
	}
	bool only_text = true;
	for (int child = 0; child < element->GetNumChildren(); child++) {
		only_text = only_text && element->GetChild(child)->GetTagName() == "#text";
	}
	if (only_text) {
		std::string const text = Plain_Text(element);
		if (!text.empty()) {
			Rml::Vector2f const offset = element->GetAbsoluteOffset(Rml::BoxArea::Content);
			Rml::Vector2f const size = element->GetBox().GetSize(Rml::BoxArea::Content);
			Rml::Colourb const color = element->GetComputedValues().color();
			DebugString("AUTOTEST hud text \"%s\" at %.0f,%.0f size %.0fx%.0f color #%02x%02x%02x font %.0f\n", text.c_str(),
				offset.x, offset.y, size.x, size.y, (unsigned)color.red, (unsigned)color.green, (unsigned)color.blue,
				element->GetComputedValues().font_size());
			texts++;
		}
		return;
	}
	for (int child = 0; child < element->GetNumChildren(); child++) {
		Log_Hud_Texts(element->GetChild(child), texts);
	}
}


// Logs the texts of the HUD documents on show, then how many documents and texts that was.
void Log_Hud_Document_Texts(Rml::Context * context)
{
	int documents = 0;
	int texts = 0;
	for (int index = 0; index < context->GetNumDocuments(); index++) {
		Rml::ElementDocument * document = context->GetDocument(index);
		if (document != nullptr && document->IsVisible() && document->IsClassSet("hud")) {
			DebugString("AUTOTEST hud document %s\n", document->GetSourceURL().c_str());
			float const opacity = document->GetComputedValues().opacity();
			if (opacity < 1.0f) {
				DebugString("AUTOTEST hud document opacity %.2f\n", opacity);
			}
			Log_Hud_Texts(document, texts);
			documents++;
		}
	}
	DebugString("AUTOTEST hud documents %d texts %d\n", documents, texts);
}


bool Step_Hudtexts(Rml::Context * context, UIStepType const &, long long)
{
	Log_Hud_Document_Texts(context);
	return(false);
}


bool Step_Hudlayout(Rml::Context *, UIStepType const &, long long)
{
	Hud_Log_Layout();
	return(false);
}


// "Section Key" logs the value the settings file holds on disk.
bool Step_Settingsfile(Rml::Context *, UIStepType const & step, long long)
{
	std::istringstream fields(step.Argument);
	std::string section;
	std::string key;
	fields >> section >> key;
	INIClass saved;
	CCFileClass file(DeploymentConfig.SettingsFile.c_str());
	saved.Load(file, false);
	char value[64];
	saved.Get_String(section.c_str(), key.c_str(), "(none)", value, sizeof(value));
	DebugString("AUTOTEST settingsfile %s %s %s\n", section.c_str(), key.c_str(), value);
	return(false);
}


// "id dx dy [fx fy]" drags from a point of the element, the centre unless fractions of its box are given, by that many window pixels
// with the button held, as a player's drag arrives.
bool Step_Drag(Rml::Context * context, UIStepType const & step, long long now)
{
	std::istringstream fields(step.Argument);
	std::string id;
	int dx = 0;
	int dy = 0;
	float fx = 0.5f;
	float fy = 0.5f;
	fields >> id >> dx >> dy;
	bool const distance = !fields.fail();
	float from_x = 0.0f;
	float from_y = 0.0f;
	if (fields >> from_x >> from_y) {
		fx = from_x;
		fy = from_y;
	}
	Rml::Element * element = Find_Element(context, id);
	if (element == nullptr || !distance) {
		Log_No_Element(step, " or no distance");
		return(false);
	}

	Rml::Vector2f const origin = element->GetAbsoluteOffset(Rml::BoxArea::Border);
	Rml::Vector2f const size = element->GetBox().GetSize(Rml::BoxArea::Border);
	int const x = (int)(origin.x + fx * size.x);
	int const y = (int)(origin.y + fy * size.y);
	context->ProcessMouseMove(x, y, 0);
	context->ProcessMouseButtonDown(0, 0);
	for (int part = 1; part <= 4; part++) {
		context->ProcessMouseMove(x + dx * part / 4, y + dy * part / 4, 0);
	}
	context->ProcessMouseButtonUp(0, 0);
	return(Settle(now));
}


// "id [container]" logs whether the element's box lies wholly inside the container's box, or inside the screen when no
// container is named: AUTOTEST inside <id> <x>,<y> <w>x<h> of <w>x<h>: 1 or 0.
bool Step_Inside(Rml::Context * context, UIStepType const & step, long long)
{
	std::istringstream fields(step.Argument);
	std::string id;
	std::string container_id;
	fields >> id >> container_id;
	Rml::Element * element = Find_Element(context, id);
	Rml::Element * container = container_id.empty() ? nullptr : Find_Element(context, container_id);
	if (element == nullptr || (!container_id.empty() && container == nullptr)) {
		Log_No_Element(step, "");
		return(false);
	}

	Rml::Vector2f const at = element->GetAbsoluteOffset(Rml::BoxArea::Border);
	Rml::Vector2f const size = element->GetBox().GetSize(Rml::BoxArea::Border);
	Rml::Vector2f outer_at(0, 0);
	Rml::Vector2f outer_size((float)context->GetDimensions().x, (float)context->GetDimensions().y);
	if (container != nullptr) {
		outer_at = container->GetAbsoluteOffset(Rml::BoxArea::Border);
		outer_size = container->GetBox().GetSize(Rml::BoxArea::Border);
	}
	bool const inside = at.x >= outer_at.x - 0.5f && at.y >= outer_at.y - 0.5f
		&& at.x + size.x <= outer_at.x + outer_size.x + 0.5f && at.y + size.y <= outer_at.y + outer_size.y + 0.5f;
	DebugString("AUTOTEST inside %s %.0f,%.0f %.0fx%.0f of %.0fx%.0f: %d\n", id.c_str(), at.x, at.y, size.x, size.y,
		outer_size.x, outer_size.y, inside ? 1 : 0);
	return(false);
}


// "id" logs the text of the list row that has the selected class: AUTOTEST selected <id> <text>, or (none).
bool Step_Selected(Rml::Context * context, UIStepType const & step, long long)
{
	Rml::Element * element = Find_Element(context, step.Argument);
	if (element == nullptr) {
		Log_No_Element(step, "");
		return(false);
	}

	Rml::Element * row = element->QuerySelector(".selected");
	DebugString("AUTOTEST selected %s %s\n", step.Argument.c_str(), row != nullptr ? Plain_Text(row).c_str() : "(none)");
	return(false);
}


// The two elements a step names by id, with the ids for its log line.
struct ElementPair
{
	std::string FirstId;
	std::string SecondId;
	Rml::Element * First = nullptr;
	Rml::Element * Second = nullptr;
};


// Reads the two element ids that open a step's argument, then the number that may follow them, and finds both elements. Logs the missing
// one and returns false when either is absent.
bool Find_Element_Pair(Rml::Context * context, UIStepType const & step, ElementPair & pair, float * number = nullptr)
{
	std::istringstream fields(step.Argument);
	fields >> pair.FirstId >> pair.SecondId;
	if (number != nullptr) {
		fields >> *number;
	}
	pair.First = Find_Element(context, pair.FirstId);
	pair.Second = Find_Element(context, pair.SecondId);
	if (pair.First == nullptr || pair.Second == nullptr) {
		Log_No_Element(step, "");
		return(false);
	}
	return(true);
}


// "id id" logs whether the two elements' right edges lie within a pixel of each other: AUTOTEST rightedge <id> <id>: 1 or 0.
bool Step_Rightedge(Rml::Context * context, UIStepType const & step, long long)
{
	ElementPair pair;
	if (!Find_Element_Pair(context, step, pair)) {
		return(false);
	}
	Rml::Element * const first = pair.First;
	Rml::Element * const second = pair.Second;

	float const first_edge = first->GetAbsoluteOffset(Rml::BoxArea::Border).x + first->GetBox().GetSize(Rml::BoxArea::Border).x;
	float const second_edge = second->GetAbsoluteOffset(Rml::BoxArea::Border).x + second->GetBox().GetSize(Rml::BoxArea::Border).x;
	DebugString("AUTOTEST rightedge %s %.0f %s %.0f: %d\n", pair.FirstId.c_str(), first_edge, pair.SecondId.c_str(), second_edge,
		std::fabs(first_edge - second_edge) <= 1.0f ? 1 : 0);
	return(false);
}


// "id id minimum" logs the vertical gap in dp from the first element's bottom edge to the second's top edge, and whether it is at
// least the minimum: AUTOTEST gap <id> <id> <gap>dp (min <minimum>dp): 1 or 0.
bool Step_Gap(Rml::Context * context, UIStepType const & step, long long)
{
	ElementPair pair;
	float minimum = 0.0f;
	if (!Find_Element_Pair(context, step, pair, &minimum)) {
		return(false);
	}
	Rml::Element * const first = pair.First;
	Rml::Element * const second = pair.Second;

	float const ratio = context->GetDensityIndependentPixelRatio();
	float const bottom = first->GetAbsoluteOffset(Rml::BoxArea::Border).y + first->GetBox().GetSize(Rml::BoxArea::Border).y;
	float const gap = (second->GetAbsoluteOffset(Rml::BoxArea::Border).y - bottom) / ratio;
	DebugString("AUTOTEST gap %s %s %.0fdp (min %.0fdp): %d\n", pair.FirstId.c_str(), pair.SecondId.c_str(), gap, minimum, gap >= minimum ? 1 : 0);
	return(false);
}


// "id id" logs how far the second element's horizontal centre lies from the first's, in dp, and the first's width as a share of the second's.
bool Step_Centred(Rml::Context * context, UIStepType const & step, long long)
{
	ElementPair pair;
	if (!Find_Element_Pair(context, step, pair)) {
		return(false);
	}
	Rml::Element * const first = pair.First;
	Rml::Element * const second = pair.Second;

	float const ratio = context->GetDensityIndependentPixelRatio();
	Rml::Vector2f const a_size = first->GetBox().GetSize(Rml::BoxArea::Border);
	Rml::Vector2f const b_size = second->GetBox().GetSize(Rml::BoxArea::Border);
	float const a_centre = first->GetAbsoluteOffset(Rml::BoxArea::Border).x + a_size.x / 2.0f;
	float const b_centre = second->GetAbsoluteOffset(Rml::BoxArea::Border).x + b_size.x / 2.0f;
	DebugString("AUTOTEST centred %s %s off %.1fdp width %.0f%%\n", pair.FirstId.c_str(), pair.SecondId.c_str(), (a_centre - b_centre) / ratio,
		b_size.x > 0.0f ? a_size.x * 100.0f / b_size.x : 0.0f);
	return(false);
}


// "id id" logs the size in dp of two elements and whether they match: AUTOTEST samesize <id> <w>x<h>dp | <id> <w>x<h>dp: 1 or 0.
bool Step_Samesize(Rml::Context * context, UIStepType const & step, long long)
{
	ElementPair pair;
	if (!Find_Element_Pair(context, step, pair)) {
		return(false);
	}
	Rml::Element * const first = pair.First;
	Rml::Element * const second = pair.Second;

	float const ratio = context->GetDensityIndependentPixelRatio();
	Rml::Vector2f const a = first->GetBox().GetSize(Rml::BoxArea::Border) / ratio;
	Rml::Vector2f const b = second->GetBox().GetSize(Rml::BoxArea::Border) / ratio;
	bool const same = std::fabs(a.x - b.x) < 0.6f && std::fabs(a.y - b.y) < 0.6f;
	DebugString("AUTOTEST samesize %s %.0fx%.0fdp | %s %.0fx%.0fdp: %d\n", pair.FirstId.c_str(), a.x, a.y, pair.SecondId.c_str(), b.x, b.y, same ? 1 : 0);
	return(false);
}


// "id id" logs whether the first element lies left of the second on one row: AUTOTEST order <id> <id> left: 1 or 0.
bool Step_Order(Rml::Context * context, UIStepType const & step, long long)
{
	ElementPair pair;
	if (!Find_Element_Pair(context, step, pair)) {
		return(false);
	}
	Rml::Element * const first = pair.First;
	Rml::Element * const second = pair.Second;

	Rml::Vector2f const a = first->GetAbsoluteOffset(Rml::BoxArea::Border);
	Rml::Vector2f const b = second->GetAbsoluteOffset(Rml::BoxArea::Border);
	bool const left = a.x + first->GetBox().GetSize(Rml::BoxArea::Border).x <= b.x + 0.5f && std::fabs(a.y - b.y) < 20.0f;
	DebugString("AUTOTEST order %s %s left: %d\n", pair.FirstId.c_str(), pair.SecondId.c_str(), left ? 1 : 0);
	return(false);
}


// "selector | selector" logs the font size in dp of the first element each CSS selector finds on a visible screen, and whether
// the two match: AUTOTEST samefont <selector> <size>dp | <selector> <size>dp: 1 or 0.
bool Step_Samefont(Rml::Context * context, UIStepType const & step, long long)
{
	size_t const bar = step.Argument.find(" | ");
	if (bar == std::string::npos) {
		Log_No_Element(step, " or no second selector");
		return(false);
	}

	std::string const selectors[2] = {step.Argument.substr(0, bar), step.Argument.substr(bar + 3)};
	float sizes[2] = {0.0f, 0.0f};
	for (int index = 0; index < 2; index++) {
		Rml::Element * element = First_Visible(context, [&](Rml::ElementDocument * document) { return document->QuerySelector(selectors[index]); });
		if (element == nullptr) {
			Log_No_Element(step, "");
			return(false);
		}
		sizes[index] = element->GetComputedValues().font_size() / context->GetDensityIndependentPixelRatio();
	}
	DebugString("AUTOTEST samefont %s %.1fdp | %s %.1fdp: %d\n", selectors[0].c_str(), sizes[0], selectors[1].c_str(), sizes[1],
		std::fabs(sizes[0] - sizes[1]) < 0.1f ? 1 : 0);
	return(false);
}


// "id" logs the value a drop-down or other form control holds: AUTOTEST value <id> <value>.
bool Step_Value(Rml::Context * context, UIStepType const & step, long long)
{
	Rml::Element * element = Find_Element(context, step.Argument);
	Rml::ElementFormControl * control = rmlui_dynamic_cast<Rml::ElementFormControl *>(element);
	if (control == nullptr) {
		Log_No_Element(step, "");
	} else {
		DebugString("AUTOTEST value %s %s\n", step.Argument.c_str(), control->GetValue().c_str());
	}
	return(false);
}


// "selector" logs the text of the first element a CSS selector finds on a visible screen: AUTOTEST text <selector> <text>.
bool Step_Text(Rml::Context * context, UIStepType const & step, long long)
{
	Rml::Element * element = First_Visible(context, [&step](Rml::ElementDocument * document) { return document->QuerySelector(step.Argument); });
	if (element == nullptr) {
		Log_No_Element(step, "");
	} else {
		DebugString("AUTOTEST text %s %s\n", step.Argument.c_str(), Plain_Text(element).c_str());
	}
	return(false);
}


// "id [fx fy]" moves the pointer without pressing to the middle of the element, or to a point given as fractions of its box, which
// may lie outside it, as the open list of a drop-down does. The hover state and the tip lines follow as for a player.
bool Step_Hover(Rml::Context * context, UIStepType const & step, long long now)
{
	std::istringstream fields(step.Argument);
	std::string id;
	float fx = 0.5f;
	float fy = 0.5f;
	fields >> id;
	if (float x, y; fields >> x >> y) {
		fx = x;
		fy = y;
	}
	Rml::Element * element = Find_Element(context, id);
	if (element == nullptr) {
		Log_No_Element(step, "");
		return(false);
	}
	Rml::Vector2f const origin = element->GetAbsoluteOffset(Rml::BoxArea::Border);
	Rml::Vector2f const size = element->GetBox().GetSize(Rml::BoxArea::Border);
	context->ProcessMouseMove((int)(origin.x + size.x * fx), (int)(origin.y + size.y * fy), 0);
	return(Settle(now));
}


// "id" gives the element the keyboard focus, as Tab would, and marks the keyboard as in use.
bool Step_Focus(Rml::Context * context, UIStepType const & step, long long now)
{
	Rml::Element * element = Find_Element(context, step.Argument);
	if (element == nullptr) {
		Log_No_Element(step, "");
		return(false);
	}
	element->Focus();
	return(Settle(now));
}


// Splits a step's argument into a CSS selector and the word after the last space, and finds the first element the selector
// matches on a visible screen. False, with the problem logged, when there is no word or no such element.
static bool Find_By_Selector_And_Word(Rml::Context * context, UIStepType const & step, char const * missing_word, std::string & selector,
	std::string & word, Rml::Element * & element)
{
	size_t const bar = step.Argument.rfind(' ');
	if (bar == std::string::npos) {
		Log_No_Element(step, missing_word);
		return(false);
	}
	selector = step.Argument.substr(0, bar);
	word = step.Argument.substr(bar + 1);
	element = First_Visible(context, [&](Rml::ElementDocument * document) { return document->QuerySelector(selector); });
	if (element == nullptr) {
		Log_No_Element(step, "");
		return(false);
	}
	return(true);
}


// "selector attribute" logs an attribute of the first element a CSS selector finds on a visible screen:
// AUTOTEST attr <selector> <attribute> <value>, or (none) when the element lacks it.
bool Step_Attr(Rml::Context * context, UIStepType const & step, long long)
{
	std::string selector;
	std::string attribute;
	Rml::Element * element = nullptr;
	if (Find_By_Selector_And_Word(context, step, " or no attribute", selector, attribute, element)) {
		DebugString("AUTOTEST attr %s %s %s\n", selector.c_str(), attribute.c_str(), element->GetAttribute<Rml::String>(attribute, "(none)").c_str());
	}
	return(false);
}


// "selector property" logs a style property of the first element a CSS selector finds on a visible screen, as its style sheets set
// it for the state the element is in now: AUTOTEST style <selector> <property> <value>, or (none) when no rule sets it.
bool Step_Style(Rml::Context * context, UIStepType const & step, long long)
{
	std::string selector;
	std::string property;
	Rml::Element * element = nullptr;
	if (Find_By_Selector_And_Word(context, step, " or no property", selector, property, element)) {
		Rml::Property const * value = element->GetProperty(property);
		DebugString("AUTOTEST style %s %s %s\n", selector.c_str(), property.c_str(), value != nullptr ? value->ToString().c_str() : "(none)");
	}
	return(false);
}


// "join|leave|message|start|ready [own] [ignored] [guest] [plain]" raises the lobby alert of that name, as a room does when its
// players change, and logs it as AUTOTEST lobby alert <name> sound=<0|1> flash=<0|1> front=<0|1>. By default the event comes from another
// player in the player's own room, with a message that names the player; the words own, ignored, guest (the player does not host)
// plain (the message does not name the player), front and away (the window is in front, or behind another) change that. Without front or away the real focus counts.
bool Step_Cue(Rml::Context *, UIStepType const & step, long long)
{
	std::istringstream words(step.Argument);
	std::string name;
	words >> name;
	for (UILobbyCue cue : {UILobbyCue::JOIN, UILobbyCue::LEAVE, UILobbyCue::MESSAGE, UILobbyCue::START, UILobbyCue::READY}) {
		if (name == UI_Lobby_Cue_Name(cue)) {
			UILobbyEvent event;
			event.Cue = cue;
			event.Host = true;
			event.Mentioned = true;
			for (std::string flag; words >> flag;) {
				event.Own |= flag == "own";
				event.Ignored |= flag == "ignored";
				event.Host &= flag != "guest";
				event.Mentioned &= flag != "plain";
				if (flag == "away" || flag == "front") {
					event.InFront = (flag == "front");
				}
			}
			UI_Lobby_Alert(event);
			return(false);
		}
	}
	DebugString("UISCRIPT   cue %s: no such cue\n", step.Argument.c_str());
	return(false);
}


// "played <map file>" notes a game on the map for the map picker's Recent list, "won <map file> [level]" records a won campaign
// mission at the difficulty level (0 Easy, 1 Normal, 2 Hard; none when left out) and "forget" clears the won missions, as a game would, so a script can set up what the lists show.
bool Step_Played(Rml::Context *, UIStepType const & step, long long)
{
	UI_Map_Played(step.Argument.c_str());
	return(false);
}


bool Step_Won(Rml::Context *, UIStepType const & step, long long)
{
	std::size_t const space = step.Argument.find(' ');
	int const level = space == std::string::npos ? UIMissionProgressClass::LEVEL_UNKNOWN : std::atoi(step.Argument.c_str() + space + 1);
	UI_Mission_Won(step.Argument.substr(0, space).c_str(), level);
	return(false);
}


bool Step_Forget(Rml::Context *, UIStepType const &, long long)
{
	UI_Mission_Progress_Forget();
	return(false);
}


// "stat <skirmish|network|campaign> <won|lost|left> <country> <map> <score or -> <seconds>" adds a match to the statistics, as a game
// would when it ends, and "forgetstats" resets the figures of the game in force. An underscore in the map stands for a space.
bool Step_Stat(Rml::Context *, UIStepType const & step, long long)
{
	std::istringstream words(step.Argument);
	std::string kind, result, country, map, score;
	long long seconds = 0;
	words >> kind >> result >> country >> map >> score >> seconds;

	UIStatsMatchType match;
	match.Kind = kind == "campaign" ? UI_STATS_CAMPAIGN : kind == "network" ? UI_STATS_NETWORK : UI_STATS_SKIRMISH;
	match.Result = result == "won" ? UI_STATS_WON : result == "lost" ? UI_STATS_LOST : UI_STATS_LEFT;
	match.Country = country;
	match.Map = map;
	std::replace(match.Map.begin(), match.Map.end(), '_', ' ');
	match.Score = score == "-" ? -1 : std::atoll(score.c_str());
	match.Seconds = seconds;
	match.Date = "2026-12-19";
	match.UnitsDestroyed = 12;
	match.BuildingsDestroyed = 3;
	match.UnitsLost = 5;
	match.BuildingsLost = 1;
	UI_Stats_Add_For_Test(match);
	return(false);
}


bool Step_Forgetstats(Rml::Context *, UIStepType const &, long long)
{
	UI_Stats_Reset();
	return(false);
}


// "selector" logs how many elements of the visible screens a CSS selector finds: AUTOTEST count <selector> <n>.
bool Step_Count(Rml::Context * context, UIStepType const & step, long long)
{
	int count = 0;
	for (int index = 0; index < context->GetNumDocuments(); index++) {
		Rml::ElementDocument * document = context->GetDocument(index);
		if (document != nullptr && document->IsVisible()) {
			Rml::ElementList found;
			document->QuerySelectorAll(found, step.Argument);
			for (Rml::Element * element : found) {
				count += element->IsVisible(true) ? 1 : 0;
			}
		}
	}
	DebugString("AUTOTEST count %s %d\n", step.Argument.c_str(), count);
	return(false);
}


// "Key Key ..." logs the value each named client setting holds now: AUTOTEST setting <Key> <value>, in one line.
bool Step_Setting(Rml::Context *, UIStepType const & step, long long)
{
	std::string line = "AUTOTEST setting";
	std::istringstream keys(step.Argument);
	for (std::string key; keys >> key; ) {
		auto const found = std::find_if(Option_Settings().begin(), Option_Settings().end(), [&](Setting<OptionsClass> const & setting) { return(key == setting.Key); });
		line += " " + key + "=" + (found == Option_Settings().end() ? std::string("?") : std::to_string(Setting_Value(*found, Options)));
	}
	DebugString("%s\n", line.c_str());
	return(false);
}


// Logs how many warnings and errors RmlUi has reported so far, as AUTOTEST ui problems <count>.
bool Step_Problems(Rml::Context *, UIStepType const &, long long)
{
	DebugString("AUTOTEST ui problems %d\n", UI_Problem_Count());
	return(false);
}


bool Step_Hudrows(Rml::Context *, UIStepType const &, long long)
{
	DebugString("AUTOTEST hud rows %d saved %d\n", Hud_Rows(), Options.SidebarRows);
	return(false);
}


// "<x> <y> [<speed x> <speed y>]": puts the menu battle's view at a map pixel and pans from there, in map pixels a second.
bool Step_Battlepan(Rml::Context *, UIStepType const & step, long long)
{
	int x = 0;
	int y = 0;
	double speedx = 0.0;
	double speedy = 0.0;
	if (std::sscanf(step.Argument.c_str(), "%d %d %lf %lf", &x, &y, &speedx, &speedy) < 2) {
		DebugString("UISCRIPT   battlepan needs a map pixel\n");
		return(false);
	}
	Shellmap_Pan_Camera(x, y, speedx, speedy);
	return(false);
}


// Logs the view zoom and speed, as the viewstate game step does.
bool Step_Battleview(Rml::Context *, UIStepType const &, long long)
{
	Shellmap_Log_View();
	return(false);
}


// Starts the update check for an installed build and a local feed, as the title menu does from the install record.
bool Step_Updatecheck(Rml::Context *, UIStepType const & step, long long)
{
	std::string::size_type const space = step.Argument.find(' ');
	if (space == std::string::npos) {
		DebugString("UISCRIPT updatecheck needs a build and a feed\n");
		return(false);
	}
	Update_Check_Begin(step.Argument.substr(0, space), step.Argument.substr(space + 1));
	return(false);
}


std::vector<std::filesystem::path> MadeMods;

// "<folder>": copies each mod folder inside <folder>, below the script's folder, into the Mods folder beside the game, so the
// Mods page can be tried with small made-up mods. "clean" removes the copies again.
bool Step_Modsmake(Rml::Context *, UIStepType const & step, long long)
{
	std::error_code error;
	for (std::filesystem::path const & made : MadeMods) {
		std::filesystem::remove_all(made, error);
	}
	MadeMods.clear();
	if (step.Argument == "clean" || step.Argument.empty()) {
		return(false);
	}

	std::filesystem::path const source = std::filesystem::absolute(AutoTest_Input_Path(step.Argument), error);
	std::filesystem::create_directories("Mods", error);
	for (std::filesystem::directory_entry const & mod : std::filesystem::directory_iterator(source, error)) {
		if (!mod.is_directory()) {
			continue;
		}
		std::filesystem::path const target = std::filesystem::path("Mods") / mod.path().filename();
		std::filesystem::remove_all(target, error);
		std::filesystem::copy(mod.path(), target, std::filesystem::copy_options::recursive, error);
		MadeMods.push_back(target);
		DebugString("UISCRIPT made mod %s%s\n", mod.path().filename().string().c_str(), error ? " failed" : "");
	}
	return(false);
}


// "<path>": the Mods page's next Install from zip or folder takes this path, below the script's folder, without asking.
bool Step_Modsource(Rml::Context *, UIStepType const & step, long long)
{
	std::error_code error;
	Mod_Pick_Next(std::filesystem::absolute(AutoTest_Input_Path(step.Argument), error).string());
	return(false);
}


// "<path>": a file or folder below the script's folder is dropped on the window. "modsmake clean" removes the
// mission pack of that name again.
bool Step_Drop(Rml::Context *, UIStepType const & step, long long)
{
	std::error_code error;
	std::filesystem::path const path = std::filesystem::absolute(AutoTest_Input_Path(step.Argument), error);
	std::filesystem::path const installed = std::filesystem::path("Mods") / path.stem();
	if (!std::filesystem::exists(installed, error)) {
		MadeMods.push_back(installed);
	}
	Dropped_File_Set(path.string());
	return(false);
}


// "<address or path>": the Browse view reads the mod list from there instead of the address in content.ini, and the
// links it would open are logged. Without an argument the normal address returns.
bool Step_Modlist(Rml::Context *, UIStepType const & step, long long)
{
	bool const text = step.Argument.rfind("http", 0) == 0 || step.Argument == "forget" || step.Argument.empty();
	std::error_code error;
	Mod_List_Test(text ? step.Argument : std::filesystem::absolute(AutoTest_Input_Path(step.Argument), error).string());
	return(false);
}


std::filesystem::path ModDownloadsFolder;

// "<path>": the Browse view watches this folder, below the script's folder, instead of the Downloads folder. "temp" is a
// new empty folder in the temporary folder.
bool Step_Moddownloads(Rml::Context *, UIStepType const & step, long long)
{
	std::error_code error;
	if (step.Argument == "temp") {
		ModDownloadsFolder = std::filesystem::temp_directory_path(error) / "openyr-mod-downloads-test";
		std::filesystem::remove_all(ModDownloadsFolder, error);
		std::filesystem::create_directories(ModDownloadsFolder, error);
	} else if (!step.Argument.empty()) {
		ModDownloadsFolder = std::filesystem::absolute(AutoTest_Input_Path(step.Argument), error);
	} else {
		ModDownloadsFolder.clear();
	}
	Mod_Downloads_Test(ModDownloadsFolder.string());
	return(false);
}


// "<file>": starts a download in the watched folder, as a browser does, by copying the file there under the name
// <file>.crdownload. "finish" renames every .crdownload file there to its final name.
bool Step_Moddrop(Rml::Context *, UIStepType const & step, long long)
{
	std::error_code error;
	if (ModDownloadsFolder.empty()) {
		DebugString("UISCRIPT moddrop needs moddownloads first\n");
		return(false);
	}
	if (step.Argument == "finish") {
		std::vector<std::filesystem::path> partial;
		for (std::filesystem::directory_iterator it(ModDownloadsFolder, error), end; !error && it != end; it.increment(error)) {
			if (it->path().extension() == ".crdownload") {
				partial.push_back(it->path());
			}
		}
		for (std::filesystem::path const & path : partial) {
			std::filesystem::path done = path;
			std::filesystem::rename(path, done.replace_extension(), error);
		}
	} else {
		std::filesystem::path const source = std::filesystem::absolute(AutoTest_Input_Path(step.Argument), error);
		std::filesystem::copy_file(source, ModDownloadsFolder / (source.filename().string() + ".crdownload"), std::filesystem::copy_options::overwrite_existing, error);
	}
	return(false);
}


// "[refusals]": the next present reports a lost graphics device, and the next refusals restarts fail.
bool Step_Devicelost(Rml::Context *, UIStepType const & step, long long)
{
	Video_Simulate_Device_Loss(std::atoi(step.Argument.c_str()));
	return(false);
}


bool Step_Devicestate(Rml::Context *, UIStepType const &, long long)
{
	Video_Log_Device_State();
	return(false);
}


// "0" or "1": presents are skipped as for a minimised window while it is 1.
bool Step_Minimised(Rml::Context *, UIStepType const & step, long long)
{
	Video_Pretend_Minimized(std::atoi(step.Argument.c_str()) != 0);
	return(false);
}


// A dialog no menu path reaches, filled with sample data (see ui/dialogpreview.h).
bool Step_Preview(Rml::Context *, UIStepType const & step, long long)
{
	if (!UI_Show_Sample_Dialog(step.Argument)) {
		DebugString("UISCRIPT   no preview named %s\n", step.Argument.c_str());
	}
	return(false);
}


// "<fps|all|0> [name]": starts or stops the frame dump of the autotest (see AutoTest_Frame_Dump).
bool Step_Framedump(Rml::Context *, UIStepType const & step, long long)
{
	AutoTest_Frame_Dump(step.Argument.c_str());
	return(false);
}


// The next save load fails after it has taken the running game down, as a save with an orphan pointer does.
bool Step_Failload(Rml::Context *, UIStepType const &, long long)
{
	Swizzler.Fail_Next_Resolve();
	return(false);
}


// Every save of that file of the user folder fails, as on a full disk, until the step names the file again. A folder stands
// where the temporary file would be written; the folder in it keeps a failed save from removing it.
bool Step_Failsave(Rml::Context *, UIStepType const & step, long long)
{
	std::filesystem::path const obstacle = User_File_Write_Name(step.Argument.c_str()) + ".tmp";
	std::error_code error;
	if (std::filesystem::is_directory(obstacle, error)) {
		std::filesystem::remove(obstacle / "kept", error);
		std::filesystem::remove(obstacle, error);
	} else {
		std::filesystem::create_directories(obstacle / "kept", error);
	}
	return(false);
}


bool Step_Leftovers(Rml::Context *, UIStepType const &, long long)
{
	AutoTest_Log_Leftovers();
	return(false);
}


bool Step_Quit(Rml::Context *, UIStepType const &, long long)
{
	DebugString("UISCRIPT quit\n");
	std::exit(0);
}


// Closes the game's window, as its close button and Alt+F4 do.
bool Step_Closewindow(Rml::Context *, UIStepType const &, long long)
{
	AutoTest_Close_Window();
	return(false);
}


StepHandler Find_Step_Handler(std::string const & command)
{
	static struct { char const * Command; StepHandler Handler; } const handlers[] = {
		{"wait", Step_Wait},
		{"shot", Step_Shot},
		{"measure", Step_Measure},
		{"frames", Step_Frames},
		{"battlerate", Step_Battlerate},
		{"battleoutcome", Step_Battleoutcome},
		{"ids", Step_Ids},
		{"box", Step_Box},
		{"audit", Step_Audit},
		{"overflow", Step_Overflow},
		{"click", Step_Click},
		{"set", Step_Set},
		{"pointer", Step_Pointer},
		{"xbutton", Step_Xbutton},
		{"wclick", Step_Wclick},
		{"press", Step_Press},
		{"choose", Step_Choose},
		{"key", Step_Key},
		{"wkey", Step_Wkey},
		{"keydown", Step_Keydown_Or_Keyup},
		{"keyup", Step_Keydown_Or_Keyup},
		{"theme", Step_Theme},
		{"stall", Step_Stall},
		{"longestpass", Step_Longestpass},
		{"command", Step_Command},
		{"movie", Step_Movie},
		{"checked", Step_Checked},
		{"disabled", Step_Disabled},
		{"shown", Step_Shown},
		{"inside", Step_Inside},
		{"value", Step_Value},
		{"text", Step_Text},
		{"hover", Step_Hover},
		{"focus", Step_Focus},
		{"attr", Step_Attr},
		{"style", Step_Style},
		{"count", Step_Count},
		{"cue", Step_Cue},
		{"played", Step_Played},
		{"won", Step_Won},
		{"forget", Step_Forget},
		{"stat", Step_Stat},
		{"forgetstats", Step_Forgetstats},
		{"selected", Step_Selected},
		{"rightedge", Step_Rightedge},
		{"gap", Step_Gap},
		{"samesize", Step_Samesize},
		{"centred", Step_Centred},
		{"order", Step_Order},
		{"samefont", Step_Samefont},
		{"setting", Step_Setting},
		{"problems", Step_Problems},
		{"hudrows", Step_Hudrows},
		{"hudlayout", Step_Hudlayout},
		{"settingsfile", Step_Settingsfile},
		{"drag", Step_Drag},
		{"hudtexts", Step_Hudtexts},
		{"battleview", Step_Battleview},
		{"battlepan", Step_Battlepan},
		{"drop", Step_Drop},
		{"modsource", Step_Modsource},
		{"modsmake", Step_Modsmake},
		{"modlist", Step_Modlist},
		{"moddownloads", Step_Moddownloads},
		{"moddrop", Step_Moddrop},
		{"updatecheck", Step_Updatecheck},
		{"devicelost", Step_Devicelost},
		{"devicestate", Step_Devicestate},
		{"minimised", Step_Minimised},
		{"preview", Step_Preview},
		{"framedump", Step_Framedump},
		{"failload", Step_Failload},
		{"failsave", Step_Failsave},
		{"leftovers", Step_Leftovers},
		{"quit", Step_Quit},
		{"closewindow", Step_Closewindow},
	};
	for (auto const & entry : handlers) {
		if (command == entry.Command) {
			return(entry.Handler);
		}
	}
	return(nullptr);
}

}	// namespace


void UIScript_Add(std::string const & command, std::string const & argument)
{
	Steps.push_back(UIStepType{command, argument});
}


void UIScript_Log_Hud_Texts(void)
{
	if (Rml::Context * context = UIShell.Rml_Context()) {
		Log_Hud_Document_Texts(context);
	}
}


void UIScript_Log_Hud_Classes(std::string const & ids)
{
	Rml::Context * context = UIShell.Rml_Context();
	for (std::string const & id : Split_List(ids, ' ', TRIM_SPACE_TAB, true)) {
		Rml::Element * element = context != nullptr ? Find_Element(context, id) : nullptr;
		if (element == nullptr) {
			DebugString("AUTOTEST   hudclass %s missing\n", id.c_str());
		} else {
			// Sorted, since the order of the classes depends on the order the bindings set them in.
			std::vector<std::string> names = Split_List(element->GetClassNames(), ' ', TRIM_SPACE_TAB, true);
			std::sort(names.begin(), names.end());
			std::string classes;
			for (std::string const & name : names) {
				classes += (classes.empty() ? "" : " ") + name;
			}
			DebugString("AUTOTEST   hudclass %s [%s]\n", id.c_str(), classes.c_str());
		}
	}
}


void UIScript_Log_Hud_Fonts(std::string const & ids)
{
	Rml::Context * context = UIShell.Rml_Context();
	for (std::string const & id : Split_List(ids, ' ', TRIM_SPACE_TAB, true)) {
		Rml::Element * element = context != nullptr ? Find_Element(context, id) : nullptr;
		if (element == nullptr) {
			DebugString("AUTOTEST   hudfont %s missing\n", id.c_str());
			continue;
		}
		Rml::Element * line = element->QuerySelector(".line");
		Rml::Element * text = (line != nullptr) ? line : element;
		Rml::Vector2f const offset = element->GetAbsoluteOffset(Rml::BoxArea::Border);
		Rml::Vector2f const size = element->GetBox().GetSize(Rml::BoxArea::Border);
		Rml::Style::ComputedValues const & values = text->GetComputedValues();
		DebugString("AUTOTEST   hudfont %s family %s weight %d size %.0f text at %.0f in box %.0f,%.0f %.0fx%.0f\n", id.c_str(),
			values.font_family().c_str(), (int)values.font_weight(), values.font_size(),
			text->GetAbsoluteOffset(Rml::BoxArea::Content).x - offset.x, offset.x, offset.y, size.x, size.y);
	}
}


bool UIScript_Pending(void)
{
	return(Next < Steps.size());
}


/// <summary>
/// Carries out the menu steps that are due. A step that opens a screen running its own loop
/// returns only when that screen closes, and the steps after it run from that loop's ticks.
/// Steps: wait (milliseconds), waitfor (an element id, then optionally the seconds to wait for it, 20 when not given), waitbutton (a button's label, then optionally the seconds, as waitfor), waittext (as choose finds it, then optionally the seconds), briefing (clicks the mission
/// briefing's More button until its Resume button shows, then Resume; waits up to 120 seconds, or the number it is given), click (an element
/// id), pointer (an element id and two fractions of its box, where the mouse is pressed and released),
/// waitgame (a frame, and the most seconds to wait, 120 when left out: waits until a match that starts after the step, or one that is not that far yet, reaches the frame),
/// set (a slider's id and the value to give it, separated by a space; a text box's id alone empties it),
/// xbutton (an element id and 1 or 2: a press of Mouse 4 or Mouse 5 at its centre, through the window events),
/// wclick (an element id: a left click at its centre, through the window events),
/// press (a button's label, ignoring case), choose (the text of a list row or drop-down entry, or "id|text" to look only
/// inside the element with that id; text ending in * matches a start), key (escape, return, tab, space, page up or down, an arrow, a letter, a digit, shift
/// or ctrl, with ctrl+, shift+ or alt+ in front to hold that key),
/// style (a selector and a style property: logs the property's value as the style sheets set it), frames (logs the game frame count and the clock), battlerate (start, or the lowest and highest frames a second the menu battle may have run at since the start: logs PASS or FAIL), keydown and keyup (a key name, pressed or released, with the
/// shift, ctrl and alt keys that keydown holds), inside (an element id and optionally a container id: logs whether the element lies wholly inside the container, or the screen), shot (a name for a .tga in the screenshots folder), ids (logs the ids and buttons of every
/// visible screen), box (logs where an element and each element around it lie), theme (sets the menu tint to allied, soviet, yuri or random, as the MenuTheme setting does), movie (plays the
/// movie of that file name, as a campaign does), stall (milliseconds to hold the main thread
/// without pumping messages, for testing the hang watchdog), longestpass (nothing, or milliseconds: logs whether each pass since the last such step was shorter), command (runs the registered command of that
/// name, as its key does; the in-game script's command step cannot run while a replay is paused), updatecheck (an installed
/// build such as beta33 and a local feed file, separated by a space: starts the update check the title menus start from the
/// install record), modsource (a zip or folder path the Mods page's next Install from zip or folder takes without asking), battleoutcome (defeat, or nothing: logs the menu battle's houses flagged to win or lose), battleview (logs the menu battle's view zoom, map view size and speed), battlepan (a map pixel and a speed for the menu battle's camera), preview (opens the dialog of that name with sample data: message, confirm, version, abort, desync, desync-wait, reconnect or reconnect-hide), failload (the next save load fails after it took the running game down), failsave (every save of that file of the user folder fails until the step names it again), leftovers (logs what of the last game is still there) and quit.
/// </summary>
void UIScript_Tick(Rml::Context * context)
{
	if (context == nullptr) {
		return;
	}

	long long const pass = Monotonic_Milliseconds();
	LongestPass = LastPass > 0 ? std::max(LongestPass, pass - LastPass) : 0;
	LastPass = pass;

	WaitTicks = std::max(0, WaitTicks - 1);
	while (Next < Steps.size()) {
		long long const now = Monotonic_Milliseconds();
		if (now < WaitUntil || WaitTicks > 0) {
			return;
		}

		UIStepType const step = Steps[Next];

		if (step.Command == "waitgame") {
			std::string target = step.Argument;
			int seconds = 120;
			Split_Seconds(target, seconds);
			if (WaitForSince == 0) {
				WaitForSince = now;
				WaitGameFrame = Frame;
				WaitGameFresh = false;
			}
			bool const reached = Game_Reached(std::atoi(target.c_str()));
			if (!reached && now - WaitForSince < seconds * 1000LL) {
				return;
			}
			DebugString("UISCRIPT waitgame %s: %s\n", target.c_str(), reached ? "reached" : "not reached in time");
			WaitForSince = 0;
			Next++;
			continue;
		}

		if (step.Command == "waitfor" || step.Command == "waitbutton" || step.Command == "waittext") {
			std::string target = step.Argument;
			int seconds = 20;
			Split_Seconds(target, seconds);
			if (WaitForSince == 0) {
				WaitForSince = now;
			}
			Rml::Element const * found = step.Command == "waitbutton" ? Find_Button(context, target)
				: step.Command == "waittext" ? Find_Named_Text(context, target) : Find_Element(context, target);
			bool const present = found != nullptr;
			if (!present) {
				if (now - WaitForSince < seconds * 1000LL) {
					return;
				}
				DebugString("UISCRIPT %s %s: not found after %d seconds\n", step.Command.c_str(), target.c_str(), seconds);
			} else {
				DebugString("UISCRIPT %s %s: found\n", step.Command.c_str(), target.c_str());
			}
			WaitForSince = 0;
			Next++;
			continue;
		}

		if (step.Command == "briefing") {
			int seconds = std::atoi(step.Argument.c_str());
			seconds = (seconds > 0) ? seconds : 120;
			if (WaitForSince == 0) {
				WaitForSince = now;
			}
			Rml::Element * resume = Find_Element(context, "resume");
			if (resume == nullptr || !resume->IsVisible()) {
				Rml::Element * more = Find_Element(context, "more");
				if (more != nullptr && more->IsVisible()) {
					DebugString("UISCRIPT briefing: click more\n");
					more->Click();
					WaitUntil = now + 300;
					return;
				}
				if (now - WaitForSince < seconds * 1000LL) {
					return;
				}
				DebugString("UISCRIPT briefing: no Resume button after %d seconds\n", seconds);
			} else {
				DebugString("UISCRIPT briefing: click resume\n");
				resume->Click();
				WaitUntil = now + 300;
			}
			WaitForSince = 0;
			Next++;
			return;
		}

		// The step is consumed before it acts, so a screen it opens continues with the next one.
		Next++;
		DebugString("UISCRIPT %s %s\n", step.Command.c_str(), step.Argument.c_str());

		StepHandler const handler = Find_Step_Handler(step.Command);
		if (handler == nullptr) {
			DebugString("UISCRIPT   unknown step %s\n", step.Command.c_str());
		} else if (handler(context, step, now)) {
			return;
		}
	}
}


bool UIScript_Fullscreen_Tick(void)
{
	WaitTicks = std::max(0, WaitTicks - 1);
	while (Next < Steps.size()) {
		long long const now = Monotonic_Milliseconds();
		if (now < WaitUntil || WaitTicks > 0) {
			return(false);
		}

		UIStepType const step = Steps[Next];
		if (step.Command == "wait") {
			Next++;
			WaitUntil = now + std::atoi(step.Argument.c_str());
			return(false);
		} else if (step.Command == "shot") {
			Next++;
			DebugString("UISCRIPT %s %s\n", step.Command.c_str(), step.Argument.c_str());
			ShotPath = Screenshot_Name((step.Argument + ".tga").c_str());
			Backend_Request_Window_Capture(ShotPath.c_str());
			Video_Mark_Overlay_Dirty();
			WaitUntil = now + 500;
			return(false);
		} else if (step.Command == "measure") {
			Next++;
			DebugString("UISCRIPT %s %s\n", step.Command.c_str(), step.Argument.c_str());
			Step_Measure(nullptr, step, now);
			return(false);
		} else if (step.Command == "devicelost" || step.Command == "devicestate") {
			Next++;
			DebugString("UISCRIPT %s %s\n", step.Command.c_str(), step.Argument.c_str());
			Find_Step_Handler(step.Command)(nullptr, step, now);
			return(false);
		} else if (step.Command == "focus") {
			// "0" or "1": the game window counts as out of focus or in it, which a run that hides its window never otherwise sees.
			Next++;
			DebugString("UISCRIPT %s %s\n", step.Command.c_str(), step.Argument.c_str());
			GameInFocus = std::atoi(step.Argument.c_str()) != 0;
			return(false);
		} else if (step.Command == "key" && step.Argument == "escape") {
			Next++;
			DebugString("UISCRIPT %s %s\n", step.Command.c_str(), step.Argument.c_str());
			return(true);
		} else if (step.Command == "quit") {
			DebugString("UISCRIPT quit\n");
			std::exit(0);
		}
		return(false);
	}
	return(false);
}
