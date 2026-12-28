/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The in-game HUD's element table and the layout that places its elements (docs/INGAME_UI.md, "HUD framework").

#pragma once

#include "rect.h"

#include <optional>
#include <span>
#include <string>
#include <vector>

class INIClass;


// Every in-game interface element, in the order of the table in hudelements.cpp.
enum HudElementId : int
{
	HUD_SCREEN = -1,		// Not an element: the frame, as an anchor target.
	HUD_MAP,
	HUD_BUILD_PANEL,
	HUD_BUTTON_ROW,
	HUD_PANEL_BUTTONS,
	HUD_OPTIONS_BUTTON,
	HUD_RADAR,
	HUD_READOUTS,
	HUD_CREDITS,
	HUD_POWER_READOUT,
	HUD_BUILD_AREA,
	HUD_POWER_BAR,
	HUD_TABS,
	HUD_CAMEO_GRID,
	HUD_SCROLL_ARROWS,
	HUD_SIDEBAR,
	HUD_COMMAND_BAR,
	HUD_TIMERS,
	HUD_MESSAGES,
	HUD_TOOLTIP,
	HUD_FPS,
	HUD_FRAME_GRAPH,
	HUD_REPLAY_LABEL,
	HUD_PERF_OVERLAY,
	HUD_OBJECT_MARKS,
	HUD_BEACONS,
	HUD_CURSOR,
	HUD_BRIEFING,
	HUD_GAME_MENUS,
	HUD_SCORE,
	HUD_LOADING_NOTICE,
	HUD_WATCH_OPTIONS,
	HUD_WATCH_PAGES,
	HUD_WATCH_TABLE,
	HUD_WATCH_CLOCK,
	HUD_WATCH_PANEL,
	HUD_WATCH_RADAR,
	HUD_WATCH_VIEWS,
	HUD_WATCH_VALUES,
	HUD_WATCH_CARD,
	HUD_WATCH_OUT,
	HUD_WATCH_SKIP,
	HUD_WATCH_TIMELINE,
	HUD_ELEMENT_COUNT
};


// What draws an element.
enum class HudKind : unsigned char
{
	DOCUMENT,	// An RmlUi document.
	GAME,		// The game's own drawing, kept on purpose and placed by the layout: the cameo grid, the radar, the power bar, the map.
	OLD			// Code not yet converted to a document.
};


// Where an element stands in one interface style.
enum class HudPlace : unsigned char
{
	ABSENT,		// The style does not show it.
	LAYOUT,		// The layout places it from its X and Y rules.
	REPORTED,	// Old code places it; the layout reports the rectangle that code uses.
	OWN,		// Old code places it inside its drawing, with no rectangle to report.
	WORLD,		// It follows objects on the map.
	POINTER,	// It follows the mouse pointer.
	SCREEN		// It is a screen or dialog of its own over the game.
};


enum class HudEdge : unsigned char
{
	START,		// Left or top.
	CENTER,
	END			// Right or bottom.
};


// How an element's length along one axis is found.
enum class HudLength : unsigned char
{
	FIXED,		// Size pixels.
	ROWS,		// Size pixels for each cameo row the grid shows.
	MATCH,		// The length of SizeTarget plus Size. The screen's length is taken at the element's scale.
	TO,			// From the element's start to SizeTarget's SizeEdge plus Size.
	MEASURED,	// Measured from what the element shows now.
	MAP			// Takes the shape of the map: see HudLayoutClass::Map_Length. Both axes of the element use it.
};


enum class HudMeasure : unsigned char
{
	NONE,
	TIMER_WIDTH,	// The widest line of the timer list.
	TIMER_HEIGHT,	// The timer list's lines.
	COMMAND_BAR_WIDTH,	// The command bar's frame around the buttons it shows.
	WATCH_PAGES_HEIGHT,	// The spectator's page picker, with its list while that is open.
	WATCH_TABLE_WIDTH,
	WATCH_TABLE_HEIGHT,
	WATCH_VIEWS_HEIGHT,	// The menu under the minimap, with its list while that is open.
	WATCH_VALUES_HEIGHT,
	WATCH_CARD_HEIGHT,
	WATCH_OUT_HEIGHT,	// The notice for a player who is out of the match.
	WATCH_SKIP_WIDTH,	// The buttons that skip in a replay, as many as find room.
	WATCH_TIMELINE_WIDTH
};


// Who sees an element of the modern interface: everyone, a person who plays, or a spectator (docs/INGAME_UI.md, "Spectator view").
enum class HudAudience : unsigned char
{
	ALL,
	PLAYER,
	SPECTATOR
};


// Old code that places an element itself, whose rectangle the layout reports.
enum class HudReport : unsigned char
{
	NONE,
	MAP,
	CLASSIC_BUTTONS,
	CLASSIC_RADAR,
	CLASSIC_POWER_BAR,
	CLASSIC_TABS,
	CLASSIC_GRID
};


// Where a tooltip for the element shows.
enum class HudTip : unsigned char
{
	NONE,			// The element has no tooltips.
	LEFT_OF_PANEL,	// On the map left of the build panel, level with the pointer.
	ABOVE_ELEMENT,	// Just above the element, centred on the pointer.
	ABOVE_HOVER_TEXT,	// The same, one height of the element further up: clear of the text it shows over the pointer.
	UNDER_POINTER	// Under the pointer, or above it near the bottom of its area.
};


// The settings a player can give an element. Each is a key in the element's own section of RA2MD.INI.
enum HudSettingBits : unsigned
{
	HUD_SETTING_OFFSET = 1,		// OffsetX and OffsetY, in interface units, right and down.
	HUD_SETTING_SCALE = 2,		// Scale, in percent of the natural size.
	HUD_SETTING_OPACITY = 4,	// Opacity, in percent.
	HUD_SETTING_VISIBLE = 8		// Visible.
};


// One axis of an element's placement: the point of the target that the element's own edge is held to, and how long the
// element is along the axis.
struct HudAxisRule
{
	HudElementId Target = HUD_SCREEN;
	HudEdge TargetEdge = HudEdge::START;
	HudEdge Edge = HudEdge::START;
	int Offset = 0;

	HudLength Length = HudLength::FIXED;
	int Size = 0;
	HudElementId SizeTarget = HUD_SCREEN;
	HudEdge SizeEdge = HudEdge::START;
	HudMeasure Measure = HudMeasure::NONE;
	int Min = 0;	// A MAP length's least: the narrowest on the horizontal axis, the shortest on the vertical one.
	int Max = 0;	// A MAP length's most on the vertical axis. The horizontal axis takes the most from SizeTarget and Size.
};


// An element's placement in one interface style.
struct HudPlacementRule
{
	HudPlace Place = HudPlace::ABSENT;
	HudAxisRule X;
	HudAxisRule Y;
	HudReport Report = HudReport::NONE;
	HudTip Tip = HudTip::NONE;
};


// One entry of the element table. Entries hold data only, so that a mod file can replace one by its name.
struct HudElementType
{
	HudElementId Id = HUD_SCREEN;	// The entry's place in the table.

	// The stable name, also the element's name in autotest logs. The settings section is "Hud" and the name in camel
	// case, such as HudTimers.
	char const * Name = nullptr;
	// The name a settings page shows, or null to make one from Name.
	char const * Label = nullptr;
	// What the element shows, in a sentence a settings page shows under its name, or null.
	char const * Description = nullptr;
	HudKind Kind = HudKind::OLD;
	std::optional<HudKind> ClassicKind;	// What draws it in the classic style when that differs from Kind.
	HudPlacementRule Modern;
	HudPlacementRule Classic;
	unsigned Settings = 0;		// HudSettingBits.
	bool ClassicOnlySettings = false;	// The settings apply in the classic style only; the modern build panel shows the element as part of another.
	bool FollowsHudScale = false;		// The modern style multiplies the element's Scale by the HUD size setting.

	// The element this one is a part of, or HUD_SCREEN. A part takes its parent's scale, opacity and visibility on top of
	// its own, so it moves and scales with the parent it is anchored to. In a style without the parent it follows nothing.
	// A part the old code places, whose rectangle is reported, stands where its parent's box shows the parent's default box.
	HudElementId Parent = HUD_SCREEN;
	std::optional<HudElementId> ClassicParent;	// The parent in the classic style when that differs from Parent.
	int Layer = 0;				// Drawing order: a higher layer draws over a lower one.
	bool TakesClicks = false;	// A click inside it goes to the element and never reaches the map.

	// A part of the modern build panel that HudSeparateParts lets the player move on its own. Its settings apply only while
	// that switch is on, and then move it from its place in the panel, with the elements whose parent it is.
	bool Part = false;
	// The element exists only to group other elements into a part: the hudlayout log leaves it out while HudSeparateParts is off.
	bool PartOnly = false;
	HudAudience Audience = HudAudience::ALL;
};


// The player's settings for one element, as RA2MD.INI holds them.
struct HudElementSettings
{
	int OffsetX;
	int OffsetY;
	int Scale;
	int Opacity;
	bool Visible;
};


// The parts of the spectator interface whose size follows what they show (watchhud.h), in frame pixels at a HUD size of 100.
struct HudWatchInput
{
	bool On = false;		// Lay out for a spectator.
	int PagesHeight = 0;
	int TableWidth = 0;
	int TableHeight = 0;
	int ViewsHeight = 0;
	int ValuesHeight = 0;
	int CardHeight = 0;
	int OutHeight = 0;
	int SkipWidth = 0;
	int TimelineWidth = 0;
	int TextTop = 0;		// How far the messages and counts at the top left move down, at the HUD size in force.
};


// What the layout is worked out for.
struct HudLayoutInput
{
	int Width = 0;				// The frame, in frame pixels.
	int Height = 0;
	bool Modern = true;
	int Rows = 1;				// The cameo rows the grid shows.
	int MapWidth = 0;			// The shape of the map the radar shows, in any one unit; zero while there is none.
	int MapHeight = 0;
	bool PlayerSettings = false;	// Apply the player's settings and the previews shown; otherwise lay out the default look.
	HudWatchInput Watch;
};


// An element as the layout places it.
struct HudPlacement
{
	HudPlace Place = HudPlace::ABSENT;
	Rect Box;				// In frame pixels. Empty for a place without a rectangle.
	int Opacity = 100;
	bool Visible = true;
};


// A frame the modern build panel is drawn with, in frame pixels.
struct HudPanelFrame
{
	HudElementId Part = HUD_BUILD_PANEL;	// The part it frames on its own, or HUD_BUILD_PANEL for a frame round parts left in the panel.
	Rect Box;
	Rect Band;				// Where the panel holds the frame, before the part's own settings move it.
	unsigned Parts = 0;		// The parts inside it, a bit for each index of Hud_Panel_Parts.
	bool Visible = true;
};


// The name a settings page shows for the element: its Label, or one made from its Name, so "frame-graph" gives "Frame graph".
std::string Hud_Element_Label(HudElementId id);

// The elements that take settings, in table order.
std::vector<HudElementId> Hud_Settable_Elements(void);

// A starting layout the Interface page offers: an interface style with every element at its default settings.
struct HudLayoutPreset
{
	char const * Name = nullptr;		// Stable, for the page's markup and autotests.
	char const * Label = nullptr;
	char const * Description = nullptr;
	bool Modern = true;
};

std::span<HudLayoutPreset const> Hud_Layout_Presets(void);

// Does the element take settings in the interface style? False for an element without settings and for one whose settings
// apply to the other style only.
bool Hud_Takes_Settings(HudElementId id, bool modern);

// Does the framework draw the elements as their settings say? That is Options.HudFramework, or the value a settings screen previews.
bool Hud_Framework_On(void);

// Why the element's settings have no effect in the interface style and framework state given, or an empty text when they do.
std::string Hud_Settings_Ignored_Reason(HudElementId id, bool modern, bool framework);

// Can each part of the modern build panel be moved on its own, with settings of its own? That is Options.HudSeparateParts, or
// the value a settings screen previews.
bool Hud_Separate_Parts_On(void);

// Do the build panel and the command bar take their frames from the classic art? That is Options.PanelArt, or the value a
// settings screen previews.
bool Hud_Classic_Panel_Art(void);

// The parts of the modern build panel that can be moved on their own, top to bottom.
std::span<HudElementId const> Hud_Panel_Parts(void);

// The HUD size in percent: Options.HudScale, or the value a settings screen previews. The modern build panel, command bar and
// superweapon timers are drawn that much larger than their own Scale says, when the player's settings apply.
int Hud_Scale_Percent(void);

// The size of the message list in percent: Options.MessageSize, or the value a settings screen previews, with Auto resolved
// for the interface scale. It multiplies the list's own Scale, and applies with HudFramework off too.
int Hud_Message_Size_Percent(void);

// Keeps new settings for an element, for the framework or for the separate parts, and drops the previews of them.
void Hud_Settings_Set(HudElementId id, HudElementSettings const & settings);
void Hud_Framework_Set(bool on);
void Hud_Separate_Parts_Set(bool on);
void Hud_Panel_Art_Set(bool classic);
void Hud_Scale_Set(int percent);
void Hud_Message_Size_Set(int percent);

// The table as hudelements.cpp holds it, and the table in force: with HudFramework on and a mod's layout file read, the
// built-in table with the file's changes (hudmod.h).
std::span<HudElementType const> Hud_Builtin_Elements(void);
std::span<HudElementType const> Hud_Elements(void);
HudElementType const & Hud_Element(HudElementId id);
HudPlacementRule const & Hud_Placement_Rule(HudElementId id, bool modern);
HudKind Hud_Kind(HudElementId id, bool modern);
char const * Hud_Kind_Name(HudKind kind);
char const * Hud_Place_Name(HudPlace place);


// Places elements for one input. Each element is worked out once, when it or an element anchored to it is first asked for.
class HudLayoutClass
{
	public:
		explicit HudLayoutClass(HudLayoutInput const & input);

		HudLayoutInput const & Layout_Input(void) const {return(Input);}

		// An element that is not for the person at the screen is ABSENT.
		HudPlacement Place(HudElementId id);
		bool Is_For_Viewer(HudElementId id) const;
		Rect Box(HudElementId id) {return(Place(id).Box);}

		// The frame coordinate the element's own edge is held to along an axis, which does not move when the element
		// changes size. Only for an element the layout places.
		int Anchor(HudElementId id, bool vertical);

		// Do the modern build tabs stand in a row above the cameo grid, because a column of them would not fit beside the rows?
		// The grid and everything under it are then lowered by HUD_TAB_ROW_HEIGHT.
		bool Tabs_Across(void);

		// The settings the layout applies to the element: the player's for the settings the element takes when the input
		// asks for them, and the defaults otherwise.
		HudElementSettings Applied_Settings(HudElementId id) const;

		// How the element looks: its opacity and visibility as its parents' take part in them, so that a part fades and hides
		// with the element it belongs to.
		HudElementSettings Look(HudElementId id) const;

		// The panel's parts that their settings take out of the panel: moved, scaled or hidden while HudSeparateParts is on
		// in the modern style. A bit for each index of Hud_Panel_Parts.
		unsigned Moved_Parts(void);

		// The frames the build panel is drawn with while the parts given are out of it, in drawing order: one round each
		// run of neighbouring parts left in the panel, then one round each part out of it, moved with the part. With no part
		// out, the panel's own box.
		std::vector<HudPanelFrame> Panel_Frames(unsigned moved);

		// Where the layout places an element while every part is in the panel, before a part's own settings move it.
		Rect Docked(HudElementId id);

		// The frame round a part, where the part's settings put it: its strip of the panel, moved and scaled with the part.
		Rect Part_Frame(HudElementId part);

		// The frame that holds the point, of the frames Panel_Frames gives for the parts moved now, or none.
		std::optional<HudPanelFrame> Panel_Frame_At(Point2D const & point);

	private:
		struct Axis {
			int Start = 0;
			int Length = 0;
			bool HasStart = false;
			bool HasLength = false;
		};

		HudAxisRule const & Rule(HudElementId id, bool vertical) const;
		int Start(HudElementId id, bool vertical);
		int Length(HudElementId id, bool vertical);
		int Edge_Position(HudElementId id, HudEdge edge, bool vertical);
		int Match_Length(HudElementId target, bool vertical, int scale);
		int Map_Length(HudElementId id, bool vertical, int scale);
		int Measured(HudMeasure measure) const;
		HudElementId Parent(HudElementId id) const;	// The parent the element follows in this style.
		int Parent_Scale(HudElementId id) const;
		HudElementSettings Chain_Settings(HudElementId id) const;	// The settings the rules see: a part's own offset and scale stay out.
		HudElementId Part_Of(HudElementId id) const;	// The panel part the element is or belongs to, or HUD_SCREEN.
		bool Is_Moved(HudElementId part) const;
		Rect Moved_Box(HudElementId part, Rect const & docked) const;
		Rect Part_Band(HudElementId part);

		HudLayoutInput Input;
		Axis Axes[HUD_ELEMENT_COUNT][2];

		// How deep the rules being worked out are nested; a rule that leads back to itself stops at a limit.
		int Depth = 0;
};


// A rectangle inside from, moved and scaled as from would be to become to.
Rect Hud_Rect_Mapped(Rect const & rect, Rect const & from, Rect const & to);

// The sidebar's top rows that hold the credits, as a sidebar shown in the box covers them. The sidebar's picture and its clicks
// leave them to the credits' document, so a moved or hidden credits leave a gap there.
Rect Hud_Classic_Credits_Slot(Rect const & sidebar, int frame_height);

// The input for the screen as it stands: the frame size, the interface style and the cameo rows shown.
HudLayoutInput Hud_Current_Input(bool player_settings);

// The element as the layout places it on the screen as it stands, with the player's settings and the previews shown.
HudPlacement Hud_Place(HudElementId id);

// The element as it is drawn now. The player's settings apply only while HudFramework is on; with it off, the old code
// draws the defaults and ignores them.
HudPlacement Hud_Drawn_Place(HudElementId id);

// The settings the element is drawn with now: the player's while HudFramework is on, the defaults otherwise.
HudElementSettings Hud_Drawn_Settings(HudElementId id);

// Does an element that takes clicks hold the point, so that the map does not? A point is in frame pixels.
bool Hud_Takes_Click_At(Point2D const & point);

// The box of the element whose tooltips show by the given rule and that holds the point, or an empty rectangle.
Rect Hud_Tip_Box(HudTip tip, Point2D const & point);

// The settings the element has when the player has changed none: the built-in ones, or those a mod's layout file gives.
HudElementSettings Hud_Default_Settings(HudElementId id);

// The player's settings for an element, with any value a settings screen previews in place of the saved one.
HudElementSettings Hud_Effective_Settings(HudElementId id);

// Do the element's effective settings leave it as its defaults do?
bool Hud_Settings_At_Default(HudElementId id);

// Sets, reads and writes the player's settings of every element that takes settings, through the settings registry.
void Hud_Settings_Reset(HudElementSettings (&settings)[HUD_ELEMENT_COUNT]);
void Hud_Settings_Load(INIClass const & ini, HudElementSettings (&settings)[HUD_ELEMENT_COUNT]);
void Hud_Settings_Save(INIClass & ini, HudElementSettings const (&settings)[HUD_ELEMENT_COUNT]);

// Writes each element with its kind and its rectangle in frame pixels to the log, as the autotest steps hudlayout do:
// "AUTOTEST hudlayout <name> <kind> <x>,<y> <w>x<h>", with the opacity and hidden state the settings give.
void Hud_Log_Layout(void);

// Registers a settings preview for each setting, named as its section and key, such as "HudTimers.OffsetX". A preview
// changes the layout at once; a revert puts back the saved value.
void Hud_Register_Setting_Previews(void);
