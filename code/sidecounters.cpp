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
#include "csf.h"
#include "dialog.h"
#include "framesample.h"
#include "globals.h"
#include "house.h"
#include "hud.h"
#include "_rules.h"
#include "goptions.h"
#include "rules.h"
#include "scheme.h"
#include "sidebar.h"
#include "stimer.h"
#include "surface.h"
#include "techtype.h"
#include "uicontrol.h"
#include "unit.h"
#include "unittype.h"

#include "color.hh"
#include "watchview.h"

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
};

CountedType Counted;
int LastHarvesterFrame = -TICKS_PER_SECOND;


// Is the counter on screen? The option shows it unless the file said no, and a force shows it whatever either says.
bool Counter_Shown(int which)
{
	if (Rule == NULL) {
		return(false);
	}
	bool const forced = which == 0 ? (UIControls.IsPowerDeltaForced || Rule->IsPowerDeltaForced) : (UIControls.IsHarvesterCounterForced || Rule->IsHarvesterCounterForced);
	bool const allowed = which == 0 ? UIControls.IsPowerDeltaAllowed : UIControls.IsHarvesterCounterAllowed;
	return(forced || (Options.ShowSidebarCounters && allowed));
}


bool Counters_Apply(void)
{
	return(PlayerPtr != NULL && GameActive && ScenarioActive && !Debug_Map && !Is_Watching_Match() && Map.IsSidebarActive);
}


// A unit that hauls ore, or a slave miner that sends out slaves, counts as a harvester. It is at work while
// it is gathering, heading for the refinery, unloading or on its way to either.
void Count_Harvesters(int & active, int & total)
{
	active = 0;
	total = 0;
	for (int index = 0; index < Units.Count(); index++) {
		UnitClass const * unit = Units[index];
		if (unit == NULL || !unit->IsActive || unit->IsInLimbo || unit->House != PlayerPtr) {
			continue;
		}
		if (!unit->Class->IsToHarvest && unit->Class->Enslaves == NULL) {
			continue;
		}
		total++;
		switch (unit->Get_Mission()) {
			case MISSION_HARVEST:
			case MISSION_RETURN:
			case MISSION_UNLOAD:
			case MISSION_MOVE:
			case MISSION_QMOVE:
			case MISSION_ENTER:
				active++;
				break;

			default:
				break;
		}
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


std::string Power_Text(CountedType const & counted)
{
	int const delta = counted.Output - counted.Drain;
	return((delta >= 0 ? "+" : "") + std::to_string(delta));
}


std::string Harvester_Text(CountedType const & counted)
{
	std::string text;
	if (!UIControls.HarvesterCounterLabel.empty()) {
		text = Fetch_String_UTF8(UIControls.HarvesterCounterLabel.c_str());
	}
	return(text + std::to_string(counted.Active) + "/" + std::to_string(counted.Total));
}


char const * Colour_Name(CounterColorType colour)
{
	static char const * const NAMES[] = {"Green", "Yellow", "Red", "Grey"};
	return(NAMES[colour]);
}


void Print_Counter(Surface & surface, Rect const & clip, Point2D const & at, bool right, std::string const & text, CounterColorType colour)
{
	TextPrintType const flags = TextPrintType(TPF_FULLSHADOW | TPF_8POINT | (right ? TPF_RIGHT : 0));
	Fancy_Text_Print("%s", surface, clip, at, Fetch_Scheme_By_Name(Colour_Name(colour)), TBLACK, flags, text.c_str());
}


void Print_Counters(Surface & surface, Rect const & clip, Rect const & strip)
{
	if (Counter_Shown(0)) {
		Print_Counter(surface, clip, Point2D(strip.X + 4, strip.Y), false, Power_Text(Counted), Power_Color(Counted));
	}
	if (Counter_Shown(1)) {
		Print_Counter(surface, clip, Point2D(strip.X + strip.Width - 4, strip.Y), true, Harvester_Text(Counted), Harvester_Color(Counted));
	}
}

}


bool Sidebar_Counters_Update(void)
{
	// A counter that was just turned on or off needs the strip drawn again, and a harvester count taken at once.
	static bool WasShown[2] = {false, false};
	bool const shown[2] = {Counter_Shown(0), Counter_Shown(1)};
	bool const switched = shown[0] != WasShown[0] || shown[1] != WasShown[1];
	if (shown[1] && !WasShown[1]) {
		LastHarvesterFrame = -TICKS_PER_SECOND;
	}
	WasShown[0] = shown[0];
	WasShown[1] = shown[1];
	if ((!shown[0] && !shown[1] && !switched) || !Counters_Apply()) {
		return(false);
	}

	CountedType const before = Counted;
	Counted.Output = PlayerPtr->Power_Output();
	Counted.Drain = PlayerPtr->Power_Drain();
	Counted.IsBlackout = PlayerPtr->Is_Power_Blackout();
	if (shown[1] && Frame_Sample_Due(Frame, LastHarvesterFrame, TICKS_PER_SECOND / 2)) {
		LastHarvesterFrame = Frame;
		Count_Harvesters(Counted.Active, Counted.Total);
	}

	if (switched || (shown[0] && (Power_Text(Counted) != Power_Text(before) || Power_Color(Counted) != Power_Color(before)))) {
		return(true);
	}
	return(shown[1] && (Harvester_Text(Counted) != Harvester_Text(before) || Harvester_Color(Counted) != Harvester_Color(before)));
}


void Sidebar_Counters_Draw_Strip(Surface & surface, Rect const & strip)
{
	if (Counters_Apply()) {
		Print_Counters(surface, surface.Get_Rect(), Rect(strip.X, strip.Y + 3, strip.Width, strip.Height));
	}
}


void Sidebar_Counters_Draw_Panel(Surface & surface)
{
	if (!Modern_Interface() || !Counters_Apply()) {
		return;
	}
	HudLayout const layout = Hud_Layout();
	Rect const radar = layout.Radar + layout.Panel.Top_Left();
	Print_Counters(surface, surface.Get_Rect(), Rect(radar.X, radar.Y + radar.Height - 13, radar.Width, 12));
}


bool Sidebar_Counter_Text(int which, std::string & text, std::string & colour)
{
	if (which == 0 && Counter_Shown(0)) {
		text = Power_Text(Counted);
		colour = Colour_Name(Power_Color(Counted));
		return(true);
	}
	if (which == 1 && Counter_Shown(1)) {
		text = Harvester_Text(Counted);
		colour = Colour_Name(Harvester_Color(Counted));
		return(true);
	}
	return(false);
}
