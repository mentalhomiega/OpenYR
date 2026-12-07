/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "revent.h"

#include "_map.h"
#include "_rules.h"
#include "coord.h"
#include "dsurface.h"
#include "globals.h"
#include "matrix3d.h"
#include "mouse.h"
#include "rules.h"
#include "savestream.h"
#include "vector.h"

#include <algorithm>
#include <vector>

DynamicVectorClass<RadarEventClass *> RadarEventClass::RadarEvents;

Cell LastRadarEventCell(0,0);

static RadarEventRecentCells RecentRadarEventCells;
static unsigned long LastRadarEventJumpTime = 0;

const char * RadarEventNames[RADAREVENT_COUNT] = {
	"Combat Event",
	"Noncombat Event",
	"DropZone Event",
	"Base Attacked Event",
	"Harvester Attacked Event",
	"Enemy Sensed Event",
	"Factory Output Event",
	"Unit Lost Event",
	"Repair Event",
	"Infiltration Event",
	"Owner Changed Event",
	"Beacon Event",
	"Building Placed Event",
	"Superweapon Event",
	"Factory Found Event",
	"Mind Control Event",
	"Ally Attacked Event"
};


/// <summary>
/// Raises a radar event at the specified cell.
/// This is the routine the game logic calls to draw the player's eye to something
/// worth looking at. A new event is refused when an event of the same kind is in play
/// within the kind's suppression distance, and the caller must then skip its EVA line.
/// A created event also becomes the newest cell for the space-bar jump.
/// </summary>
/// <param name="event">The kind of event to raise.</param>
/// <param name="cell">The cell that the event should draw attention to.</param>
/// <returns>bool; Was an event actually created?</returns>
bool Submit_Radar_Event(RadarEventType event, Cell cell)
{
	if (!Radar_Event_Is_Valid(event)) {
		return(false);
	}
	for (int index = 0; index < RadarEventClass::RadarEvents.Count(); index++) {
		RadarEventClass const * existing = RadarEventClass::RadarEvents[index];
		if (Radar_Event_Suppresses(event, cell, existing->Type, existing->Location)) {
			return(false);
		}
	}
	new RadarEventClass(event, cell);
	Push_Radar_Event_Cell(cell);
	return(true);
}


/// <summary>
/// Records a cell as the newest event location without raising an event.
/// Gamemd's team, ally and building-destroyed paths record a location this way, so the
/// space-bar jump reaches it even though no radar box is drawn.
/// </summary>
/// <param name="cell">The cell to record.</param>
void Push_Radar_Event_Cell(Cell cell)
{
	RecentRadarEventCells.Push(cell);
	LastRadarEventCell = cell;
}


/// <summary>
/// Chooses the cell the space-bar jump centers on.
/// A press within the repeat window after the previous one steps back to an older recent
/// cell. Any other press returns the newest cell.
/// </summary>
/// <param name="now">The current time in milliseconds.</param>
/// <returns>Cell; The cell to center on, or (0,0) when no event has been recorded.</returns>
Cell Next_Radar_Event_Jump_Cell(unsigned long now)
{
	bool const repeat = Radar_Event_Jump_Repeats(now, LastRadarEventJumpTime);
	LastRadarEventJumpTime = now;
	return(repeat ? RecentRadarEventCells.Step_Back() : RecentRadarEventCells.Newest());
}


// The shifts each line of an event's box is drawn at, so that the box is as wide as the radar's outlines: (0,0) alone on the
// sidebar surface.
static std::vector<Point2D> Line_Shifts(void)
{
	std::vector<Point2D> shifts = {Point2D(0, 0)};
	for (int step = 1; step < Map.Radar_Line_Width(); step++) {
		shifts.push_back(Point2D(step, 0));
		shifts.push_back(Point2D(0, step));
	}
	return(shifts);
}


void RadarEventClass::Refit_All(float ratio)
{
	for (int index = 0; index < RadarEvents.Count(); index++) {
		RadarEventClass * event = RadarEvents[index];
		event->Offset = Map.Cell_To_Radar_Pixel(event->Location).TopLeft - Map.RadarRect.TopLeft;
		event->Radius *= ratio;
	}
}


/// <summary>
/// Plots a single radar event pixel.
/// This routine is handed to the line plotter as its callback, so that the event box
/// is stroked through the radar's own pixel routine.
/// </summary>
/// <param name="point">The radar pixel to light up.</param>
void Plot_Radar_Event_Point(Point2D const & point)
{
	Map.Radar_Pixel(point);
}


/// <summary>
/// Creates a radar event at the specified cell.
/// The event starts out as a wide spinning box that will close in on the cell it is
/// flagging. It adds itself to the master list, so the caller has no need to keep
/// hold of the pointer.
/// </summary>
/// <param name="type">The kind of event being flagged.</param>
/// <param name="cell">The cell that the event should draw attention to.</param>
RadarEventClass::RadarEventClass(RadarEventType type, Cell cell):
	Type(type),
	RotationAngle((float)DEG_TO_RAD(45)),
	RotationSpeed(Rule->RadarEventRotationSpeed),
	ColorFactor(0),
	ColorSpeed(Rule->RadarEventColorSpeed),
	Location(cell),
	DurationTimer(0),
	VisibilityTimer(0),
	IsRotating(true),
	IsVisible(true)
{
	Offset = Map.Cell_To_Radar_Pixel(cell).TopLeft - Map.RadarRect.TopLeft;
	Radius = std::max(Offset.X, std::max(Offset.Y, std::max(Map.RadarRect.Width - Offset.X, Map.RadarRect.Height - Offset.Y)));
	RadarEvents.Add(this);
}


/// <summary>
/// Destroys this radar event.
/// The event takes itself out of the master list, so deleting one is all that is
/// needed to retire it from the radar.
/// </summary>
RadarEventClass::~RadarEventClass(void)
{
	RadarEvents.Delete(this);
}


/// <summary>
/// Advances every radar event in play.
/// This routine is called by the main game logic loop so that the radar pings keep
/// closing in and pulsing.
/// </summary>
void Process_Radar_Events(void)
{
	for (int index = 0; index < RadarEventClass::RadarEvents.Count(); index++) {
		RadarEventClass::RadarEvents[index]->Process();
	}
}


/// <summary>
/// Advances this radar event by one game frame.
/// The event closes in on the spot it is flagging, spinning as it goes, and once it
/// has settled square it merely pulses in place until its time runs out. The event
/// plots itself on the radar as part of this update.
/// </summary>
void RadarEventClass::Process(void)
{
	if (IsVisible) {
		if (!IsRotating && VisibilityTimer == 0) {
			IsVisible = false;
		}

		Plot();
		// The rules give the speed and the smallest box in pixels of the sidebar surface's radar.
		float const scale = Map.Radar_Pixel_Scale();
		Radius = std::max<float>(Radius - Rule->RadarEventSpeed * scale, Rule->RadarEventMinRadius * scale);
		float normalized_angle = RotationAngle + (M_PI / 4) - (int)((RotationAngle + (M_PI / 4)) * (2 / M_PI)) * M_PI / 2;
		if (IsRotating) {
			if (fabs(Radius - Rule->RadarEventMinRadius * scale) < 0.01) {
				if (normalized_angle < RotationSpeed) {
					RotationAngle = normalized_angle + RotationAngle;
					IsRotating = false;
					VisibilityTimer = Get_Visibility_Duration();
					DurationTimer = Get_Duration();
				} else {
					RotationAngle += RotationSpeed;
					RotationSpeed = std::max(Rule->RadarEventRotationSpeed * (1.0f / 3.0f), RotationSpeed - Rule->RadarEventRotationSpeed * 0.02f);
				}
			} else {
				RotationAngle = RotationSpeed + RotationAngle;
			}
		}

		if (RotationAngle > DEG_TO_RAD(360)) {
			RotationAngle -= DEG_TO_RAD(360);
		}

		ColorFactor += ColorSpeed;
		if (ColorFactor < 0.0f && ColorSpeed < 0.0f) {
			ColorSpeed = -ColorSpeed;
			ColorFactor = 0.0f;
		} else if (ColorFactor > 1.0f && ColorSpeed > 0.0f) {
			ColorSpeed = -ColorSpeed;
			ColorFactor = 1.0f;
		}
	}
}


/// <summary>
/// Draws every radar event that still has something to show.
/// This routine is called by the radar rendering code. Events that have gone quiet
/// are passed over rather than drawn.
/// </summary>
void RadarEventClass::Draw_Events(void)
{
	for (int index = 0; index < RadarEvents.Count(); index++) {
		RadarEventClass * event = RadarEvents[index];
		if (event->VisibilityTimer > 0 || event->IsRotating) {
			event->Draw();
		}
	}
}


/// <summary>
/// Draws this radar event onto the radar surface.
/// The event box is stroked as a gradient line that cycles between the event's two
/// colors, which is what gives the ping its pulse. The radar's dirty rectangle is
/// grown to cover whatever was drawn.
/// </summary>
void RadarEventClass::Draw(void)
{
	Point2D event_rect[4];
	int i;

	if (!Radar_Event_Is_Valid(Type) || RadarEventKinds[Type].ColorGroup == RADAREVENT_GROUP_NONE) {
		return;
	}

	Get_Event_Rect(event_rect);

	for (i = 0; i < ARRAY_SIZE(event_rect); i++) {
		event_rect[i] += Offset;
	}

	float color_factor = ColorFactor;

	int dy = abs(event_rect[0].Y - event_rect[1].Y);
	int dx = abs(event_rect[0].X - event_rect[1].X);
	int maxdist = std::max(dx, dy);

	float rate = (Radius * 2) * M_SQRT_2 / (float)maxdist * ColorSpeed;

	RGBClass color1 = Get_Max_Color();
	RGBClass color2 = Get_Min_Color();

	// Each line carries the gradient on to the next, and every shifted copy of the box starts it where the box does.
	float const first_rate = rate;
	float const first_factor = color_factor;
	for (Point2D const & shift : Line_Shifts()) {
		rate = first_rate;
		color_factor = first_factor;
		for (i = 0; i < ARRAY_SIZE(event_rect); i++) {
			Map.RadarSurface->Draw_Ping_Pong_Gradient_Line(Map.RadarSurface->Get_Rect(), event_rect[i] + shift, event_rect[(i + 1) % 4] + shift, color1, color2, rate, color_factor);
		}
	}

	for (i = 0; i < ARRAY_SIZE(event_rect); i++) {
		Clip_Line_To_Rect(event_rect[i], event_rect[(i + 1) % 4], Map.RadarSurface->Get_Rect());
	}

	if (Map.RadarMode == RadarClass::RMODE_TACTICAL && Map.RadarState == RadarClass::RSTATE_ACTIVE) {
		for (i = 0; i < ARRAY_SIZE(event_rect); i++) {
			Map.LastDrawRect = Intersect(Union(Map.LastDrawRect, Rect(event_rect[i].X, event_rect[i].Y, 1, 1) + Map.RadarRect.TopLeft), Map.RadarRect);
		}
	}
}


/// <summary>
/// Deletes the radar events that have run their course.
/// This routine is called once the events have been processed for the frame, and
/// disposes of any that have finished shrinking and outlived their duration.
/// </summary>
void RadarEventClass::Remove_Finished(void)
{
	for (int index = RadarEvents.Count() - 1; index >= 0; index--) {
		if (RadarEventClass::RadarEvents[index]->DurationTimer == 0 && !RadarEvents[index]->IsRotating) {
			delete RadarEventClass::RadarEvents[index];
		}
	}
}


/// <summary>
/// Are there no radar events in play?
/// </summary>
/// <returns>bool; Is the radar free of events?</returns>
bool No_Radar_Events_Submitted(void)
{
	if (RadarEventClass::RadarEvents.Count() == 0) {
		return(true);
	}
	return(false);
}


/// <summary>
/// Plots the event box onto the radar map.
/// This routine stamps the box as plain radar pixels rather than a shaded gradient,
/// and grows the radar's dirty rectangle so the pixels touched will be blitted.
/// </summary>
void RadarEventClass::Plot(void)
{
	Point2D event_rect[4];
	int i;

	Get_Event_Rect(event_rect);

	for (i = 0; i < ARRAY_SIZE(event_rect); i++) {
		event_rect[i] += Offset;
	}

	// Plot_Line clips its end points in place, so the lines at no shift take the corners themselves, as they always have.
	for (Point2D const & shift : Line_Shifts()) {
		for (i = 0; i < ARRAY_SIZE(event_rect); i++) {
			if (shift.X == 0 && shift.Y == 0) {
				Map.RadarSurface->Plot_Line(Map.RadarSurface->Get_Rect(), event_rect[i], event_rect[(i + 1) % 4], Plot_Radar_Event_Point);
			} else {
				Point2D start = event_rect[i] + shift;
				Point2D end = event_rect[(i + 1) % 4] + shift;
				Map.RadarSurface->Plot_Line(Map.RadarSurface->Get_Rect(), start, end, Plot_Radar_Event_Point);
			}
		}
	}

	for (i = 0; i < ARRAY_SIZE(event_rect); i++) {
		Clip_Line_To_Rect(event_rect[i], event_rect[(i + 1) % 4], Map.RadarSurface->Get_Rect());
	}

	if (Map.RadarMode == RadarClass::RMODE_TACTICAL && Map.RadarState == RadarClass::RSTATE_ACTIVE) {
		for (i = 0; i < ARRAY_SIZE(event_rect); i++) {
			Map.LastDrawRect = Intersect(Union(Map.LastDrawRect, Rect(event_rect[i].X, event_rect[i].Y, 1, 1) + Map.RadarRect.TopLeft), Map.RadarRect);
		}
	}
}


/// <summary>
/// Builds the four corners of the event box.
/// This routine hands back the box at its current radius and rotation, centered about
/// the origin. Callers offset the corners to the event's place on the radar before
/// they plot or draw them.
/// </summary>
void RadarEventClass::Get_Event_Rect(Point2D (& event_rect)[4]) const
{
	Matrix3D matrix;
	matrix.Make_Identity();
	matrix.Rotate_Z(RotationAngle);

	Vector3 vector(Radius, 0, 0);
	vector = matrix * vector;
	int x_radius = vector.X;
	int y_radius = vector.Y;

	event_rect[0] = Point2D(x_radius, y_radius);
	event_rect[1] = Point2D(-y_radius, x_radius);
	event_rect[2] = Point2D(-x_radius, -y_radius);
	event_rect[3] = Point2D(y_radius, -x_radius);
}


/// <summary>
/// Writes the radar events out to a saved game.
/// This routine is called by the save/load system. Every event still in play is
/// written, along with the cell of the most recent one.
/// </summary>
/// <param name="stream">The stream to write the radar events to.</param>
/// <returns>bool; Were the events written successfully?</returns>
bool RadarEventClass::Save(SaveStreamClass & stream)
{
	// The radar's event marks are the player's and drawing animates them, so they are no part of the game state.
	if (stream.Is_Steady()) {
		return(true);
	}

	int count = RadarEvents.Count();
	stream.Serialize(count);

	for (int index = 0; index < count; index++) {
		RadarEvents[index]->Serialize(stream);
	}

	stream.Serialize(LastRadarEventCell);

	return(!stream.Was_Error());
}


/// <summary>
/// Reads the radar events back from a saved game.
/// This routine is called by the save/load system. Any events currently in play are
/// discarded first, so the stream's events entirely replace them.
/// </summary>
/// <param name="stream">The stream to read the radar events from.</param>
/// <returns>bool; Were the events read successfully?</returns>
bool RadarEventClass::Load(SaveStreamClass & stream)
{
	// The destructor takes the event off the list, so the list drains as they are deleted.
	for (int i = RadarEvents.Count() - 1; i >= 0; i--) {
		delete RadarEvents[i];
	}

	stream.Set_Context("RadarEventClass");

	int count = 0;
	stream.Serialize(count);
	if (!stream.Fits(count, 1)) {
		return(false);
	}

	for (int index = 0; index < count && !stream.Was_Error(); index++) {
		RadarEventClass * event = new RadarEventClass(RADAREVENT_NONE, Cell(0, 0));
		event->Serialize(stream);
	}

	stream.Serialize(LastRadarEventCell);

	RecentRadarEventCells.Clear();
	if (LastRadarEventCell != Cell(0,0)) {
		RecentRadarEventCells.Push(LastRadarEventCell);
	}

	return(!stream.Was_Error());
}


/// <summary>
/// Lists the members this radar event carries.
/// </summary>
/// <param name="stream">The stream carrying the members.</param>
void RadarEventClass::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(Type);
	stream.Serialize(Offset);
	stream.Serialize(Radius);
	stream.Serialize(RotationAngle);
	stream.Serialize(RotationSpeed);
	stream.Serialize(ColorFactor);
	stream.Serialize(ColorSpeed);
	stream.Serialize(Location);
	stream.Serialize(DurationTimer);
	stream.Serialize(VisibilityTimer);
	stream.Serialize(IsRotating);
	stream.Serialize(IsVisible);

	// RadarEvents -- the master list, rebuilt as the events are constructed.
}


// The bright and dark ends of the color cycle that a color group pulses between.
struct RadarEventColorCycle
{
	RGBClass Max;
	RGBClass Min;
};


static RadarEventColorCycle Radar_Event_Color_Cycle(RadarEventColorGroup group)
{
	switch (group) {
		case RADAREVENT_GROUP_MAGENTA:
			return(RadarEventColorCycle{RGBClass(255,0,255), RGBClass(128,0,128)});

		case RADAREVENT_GROUP_YELLOW:
			return(RadarEventColorCycle{RGBClass(255,255,0), RGBClass(128,128,0)});

		case RADAREVENT_GROUP_CYAN:
			return(RadarEventColorCycle{RGBClass(0,255,255), RGBClass(0,128,128)});

		default:
			return(RadarEventColorCycle{RGBClass(0,0,0), RGBClass(0,0,0)});
	}
}


/// <summary>
/// Fetches the bright end of this event's color cycle.
/// The event pulses between this color and the one Get_Min_Color returns. Gamemd
/// draws magenta for kinds 0, 3 and 4, yellow for 1, 2, 11 and 12, and cyan for 5.
/// </summary>
/// <returns>Returns with the brightest color this event will be drawn in.</returns>
RGBClass RadarEventClass::Get_Max_Color(void) const
{
	return(Radar_Event_Color_Cycle(Radar_Event_Is_Valid(Type) ? RadarEventKinds[Type].ColorGroup : RADAREVENT_GROUP_NONE).Max);
}


/// <summary>
/// Fetches the dark end of this event's color cycle.
/// The event pulses between this color and the one Get_Max_Color returns.
/// </summary>
/// <returns>Returns with the darkest color this event will be drawn in.</returns>
RGBClass RadarEventClass::Get_Min_Color(void) const
{
	return(Radar_Event_Color_Cycle(Radar_Event_Is_Valid(Type) ? RadarEventKinds[Type].ColorGroup : RADAREVENT_GROUP_NONE).Min);
}


/// <summary>
/// Fetches how long this event stays visible.
/// Once the shrinking box has settled, the event holds still on the radar for this
/// long before it stops being drawn.
/// </summary>
/// <returns>Returns with the number of game frames the settled event remains drawn.</returns>
int RadarEventClass::Get_Visibility_Duration(void)
{
	return(Radar_Event_Is_Valid(Type) ? RadarEventKinds[Type].VisibilityFrames : 0);
}


/// <summary>
/// Fetches the lifetime of this radar event.
/// The event leaves the list this many frames after it settles, unless it is still
/// closing in.
/// </summary>
/// <returns>Returns with the number of game frames this event should survive.</returns>
int RadarEventClass::Get_Duration(void)
{
	return(Radar_Event_Is_Valid(Type) ? RadarEventKinds[Type].DurationFrames : 0);
}


/// <summary>
/// Removes every radar event currently in play.
/// This routine is used when the radar events must be discarded wholesale, such as
/// when a scenario is torn down or a saved game is about to be read in.
/// </summary>
void RadarEventClass::Clear(void)
{
	for (int i = RadarEvents.Count() - 1; i >= 0; i--) {
		delete RadarEvents[i];
	}

	RecentRadarEventCells.Clear();
	LastRadarEventCell = Cell(0,0);
}
