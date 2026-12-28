/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The table of in-game interface elements. To add an element, add its id to HudElementId and its entry here, in the
// same place. docs/INGAME_UI.md, "HUD framework", describes the fields.

#include "always.h"

#include "hudlayout.h"

#include "hud.h"
#include "sidebar.h"
#include "video.h"

#include <iterator>


namespace
{

using enum HudEdge;
using enum HudPlace;

struct LengthRule
{
	HudLength Length = HudLength::FIXED;
	int Size = 0;
	HudElementId SizeTarget = HUD_SCREEN;
	HudEdge SizeEdge = START;
	HudMeasure Measure = HudMeasure::NONE;
	int Min = 0;
	int Max = 0;
};

constexpr LengthRule Fixed(int size) {return(LengthRule{.Length = HudLength::FIXED, .Size = size});}
constexpr LengthRule Rows(int size) {return(LengthRule{.Length = HudLength::ROWS, .Size = size});}
constexpr LengthRule Match(HudElementId target, int extra) {return(LengthRule{.Length = HudLength::MATCH, .Size = extra, .SizeTarget = target});}
constexpr LengthRule To(HudElementId target, HudEdge edge, int extra) {return(LengthRule{.Length = HudLength::TO, .Size = extra, .SizeTarget = target, .SizeEdge = edge});}
constexpr LengthRule Measured(HudMeasure measure) {return(LengthRule{.Length = HudLength::MEASURED, .Measure = measure});}

// The radar's box: at most as wide as the target plus extra, in the map's shape. With no map the box is that wide and
// fallback high. A map's shape keeps the height between min_height and max_height and the width at least min_width.
constexpr LengthRule Map_Width(HudElementId target, int extra, int min_width) {return(LengthRule{.Length = HudLength::MAP, .Size = extra, .SizeTarget = target, .Min = min_width});}
constexpr LengthRule Map_Height(int fallback, int min_height, int max_height) {return(LengthRule{.Length = HudLength::MAP, .Size = fallback, .Min = min_height, .Max = max_height});}

// The element's edge is held offset pixels from the target's edge, and its length follows the length rule.
constexpr HudAxisRule At(HudElementId target, HudEdge target_edge, HudEdge edge, int offset, LengthRule length)
{
	return(HudAxisRule{.Target = target, .TargetEdge = target_edge, .Edge = edge, .Offset = offset, .Length = length.Length,
		.Size = length.Size, .SizeTarget = length.SizeTarget, .SizeEdge = length.SizeEdge, .Measure = length.Measure, .Min = length.Min, .Max = length.Max});
}

constexpr HudPlacementRule Laid_Out(HudAxisRule x, HudAxisRule y, HudTip tip = HudTip::NONE)
{
	return(HudPlacementRule{.Place = LAYOUT, .X = x, .Y = y, .Tip = tip});
}

constexpr HudPlacementRule Reported(HudReport report, HudTip tip = HudTip::NONE)
{
	return(HudPlacementRule{.Place = REPORTED, .Report = report, .Tip = tip});
}

constexpr HudPlacementRule Placed(HudPlace place, HudTip tip = HudTip::NONE)
{
	return(HudPlacementRule{.Place = place, .Tip = tip});
}

constexpr HudPlacementRule Absent = {};

constexpr int OPTIONS_GAP = 12;				// Between the repair button and the options button.
constexpr int PANEL_BUTTONS = 4;			// Beacon, sell, power and repair.
constexpr int PANEL_BUTTONS_WIDTH = PANEL_BUTTONS * HUD_BUTTON_SIZE + (PANEL_BUTTONS - 1) * HUD_BUTTON_GAP;
constexpr int PANEL_INNER = HUD_PANEL_WIDTH - HUD_MARGIN * 2;
constexpr int READOUT_WIDTH = (PANEL_INNER - 4) / 2;
constexpr int RADAR_HEIGHT = 112;			// The radar box's height while no map is loaded.
constexpr int RADAR_MIN_HEIGHT = 64;		// The map's shape keeps the radar box between these heights, and at least RADAR_MIN_WIDTH wide.
constexpr int RADAR_MAX_HEIGHT = 150;
constexpr int RADAR_MIN_WIDTH = 64;
constexpr int READOUTS_HEIGHT = 20;
constexpr int CAMEO_WIDTH = SidebarClass::StripClass::OBJECT_WIDTH;
constexpr int CAMEO_HEIGHT = SidebarClass::StripClass::OBJECT_HEIGHT;
constexpr int TIMERS_ABOVE_BOTTOM = SidebarClass::COMMAND_BAR_HEIGHT + HUD_MARGIN * 3;
constexpr int CLASSIC_TIMERS_INSET = 3;
constexpr int COMMAND_BAR_FRAME_HEIGHT = SidebarClass::COMMAND_BAR_HEIGHT + 6;	// The strip and its frame's border above and below.
constexpr int DIAGNOSTICS_INSET = 4;		// The frame-rate counts' distance from the screen's top left corner.
constexpr int FPS_WIDTH = 100;
constexpr int FPS_HEIGHT = 20;				// Two lines of 10 pixels.
constexpr int MESSAGES_HEIGHT = HUD_MESSAGE_LINES * HUD_MESSAGE_LINE_HEIGHT;
constexpr int REPLAY_LABEL_WIDTH = 400;		// Room for the longest label; the text is centred in it.
constexpr int REPLAY_LABEL_TOP = 6;
constexpr int REPLAY_LABEL_HEIGHT = 10;
constexpr int WATCH_BAR_HEIGHT = 26;		// The spectator's Options button, page picker, clock and view menu.
constexpr int WATCH_GAP = 4;
constexpr int WATCH_OPTIONS_WIDTH = 84;
constexpr int WATCH_PAGES_WIDTH = 130;
constexpr int WATCH_CLOCK_WIDTH = 92;
constexpr int WATCH_OUT_WIDTH = 270;
constexpr int FRAME_GRAPH_GAP = 2;
constexpr int FRAME_GRAPH_HEIGHT = 40;

// The frame-rate counts and the frame graph under them stand in the top left corner in both interface styles.
constexpr HudPlacementRule Fps_Placement = Laid_Out(At(HUD_SCREEN, START, START, DIAGNOSTICS_INSET, Fixed(FPS_WIDTH)), At(HUD_SCREEN, START, START, DIAGNOSTICS_INSET, Fixed(FPS_HEIGHT)));
constexpr HudPlacementRule Frame_Graph_Placement = Laid_Out(At(HUD_FPS, START, START, 0, Fixed(VIDEO_FRAME_TIME_HISTORY)), At(HUD_FPS, END, START, FRAME_GRAPH_GAP, Fixed(FRAME_GRAPH_HEIGHT)));

constexpr unsigned ALL_SETTINGS = HUD_SETTING_OFFSET | HUD_SETTING_SCALE | HUD_SETTING_OPACITY | HUD_SETTING_VISIBLE;

enum HudLayers
{
	LAYER_MAP = 0,
	LAYER_WORLD = 1,
	LAYER_COMMAND_BAR = 10,
	LAYER_PANEL = 20,
	LAYER_WATCH_MENU = 25,
	LAYER_MESSAGES = 30,
	LAYER_TIMERS = 40,
	LAYER_DIAGNOSTICS = 50,
	LAYER_REPLAY_LABEL = 60,
	LAYER_TOOLTIP = 70,
	LAYER_PERF_OVERLAY = 80,
	LAYER_SCREENS = 90,
	LAYER_CURSOR = 100
};


constexpr HudElementType Elements[] = {
	{
		.Id = HUD_MAP, .Name = "map", .Kind = HudKind::GAME,
		.Modern = Reported(HudReport::MAP), .Classic = Reported(HudReport::MAP),
		.Layer = LAYER_MAP,
	},
	{
		.Id = HUD_BUILD_PANEL, .Name = "build-panel", .Label = "Build panel",
		.Description = "The buttons, radar, credits and power, and the build area in one framed panel.",
		.Kind = HudKind::DOCUMENT, .ClassicKind = HudKind::OLD,
		.Modern = Laid_Out(At(HUD_SCREEN, END, END, 0, Fixed(HUD_PANEL_WIDTH)), At(HUD_SCREEN, START, START, 0, To(HUD_SCROLL_ARROWS, END, HUD_MARGIN)), HudTip::LEFT_OF_PANEL),
		.Classic = Absent,
		.Settings = ALL_SETTINGS, .FollowsHudScale = true, .Layer = LAYER_PANEL, .TakesClicks = true, .Audience = HudAudience::PLAYER,
	},
	{
		// The panel buttons and the options button as one centred row.
		.Id = HUD_BUTTON_ROW, .Name = "button-row", .Label = "Buttons",
		.Description = "Place beacon, sell, power down, repair and the options button.",
		.Kind = HudKind::DOCUMENT, .ClassicKind = HudKind::OLD,
		.Modern = Laid_Out(At(HUD_BUILD_PANEL, CENTER, CENTER, 0, Fixed(PANEL_BUTTONS_WIDTH + OPTIONS_GAP + HUD_BUTTON_SIZE)), At(HUD_BUILD_PANEL, START, START, HUD_MARGIN, Fixed(HUD_BUTTON_SIZE))),
		.Classic = Absent,
		.Settings = ALL_SETTINGS, .Parent = HUD_BUILD_PANEL, .Layer = LAYER_PANEL, .TakesClicks = true, .Part = true, .Audience = HudAudience::PLAYER,
	},
	{
		.Id = HUD_PANEL_BUTTONS, .Name = "panel-buttons", .Kind = HudKind::DOCUMENT, .ClassicKind = HudKind::OLD,
		.Modern = Laid_Out(At(HUD_BUTTON_ROW, START, START, 0, Fixed(PANEL_BUTTONS_WIDTH)), At(HUD_BUTTON_ROW, START, START, 0, Match(HUD_BUTTON_ROW, 0)), HudTip::LEFT_OF_PANEL),
		.Classic = Reported(HudReport::CLASSIC_BUTTONS, HudTip::UNDER_POINTER),
		.Parent = HUD_BUTTON_ROW, .ClassicParent = HUD_SIDEBAR, .Layer = LAYER_PANEL, .TakesClicks = true, .Audience = HudAudience::PLAYER,
	},
	{
		.Id = HUD_OPTIONS_BUTTON, .Name = "options-button", .Kind = HudKind::DOCUMENT, .ClassicKind = HudKind::OLD,
		.Modern = Laid_Out(At(HUD_BUTTON_ROW, END, END, 0, Fixed(HUD_BUTTON_SIZE)), At(HUD_BUTTON_ROW, START, START, 0, Fixed(HUD_BUTTON_SIZE)), HudTip::LEFT_OF_PANEL),
		.Classic = Placed(OWN, HudTip::UNDER_POINTER),
		.Parent = HUD_BUTTON_ROW, .ClassicParent = HUD_SIDEBAR, .Layer = LAYER_PANEL, .TakesClicks = true, .Audience = HudAudience::PLAYER,
	},
	{
		.Id = HUD_RADAR, .Name = "radar", .Label = "Radar",
		.Description = "The map overview in its frame.",
		.Kind = HudKind::GAME,
		.Modern = Laid_Out(At(HUD_BUILD_PANEL, CENTER, CENTER, 0, Map_Width(HUD_BUILD_PANEL, -HUD_MARGIN * 2, RADAR_MIN_WIDTH)), At(HUD_BUTTON_ROW, END, START, 4, Map_Height(RADAR_HEIGHT, RADAR_MIN_HEIGHT, RADAR_MAX_HEIGHT))),
		.Classic = Reported(HudReport::CLASSIC_RADAR),
		.Settings = ALL_SETTINGS, .Parent = HUD_BUILD_PANEL, .ClassicParent = HUD_SIDEBAR, .Layer = LAYER_PANEL, .TakesClicks = true, .Part = true, .Audience = HudAudience::PLAYER,
	},
	{
		.Id = HUD_READOUTS, .Name = "readouts", .Label = "Credits and power",
		.Description = "Your credits and the power your base makes and uses.",
		.Kind = HudKind::DOCUMENT, .ClassicKind = HudKind::OLD,
		.Modern = Laid_Out(At(HUD_BUILD_PANEL, START, START, HUD_MARGIN, Match(HUD_BUILD_PANEL, -HUD_MARGIN * 2)), At(HUD_RADAR, END, START, 4, Fixed(READOUTS_HEIGHT))),
		.Classic = Absent,
		.Settings = ALL_SETTINGS, .Parent = HUD_BUILD_PANEL, .Layer = LAYER_PANEL, .TakesClicks = true, .Part = true, .Audience = HudAudience::PLAYER,
	},
	{
		// The modern readout is a part of the build panel's document. The classic credits are the game's picture of the sidebar's
		// top rows on a surface of its own, shown by a document that stands over the sidebar's.
		.Id = HUD_CREDITS, .Name = "credits", .Label = "Credits",
		.Description = "Your credits at the top of the classic sidebar.",
		.Kind = HudKind::DOCUMENT,
		.Modern = Laid_Out(At(HUD_READOUTS, START, START, 0, Fixed(READOUT_WIDTH)), At(HUD_READOUTS, START, START, 0, Match(HUD_READOUTS, 0))),
		.Classic = Laid_Out(At(HUD_SIDEBAR, START, START, 0, Fixed(SidebarClass::SIDE_WIDTH)), At(HUD_SIDEBAR, START, START, 0, Fixed(SidebarClass::CREDITS_HEIGHT))),
		.Settings = ALL_SETTINGS, .ClassicOnlySettings = true, .Parent = HUD_READOUTS, .ClassicParent = HUD_SIDEBAR, .Layer = LAYER_PANEL, .TakesClicks = true, .Audience = HudAudience::PLAYER,
	},
	{
		.Id = HUD_POWER_READOUT, .Name = "power-readout", .Kind = HudKind::DOCUMENT, .ClassicKind = HudKind::OLD,
		.Modern = Laid_Out(At(HUD_READOUTS, END, END, 0, Fixed(READOUT_WIDTH)), At(HUD_READOUTS, START, START, 0, Match(HUD_READOUTS, 0))),
		.Classic = Absent,
		.Parent = HUD_READOUTS, .Layer = LAYER_PANEL, .TakesClicks = true, .Audience = HudAudience::PLAYER,
	},
	{
		// The power bar, the tabs, the cameo grid and the scroll arrows as one part of the panel.
		.Id = HUD_BUILD_AREA, .Name = "build-area", .Label = "Build area",
		.Description = "The power bar, the tabs, the buildings and units you can build and their scroll buttons.",
		.Kind = HudKind::DOCUMENT, .ClassicKind = HudKind::OLD,
		.Modern = Laid_Out(At(HUD_BUILD_PANEL, START, START, HUD_MARGIN, To(HUD_CAMEO_GRID, END, 0)), At(HUD_READOUTS, END, START, 6, To(HUD_SCROLL_ARROWS, END, 0))),
		.Classic = Absent,
		.Settings = ALL_SETTINGS, .Parent = HUD_BUILD_PANEL, .Layer = LAYER_PANEL, .TakesClicks = true, .Part = true, .PartOnly = true, .Audience = HudAudience::PLAYER,
	},
	{
		// The power bar runs down the panel's left side to the bottom of the scroll arrows.
		.Id = HUD_POWER_BAR, .Name = "power-bar", .Kind = HudKind::GAME,
		.Modern = Laid_Out(At(HUD_BUILD_PANEL, START, START, HUD_MARGIN, Fixed(HUD_POWER_WIDTH)), At(HUD_READOUTS, END, START, 6, To(HUD_SCROLL_ARROWS, END, 0))),
		.Classic = Reported(HudReport::CLASSIC_POWER_BAR),
		.Parent = HUD_BUILD_AREA, .ClassicParent = HUD_SIDEBAR, .Layer = LAYER_PANEL, .TakesClicks = true, .Audience = HudAudience::PLAYER,
	},
	{
		.Id = HUD_TABS, .Name = "tabs", .Kind = HudKind::DOCUMENT, .ClassicKind = HudKind::OLD,
		.Modern = Laid_Out(At(HUD_POWER_BAR, END, START, 2, Fixed(HUD_TAB_WIDTH)), At(HUD_READOUTS, END, START, 6, Rows(CAMEO_HEIGHT)), HudTip::LEFT_OF_PANEL),
		.Classic = Reported(HudReport::CLASSIC_TABS, HudTip::UNDER_POINTER),
		.Parent = HUD_BUILD_AREA, .ClassicParent = HUD_SIDEBAR, .Layer = LAYER_PANEL, .TakesClicks = true, .Audience = HudAudience::PLAYER,
	},
	{
		.Id = HUD_CAMEO_GRID, .Name = "cameo-grid", .Kind = HudKind::GAME,
		.Modern = Laid_Out(At(HUD_TABS, END, START, 2, Fixed(HUD_GRID_COLUMNS * CAMEO_WIDTH)), At(HUD_READOUTS, END, START, 6, Rows(CAMEO_HEIGHT)), HudTip::LEFT_OF_PANEL),
		.Classic = Reported(HudReport::CLASSIC_GRID, HudTip::UNDER_POINTER),
		.Parent = HUD_BUILD_AREA, .ClassicParent = HUD_SIDEBAR, .Layer = LAYER_PANEL, .TakesClicks = true, .Audience = HudAudience::PLAYER,
	},
	{
		.Id = HUD_SCROLL_ARROWS, .Name = "scroll-arrows", .Kind = HudKind::DOCUMENT, .ClassicKind = HudKind::OLD,
		.Modern = Laid_Out(At(HUD_CAMEO_GRID, START, START, 0, Match(HUD_CAMEO_GRID, 0)), At(HUD_CAMEO_GRID, END, START, 2, Fixed(HUD_ARROWS_HEIGHT - 2))),
		.Classic = Placed(OWN),
		.Parent = HUD_BUILD_AREA, .ClassicParent = HUD_SIDEBAR, .Layer = LAYER_PANEL, .TakesClicks = true, .Audience = HudAudience::PLAYER,
	},
	{
		// The classic sidebar column, which holds the credits, the classic radar, buttons, tabs and cameos. The game draws
		// it on the sidebar surface.
		.Id = HUD_SIDEBAR, .Name = "sidebar", .Label = "Classic sidebar",
		.Description = "The whole classic sidebar: radar, buttons, tabs, cameos and power bar.",
		.Kind = HudKind::GAME,
		.Modern = Absent,
		.Classic = Laid_Out(At(HUD_SCREEN, END, END, 0, Fixed(SidebarClass::SIDE_WIDTH)), At(HUD_SCREEN, START, START, 0, Match(HUD_SCREEN, 0)), HudTip::UNDER_POINTER),
		.Settings = ALL_SETTINGS, .Layer = LAYER_PANEL, .TakesClicks = true,
	},
	{
		// The modern bar is a document of its own. The classic strip is the game's picture of it on a surface of its own, shown
		// by a document, along the bottom left of the screen as wide as the map is without the sidebar.
		.Id = HUD_COMMAND_BAR, .Name = "command-bar", .Label = "Command bar",
		.Description = "The command buttons in the bottom left corner.",
		.Kind = HudKind::DOCUMENT,
		.Modern = Laid_Out(At(HUD_SCREEN, START, START, HUD_MARGIN, Measured(HudMeasure::COMMAND_BAR_WIDTH)), At(HUD_SCREEN, END, END, -HUD_MARGIN, Fixed(COMMAND_BAR_FRAME_HEIGHT)), HudTip::ABOVE_ELEMENT),
		.Classic = Laid_Out(At(HUD_SCREEN, START, START, 0, Match(HUD_SCREEN, -SidebarClass::SIDE_WIDTH)), At(HUD_SCREEN, END, END, 0, Fixed(SidebarClass::COMMAND_BAR_HEIGHT)), HudTip::UNDER_POINTER),
		.Settings = ALL_SETTINGS, .FollowsHudScale = true, .Layer = LAYER_COMMAND_BAR, .TakesClicks = true, .Audience = HudAudience::PLAYER,
	},
	{
		// The superweapon and mission timers, the first line lowest. Classic stands them in the bottom right of the map, left of the sidebar and above the command strip.
		.Id = HUD_TIMERS, .Name = "timers", .Label = "Superweapon timers",
		.Description = "The superweapon and mission countdowns.",
		.Kind = HudKind::DOCUMENT,
		.Modern = Laid_Out(At(HUD_SCREEN, START, START, HUD_MARGIN, Measured(HudMeasure::TIMER_WIDTH)), At(HUD_SCREEN, END, END, -TIMERS_ABOVE_BOTTOM, Measured(HudMeasure::TIMER_HEIGHT))),
		.Classic = Laid_Out(At(HUD_SCREEN, END, END, -(SidebarClass::SIDE_WIDTH + CLASSIC_TIMERS_INSET), Measured(HudMeasure::TIMER_WIDTH)), At(HUD_SCREEN, END, END, -SidebarClass::COMMAND_BAR_HEIGHT, Measured(HudMeasure::TIMER_HEIGHT))),
		.Settings = ALL_SETTINGS, .FollowsHudScale = true, .Layer = LAYER_TIMERS,
	},
	{
		// Chat and EVA text at the top left of the map, and the chat edit line. The classic map stops left of the sidebar.
		.Id = HUD_MESSAGES, .Name = "messages", .Label = "Messages",
		.Description = "Chat, announcer text and mission messages.",
		.Kind = HudKind::DOCUMENT,
		.Modern = Laid_Out(At(HUD_SCREEN, START, START, 0, To(HUD_SCREEN, END, 0)), At(HUD_SCREEN, START, START, 0, Fixed(MESSAGES_HEIGHT))),
		.Classic = Laid_Out(At(HUD_SCREEN, START, START, 0, To(HUD_SCREEN, END, -SidebarClass::SIDE_WIDTH)), At(HUD_SCREEN, START, START, SidebarClass::VIEW_TOP, Fixed(MESSAGES_HEIGHT))),
		.Settings = ALL_SETTINGS, .Layer = LAYER_MESSAGES,
	},
	{
		.Id = HUD_TOOLTIP, .Name = "tooltip", .Kind = HudKind::DOCUMENT,
		.Modern = Placed(POINTER), .Classic = Placed(POINTER),
		.Layer = LAYER_TOOLTIP,
	},
	{
		// The ShowFPS counts: the render rate and the game rate.
		.Id = HUD_FPS, .Name = "fps", .Label = "FPS counter",
		.Description = "The frame rate numbers, shown while Show FPS is on.",
		.Kind = HudKind::DOCUMENT,
		.Modern = Fps_Placement, .Classic = Fps_Placement,
		.Settings = ALL_SETTINGS, .Layer = LAYER_DIAGNOSTICS,
	},
	{
		// The ShowFrameGraph graph, under the counts. The game draws it on the frame.
		.Id = HUD_FRAME_GRAPH, .Name = "frame-graph", .Label = "Frame graph",
		.Description = "The graph of recent frame times, shown while the frame graph is on.",
		.Kind = HudKind::GAME,
		.Modern = Frame_Graph_Placement, .Classic = Frame_Graph_Placement,
		.Settings = ALL_SETTINGS, .Layer = LAYER_DIAGNOSTICS,
	},
	{
		// The label of a replay, centred on the map at its top.
		.Id = HUD_REPLAY_LABEL, .Name = "replay-label", .Label = "Replay title",
		.Description = "The name of the replay, shown while one plays.",
		.Kind = HudKind::DOCUMENT,
		.Modern = Laid_Out(At(HUD_SCREEN, CENTER, CENTER, 0, Fixed(REPLAY_LABEL_WIDTH)), At(HUD_SCREEN, START, START, REPLAY_LABEL_TOP, Fixed(REPLAY_LABEL_HEIGHT))),
		.Classic = Laid_Out(At(HUD_SCREEN, CENTER, CENTER, -SidebarClass::SIDE_WIDTH / 2, Fixed(REPLAY_LABEL_WIDTH)), At(HUD_SCREEN, START, START, SidebarClass::VIEW_TOP + REPLAY_LABEL_TOP, Fixed(REPLAY_LABEL_HEIGHT))),
		.Settings = ALL_SETTINGS, .Layer = LAYER_REPLAY_LABEL, .Audience = HudAudience::PLAYER,
	},
	{
		// Dear ImGui windows at the window's own resolution. The box is the part of the map they may cover: clear of the
		// build panel in the modern style, the sidebar and the command strip in the classic one.
		.Id = HUD_PERF_OVERLAY, .Name = "perf-overlay", .Label = "Performance overlay",
		.Description = "The frame rates and timings overlay, shown while it is turned on.",
		.Kind = HudKind::GAME,
		.Modern = Laid_Out(At(HUD_SCREEN, START, START, HUD_MARGIN, To(HUD_BUILD_PANEL, START, -HUD_MARGIN)), At(HUD_SCREEN, START, START, HUD_MARGIN, To(HUD_SCREEN, END, -HUD_MARGIN))),
		.Classic = Laid_Out(At(HUD_SCREEN, START, START, HUD_MARGIN, To(HUD_SCREEN, END, -(SidebarClass::SIDE_WIDTH + HUD_MARGIN))), At(HUD_SCREEN, START, START, SidebarClass::VIEW_TOP + HUD_MARGIN, To(HUD_SCREEN, END, -(SidebarClass::COMMAND_BAR_HEIGHT + HUD_MARGIN)))),
		.Settings = ALL_SETTINGS, .Layer = LAYER_PERF_OVERLAY,
	},
	{
		// Selection boxes, health bars and pips.
		.Id = HUD_OBJECT_MARKS, .Name = "object-marks", .Kind = HudKind::OLD,
		.Modern = Placed(WORLD), .Classic = Placed(WORLD),
		.Layer = LAYER_WORLD,
	},
	{
		// Beacons and planning-mode lines.
		.Id = HUD_BEACONS, .Name = "beacons", .Kind = HudKind::OLD,
		.Modern = Placed(WORLD), .Classic = Placed(WORLD),
		.Layer = LAYER_WORLD,
	},
	{
		.Id = HUD_CURSOR, .Name = "cursor", .Kind = HudKind::OLD,
		.Modern = Placed(POINTER), .Classic = Placed(POINTER),
		.Layer = LAYER_CURSOR,
	},
	{
		.Id = HUD_BRIEFING, .Name = "briefing", .Kind = HudKind::DOCUMENT,
		.Modern = Placed(SCREEN), .Classic = Placed(SCREEN),
		.Layer = LAYER_SCREENS,
	},
	{
		// In-game options, abort, surrender, message boxes, save and load, desync and reconnect.
		.Id = HUD_GAME_MENUS, .Name = "game-menus", .Kind = HudKind::DOCUMENT,
		.Modern = Placed(SCREEN), .Classic = Placed(SCREEN),
		.Layer = LAYER_SCREENS,
	},
	{
		.Id = HUD_SCORE, .Name = "score", .Kind = HudKind::OLD,
		.Modern = Placed(SCREEN), .Classic = Placed(SCREEN),
		.Layer = LAYER_SCREENS,
	},
	{
		// The wait box a long load shows. It follows the menu style, not the interface style: the classic menus show nothing.
		.Id = HUD_LOADING_NOTICE, .Name = "loading-notice", .Kind = HudKind::DOCUMENT,
		.Modern = Placed(SCREEN), .Classic = Placed(SCREEN),
		.Layer = LAYER_SCREENS,
	},
	{
		// The spectator interface (docs/INGAME_UI.md, "Spectator view"): one document draws every element below.
		.Id = HUD_WATCH_OPTIONS, .Name = "watch-options", .Kind = HudKind::DOCUMENT,
		.Modern = Laid_Out(At(HUD_SCREEN, START, START, HUD_MARGIN, Fixed(WATCH_OPTIONS_WIDTH)), At(HUD_SCREEN, START, START, HUD_MARGIN, Fixed(WATCH_BAR_HEIGHT))),
		.FollowsHudScale = true, .Layer = LAYER_PANEL, .TakesClicks = true, .Audience = HudAudience::SPECTATOR,
	},
	{
		.Id = HUD_WATCH_PAGES, .Name = "watch-pages", .Kind = HudKind::DOCUMENT,
		.Modern = Laid_Out(At(HUD_WATCH_OPTIONS, END, START, WATCH_GAP, Fixed(WATCH_PAGES_WIDTH)), At(HUD_WATCH_OPTIONS, START, START, 0, Measured(HudMeasure::WATCH_PAGES_HEIGHT))),
		.FollowsHudScale = true, .Layer = LAYER_WATCH_MENU, .TakesClicks = true, .Audience = HudAudience::SPECTATOR,
	},
	{
		.Id = HUD_WATCH_TABLE, .Name = "watch-table", .Kind = HudKind::DOCUMENT,
		.Modern = Laid_Out(At(HUD_WATCH_OPTIONS, START, START, 0, Measured(HudMeasure::WATCH_TABLE_WIDTH)), At(HUD_WATCH_OPTIONS, END, START, WATCH_GAP, Measured(HudMeasure::WATCH_TABLE_HEIGHT))),
		.FollowsHudScale = true, .Layer = LAYER_PANEL, .TakesClicks = true, .Audience = HudAudience::SPECTATOR,
	},
	{
		.Id = HUD_WATCH_CLOCK, .Name = "watch-clock", .Kind = HudKind::DOCUMENT,
		.Modern = Laid_Out(At(HUD_SCREEN, CENTER, CENTER, 0, Fixed(WATCH_CLOCK_WIDTH)), At(HUD_SCREEN, START, START, HUD_MARGIN, Fixed(WATCH_BAR_HEIGHT))),
		.FollowsHudScale = true, .Layer = LAYER_PANEL, .Audience = HudAudience::SPECTATOR,
	},
	{
		// The minimap's frame. The game draws the radar inside it.
		.Id = HUD_WATCH_PANEL, .Name = "watch-panel", .Kind = HudKind::DOCUMENT,
		.Modern = Laid_Out(At(HUD_SCREEN, END, END, 0, Fixed(HUD_PANEL_WIDTH)), At(HUD_SCREEN, START, START, 0, To(HUD_WATCH_RADAR, END, HUD_MARGIN))),
		.FollowsHudScale = true, .Layer = LAYER_PANEL, .TakesClicks = true, .Audience = HudAudience::SPECTATOR,
	},
	{
		.Id = HUD_WATCH_RADAR, .Name = "watch-radar", .Kind = HudKind::GAME,
		.Modern = Laid_Out(At(HUD_WATCH_PANEL, CENTER, CENTER, 0, Map_Width(HUD_WATCH_PANEL, -HUD_MARGIN * 2, RADAR_MIN_WIDTH)), At(HUD_WATCH_PANEL, START, START, HUD_MARGIN + 2, Map_Height(RADAR_HEIGHT, RADAR_MIN_HEIGHT, RADAR_MAX_HEIGHT))),
		.Parent = HUD_WATCH_PANEL, .Layer = LAYER_PANEL, .TakesClicks = true, .Audience = HudAudience::SPECTATOR,
	},
	{
		.Id = HUD_WATCH_VIEWS, .Name = "watch-views", .Kind = HudKind::DOCUMENT,
		.Modern = Laid_Out(At(HUD_WATCH_PANEL, START, START, 0, Match(HUD_WATCH_PANEL, 0)), At(HUD_WATCH_PANEL, END, START, WATCH_GAP, Measured(HudMeasure::WATCH_VIEWS_HEIGHT))),
		.FollowsHudScale = true, .Layer = LAYER_WATCH_MENU, .TakesClicks = true, .Audience = HudAudience::SPECTATOR,
	},
	{
		.Id = HUD_WATCH_VALUES, .Name = "watch-values", .Kind = HudKind::DOCUMENT,
		.Modern = Laid_Out(At(HUD_WATCH_PANEL, START, START, 0, Match(HUD_WATCH_PANEL, 0)), At(HUD_WATCH_PANEL, END, START, WATCH_GAP * 2 + WATCH_BAR_HEIGHT, Measured(HudMeasure::WATCH_VALUES_HEIGHT))),
		.FollowsHudScale = true, .Layer = LAYER_PANEL, .Audience = HudAudience::SPECTATOR,
	},
	{
		.Id = HUD_WATCH_CARD, .Name = "watch-card", .Kind = HudKind::DOCUMENT,
		.Modern = Laid_Out(At(HUD_WATCH_PANEL, START, START, 0, Match(HUD_WATCH_PANEL, 0)), At(HUD_SCREEN, END, END, 0, Measured(HudMeasure::WATCH_CARD_HEIGHT))),
		.FollowsHudScale = true, .Layer = LAYER_PANEL, .Audience = HudAudience::SPECTATOR,
	},
	{
		// The notice for a player who is out of the match, with its Leave button.
		.Id = HUD_WATCH_OUT, .Name = "watch-out", .Kind = HudKind::DOCUMENT,
		.Modern = Laid_Out(At(HUD_SCREEN, CENTER, CENTER, 0, Fixed(WATCH_OUT_WIDTH)), At(HUD_SCREEN, END, END, -HUD_MARGIN, Measured(HudMeasure::WATCH_OUT_HEIGHT))),
		.FollowsHudScale = true, .Layer = LAYER_PANEL, .TakesClicks = true, .Audience = HudAudience::SPECTATOR,
	},
	{
		// The buttons of a replay that skip, left of the match clock.
		.Id = HUD_WATCH_SKIP, .Name = "watch-skip", .Kind = HudKind::DOCUMENT,
		.Modern = Laid_Out(At(HUD_WATCH_CLOCK, START, END, -WATCH_GAP, Measured(HudMeasure::WATCH_SKIP_WIDTH)), At(HUD_WATCH_CLOCK, START, START, 0, Fixed(WATCH_BAR_HEIGHT))),
		.FollowsHudScale = true, .Layer = LAYER_PANEL, .TakesClicks = true, .Audience = HudAudience::SPECTATOR,
	},
	{
		// The timeline of a replay, between the bottom corners, where the card of the selection stands in the right one.
		.Id = HUD_WATCH_TIMELINE, .Name = "watch-timeline", .Kind = HudKind::DOCUMENT,
		.Modern = Laid_Out(At(HUD_SCREEN, CENTER, CENTER, 0, Measured(HudMeasure::WATCH_TIMELINE_WIDTH)), At(HUD_SCREEN, END, END, -HUD_MARGIN, Fixed(WATCH_BAR_HEIGHT)), HudTip::ABOVE_HOVER_TEXT),
		.FollowsHudScale = true, .Layer = LAYER_PANEL, .TakesClicks = true, .Audience = HudAudience::SPECTATOR,
	},
};

// The Interface page's presets, in the order it shows them.
constexpr HudLayoutPreset Layout_Presets[] = {
	{
		.Name = "modern", .Label = "Modern compact",
		.Description = "The map fills the screen, with a compact build panel in the top right corner.",
		.Modern = true,
	},
	{
		.Name = "classic", .Label = "Classic sidebar",
		.Description = "The Yuri's Revenge sidebar down the right side of the screen.",
		.Modern = false,
	},
};

static_assert(std::size(Elements) == HUD_ELEMENT_COUNT, "HudElementId and the element table must list the same elements");

constexpr bool Elements_In_Id_Order(void)
{
	for (int index = 0; index < HUD_ELEMENT_COUNT; index++) {
		if (Elements[index].Id != index) {
			return(false);
		}
	}
	return(true);
}

static_assert(Elements_In_Id_Order(), "The element table must list the elements in HudElementId order");

constexpr int Part_Count(void)
{
	int count = 0;
	for (HudElementType const & element : Elements) {
		count += element.Part ? 1 : 0;
	}
	return(count);
}

static_assert(Part_Count() == HUD_PANEL_PARTS, "HudLayout::Parts holds a rectangle for each part of the build panel");

}


std::span<HudElementType const> Hud_Builtin_Elements(void)
{
	return(Elements);
}


std::span<HudLayoutPreset const> Hud_Layout_Presets(void)
{
	return(Layout_Presets);
}
