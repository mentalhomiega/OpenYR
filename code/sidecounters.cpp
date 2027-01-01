/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "sidecounters.h"

#include "_map.h"
#include "_uicontrol.h"
#include "building.h"
#include "cctooltip.h"
#include "csf.h"
#include "dialog.h"
#include "framesample.h"
#include "phobosplayer.h"
#include "globals.h"
#include "house.h"
#include "interfacekeys.h"
#include "hud.h"
#include "_rules.h"
#include "goptions.h"
#include "rules.h"
#include "scheme.h"
#include "side.h"
#include "sidebar.h"
#include "stimer.h"
#include "surface.h"
#include "techno.h"
#include "techtype.h"
#include "uicolors.h"
#include "uicontrol.h"
#include "unit.h"
#include "unittype.h"

#include "color.hh"
#include "watchview.h"

#include <optional>
#include <string>


namespace {

enum CounterColorType {
	COUNTER_GREEN,
	COUNTER_YELLOW,
	COUNTER_RED,
	COUNTER_GREY
};

// What the counters last counted.
struct CountedType
{
	int Output = 0;
	int Drain = 0;
	bool IsBlackout = false;
	int Active = 0;
	int Total = 0;
	int Weeds = 0;
};

CountedType Counted;
int LastHarvesterFrame = -TICKS_PER_SECOND;


enum CounterType {
	COUNTER_POWER,
	COUNTER_HARVESTERS,
	COUNTER_WEEDS,
	COUNTER_COUNT
};


// Does uimd.ini show the counter in so many words, as Phobos reads it? The player's own file can still hide it.
bool Is_Shown_By_Mod(int which)
{
	SidebarInterfaceKeys const & keys = UIControls.SidebarKeys;
	switch (which) {
		case COUNTER_POWER:
			return(keys.IsPowerDelta.value_or(false) && PhobosPlayer.IsPowerDelta);
		case COUNTER_HARVESTERS:
			return(keys.IsHarvesterCounter.value_or(false) && PhobosPlayer.IsHarvesterCounter);
		default:
			return(keys.IsWeedsCounter && PhobosPlayer.IsWeedsCounter);
	}
}


// Is the counter on screen? The option shows it unless the file said no, and a force shows it whatever either says.
bool Counter_Shown(int which)
{
	if (Rule == NULL) {
		return(false);
	}
	if (Is_Shown_By_Mod(which)) {
		return(true);
	}
	if (which == COUNTER_WEEDS) {
		return(false);
	}
	bool const forced = which == COUNTER_POWER ? (UIControls.IsPowerDeltaForced || Rule->IsPowerDeltaForced) : (UIControls.IsHarvesterCounterForced || Rule->IsHarvesterCounterForced);
	bool const allowed = which == COUNTER_POWER ? UIControls.IsPowerDeltaAllowed : UIControls.IsHarvesterCounterAllowed;
	return(forced || (Options.ShowSidebarCounters && allowed));
}


bool Counters_Apply(void)
{
	return(PlayerPtr != NULL && GameActive && ScenarioActive && !Debug_Map && !Is_Watching_Match() && Map.IsSidebarActive);
}


void Count_Harvesters(int & active, int & total)
{
	active = 0;
	total = 0;
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass const * techno = Technos[index];
		if (techno == NULL || !techno->IsActive || techno->IsInLimbo || techno->House != PlayerPtr || !Is_Counted_Harvester(*techno)) {
			continue;
		}
		total++;
		active += Is_Harvester_Busy(*techno) ? 1 : 0;
	}
}


CounterColorType Power_Color(CountedType const & counted)
{
	if (counted.IsBlackout) {
		return(COUNTER_GREY);
	}
	if (counted.Output == 0 && counted.Drain == 0) {
		return(COUNTER_YELLOW);
	}
	if (counted.Drain > UIControls.PowerDeltaRed * counted.Output) {
		return(COUNTER_RED);
	}
	if (counted.Drain > UIControls.PowerDeltaYellow * counted.Output) {
		return(COUNTER_YELLOW);
	}
	return(COUNTER_GREEN);
}


CounterColorType Harvester_Color(CountedType const & counted)
{
	if (counted.Active <= UIControls.HarvesterCounterRed * counted.Total) {
		return(COUNTER_RED);
	}
	if (counted.Active <= UIControls.HarvesterCounterYellow * counted.Total) {
		return(COUNTER_YELLOW);
	}
	return(COUNTER_GREEN);
}


std::string Label_Text(std::string const & label)
{
	return(label.empty() ? std::string() : Fetch_String_UTF8(label.c_str()));
}


SideInterfaceKeys const & Side_Keys(void)
{
	static SideInterfaceKeys const none;
	SideClass const * const side = PlayerPtr != NULL ? PlayerPtr->Acted_Side() : NULL;
	return(side != NULL ? side->InterfaceKeys : none);
}


std::string Power_Text(CountedType const & counted)
{
	ToolTipInterfaceKeys const & labels = UIControls.ToolTipKeys;
	if (counted.IsBlackout && !labels.BlackoutLabel.empty()) {
		return(Label_Text(labels.BlackoutLabel));
	}
	int const delta = counted.Output - counted.Drain;
	return(Label_Text(labels.PowerLabel) + (delta >= 0 ? "+" : "") + std::to_string(delta));
}


std::string Harvester_Text(CountedType const & counted)
{
	SideInterfaceKeys const & keys = Side_Keys();
	std::string const label = Label_Text(UIControls.HarvesterCounterLabel);
	if (keys.IsHarvesterMaxHidden) {
		return(label + std::to_string(counted.Active));
	}
	if (keys.IsHarvesterMaxOnly) {
		return(label + std::to_string(counted.Total));
	}
	return(label + std::to_string(counted.Active) + "/" + std::to_string(counted.Total));
}


std::string Counter_Text(int which)
{
	switch (which) {
		case COUNTER_POWER:
			return(Power_Text(Counted));
		case COUNTER_HARVESTERS:
			return(Harvester_Text(Counted));
		default:
			return(std::to_string(Counted.Weeds));
	}
}


CounterColorType Counter_Color(int which)
{
	return(which == COUNTER_POWER ? Power_Color(Counted) : which == COUNTER_HARVESTERS ? Harvester_Color(Counted) : COUNTER_GREEN);
}


// The color a side gives the counter in its present state, or none for the stock scheme. The harvesters and the weeds take
// the side's tooltip color where a mod shows them.
std::optional<RGBClass> Side_Color(int which)
{
	SideInterfaceKeys const & keys = Side_Keys();
	CounterColorType const state = Counter_Color(which);
	std::optional<RGBClass> color;
	if (which == COUNTER_POWER) {
		std::optional<RGBClass> const colors[] = {keys.PowerGreen, keys.PowerYellow, keys.PowerRed, keys.PowerGrey};
		return(colors[state]);
	}
	if (which == COUNTER_HARVESTERS) {
		std::optional<RGBClass> const colors[] = {keys.HarvesterGreen, keys.HarvesterYellow, keys.HarvesterRed, std::nullopt};
		color = colors[state];
	} else {
		color = keys.WeedsColor;
	}
	if (!color && state == COUNTER_GREEN && Is_Shown_By_Mod(which)) {
		RGBClass border;
		ColorScheme * scheme;
		CCToolTip::Classic_Colors(border, scheme);
		color = border;
	}
	return(color);
}


char const * Colour_Name(CounterColorType colour)
{
	static char const * const NAMES[] = {"Green", "Yellow", "Red", "Grey"};
	return(NAMES[colour]);
}


void Print_Counter(Surface & surface, Rect const & clip, Point2D const & at, TextPrintType flags, int which)
{
	std::optional<UITextColorScope> scope;
	if (std::optional<RGBClass> const color = Side_Color(which)) {
		scope.emplace(color);
	}
	Fancy_Text_Print(Counter_Text(which).c_str(), surface, clip, at, Fetch_Scheme_By_Name(Colour_Name(Counter_Color(which))), TBLACK, flags);
}


TextPrintType Align_Flag(unsigned align)
{
	return(align == ObjectDisplayRules::ALIGN_CENTER ? TPF_CENTER : align == ObjectDisplayRules::ALIGN_RIGHT ? TPF_RIGHT : TextPrintType(0));
}


// The counters at the places Phobos gives them, measured from the middle of the sidebar, in the font of the credits. A mod
// that shows them has drawn its sidebar for these places.
void Print_Mod_Counter(Surface & surface, int which)
{
	static constexpr int BESIDE_CREDITS[COUNTER_COUNT] = {-70, 50, 50};
	SideInterfaceKeys const & keys = Side_Keys();
	Point2D const offset = (which == COUNTER_POWER ? keys.PowerOffset : which == COUNTER_HARVESTERS ? keys.HarvesterOffset : keys.WeedsOffset).value_or(TPoint2D<int>(0, 0));
	TextPrintType const align = Align_Flag(which == COUNTER_POWER ? keys.PowerAlign.Value : ObjectDisplayRules::ALIGN_CENTER);
	Print_Counter(surface, surface.Get_Rect(), Point2D(surface.Get_Width() / 2 + BESIDE_CREDITS[which], 2) + offset, TextPrintType(TPF_USE_GRAD_PAL | TPF_METAL12 | align), which);
}


void Print_Counters(Surface & surface, Rect const & clip, Rect const & strip, bool is_classic)
{
	TextPrintType const small = TextPrintType(TPF_FULLSHADOW | TPF_8POINT);
	for (int which = 0; which < COUNTER_COUNT; which++) {
		if (!Counter_Shown(which)) {
			continue;
		}
		if (is_classic && Is_Shown_By_Mod(which)) {
			Print_Mod_Counter(surface, which);
		} else if (which == COUNTER_POWER) {
			Print_Counter(surface, clip, Point2D(strip.X + 4, strip.Y), small, which);
		} else if (which == COUNTER_HARVESTERS) {
			Print_Counter(surface, clip, Point2D(strip.X + strip.Width - 4, strip.Y), TextPrintType(small | TPF_RIGHT), which);
		} else {
			Print_Counter(surface, clip, Point2D(strip.X + strip.Width / 2, strip.Y), TextPrintType(small | TPF_CENTER), which);
		}
	}
}

}


// Harvester.Counted says which types count. Without it those that haul ore do, and those that send out slaves.
bool Is_Counted_Harvester(TechnoClass const & techno)
{
	TechnoTypeClass const & type = *techno.TClass;
	bool const hauls = techno.RTTI == RTTI_UNIT && static_cast<UnitClass const &>(techno).Class->IsToHarvest;
	return(type.InterfaceKeys.IsHarvesterCounted.value_or(hauls || type.Enslaves != NULL));
}


// A unit is at work while it is gathering, heading for the refinery, unloading or on its way to either, and a structure while
// it has power.
bool Is_Harvester_Busy(TechnoClass const & techno)
{
	if (techno.RTTI == RTTI_BUILDING) {
		return(static_cast<BuildingClass const &>(techno).Is_Powered_On());
	}
	switch (techno.Get_Mission()) {
		case MISSION_HARVEST:
		case MISSION_RETURN:
		case MISSION_UNLOAD:
		case MISSION_MOVE:
		case MISSION_QMOVE:
		case MISSION_ENTER:
			return(true);

		default:
			return(false);
	}
}


bool Sidebar_Counters_Update(void)
{
	// A counter that was just turned on or off needs the strip drawn again, and a harvester count taken at once.
	static bool WasShown[COUNTER_COUNT] = {};
	bool is_any_shown = false;
	bool is_switched = false;
	for (int which = 0; which < COUNTER_COUNT; which++) {
		bool const shown = Counter_Shown(which);
		is_any_shown = is_any_shown || shown;
		if (shown != WasShown[which]) {
			is_switched = true;
			if (which == COUNTER_HARVESTERS && shown) {
				LastHarvesterFrame = -TICKS_PER_SECOND;
			}
		}
		WasShown[which] = shown;
	}
	if ((!is_any_shown && !is_switched) || !Counters_Apply()) {
		return(false);
	}

	std::string before[COUNTER_COUNT];
	CounterColorType before_color[COUNTER_COUNT];
	for (int which = 0; which < COUNTER_COUNT; which++) {
		before[which] = Counter_Text(which);
		before_color[which] = Counter_Color(which);
	}
	Counted.Output = PlayerPtr->Power_Output();
	Counted.Drain = PlayerPtr->Power_Drain();
	Counted.IsBlackout = PlayerPtr->Is_Power_Blackout();
	Counted.Weeds = PlayerPtr->Weed.Get_Total_Amount();
	if (WasShown[COUNTER_HARVESTERS] && Frame_Sample_Due(Frame, LastHarvesterFrame, TICKS_PER_SECOND / 2)) {
		LastHarvesterFrame = Frame;
		Count_Harvesters(Counted.Active, Counted.Total);
	}

	bool is_changed = is_switched;
	for (int which = 0; which < COUNTER_COUNT; which++) {
		is_changed = is_changed || (WasShown[which] && (Counter_Text(which) != before[which] || Counter_Color(which) != before_color[which]));
	}
	return(is_changed);
}


void Sidebar_Counters_Draw_Strip(Surface & surface, Rect const & strip)
{
	if (Counters_Apply()) {
		Print_Counters(surface, surface.Get_Rect(), Rect(strip.X, strip.Y + 3, strip.Width, strip.Height), true);
	}
}


void Sidebar_Counters_Draw_Panel(Surface & surface)
{
	if (!Modern_Interface() || !Counters_Apply()) {
		return;
	}
	HudLayout const layout = Hud_Layout();
	Rect const radar = layout.Radar + layout.Panel.Top_Left();
	Print_Counters(surface, surface.Get_Rect(), Rect(radar.X, radar.Y + radar.Height - 13, radar.Width, 12), false);
}


bool Sidebar_Counter_Text(int which, std::string & text, std::string & colour)
{
	if (which < 0 || which >= COUNTER_COUNT || !Counter_Shown(which)) {
		return(false);
	}
	text = Counter_Text(which);
	colour = Colour_Name(Counter_Color(which));
	if (std::optional<RGBClass> const color = Side_Color(which)) {
		colour = std::to_string(color->Get_Red()) + "," + std::to_string(color->Get_Green()) + "," + std::to_string(color->Get_Blue());
	}
	return(true);
}
