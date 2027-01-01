/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "hud.h"
#include "hudlayout.h"
#include "hudmod.h"

#include "_deploymentconfig.h"
#include "_map.h"
#include "_mixfile.h"
#include "_rect.h"
#include "_surface.h"
#include "bsurface.h"
#include "csf.h"
#include "debugconsole.h"
#include "deploymentconfig.h"
#include "dsurface.h"
#include "emissive.h"
#include "emissive_surface.h"
#include "globals.h"
#include "goptions.h"
#include "house.h"
#include "init.h"
#include "messageboard.h"
#include "mixfile.h"
#include "rgb565.h"
#include "houstype.h"
#include "side.h"
#include "shellmap.h"
#include "sidebar.h"
#include "superbar.h"
#include "hsv.h"
#include "truecolour.h"
#include "shapeset.h"
#include "tab.h"
#include "viewzoom.h"
#include "video.h"
#include "draw.h"
#include "watchhud.h"
#include "watchview.h"
#include "ui/hud/uihud.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <optional>
#include <span>
#include <utility>
#include <vector>

#if defined(__SSE2__) || defined(_M_IX86) || defined(_M_X64)
#include <emmintrin.h>
#define HUD_PANEL_SSE2 1
#endif


bool Modern_Interface(void)
{
	return(Options.ModernInterface && !Debug_Map);
}


bool Classic_Hud_Floats(void)
{
	return(!Modern_Interface() && Hud_Framework_On() && (!Hud_Settings_At_Default(HUD_SIDEBAR) || !Hud_Settings_At_Default(HUD_COMMAND_BAR) || !Hud_Settings_At_Default(HUD_CREDITS)));
}


bool Map_Under_Hud(void)
{
	// The menu battle fills the screen whichever in-game interface is chosen; the classic sidebar column is not drawn behind the menus.
	return(Modern_Interface() || Classic_Hud_Floats() || Shellmap_Running());
}


Rect Tactical_View_Rect(void)
{
	Rect rect = VisibleRect;
	if (Map_Under_Hud()) {
		return(rect);
	}
	rect.X = 0;
	rect.Y = SidebarClass::VIEW_TOP;
	rect.Width -= SidebarClass::SIDE_WIDTH;
	rect.Height -= SidebarClass::VIEW_TOP + SidebarClass::COMMAND_BAR_HEIGHT;
	return(rect);
}


int Sidebar_Screen_X(void)
{
	if (Modern_Interface()) {
		return(Hud_Layout().Panel.X);
	}
	// The floating sidebar's gadgets keep their column while the map takes the whole width.
	if (Classic_Hud_Floats()) {
		return(VisibleRect.Width - SidebarClass::SIDE_WIDTH);
	}
	return(ScreenTacticalRect.X + ScreenTacticalRect.Width);
}


int Sidebar_Screen_Y(void)
{
	return(Modern_Interface() ? Hud_Layout().Panel.Y : 0);
}


int Sidebar_Surface_Width(void)
{
	return(Modern_Interface() ? HUD_PANEL_WIDTH : SidebarClass::SIDE_WIDTH);
}


bool Point_Over_Map(Point2D const & point)
{
	if (!ScreenTacticalRect.Is_Point_Within(point)) {
		return(false);
	}
	if (Super_Bar_Blocks_Point(point) || Message_Board_Blocks_Point(point) || Debug_Console_Covers(point.X, point.Y)) {
		return(false);
	}
	if (!Map_Under_Hud()) {
		return(true);
	}
	if (!Hud_Takes_Click_At(point)) {
		return(true);
	}
	// The see-through parts of the modern build panel pass clicks to the map.
	Point2D const laid = Hud_Panel_Input_Point(point);
	return(Modern_Interface() && Hud_Layout().Panel.Is_Point_Within(laid) && !Map.Panel_Blocks_Point(laid));
}


void Classic_View_Follow_Sidebar(void)
{
	if (Modern_Interface() || Debug_Map || !GameActive || SidebarSurface == NULL || CompositeSurface == NULL) {
		return;
	}
	// The surfaces can be older than the view: start-up allocates them before the settings of a match apply.
	bool const whole = ScreenTacticalRect.Width == VisibleRect.Width && CompositeSurface->Get_Width() == VisibleRect.Width;
	bool const column = ScreenTacticalRect.Width < VisibleRect.Width && CompositeSurface->Get_Width() < VisibleRect.Width;
	bool const floats = Map_Under_Hud();
	if ((floats && whole) || (!floats && column)) {
		return;
	}
	Rect const view = Allocate_Tactical_Surfaces();
	LogicalSurface = HiddenSurface;
	Map.Set_View_Dimensions(view);
	Map.Flag_To_Redraw(GS_REDRAW_ALL);
}


static int HudPreviewRows = 0;


void Hud_Rows_Preview(int rows)
{
	HudPreviewRows = (rows > 0) ? rows : 0;
}


// The modern build panel laid out by the HUD layout for a frame of the given size.
static HudLayoutClass Panel_Layout(int rows, int frame_width, int frame_height)
{
	HudLayoutInput input;
	input.Width = frame_width;
	input.Height = frame_height;
	input.Modern = true;
	input.Rows = rows;
	Map.Radar_Shape(input.MapWidth, input.MapHeight);
	return(HudLayoutClass(input));
}


int Hud_Max_Rows_For_Frame(int frame_height)
{
	// The part of the panel above the cameo grid is the same for every row count; the map's shape sets the radar's height.
	static int _last_height = -1;
	static int _last_shape_width = -1;
	static int _last_shape_height = -1;
	static int _last_top = 0;
	int shape_width = 0;
	int shape_height = 0;
	Map.Radar_Shape(shape_width, shape_height);
	if (frame_height != _last_height || shape_width != _last_shape_width || shape_height != _last_shape_height) {
		_last_top = Panel_Layout(HUD_MIN_ROWS, HUD_PANEL_WIDTH, frame_height).Docked(HUD_TABS).Y;
		_last_height = frame_height;
		_last_shape_width = shape_width;
		_last_shape_height = shape_height;
	}
	int const top = _last_top;
	int const fit = (frame_height - top - HUD_ARROWS_HEIGHT - HUD_MARGIN) / SidebarClass::StripClass::OBJECT_HEIGHT;
	int const most = SidebarClass::StripClass::MAX_SLOTS / HUD_GRID_COLUMNS;
	return(std::clamp(fit, int(HUD_MIN_ROWS), most));
}


// The cameo rows the build panel can show at the current screen height: as many as fit above the
// scroll arrows, at least HUD_MIN_ROWS and at most the grid's slots allow.
static int Hud_Max_Rows(void)
{
	return(Hud_Max_Rows_For_Frame(VisibleRect.Height));
}


// A frame whose bottom edge is that of the frame round the cameo grid: the panel's, or with HudSeparateParts the build area's
// own frame, which ends where the panel does while the build area is in it.
static Rect Grid_Frame(HudLayoutClass & layout)
{
	return(Hud_Separate_Parts_On() ? layout.Part_Frame(HUD_BUILD_AREA) : layout.Place(HUD_BUILD_PANEL).Box);
}


// With the framework on, a panel scaled up or moved down must still end above the bottom of the screen: the rows it shows
// are the most that fit at its place and scale, or at the place and scale of the build area while that is out of the panel.
static int Hud_Rows_Fitting_Place(int rows)
{
	HudLayoutInput input;
	input.Width = VisibleRect.Width;
	input.Height = VisibleRect.Height;
	input.Modern = true;
	input.PlayerSettings = true;
	Map.Radar_Shape(input.MapWidth, input.MapHeight);
	for (; rows > HUD_MIN_ROWS; rows--) {
		input.Rows = rows;
		HudLayoutClass layout(input);
		Rect const box = Grid_Frame(layout);
		if (box.Y + box.Height <= VisibleRect.Height) {
			break;
		}
	}
	return(rows);
}


int Hud_Rows(void)
{
	int const wanted = (HudPreviewRows > 0) ? HudPreviewRows : Options.SidebarRows;
	int const rows = std::clamp(wanted, int(HUD_MIN_ROWS), Hud_Max_Rows());
	return(Options.HudFramework ? Hud_Rows_Fitting_Place(rows) : rows);
}


HudLayout Hud_Layout_For_Frame(int rows, int frame_width, int frame_height)
{
	// The panel's code asks for the same layout many times a frame, and nothing but these numbers changes it.
	static int _last_rows = -1;
	static int _last_width = -1;
	static int _last_height = -1;
	static int _last_shape_width = -1;
	static int _last_shape_height = -1;
	static HudLayout _last {};
	int shape_width = 0;
	int shape_height = 0;
	Map.Radar_Shape(shape_width, shape_height);
	if (rows == _last_rows && frame_width == _last_width && frame_height == _last_height && shape_width == _last_shape_width && shape_height == _last_shape_height) {
		return(_last);
	}

	HudLayout layout {};
	layout.Rows = std::clamp(rows, int(HUD_MIN_ROWS), Hud_Max_Rows_For_Frame(frame_height));

	// The gadgets and the sidebar surface keep every part in the panel; the document shows a part elsewhere.
	HudLayoutClass solved = Panel_Layout(layout.Rows, frame_width, frame_height);
	layout.Panel = solved.Docked(HUD_BUILD_PANEL);
	Point2D const origin = layout.Panel.Top_Left();
	layout.Buttons = solved.Docked(HUD_PANEL_BUTTONS) - origin;
	layout.Options = solved.Docked(HUD_OPTIONS_BUTTON) - origin;
	layout.Radar = solved.Docked(HUD_RADAR) - origin;
	layout.Readouts = solved.Docked(HUD_READOUTS) - origin;
	layout.Credits = solved.Docked(HUD_CREDITS) - origin;
	layout.PowerReadout = solved.Docked(HUD_POWER_READOUT) - origin;
	layout.Power = solved.Docked(HUD_POWER_BAR) - origin;
	layout.Tabs = solved.Docked(HUD_TABS) - origin;
	layout.Grid = solved.Docked(HUD_CAMEO_GRID) - origin;
	layout.Arrows = solved.Docked(HUD_SCROLL_ARROWS) - origin;
	std::span<HudElementId const> const parts = Hud_Panel_Parts();
	for (size_t index = 0; index < parts.size(); index++) {
		layout.Parts[index] = solved.Docked(parts[index]) - origin;
	}
	// The document lowers the grid for a row of tabs, which then stands in the space above it.
	int const gaps = SidebarClass::COLUMNS - 1;
	int const spare = layout.Tabs.Height - SidebarClass::COLUMNS * HUD_TAB_WIDTH;
	layout.TabsAcross = solved.Tabs_Across();
	layout.TabGap = layout.TabsAcross ? int(HUD_TAB_GAP) : std::clamp(spare / gaps, int(HUD_TAB_MIN_GAP), int(HUD_TAB_GAP));
	if (layout.TabsAcross) {
		layout.Tabs = Rect(layout.Grid.X, layout.Grid.Y - HUD_TAB_ROW_HEIGHT, layout.Grid.Width, HUD_TAB_WIDTH);
	}

	_last_rows = rows;
	_last_width = frame_width;
	_last_height = frame_height;
	_last_shape_width = shape_width;
	_last_shape_height = shape_height;
	_last = layout;
	return(layout);
}


// The build panel laid out for the given number of cameo rows, held within Hud_Max_Rows. Everything
// that follows the row count is computed here, so a change of rows needs no other constants.
static HudLayout Hud_Layout_For_Rows(int rows)
{
	return(Hud_Layout_For_Frame(rows, VisibleRect.Width, VisibleRect.Height));
}


HudLayout Hud_Layout(void)
{
	HudLayout layout = Hud_Layout_For_Rows(Hud_Rows());
	if (Options.HudFramework) {
		HudElementSettings const panel = Hud_Effective_Settings(HUD_BUILD_PANEL);
		layout.Panel.X += panel.OffsetX;
		layout.Panel.Y += panel.OffsetY;
	}
	return(layout);
}


// The pieces of the modern panel while some of its parts are shown on their own: each such part, topmost first, then the
// frames round the parts left in the panel. A hidden part keeps a piece with no area, so that no other piece reaches its
// gadgets.
static std::vector<HudPanelPiece> Separate_Pieces(HudLayoutClass & layout, unsigned moved, HudPanelPlace const & place)
{
	HudLayout const laid = Hud_Layout();
	std::span<HudElementId const> const parts = Hud_Panel_Parts();
	std::vector<HudPanelFrame> const frames = layout.Panel_Frames(moved);
	std::vector<HudPanelPiece> pieces;
	for (auto frame = frames.rbegin(); frame != frames.rend(); ++frame) {
		HudPanelPiece piece;
		piece.Area = frame->Visible ? frame->Box : Rect(0, 0, 0, 0);
		if (frame->Part == HUD_BUILD_PANEL) {
			piece.Shown = place.Shown;
			piece.Laid = place.Laid;
			piece.Holds = Hud_Rect_Mapped(frame->Box, place.Shown, place.Laid);
		} else {
			size_t const index = std::find(parts.begin(), parts.end(), frame->Part) - parts.begin();
			piece.Shown = layout.Box(frame->Part);
			piece.Laid = laid.Parts[index] + laid.Panel.Top_Left();
			piece.Holds = piece.Laid;
			piece.Own = true;
		}
		pieces.push_back(piece);
	}
	return(pieces);
}


HudPanelPlace Hud_Panel_Place(void)
{
	bool const modern = Modern_Interface();
	HudElementId const id = modern ? HUD_BUILD_PANEL : HUD_SIDEBAR;
	HudPanelPlace place;
	place.Laid = modern ? Hud_Layout().Panel : HudLayoutClass(Hud_Current_Input(false)).Box(HUD_SIDEBAR);
	place.Shown = place.Laid;
	if (Spectator_View_On()) {
		HudLayoutClass layout(Hud_Current_Input(Hud_Framework_On()));
		Rect const radar = Hud_Layout().Radar + place.Laid.Top_Left();
		place.Shown = layout.Box(HUD_WATCH_PANEL);
		place.Pieces.push_back(HudPanelPiece{place.Shown, layout.Box(HUD_WATCH_RADAR), radar, radar, true});
		return(place);
	}
	unsigned moved = 0;
	if (UIHud.Replaces(Hud_Element(id).Name)) {
		HudLayoutClass layout(Hud_Current_Input(true));
		HudPlacement const shown = layout.Place(id);
		place.Shown = shown.Box;
		place.Visible = shown.Visible;
		moved = layout.Moved_Parts();
		if (moved != 0) {
			place.Pieces = Separate_Pieces(layout, moved, place);
		}
	}
	if (moved == 0) {
		place.Pieces.push_back(HudPanelPiece{place.Shown, place.Shown, place.Laid, place.Laid});
		// The credits' own piece stands where the sidebar's top rows are, so the sidebar's piece leaves them out.
		if (!modern && UIHud.Replaces(Hud_Element(HUD_CREDITS).Name)) {
			Rect & area = place.Pieces.front().Area;
			int const slot = Hud_Classic_Credits_Slot(place.Shown, VisibleRect.Height).Height;
			area.Y += slot;
			area.Height -= slot;
		}
	}
	if (!place.Visible) {
		for (HudPanelPiece & piece : place.Pieces) {
			piece.Area = Rect(0, 0, 0, 0);
		}
	}
	return(place);
}


HudPanelPlace Hud_Strip_Place(void)
{
	HudPanelPlace place;
	place.Laid = Rect(0, 0, 0, 0);
	place.Shown = place.Laid;
	if (Modern_Interface() || !UIHud.Replaces(Hud_Element(HUD_COMMAND_BAR).Name)) {
		return(place);
	}
	HudPlacement const shown = HudLayoutClass(Hud_Current_Input(true)).Place(HUD_COMMAND_BAR);
	place.Laid = TabClass::Command_Strip_Rect();
	place.Shown = shown.Box;
	place.Visible = shown.Visible;
	place.Pieces.push_back(HudPanelPiece{shown.Visible ? shown.Box : Rect(0, 0, 0, 0), shown.Box, place.Laid, place.Laid});
	return(place);
}


HudPanelPlace Hud_Credits_Place(void)
{
	HudPanelPlace place;
	place.Laid = Rect(0, 0, 0, 0);
	place.Shown = place.Laid;
	if (Modern_Interface() || !UIHud.Replaces(Hud_Element(HUD_CREDITS).Name)) {
		return(place);
	}
	HudPlacement const shown = HudLayoutClass(Hud_Current_Input(true)).Place(HUD_CREDITS);
	place.Laid = HudLayoutClass(Hud_Current_Input(false)).Box(HUD_CREDITS);
	place.Shown = shown.Box;
	place.Visible = shown.Visible;
	// The credits show a count and no gadget stands under them, so a point they cover reaches none.
	place.Pieces.push_back(HudPanelPiece{shown.Visible ? shown.Box : Rect(0, 0, 0, 0), shown.Box, place.Laid, Rect(0, 0, 0, 0)});
	return(place);
}


namespace {

// The point of a place's laid-out rectangle that a screen point lands on: one a piece shows maps to its place, and one no gadget
// holds stands for a piece whose gadgets the point does not reach. Empty when no piece of the place covers the point.
std::optional<Point2D> Place_Input_Point(HudPanelPlace const & place, Point2D const & point)
{
	Point2D const nowhere(-0x4000, -0x4000);
	for (HudPanelPiece const & piece : place.Pieces) {
		if (!piece.Area.Is_Point_Within(point)) {
			continue;
		}
		Point2D const laid(piece.Laid.X + (point.X - piece.Shown.X) * piece.Laid.Width / std::max(1, piece.Shown.Width),
			piece.Laid.Y + (point.Y - piece.Shown.Y) * piece.Laid.Height / std::max(1, piece.Shown.Height));
		bool reaches = piece.Holds.Is_Point_Within(laid);
		for (HudPanelPiece const & other : place.Pieces) {
			reaches = reaches && (piece.Own || !other.Own || !other.Holds.Is_Point_Within(laid));
		}
		return(reaches ? laid : nowhere);
	}
	return(std::nullopt);
}

// Does the screen show the place where its gadgets lay it out, as one piece?
bool Place_Is_Natural(HudPanelPlace const & place)
{
	return(place.Pieces.empty() || (place.Visible && place.Pieces.size() == 1 && place.Shown == place.Laid));
}

}


Point2D Hud_Panel_Input_Point(Point2D const & point)
{
	if (!Options.HudFramework && !Spectator_View_On()) {
		return(point);
	}
	// The credits stand over the sidebar, and the sidebar over the strip, where they meet.
	HudPanelPlace const places[3] = {Hud_Credits_Place(), Hud_Panel_Place(), Hud_Strip_Place()};
	if (Place_Is_Natural(places[0]) && Place_Is_Natural(places[1]) && Place_Is_Natural(places[2])) {
		return(point);
	}
	for (HudPanelPlace const & place : places) {
		std::optional<Point2D> const laid = Place_Input_Point(place, point);
		if (laid) {
			return(*laid);
		}
	}
	for (HudPanelPlace const & place : places) {
		if (place.Laid.Is_Point_Within(point)) {
			return(Point2D(-0x4000, -0x4000));
		}
	}
	return(point);
}


Rect Hud_Panel_Shown_Rect(Rect const & laid)
{
	HudPanelPlace const place = Hud_Panel_Place();
	for (HudPanelPiece const & piece : place.Pieces) {
		if (piece.Own && piece.Holds.Is_Point_Within(laid.Top_Left())) {
			return(Hud_Rect_Mapped(laid, piece.Laid, piece.Shown));
		}
	}
	return(Hud_Rect_Mapped(laid, place.Laid, place.Shown));
}


Rect Hud_Strip_Shown_Rect(Rect const & laid)
{
	HudPanelPlace const place = Hud_Strip_Place();
	return(place.Pieces.empty() ? laid : Hud_Rect_Mapped(laid, place.Laid, place.Shown));
}


Rect Hud_Tooltip_Shown_Rect(unsigned id, Rect const & laid)
{
	// The spectator's parts are not on the build panel, and a spectator of everybody has none.
	if (Is_Watch_Hud_Tip(id)) {
		return(laid);
	}
	return(TabClass::Is_Command_Button_Id(id) ? Hud_Strip_Shown_Rect(laid) : Hud_Panel_Shown_Rect(laid));
}


static unsigned HudPressedButton = 0;


void Hud_Press_Button(unsigned id)
{
	HudPressedButton = id;
}


unsigned Hud_Take_Pressed_Button(void)
{
	unsigned const id = HudPressedButton;
	HudPressedButton = 0;
	return(id);
}


int Hud_Text_Right(int stock_right)
{
	if (!Modern_Interface() || !GameActive || !ScenarioActive || !Map.IsSidebarActive) {
		return(stock_right);
	}
	return(std::min(stock_right, Hud_Layout().Panel.X - HUD_MARGIN));
}


int Hud_Text_Top(int stock_top)
{
	return(Spectator_View_On() ? stock_top + Watch_Hud_Input().TextTop : stock_top);
}


bool Hud_Draws_Build_Panel(void)
{
	return(Modern_Interface() && !UIHud.Replaces("build-panel") && !Spectator_View_On());
}


namespace {

struct HudColors {
	RGBClass Border;
	RGBClass Shade;
};

int Player_Side(void)
{
	return((PlayerPtr != NULL) ? int(PlayerPtr->Class->Side) : 0);
}

// The side's own interface color, when its section sets one or its first country has a colored
// scheme, and none for the three stock sides without a key, whose colors are fixed below.
bool Side_Own_Color(int side, RGBClass & color)
{
	if (side < 0 || side >= Sides.Count()) {
		return(false);
	}
	if (side < 3 && !Sides[side]->IsHudColor) {
		return(false);
	}
	return(Sides[side]->Hud_Color(color));
}

// The Allies' blue, the Soviets' red and Yuri's purple. Another side takes its own color.
HudColors Side_Colors(void)
{
	static HudColors const _colors[] = {
		{RGBClass(72, 128, 200), RGBClass(28, 48, 80)},
		{RGBClass(196, 52, 40), RGBClass(80, 24, 20)},
		{RGBClass(150, 72, 196), RGBClass(60, 30, 84)},
	};
	int side = Player_Side();
	RGBClass own;
	if (Side_Own_Color(side, own)) {
		HSVClass const hsv = own;
		int const shade_value = hsv.Get_Value() * 2 / 5;
		HSVClass const shade((unsigned char)hsv.Get_Hue(), (unsigned char)(hsv.Get_Saturation() * 9 / 10), (unsigned char)shade_value);
		return(HudColors{own, RGBClass(shade)});
	}
	if (side < 0 || side >= int(sizeof(_colors) / sizeof(_colors[0]))) {
		side = 0;
	}
	HudColors colors = _colors[side];
	colors.Border = Hud_Mod_Color(HudColorKey(HUD_COLOR_SIDE0_BORDER + side * 2)).value_or(colors.Border);
	colors.Shade = Hud_Mod_Color(HudColorKey(HUD_COLOR_SIDE0_SHADE + side * 2)).value_or(colors.Shade);
	return(colors);
}


int Channel(int pixel, int right, int left)
{
	return(((pixel >> right) & (0xFF >> left)) << left);
}


// Is this hicolor pixel the near-black backing that Yuri's Revenge drew its sidebar buttons on?
bool Is_Backing(int pixel)
{
	int const most = 24;
	return(Channel(pixel, DSurface::RedRight, DSurface::RedLeft) <= most
		&& Channel(pixel, DSurface::GreenRight, DSurface::GreenLeft) <= most
		&& Channel(pixel, DSurface::BlueRight, DSurface::BlueLeft) <= most);
}

}


Rect Hud_Header_Rect(HudLayout const & layout)
{
	return(Rect(HUD_MARGIN, layout.Buttons.Y - 2, layout.Panel.Width - HUD_MARGIN * 2, layout.Buttons.Height + 4));
}


RGBClass Hud_Fill_Color(void)
{
	return(Hud_Mod_Color(HUD_COLOR_FILL).value_or(RGBClass(20, 22, 26)));
}


bool Sidebar_Opacity_Forced(void)
{
	return(DeploymentConfig.SidebarOpacity.has_value());
}


int Sidebar_Opacity_In_Force(void)
{
	return(std::clamp(DeploymentConfig.SidebarOpacity.value_or(Options.SidebarOpacity), 0, 100));
}


RGBClass Hud_Well_Color(void)
{
	return(Hud_Mod_Color(HUD_COLOR_WELL).value_or(RGBClass(8, 9, 11)));
}


RGBClass Hud_Well_Line_Color(void)
{
	return(Hud_Mod_Color(HUD_COLOR_WELL_LINE).value_or(RGBClass(48, 52, 60)));
}


RGBClass Hud_Flash_Color(void)
{
	return(Hud_Mod_Color(HUD_COLOR_FLASH).value_or(RGBClass(235, 235, 235)));
}


RGBClass Hud_Glyph_Color(HudGlyphType glyph)
{
	switch (glyph) {
		case HUD_GLYPH_CREDITS: return(RGBClass(255, 170, 57));
		case HUD_GLYPH_POWER: return(RGBClass(49, 190, 115));
		case HUD_GLYPH_POWER_SHORT: return(RGBClass(231, 48, 41));
		case HUD_GLYPH_NO_FUNDS: return(RGBClass(255, 170, 57));
	}
	return(RGBClass(255, 255, 255));
}


void Draw_Hud_Frame(Surface & surface, Rect const & rect)
{
	HudColors const & colors = Side_Colors();
	Draw_Hud_Fill(surface, rect);
	surface.Draw_Rect(rect, DSurface::Build_Hicolor_Pixel(colors.Border));
	Rect inner(rect.X + 1, rect.Y + 1, rect.Width - 2, rect.Height - 2);
	surface.Draw_Rect(inner, DSurface::Build_Hicolor_Pixel(colors.Shade));
}


void Draw_Hud_Well(Surface & surface, Rect const & rect)
{
	surface.Fill_Rect(rect, DSurface::Build_Hicolor_Pixel(Hud_Well_Color()));
	surface.Draw_Rect(rect, DSurface::Build_Hicolor_Pixel(Hud_Well_Line_Color()));
}


void Outline_Hud_Readout(Surface & surface, Rect const & well)
{
	Rect const inside = Intersect(surface.Get_Rect(), Rect(well.X + 1, well.Y + 1, well.Width - 2, well.Height - 2));
	SurfaceLock lock(surface);
	if (!inside.Is_Valid() || !lock.Is_Valid() || surface.Bytes_Per_Pixel() != 2) {
		return;
	}

	unsigned short * const pixels = lock.As<unsigned short>();
	int const stride = surface.Stride() / 2;
	unsigned short const empty = static_cast<unsigned short>(DSurface::Build_Hicolor_Pixel(Hud_Well_Color()));
	unsigned short const black = static_cast<unsigned short>(DSurface::Build_Hicolor_Pixel(RGBClass(0, 0, 0)));
	auto const is_drawn = [&](int x, int y) {
		unsigned short const pixel = pixels[y * stride + x];
		return(pixel != empty && pixel != black);
	};
	for (int y = inside.Y; y < inside.Y + inside.Height; y++) {
		for (int x = inside.X; x < inside.X + inside.Width; x++) {
			if (pixels[y * stride + x] != empty) {
				continue;
			}
			bool beside = false;
			for (int ny = std::max(y - 1, inside.Y); ny <= std::min(y + 1, inside.Y + inside.Height - 1); ny++) {
				for (int nx = std::max(x - 1, inside.X); nx <= std::min(x + 1, inside.X + inside.Width - 1); nx++) {
					beside = beside || is_drawn(nx, ny);
				}
			}
			if (beside) {
				pixels[y * stride + x] = black;
			}
		}
	}
}


void Draw_Hud_Highlight(Surface & surface, Rect const & rect)
{
	Draw_Hud_Well(surface, rect);
	surface.Draw_Rect(rect, DSurface::Build_Hicolor_Pixel(Side_Colors().Border));
}


int Hud_Side_Pixel(void)
{
	return(DSurface::Build_Hicolor_Pixel(Side_Colors().Border));
}


int Hud_Flash_Pixel(void)
{
	return(DSurface::Build_Hicolor_Pixel(Hud_Flash_Color()));
}


void Draw_Hud_Cutout(Surface & surface, ConvertClass & drawer, ShapeSet const * shape, int frame, Point2D const & at, int width, int height, int outline)
{
	if (shape == NULL || surface.Bytes_Per_Pixel() != 2 || width <= 0 || height <= 0) {
		return;
	}

	static BSurface * _scratch = NULL;
	int const w = width + 2;
	int const h = height + 2;
	if (_scratch == NULL || _scratch->Get_Width() < w || _scratch->Get_Height() < h) {
		delete _scratch;
		_scratch = new BSurface(std::max(w, 64), std::max(h, 64), 2);
	}

	int const key = DSurface::Build_Hicolor_Pixel(255, 0, 255);
	Rect const area(0, 0, w, h);
	_scratch->Fill_Rect(area, key);
	Draw_Shape(*_scratch, drawer, shape, frame, Point2D(1, 1), area, SHAPE_NORMAL);

	auto solid = [&](unsigned short const * row, int x) {
		int const pixel = row[x];
		return(pixel != key && !Is_Backing(pixel));
	};

	Rect const bounds = surface.Get_Rect();
	SurfaceLock scratch_lock(*_scratch);
	SurfaceLock dest_lock(surface);
	unsigned short const * source = scratch_lock.As<unsigned short const>();
	unsigned short * dest = dest_lock.As<unsigned short>();
	if (source != NULL && dest != NULL) {
		int const sstride = _scratch->Stride() / 2;
		int const dstride = surface.Stride() / 2;
		for (int y = 0; y < h; y++) {
			int const dy = at.Y - 1 + y;
			if (dy < bounds.Y || dy >= bounds.Y + bounds.Height) {
				continue;
			}
			unsigned short const * row = source + y * sstride;
			for (int x = 0; x < w; x++) {
				int const dx = at.X - 1 + x;
				if (dx < bounds.X || dx >= bounds.X + bounds.Width) {
					continue;
				}
				if (solid(row, x)) {
					dest[dy * dstride + dx] = row[x];
				} else if (outline != -1) {
					bool const edge = (x > 0 && solid(row, x - 1)) || (x + 1 < w && solid(row, x + 1))
						|| (y > 0 && solid(row - sstride, x)) || (y + 1 < h && solid(row + sstride, x));
					if (edge) {
						dest[dy * dstride + dx] = static_cast<unsigned short>(outline);
					}
				}
			}
		}
	}
}


void Draw_Hud_Ring(Surface & surface, Rect const & tile, int radius, int pixel, int thickness)
{
	int const r = radius + thickness;
	int const w = tile.Width + thickness * 2;
	int const h = tile.Height + thickness * 2;
	for (int y = 0; y < h; y++) {
		for (int x = 0; x < w; x++) {
			double const dx = x - std::clamp(x, r, w - 1 - r);
			double const dy = y - std::clamp(y, r, h - 1 - r);
			double const distance = std::sqrt(dx * dx + dy * dy);
			if (distance >= radius + 0.5 && distance < r + 0.5) {
				surface.Put_Pixel(Point2D(tile.X - thickness + x, tile.Y - thickness + y), pixel);
			}
		}
	}
}


namespace {

// The readout symbols, HUD_GLYPH_WIDTH by HUD_GLYPH_HEIGHT, in HudGlyphType order.
char const * const Glyph_Rows[][HUD_GLYPH_HEIGHT] = {
	{
		"...##...",
		".######.",
		"##.##.##",
		"##.##...",
		".#####..",
		"...####.",
		"...##.##",
		"##.##.##",
		".######.",
		"...##..."
	},
	{
		"....####",
		"...####.",
		"..####..",
		".####...",
		"########",
		"...####.",
		"..####..",
		".####...",
		".##.....",
		"#......."
	},
	{
		"....####",
		"...####.",
		"..####..",
		".###....",
		"........",
		"....###.",
		"..####..",
		".####...",
		".##.....",
		"#......."
	},
	{
		"#..##...",
		".#.####.",
		"###.#.##",
		"###.#...",
		".###.#..",
		"...##.#.",
		"...###.#",
		"##.###.#",
		".######.",
		"...##..#"
	}
};

}


void Draw_Hud_Glyph(Surface & surface, Rect const & well, HudGlyphType glyph, RGBClass const & color)
{
	char const * const * rows = Glyph_Rows[glyph];
	int const left = well.X + 5;
	int const top = well.Y + (well.Height - HUD_GLYPH_HEIGHT) / 2;
	int const shadow = DSurface::Build_Hicolor_Pixel(RGBClass(0, 0, 0));
	int const pixel = DSurface::Build_Hicolor_Pixel(color);
	for (int pass = 0; pass < 2; pass++) {
		for (int y = 0; y < HUD_GLYPH_HEIGHT; y++) {
			for (int x = 0; x < HUD_GLYPH_WIDTH; x++) {
				if (rows[y][x] == '#') {
					surface.Put_Pixel(Point2D(left + x + 1 - pass, top + y + 1 - pass), pass == 0 ? shadow : pixel);
				}
			}
		}
	}
}


namespace {

// Copies the rows of a part of a surface (the sidebar's or the command strip's) that differ from what last holds into last,
// and gives the first and the end of those rows (the nearest rows around all the changes). An empty or differently sized
// last counts as all rows changed. False when no row changed or the part is not wholly on the surface.
bool Surface_Part_Changed(Surface * surface, Rect const & part, std::vector<unsigned short> & last, HudPictureRows & rows)
{
	Rect const area = surface != NULL ? Intersect(surface->Get_Rect(), part) : Rect(0, 0, 0, 0);
	if (!area.Is_Valid() || area.Width != part.Width || area.Height != part.Height) {
		return(false);
	}

	SurfaceLock lock(*surface);
	unsigned short const * source = lock.As<unsigned short const>();
	if (source == NULL || surface->Bytes_Per_Pixel() != 2) {
		return(false);
	}

	bool const fresh = last.size() != (size_t)part.Width * part.Height;
	if (fresh) {
		last.assign((size_t)part.Width * part.Height, 0);
	}
	size_t const row_bytes = (size_t)part.Width * sizeof(unsigned short);
	int const stride = surface->Stride() / 2;
	rows = {part.Height, 0};
	for (int y = 0; y < part.Height; y++) {
		unsigned short const * from = source + (part.Y + y) * stride + part.X;
		unsigned short * to = &last[(size_t)y * part.Width];
		if (fresh || std::memcmp(to, from, row_bytes) != 0) {
			std::memcpy(to, from, row_bytes);
			rows.First = std::min(rows.First, y);
			rows.End = y + 1;
		}
	}
	return(rows.First < rows.End);
}


// The opaque RGBA bytes of every 565 pixel, widened as Rgb565_Widen_Replicated or as Rgb565_Widen does.
std::uint32_t const * Picture_Colours(bool replicated)
{
	static std::vector<std::uint32_t> _tables[2];
	std::vector<std::uint32_t> & table = _tables[replicated];
	if (table.empty()) {
		table.resize(65536);
		for (int pixel = 0; pixel < 65536; pixel++) {
			std::uint8_t bytes[4] = {0, 0, 0, 255};
			(replicated ? Rgb565_Widen_Replicated : Rgb565_Widen)((std::uint16_t)pixel, bytes[0], bytes[1], bytes[2]);
			std::memcpy(&table[pixel], bytes, 4);
		}
	}
	return(table.data());
}

}


RGBClass Hud_Frame_Color(RGBClass const & rgb)
{
	std::uint8_t bytes[4];
	std::memcpy(bytes, &Picture_Colours(Video_Frame_Replicates_Bits())[DSurface::Build_Hicolor_Pixel(rgb) & 0xFFFF], 4);
	return(RGBClass(bytes[0], bytes[1], bytes[2]));
}


unsigned Hud_Surface_Changes(Surface const * surface)
{
	DSurface const * const drawn = dynamic_cast<DSurface const *>(surface);
	return(drawn != NULL ? drawn->Change_Count() : 0);
}


bool Hud_Surface_Picture(Surface * surface, Rect const & part, HudPictureType type, std::vector<unsigned short> & last, std::vector<std::uint8_t> & rgba, HudPictureRows & rows)
{
	if (!Surface_Part_Changed(surface, part, last, rows)) {
		return(false);
	}

	rgba.resize(last.size() * 4);
	std::uint32_t const * const colours = Picture_Colours(Video_Frame_Replicates_Bits());
	size_t const first = (size_t)rows.First * part.Width;
	size_t const end = (size_t)rows.End * part.Width;
	if (type == HudPictureType::CLASSIC) {
		for (size_t index = first; index < end; index++) {
			std::memcpy(&rgba[index * 4], &colours[last[index]], 4);
		}
		return(true);
	}

	// The document draws the background, the wells and their outlines itself, under the picture, so a cutout leaves out the
	// pixels the game drew in those three colours.
	unsigned short const cut_pixels[] = {
		static_cast<unsigned short>(DSurface::Build_Hicolor_Pixel(Hud_Fill_Color())),
		static_cast<unsigned short>(DSurface::Build_Hicolor_Pixel(Hud_Well_Color())),
		static_cast<unsigned short>(DSurface::Build_Hicolor_Pixel(Hud_Well_Line_Color())),
	};
	bool const cutout = type == HudPictureType::PANEL_CUTOUT;
	for (size_t index = first; index < end; index++) {
		unsigned short const pixel = last[index];
		std::uint8_t * out = &rgba[index * 4];
		if (cutout && std::find(std::begin(cut_pixels), std::end(cut_pixels), pixel) != std::end(cut_pixels)) {
			std::memset(out, 0, 4);
		} else {
			std::memcpy(out, &colours[pixel], 4);
		}
	}
	return(true);
}


RGBClass Hud_Active_Color(void)
{
	RGBClass const & border = Side_Colors().Border;
	return(RGBClass((border.Get_Red() + 255) / 2, (border.Get_Green() + 255) / 2, (border.Get_Blue() + 255) / 2));
}


int Hud_Active_Pixel(void)
{
	return(DSurface::Build_Hicolor_Pixel(Hud_Active_Color()));
}


void Hud_Frame_Colors(RGBClass & border, RGBClass & shade)
{
	HudColors const colors = Side_Colors();
	border = colors.Border;
	shade = colors.Shade;
}


std::string Hud_Icon_File(char const * name, char const * extension, char const * request)
{
	// The hues of the interface the three stock sides' icon sheets are drawn in.
	static char const _letters[] = {'A', 'S', 'Y'};
	static int const _hues[] = {218, 4, 275};

	int side = Player_Side();
	int shape_side = (side >= 0 && side < int(sizeof(_letters))) ? side : 0;
	int turn = 0;
	RGBClass own;
	if (Side_Own_Color(side, own)) {
		HSVClass const hsv = own;
		if (hsv.Get_Saturation() >= 48) {
			int const wanted = hsv.Get_Hue() * 360 / 255;
			turn = (wanted - _hues[shape_side] + 540) % 360 - 180;
		}
	}
	char file[64];
	std::snprintf(file, sizeof(file), "HUD%c%s%s.%s", _letters[shape_side], name, request, extension);
	return(TrueColour_Tinted_Name(file, turn));
}


ShapeSet const * Hud_Icon(char const * name)
{
	return(static_cast<ShapeSet const *>(MFCD::Retrieve(Hud_Icon_File(name, "SHP").c_str())));
}


void Draw_Hud_Fill(Surface & surface, Rect const & rect)
{
	surface.Fill_Rect(rect, DSurface::Build_Hicolor_Pixel(Hud_Fill_Color()));
}


void Draw_Hud_Panel(Surface & surface)
{
	HudLayout const layout = Hud_Layout();
	Draw_Hud_Frame(surface, Rect(0, 0, layout.Panel.Width, layout.Panel.Height));
	Draw_Hud_Well(surface, layout.Credits);
	Draw_Hud_Well(surface, layout.PowerReadout);
	Draw_Hud_Well(surface, layout.Radar);
	Draw_Hud_Well(surface, layout.Power);
}


namespace {

// Mixes a panel colour over a map pixel, the colour taking the opacity percent of the result.
unsigned short Blend_Over_Map(unsigned short map, RGBClass const & colour, int opacity)
{
	RGBClass const under = DSurface::Deconstruct_Hicolor_Pixel(map);
	auto mix = [opacity](int beneath, int tint) {
		return((beneath * (100 - opacity) + tint * opacity + 50) / 100);
	};
	return(static_cast<unsigned short>(DSurface::Build_Hicolor_Pixel(
		mix(under.Get_Red(), colour.Get_Red()), mix(under.Get_Green(), colour.Get_Green()), mix(under.Get_Blue(), colour.Get_Blue()))));
}


bool Rect_Holds(Rect const & outer, Rect const & inner)
{
	Rect const common = Intersect(outer, inner);
	return(common.Is_Valid() && common.X == inner.X && common.Y == inner.Y && common.Width == inner.Width && common.Height == inner.Height);
}


// Each 16-bit pixel blended with the panel fill and with a well at one opacity. The panel is drawn every frame, so a
// lookup replaces the channel mixing for each background pixel.
struct HudBlendTable {
	int Opacity = -1;
	std::vector<unsigned short> Fill;
	std::vector<unsigned short> Well;
};


HudBlendTable const & Hud_Blend_Table(int opacity)
{
	static HudBlendTable table;
	if (table.Opacity != opacity) {
		table.Opacity = opacity;
		table.Fill.resize(65536);
		table.Well.resize(65536);
		for (int pixel = 0; pixel < 65536; pixel++) {
			table.Fill[pixel] = Blend_Over_Map(static_cast<unsigned short>(pixel), Hud_Fill_Color(), opacity);
			table.Well[pixel] = Blend_Over_Map(static_cast<unsigned short>(pixel), Hud_Well_Color(), opacity);
		}
	}
	return(table);
}


// The colours that mark panel background, and the table that blends them with the map.
struct HudPanelColours {
	unsigned short Fill;
	unsigned short Well;
	HudBlendTable const * Blend;
};


// A background pixel over the map layer key becomes the layer's tint key and over anything else is blended with it;
// any other pixel is copied.
inline unsigned short Panel_Pixel(unsigned short pixel, unsigned short target, HudPanelColours const & colours)
{
	bool const is_fill = pixel == colours.Fill;
	if (!is_fill && pixel != colours.Well) {
		return(pixel);
	}
	if (target == VIDEO_LAYER_KEY) {
		return(is_fill ? VIDEO_LAYER_TINT_KEYS[0] : VIDEO_LAYER_TINT_KEYS[1]);
	}
	return(is_fill ? colours.Blend->Fill[target] : colours.Blend->Well[target]);
}


// Draws count panel pixels from in over out, in a span that crosses no solid area.
void Panel_Span(unsigned short const * in, unsigned short * out, int count, HudPanelColours const & colours)
{
	int x = 0;
#ifdef HUD_PANEL_SSE2
	__m128i const fill = _mm_set1_epi16(static_cast<short>(colours.Fill));
	__m128i const well = _mm_set1_epi16(static_cast<short>(colours.Well));
	__m128i const key = _mm_set1_epi16(static_cast<short>(VIDEO_LAYER_KEY));
	__m128i const tint_fill = _mm_set1_epi16(static_cast<short>(VIDEO_LAYER_TINT_KEYS[0]));
	__m128i const tint_well = _mm_set1_epi16(static_cast<short>(VIDEO_LAYER_TINT_KEYS[1]));
	for (; x + 8 <= count; x += 8) {
		__m128i const pixel = _mm_loadu_si128(reinterpret_cast<__m128i const *>(in + x));
		__m128i const is_fill = _mm_cmpeq_epi16(pixel, fill);
		__m128i const background = _mm_or_si128(is_fill, _mm_cmpeq_epi16(pixel, well));
		if (_mm_movemask_epi8(background) == 0) {
			_mm_storeu_si128(reinterpret_cast<__m128i *>(out + x), pixel);
			continue;
		}
		__m128i const target = _mm_loadu_si128(reinterpret_cast<__m128i const *>(out + x));
		if (_mm_movemask_epi8(_mm_andnot_si128(_mm_cmpeq_epi16(target, key), background)) == 0) {
			__m128i const tint = _mm_or_si128(_mm_and_si128(is_fill, tint_fill), _mm_andnot_si128(is_fill, tint_well));
			_mm_storeu_si128(reinterpret_cast<__m128i *>(out + x), _mm_or_si128(_mm_and_si128(background, tint), _mm_andnot_si128(background, pixel)));
			continue;
		}
		for (int i = x; i < x + 8; i++) {
			out[i] = Panel_Pixel(in[i], out[i], colours);
		}
	}
#endif
	for (; x < count; x++) {
		out[x] = Panel_Pixel(in[x], out[x], colours);
	}
}

}


/// <summary>
/// Copies a part of the sidebar surface onto the frame for the modern build panel.
/// The panel's fill and well pixels are blended over the map beneath them at the Sidebar opacity in force
/// percent. Where the frame holds the video map layer key instead of the map, they become the layer's tint keys,
/// which the presenter blends over the map layer. Every other pixel is copied as drawn, including all of the radar
/// and the buttons.
/// While emissive masks are on, the emissive values under the panel are updated as Bit_Blit updates them,
/// so map glow behind the panel does not light it.
/// </summary>
/// <param name="surface">The frame the panel is copied onto.</param>
/// <param name="dest">The place on the frame, which must lie inside it.</param>
/// <param name="source">The sidebar surface the panel is drawn on.</param>
/// <param name="source_rect">The part of the sidebar surface to copy, the same size as dest.</param>
void Blit_Hud_Panel(Surface & surface, Rect const & dest, Surface const & source, Rect const & source_rect)
{
	int const opacity = std::clamp(Sidebar_Opacity_In_Force(), 0, 100);
	bool const fits = dest.Width == source_rect.Width && dest.Height == source_rect.Height
		&& Rect_Holds(surface.Get_Rect(), dest) && Rect_Holds(source.Get_Rect(), source_rect);
	if (opacity >= 100 || !fits || surface.Bytes_Per_Pixel() != 2 || source.Bytes_Per_Pixel() != 2) {
		surface.Blit_From(dest, source, source_rect);
		return;
	}

	// Both locks are released before the plain blit below if either one fails.
	{
		SurfaceLock out_lock(surface);
		SurfaceLock in_lock(source);
		if (out_lock.Is_Valid() && in_lock.Is_Valid()) {
			unsigned short * out = out_lock.As<unsigned short>();
			unsigned short const * in = in_lock.As<unsigned short const>();
			int const out_stride = surface.Stride() / 2;
			int const in_stride = source.Stride() / 2;
			RGBClass const fill = Hud_Fill_Color();
			RGBClass const well = Hud_Well_Color();
			int const fill_pixel = DSurface::Build_Hicolor_Pixel(fill);
			int const well_pixel = DSurface::Build_Hicolor_Pixel(well);
			HudLayout const layout = Hud_Layout();
			Rect const solid[] = {layout.Radar, layout.Buttons, layout.Options};
			HudBlendTable const & blend = Hud_Blend_Table(opacity);
			Video_Set_Layer_Tint(0, fill.Get_Red(), fill.Get_Green(), fill.Get_Blue(), opacity);
			Video_Set_Layer_Tint(1, well.Get_Red(), well.Get_Green(), well.Get_Blue(), opacity);

			HudPanelColours const colours = {static_cast<unsigned short>(fill_pixel), static_cast<unsigned short>(well_pixel), &blend};
			for (int y = 0; y < dest.Height; y++) {
				int const sy = source_rect.Y + y;
				unsigned short const * const row_in = in + sy * in_stride + source_rect.X;
				unsigned short * const row_out = out + (dest.Y + y) * out_stride + dest.X;

				// The solid areas that cross this row, as spans of x from the left of the copied part.
				std::pair<int, int> crossing[std::size(solid)];
				int crossings = 0;
				for (Rect const & rect : solid) {
					if (sy >= rect.Y && sy < rect.Y + rect.Height) {
						int const left = std::clamp(rect.X - source_rect.X, 0, dest.Width);
						int const right = std::clamp(rect.X + rect.Width - source_rect.X, 0, dest.Width);
						if (right > left) {
							crossing[crossings++] = {left, right};
						}
					}
				}
				std::sort(crossing, crossing + crossings);

				// Solid pixels are copied as drawn; the spans between them are drawn as panel.
				int x = 0;
				for (int index = 0; index < crossings; index++) {
					int const left = std::max(crossing[index].first, x);
					if (left > x) {
						Panel_Span(row_in + x, row_out + x, left - x, colours);
					}
					if (crossing[index].second > left) {
						std::memcpy(row_out + left, row_in + left, static_cast<std::size_t>(crossing[index].second - left) * sizeof(unsigned short));
						x = crossing[index].second;
					}
				}
				if (x < dest.Width) {
					Panel_Span(row_in + x, row_out + x, dest.Width - x, colours);
				}
			}

			if (Emissive_Is_Enabled()) {
				Emissive_After_Bit_Blit(surface, dest.X, dest.Y, source, source_rect.X, source_rect.Y, dest.Width, dest.Height);
			}
			return;
		}
	}

	surface.Blit_From(dest, source, source_rect);
}


std::string Panel_Text(char const * label, char const * fallback)
{
	return(StringTable.Find_UTF8(label, fallback));
}
