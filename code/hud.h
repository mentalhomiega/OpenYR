/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "rect.h"

#include <cstdint>
#include <string>
#include <vector>

class ConvertClass;
class RGBClass;
class ShapeSet;
class Surface;

// Is the modern interface on: the map over the whole screen with the controls in panels over it?
bool Modern_Interface(void);

// Does the classic sidebar or the command strip stand over the map instead of beside it? One does while HudFramework is on
// and its settings differ from the defaults: moved, scaled, faded or hidden. The map then takes the whole screen.
bool Classic_Hud_Floats(void);

// Does the map take the whole screen with the interface over it: in the modern style, or while the classic sidebar or
// command strip floats?
bool Map_Under_Hud(void);

// Lays the tactical view out again when the classic sidebar or command strip starts or stops floating, so the map takes or
// gives back their column and row. Call it between frames.
void Classic_View_Follow_Sidebar(void);

// The screen rectangle of the tactical view for the current screen size and interface style.
Rect Tactical_View_Rect(void);

// The screen column of the sidebar's left edge, and the row of its top edge.
int Sidebar_Screen_X(void);
int Sidebar_Screen_Y(void);

// The width of the surface the sidebar, radar and power bar draw into.
int Sidebar_Surface_Width(void);

// Is the screen point over the map, and not over the sidebar, the command bar or a panel drawn on the map?
bool Point_Over_Map(Point2D const & point);

// The parts of the build panel that can be moved on their own (Hud_Panel_Parts).
constexpr int HUD_PANEL_PARTS = 4;

// The modern interface's build panel, laid out for the current screen. Panel is in screen
// coordinates; the other rectangles are in the panel's own coordinates, which are also the
// sidebar surface's.
struct HudLayout {
	Rect Panel;
	Rect Buttons;		// The beacon, sell, power and repair buttons, left to right.
	Rect Options;		// The options button, right of the others.
	Rect Radar;
	Rect Readouts;		// The credits and the power readout.
	Rect Credits;
	Rect PowerReadout;
	Rect Power;			// The power bar, beside the tabs.
	Rect Tabs;			// The category tabs, one above the other, or side by side above the grid while TabsAcross.
	Rect Grid;			// The cameo slots.
	Rect Arrows;		// The cameo scroll buttons, directly under the grid.
	Rect Parts[HUD_PANEL_PARTS];		// The parts HudSeparateParts lets the player move, in the order of Hud_Panel_Parts.
	int Rows;			// The cameo rows the grid shows.
	bool TabsAcross;	// Are the tabs in a row above the grid because a column of them would not fit beside it?
	int TabGap;			// The gap between neighbouring tabs: HUD_TAB_GAP, less when the column is short.
};

enum HudEnums {
	HUD_PANEL_WIDTH=250,
	HUD_MARGIN=6,
	HUD_GRID_COLUMNS=3,
	HUD_TAB_WIDTH=28,
	HUD_TAB_GAP=4,			// The gap between neighbouring tabs.
	HUD_TAB_ROW_HEIGHT=HUD_TAB_WIDTH + 4,	// The height a row of tabs above the cameo grid takes.
	HUD_TAB_MIN_GAP=2,		// The least gap a column of tabs closes up to before they stand in a row instead.
	HUD_MIN_ROWS=1,			// The fewest cameo rows the Sidebar rows setting can ask for.
	HUD_DEFAULT_ROWS=4,		// The Sidebar rows setting's default, as OpenRA's sidebar shows.
	HUD_ARROWS_HEIGHT=26,	// The scroll arrows' row, with the gap above it.
	HUD_POWER_WIDTH=12,
	HUD_TIP_PADDING=3,
	HUD_BUTTON_SIZE=28,
	HUD_BUTTON_GAP=4,
	HUD_DEFAULT_OPACITY=40,	// The Sidebar opacity setting's default: the percent of the panel background that stays solid.
	HUD_ICON_RADIUS=4,		// The corner radius of the icons in the ui folder.
	HUD_TIMER_LINE_HEIGHT=16,	// The height of a line of the superweapon and mission timers, before any scale.
	HUD_MESSAGE_LINES=6,		// The most lines the message list shows, with the chat line being typed.
	HUD_MESSAGE_LINE_HEIGHT=14	// The height of a line of the message list, before any scale.
};

// The cameo row limit for a frame of the given height, which may be one the screen is not showing yet.
int Hud_Max_Rows_For_Frame(int frame_height);

// The cameo rows the build panel shows: the Sidebar rows setting, or the value being previewed, held
// within the rows the current screen height allows.
int Hud_Rows(void);

// Shows this many rows in the build panel while the Display page previews them. Zero ends the preview
// and goes back to the saved setting.
void Hud_Rows_Preview(int rows);

// The same layout for a frame of the given size, with the panel on its right edge. The rectangles
// other than Panel are in the panel's own coordinates, as for Hud_Layout.
HudLayout Hud_Layout_For_Frame(int rows, int frame_width, int frame_height);

// The strip behind the build panel's top row of buttons, from margin to margin, in the panel's own coordinates.
Rect Hud_Header_Rect(HudLayout const & layout);

// The build panel laid out for the rows the screen shows now. With HudFramework on, Panel follows the build panel's
// offset settings; its size is the natural one whatever the panel's scale.
HudLayout Hud_Layout(void);

// A piece of the build panel, or the classic sidebar, that the screen shows: a point inside Area is taken as the point of
// the laid-out panel that Shown maps to Laid, and reaches a gadget there only inside Holds.
struct HudPanelPiece {
	Rect Area;		// Where the screen shows the piece, frame included.
	Rect Shown;		// A rectangle where the screen shows it,
	Rect Laid;		// and the same rectangle where the gadgets lay it out.
	Rect Holds;		// The laid-out part whose gadgets the piece reaches.
	bool Own = false;	// A part shown on its own: no other piece reaches its gadgets.
};

// The build panel, or the classic sidebar, where the screen shows it (Shown) and where its gadgets and the sidebar surface
// lay it out (Laid: Hud_Layout().Panel, or the sidebar's default column). They differ only while its document shows it
// elsewhere, at another scale, or hides it. Pieces lists what the screen shows, topmost first: the whole panel, or with
// HudSeparateParts the parts shown on their own and the frames round the parts left in the panel. A piece of a hidden
// panel has no area. A spectator's screen shows the radar alone, in its own panel.
struct HudPanelPlace {
	Rect Shown;
	Rect Laid;
	bool Visible = true;
	std::vector<HudPanelPiece> Pieces;
};
HudPanelPlace Hud_Panel_Place(void);

// The classic command strip in the same terms, while its document shows it: Laid is the strip where its gadgets stand and
// its surface is drawn, Shown is where the screen shows it. It has no pieces in the modern style, or without the document.
HudPanelPlace Hud_Strip_Place(void);

// The classic credits in the same terms, while their document shows them: Laid is the credits' slot in the sidebar's top rows,
// Shown is where the screen shows them. They have no pieces in the modern style, or without the document.
HudPanelPlace Hud_Credits_Place(void);

// A screen point as the gadgets take it: a point a shown piece of the build panel, the classic sidebar, the classic credits or the classic command
// strip covers becomes the point of the laid-out panel or strip under it, and a point of the laid-out panel or strip the
// screen does not show it at becomes one no gadget holds.
Point2D Hud_Panel_Input_Point(Point2D const & point);

// A rectangle of the laid-out panel, such as a gadget's, where the screen shows it.
Rect Hud_Panel_Shown_Rect(Rect const & laid);

// The same for a rectangle of the laid-out command strip, such as a button's.
Rect Hud_Strip_Shown_Rect(Rect const & laid);

// The box of a tooltip where the screen shows it, given the id of the gadget region it belongs to: a tooltip of a command
// strip button moves and scales with the strip, any other with the panel or sidebar.
Rect Hud_Tooltip_Shown_Rect(unsigned id, Rect const & laid);

// The game's next input takes the click of a build panel gadget that a document's button queued, as if the gadget were
// clicked. Hud_Take_Pressed_Button returns the gadget's id once, or zero when none is queued.
void Hud_Press_Button(unsigned id);
unsigned Hud_Take_Pressed_Button(void);

// The screen column text at the top of the view must stay left of while the build panel floats over it: the stock right
// edge given, or the panel's left edge less a margin when that is further left.
int Hud_Text_Right(int stock_right);

// The screen row text at the top left of the view starts at: the stock row given, moved below a spectator's table.
int Hud_Text_Top(int stock_top);

// Does the game's own code draw the modern build panel over the map? Not while a document shows it, nor for a spectator.
bool Hud_Draws_Build_Panel(void);

// Lays the build panel out again after its row count changes, at once rather than on the next frame.
void Modern_Panel_Rows_Changed(void);

// Draws a panel frame in the player's side colours: a dark fill inside a bright border.
void Draw_Hud_Frame(Surface & surface, Rect const & rect);

// Draws the dark well that a cameo slot, the radar or a readout sits in.
void Draw_Hud_Well(Surface & surface, Rect const & rect);

// The top of a readout's figures below the top of its well, one value for the money and the power so they stand in one line.
int const HUD_READOUT_TEXT_TOP = 2;

// Puts a black outline round what stands in a readout's well, so the figures keep their contrast over light ground behind the panel.
void Outline_Hud_Readout(Surface & surface, Rect const & well);

// Draws a well with a border in the player's side colour, for a button under the pointer.
void Draw_Hud_Highlight(Surface & surface, Rect const & rect);

// Draws a shape frame with its near-black backing left out, so art made for the dark Yuri's Revenge
// sidebar sits cleanly on a panel. An outline pixel other than -1 traces the shape one pixel outside it.
void Draw_Hud_Cutout(Surface & surface, ConvertClass & drawer, ShapeSet const * shape, int frame, Point2D const & at, int width, int height, int outline);

// Draws a ring of the given thickness just outside a rounded tile of the given corner radius.
void Draw_Hud_Ring(Surface & surface, Rect const & tile, int radius, int pixel, int thickness);

// The ShowFPS counts, one text for each line. The code-drawn counts and the fps document both show them.
std::vector<std::string> Hud_Frame_Rate_Lines(void);

// The modern interface's icon for the player's side, such as "T0" for the first tab, from the
// sheets in the ui folder. NULL when there is no sheet for it.
ShapeSet const * Hud_Icon(char const * name);

// The file of that icon's sheet for the player's side, with the "~T" request that turns its hues to the side's colour
// when the side's own colour differs from the sheet's: "HUDAT0.SHP", or "HUDAT0~T-38.png" with extension "png". A
// request goes between the name and the tint: "-classic" for the sheet drawn for the classic panel art, and "~H42" for the
// sheet resized to 42 pixels high, as a document shows it (UI_Load_Image), so "HUDAT0-classic~H42~T-38.png".
std::string Hud_Icon_File(char const * name, char const * extension, char const * request = "");

// The hicolor pixels for an outline in the player's side colour and for a bright attention outline.
int Hud_Side_Pixel(void);
int Hud_Active_Pixel(void);		// The side colour lightened, to mark the chosen icon.

// The same colours as RGB: a frame's border and inner line, the lightened mark and the panel background.
void Hud_Frame_Colors(RGBClass & border, RGBClass & shade);
RGBClass Hud_Active_Color(void);
RGBClass Hud_Fill_Color(void);

// The percent of the panels' background that stays solid, from 0 to 100: a mod's [Display] SidebarOpacity= when it forces one, else the
// player's Sidebar opacity setting. Whether a mod forces the value, so that the setting does nothing.
int Sidebar_Opacity_In_Force(void);
bool Sidebar_Opacity_Forced(void);
RGBClass Hud_Well_Color(void);
RGBClass Hud_Well_Line_Color(void);
RGBClass Hud_Flash_Color(void);		// The outline of a tab that holds a finished item.
int Hud_Flash_Pixel(void);

enum HudGlyphType {
	HUD_GLYPH_CREDITS,
	HUD_GLYPH_POWER,
	HUD_GLYPH_POWER_SHORT,		// The power symbol with its middle bar broken, for a base that uses more power than it makes.
	HUD_GLYPH_NO_FUNDS			// The credits symbol struck through, for production waiting for money.
};

enum HudGlyphSize {
	HUD_GLYPH_WIDTH=8,
	HUD_GLYPH_HEIGHT=10
};

// The colour each readout symbol is drawn in.
RGBClass Hud_Glyph_Color(HudGlyphType glyph);

// Draws a small credits or power symbol with a drop shadow at the left end of a readout well.
void Draw_Hud_Glyph(Surface & surface, Rect const & well, HudGlyphType glyph, RGBClass const & color);

// How a part of the sidebar surface becomes a document's picture.
enum class HudPictureType {
	PANEL,				// A part of the modern build panel, opaque.
	PANEL_CUTOUT,		// A part of the modern build panel with its background and wells left out, since the document draws them.
	CLASSIC				// The classic sidebar, opaque, in the colours the presenter shows the frame's pixels in now.
};

// The rows of a picture from First up to End.
struct HudPictureRows {
	int First;
	int End;
};

// Brings rgba, the RGBA pixels with premultiplied alpha of a part of the sidebar surface or the command strip's for a
// document to show, up to date with the surface: only the rows that differ from last, which holds the part's 565 pixels as they were, are copied and
// widened, and rows gives them. A last of another size starts the picture again, all rows. Returns false when no row
// changed or the part is not wholly on the surface, and nothing is then touched.
bool Hud_Surface_Picture(Surface * surface, Rect const & part, HudPictureType type, std::vector<unsigned short> & last, std::vector<std::uint8_t> & rgba, HudPictureRows & rows);

// A count that moves whenever anything draws on or reads a surface through a lock (the sidebar's or the command strip's), 0
// without a surface. The count read after a picture's own read stays the same until the next draw.
unsigned Hud_Surface_Changes(Surface const * surface);

// The colour as the frame shows it: reduced to the frame's 565 pixel and widened as the presenter widens the frame.
RGBClass Hud_Frame_Color(RGBClass const & rgb);

// Fills a rectangle with the panel background colour.
void Draw_Hud_Fill(Surface & surface, Rect const & rect);

// Draws the build panel's frame and its fixed wells onto the sidebar surface. The radar, power
// bar, credits and buttons draw over it.
void Draw_Hud_Panel(Surface & surface);

// Copies a part of the sidebar surface onto the frame as the build panel. The panel's background is
// blended over the map at Options.SidebarOpacity percent; the radar and the buttons are always opaque.
void Blit_Hud_Panel(Surface & surface, Rect const & dest, Surface const & source, Rect const & source_rect);

// The text of a string table label, or the fallback when the table lacks it.
std::string Panel_Text(char const * label, char const * fallback);
