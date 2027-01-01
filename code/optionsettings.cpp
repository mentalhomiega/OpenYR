/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// To add a client setting, copy the nearest entry and add its member to OptionsClass. See docs/SETTINGS.md.

#include "always.h"

#include "optionsettings.h"

#include "gpuvoxel.h"
#include "hud.h"
#include "lobbyalerts.h"
#include "watchtable.h"


namespace
{

constexpr NameEntry GpuVoxelLayerDepth_Names[] = {
	{ "Shared", GPU_VOXEL_LAYER_DEPTH_SHARED },
	{ "Ordered", GPU_VOXEL_LAYER_DEPTH_ORDERED },
};

constexpr NameEntry GpuVoxelCloak_Names[] = {
	{ "Translucent", GPU_VOXEL_CLOAK_TRANSLUCENT },
	{ "Ripple", GPU_VOXEL_CLOAK_RIPPLE },
};

constexpr NameEntry PerfOverlay_Names[] = {
	{ "Off", PERF_OVERLAY_OFF },
	{ "Basic", PERF_OVERLAY_BASIC },
	{ "Detailed", PERF_OVERLAY_DETAILED },
};


constexpr NameEntry ZoomOutView_Names[] = {
	{ "Original", ZOOM_OUT_VIEW_ORIGINAL },
	{ "4K", ZOOM_OUT_VIEW_4K },
};


constexpr NameEntry PanelArt_Names[] = {
	{ "Modern", PANEL_ART_MODERN },
	{ "Classic", PANEL_ART_CLASSIC },
};

// The names Watch_Pages gives the pages.
constexpr NameEntry SpectatorPage_Names[] = {
	{ "None", (int)WatchPage::NONE },
	{ "Basic", (int)WatchPage::BASIC },
	{ "Economy", (int)WatchPage::ECONOMY },
	{ "Combat", (int)WatchPage::COMBAT },
	{ "Army", (int)WatchPage::ARMY },
	{ "Production", (int)WatchPage::PRODUCTION },
	{ "Powers", (int)WatchPage::POWERS },
};
static_assert(std::size(SpectatorPage_Names) == (std::size_t)WatchPage::COUNT, "Every page of the spectator's table needs a name");

constexpr NameEntry SoundMix_Names[] = {
	{ "Classic", SOUND_MIX_CLASSIC },
	{ "Modern", SOUND_MIX_MODERN },
};


constexpr NameEntry LobbyAlerts_Names[] = {
	{ "On", (int)LobbyAlertMode::ON },
	{ "Sound Only", (int)LobbyAlertMode::SOUND_ONLY },
	{ "Off", (int)LobbyAlertMode::OFF },
};


constexpr char const * GRAPHICS = "graphics";
constexpr char const * ACCESSIBILITY = "accessibility";
constexpr char const * QUALITY = "Graphics quality";
constexpr char const * ADVANCED = "Advanced";
constexpr char const * GPU_DRAWING = "Graphics card";
constexpr char const * GPU_VOXELS = "Vehicles and aircraft";
constexpr char const * VOXEL_DRAWING = "Vehicle details";
constexpr char const * PERFORMANCE = "performance";
constexpr char const * DEBUG = "debug";
constexpr char const * RENDERING = "Rendering";
constexpr char const * PATH_SEARCHES = "Path searches";


// Classic uses the classic sidebar and draws with the processor, as Yuri's Revenge does.
constexpr SettingPresetValue Classic_Values[] = {
	{ MODERN_INTERFACE_ROW, 0 }, { "GpuRender", 0 }, { "GpuVoxels", 0 }, { "GpuVoxelSmooth", 0 }, { "GpuVoxelSubpixel", 0 },
};

// The default: the modern interface and drawing with the graphics card, which leave the picture as it was.
constexpr SettingPresetValue Enhanced_Values[] = {
	{ MODERN_INTERFACE_ROW, 1 }, { "GpuRender", 1 }, { "GpuVoxels", 0 }, { "GpuVoxelSmooth", 0 }, { "GpuVoxelSubpixel", 0 },
};

// Enhanced, with vehicles and aircraft drawn in 3D, turning and moving smoothly, at four times the map's pixels.
constexpr SettingPresetValue Smooth_Values[] = {
	{ MODERN_INTERFACE_ROW, 1 }, { "GpuRender", 1 }, { "GpuVoxels", 1 }, { "GpuVoxelSmooth", 1 }, { "GpuVoxelSubpixel", 1 },
	{ "GpuVoxelScale", 4 },
};

constexpr SettingPreset Graphics_Presets[] = {
	{ .Label = "Classic", .Values = Classic_Values },
	{ .Label = "Enhanced", .Values = Enhanced_Values },
	{ .Label = "Smooth", .Values = Smooth_Values },
};

// The choice shows the preset that the rows it names add up to, and Custom for any other mix.
constexpr SettingPresetChoice Presets[] = {
	{
		.Page = GRAPHICS, .Key = "GraphicsQuality", .Group = QUALITY, .Label = "Preset",
		.Tip = "Classic uses the classic sidebar and draws with the processor, as the original game does. Enhanced, the default, adds the modern interface and draws with the graphics card, with the same picture. Smooth also draws vehicles and aircraft in 3D, which turn and move without steps and stay sharp at every zoom. Custom means the switches match none of them.",
		.Presets = Graphics_Presets,
	},
};


// To add a page, add an entry here and name its Id in the .Page of its rows.
constexpr SettingPage Pages[] = {
	{ .Id = PERFORMANCE, .Label = "Performance" },
	{ .Id = DEBUG, .Label = "Debug", .DebugOnly = true },
};


// The order is the order of the keys in a saved RA2MD.INI: a save rewrites each key in this order.
constexpr Setting<OptionsClass> Settings[] = {
	{
		.Section = "Video", .Key = "GpuRender",
		.Flag = &OptionsClass::GpuRender, .Default = true,
		.Page = GRAPHICS, .Group = GPU_DRAWING, .Label = "GPU rendering",
		.Tip = "Draws units and effects with the graphics card instead of the processor, in the modern and the classic interface. The switches below need it. Needs Direct3D 11.",
		.Fold = ADVANCED,
	},
	{
		.Section = "Video", .Key = "GpuVoxels",
		.Flag = &OptionsClass::GpuVoxels, .Default = false,
		.Page = GRAPHICS, .Group = GPU_VOXELS, .Label = "3D vehicles",
		.Tip = "Draws vehicles and aircraft from their 3D models with the graphics card, so turrets and barrels hide each other by depth. The next three rows work with it. Needs GPU rendering.",
		.Fold = ADVANCED,
		.Needs = "GpuRender",
	},
	{
		.Section = "Video", .Key = "GpuVoxelSmooth",
		.Flag = &OptionsClass::GpuVoxelSmooth, .Default = false,
		.Page = GRAPHICS, .Group = GPU_VOXELS, .Label = "Smooth turning",
		.Tip = "A vehicle or aircraft drawn in 3D turns to its exact facing instead of the nearest of 32. Works with 3D vehicles. Needs GPU rendering.",
		.Fold = ADVANCED,
		.Needs = "GpuRender",
	},
	{
		.Section = "Video", .Key = "GpuVoxelSubpixel",
		.Flag = &OptionsClass::GpuVoxelSubpixel, .Default = false,
		.Page = GRAPHICS, .Group = GPU_VOXELS, .Label = "Smooth movement",
		.Tip = "In a zoomed-in view, a moving or hovering vehicle or aircraft drawn in 3D is placed by screen pixels instead of map pixels, so it glides instead of stepping. Works with 3D vehicles. Needs GPU rendering.",
		.Fold = ADVANCED,
		.Needs = "GpuRender",
	},
	{
		.Section = "Video", .Key = "GpuVoxelScale",
		.Number = &OptionsClass::GpuVoxelScale, .Default = 0, .Min = 0, .Max = GPU_VOXEL_SCALE_MAX,
		.Page = GRAPHICS, .Group = GPU_VOXELS, .Label = "Vehicle sharpness",
		.Tip = "Draws the map at this many times its pixels, so vehicles and aircraft drawn in 3D stay sharp in a zoomed view. Auto follows the zoom. Works with 3D vehicles. Needs GPU rendering.",
		.Fold = ADVANCED,
		.Needs = "GpuRender", .Unit = "x", .ZeroText = "Auto",
	},
	{
		.Section = "Video", .Key = "GpuVoxelLayerDepth",
		.Number = &OptionsClass::GpuVoxelLayerDepth, .Default = GPU_VOXEL_LAYER_DEPTH_SHARED, .Names = GpuVoxelLayerDepth_Names,
	},
	{
		.Section = "Video", .Key = "GpuVoxelCloak",
		.Number = &OptionsClass::GpuVoxelCloak, .Default = GPU_VOXEL_CLOAK_TRANSLUCENT, .Names = GpuVoxelCloak_Names,
	},
	{
		.Section = "Video", .Key = "GpuVoxelCull",
		.Flag = &OptionsClass::GpuVoxelCull, .Default = true,
	},
	{
		.Section = "Video", .Key = "GpuVoxelVisibleSets",
		.Flag = &OptionsClass::GpuVoxelVisibleSets, .Default = true,
	},
	{
		.Section = "Video", .Key = "GpuBlitGrouping",
		.Flag = &OptionsClass::GpuBlitGrouping, .Default = true,
	},
	{
		.Section = "Video", .Key = "GpuVoxelBatching",
		.Flag = &OptionsClass::GpuVoxelBatching, .Default = true,
	},
	{
		.Section = "Video", .Key = "GpuKeptFrames",
		.Flag = &OptionsClass::GpuKeptFrames, .Default = true,
	},
	{
		.Section = "Video", .Key = "GpuKeptDraws",
		.Flag = &OptionsClass::GpuKeptDraws, .Default = true,
	},
	{
		.Section = "Video", .Key = "GpuTerrain",
		.Flag = &OptionsClass::GpuTerrain, .Default = false,
	},
	{
		.Section = "Video", .Key = "RenderItems",
		.Flag = &OptionsClass::RenderItems, .Default = true,
	},
	{
		.Section = "Video", .Key = "SteadyVoxelPlacement",
		.Flag = &OptionsClass::SteadyVoxelPlacement, .Default = true,
		.Page = GRAPHICS, .Group = VOXEL_DRAWING, .Label = "Steady vehicle placement",
		.Tip = "A turning vehicle or aircraft stays in place instead of wobbling by a pixel. Off places it as the original game does.",
		.Fold = ADVANCED,
	},
	{
		.Section = "Video", .Key = "ShadowStacking",
		.Flag = &OptionsClass::ShadowStacking, .Default = true,
		.Page = GRAPHICS, .Group = VOXEL_DRAWING, .Label = "Stacked shadows",
		.Tip = "Overlapping vehicle and aircraft shadows darken the ground again under each, as in the original game. Off darkens it once, so a crowd of aircraft leaves a gray patch instead of a black one.",
		.Fold = ADVANCED,
	},
	{
		.Section = "Video", .Key = "EffectsOverBuildings",
		.Flag = &OptionsClass::EffectsOverBuildings, .Default = true,
		.Page = GRAPHICS, .Group = "Effects", .Label = "Whole effects",
		.Tip = "Explosions, fire, gas and smoke on a building are drawn in full. Off cuts them along an upright line in the middle of the building, as the original game does.",
		.Fold = ADVANCED,
	},
	{
		.Section = "Video", .Key = "StockArtFixes",
		.Flag = &OptionsClass::StockArtFixes, .Default = true,
		// No row of its own: set in the settings file only, and read when the art is read.
	},
	{
		.Section = "Video", .Key = "RenderThread",
		.Flag = &OptionsClass::RenderThread, .Default = false,
		.Page = PERFORMANCE, .Group = RENDERING, .Label = "Render thread",
		.Tip = "Hands the graphics card's work and the showing of each picture to a thread of their own, so a slow picture holds up the game less. Works with Graphics API on Auto or Direct3D 11; others ignore it.",
		.NeedsRestart = true, .BeforeRenderer = true,
	},
	{
		.Section = "Video", .Key = "FastestGpu",
		.Flag = &OptionsClass::FastestGpu, .Default = true,
		.Page = PERFORMANCE, .Group = RENDERING, .Label = "Fastest graphics card",
		.Tip = "On a computer with two graphics cards, draws on the one Windows ranks fastest. Off draws on the first one Windows lists, which is often the slower one built into the processor.",
		.NeedsRestart = true, .BeforeRenderer = true,
	},
	{
		.Section = "Options", .Key = "ParallelPaths",
		.Flag = &OptionsClass::ParallelPaths, .Default = false,
		.Page = PERFORMANCE, .Group = PATH_SEARCHES, .Label = "Parallel path searches",
		.Tip = "Searches the paths of infantry and vehicles on several processor threads, which shortens the longest frames in large battles. Paths can differ slightly from the original game's. Applies to campaign and skirmish games started after the change.",
	},
	{
		.Section = "Options", .Key = "PathThreads",
		.Number = &OptionsClass::PathThreads, .Default = 0, .Min = 0, .Max = 32,
		.Page = PERFORMANCE, .Group = PATH_SEARCHES, .Label = "Path search threads",
		.Tip = "How many processor threads search paths. Auto leaves one thread free and uses at most 8. The number does not change any path.",
		.Needs = "ParallelPaths", .ZeroText = "Auto",
	},
	{
		.Section = "Video", .Key = "PerfOverlay",
		.Number = &OptionsClass::PerfOverlay, .Default = PERF_OVERLAY_OFF, .Names = PerfOverlay_Names,
		.Page = GRAPHICS, .Group = "Diagnostics", .Label = "Performance overlay",
		.Tip = "Shows the frame rates, a graph of recent frame times and where the time goes, over the top left of the map. The PerfOverlay key (Ctrl+Shift+P) also cycles it through Basic, Detailed and off.",
		.SwitchOn = PERF_OVERLAY_BASIC,
	},
	{
		.Section = "Video", .Key = "ZoomOutView",
		.Number = &OptionsClass::ZoomOutView, .Default = ZOOM_OUT_VIEW_ORIGINAL, .Names = ZoomOutView_Names,
		.Page = GRAPHICS, .Group = "Camera", .Label = "Extended zoom",
		.Tip = "Lets the mouse wheel zoom out until the view shows what the original game shows at 3840x2160, the most the game allows. Off stops at what it shows at 2560x1440. A screen smaller than the view has no more range than before.",
		.SwitchOn = ZOOM_OUT_VIEW_4K,
	},
	{
		.Section = "Options", .Key = "AirstrikeRechargeCue",
		.Flag = &OptionsClass::AirstrikeRechargeCue, .Default = true,
		.Page = GRAPHICS, .Group = "Interface", .Label = "Airstrike recharge",
		.Tip = "When a designator such as Boris marks a target while his airstrike is recharging, he keeps a steady laser line on it and \"Charging...\" shows in the messages. Off shows neither, as the original game does. A mod or map can turn it on or off for every player.",
	},
	{
		.Section = "Options", .Key = "BlockedPlacementCross",
		.Flag = &OptionsClass::BlockedPlacementCross, .Default = true,
		.Page = ACCESSIBILITY, .Group = "Building placement", .Label = "Blocked cell markers",
		.Tip = "Draws a white cross over each cell where the building you are placing cannot go, so a blocked spot differs from a valid one by shape and not only by red and green. A mod or map can turn it on or off for every player.",
	},
	{
		.Section = "Options", .Key = "AnnouncerText",
		.Flag = &OptionsClass::AnnouncerText, .Default = false,
		.Page = ACCESSIBILITY, .Group = "Hearing", .Label = "Announcer text",
		.Tip = "Writes what the announcer says among the messages at the top left, such as \"Our base is under attack.\", for playing with the sound off.",
	},
	{
		// The Controls page shows this one.
		.Section = "Options", .Key = "MinimapRightClick",
		.Flag = &OptionsClass::MinimapRightClick, .Default = false,
	},
	{
		.Section = "Options", .Key = "LiveMenuBackground",
		.Flag = &OptionsClass::LiveMenuBackground, .Default = true,
		.Page = GRAPHICS, .Group = "Interface", .Label = "Live pause background",
		.Tip = "A multiplayer match carries on while a menu is open. On shows the battlefield moving behind the menu. Off holds the picture still until you return to the match.",
	},
	{
		.Section = "Options", .Key = "OriginalGameFont",
		.Flag = &OptionsClass::OriginalGameFont, .Default = true,
		.Page = GRAPHICS, .Group = "Interface", .Label = "Original game font",
		.Tip = "Draws the game's text with the font Yuri's Revenge ships, even when a mod ships a font of its own. Turn it off for a mod whose font has letters the original lacks, such as a translation. A mod can force it on or off for every player.",
		.NeedsRestart = true, .BeforeRenderer = true,
	},
	{
		.Section = "Options", .Key = "GlyphFallback",
		.Flag = &OptionsClass::GlyphFallback, .Default = true,
		.Page = GRAPHICS, .Group = "Interface", .Label = "Backup font",
		.Tip = "Draws characters the game font lacks, such as Chinese, Japanese, Korean, Cyrillic and Greek letters, from a font installed on this computer instead of as question marks. Characters the game font has keep their original shape. A mod can force it on or off for every player.",
		.NeedsRestart = true, .BeforeRenderer = true,
	},
	{
		// Its row stands beside Autosave on the Game page.
		.Section = "Options", .Key = "AutoSaveObjectives",
		.Flag = &OptionsClass::AutoSaveObjectives, .Default = true,
	},
	{
		.Section = "Phobos", .Key = "ShowBriefing",
		.Flag = &OptionsClass::ShowBriefing, .Default = true,
		.Page = DEBUG, .Group = "Missions", .Label = "Briefing at the start",
		.Tip = "Shows the briefing page when a mission that asks for it starts. Off goes straight into the mission. The briefing stays on the pause menu.",
	},
	{
		.Section = "Phobos", .Key = "CampaignDefaultGameSpeed",
		.Number = &OptionsClass::CampaignDefaultGameSpeed, .Default = -1,
	},
	{
		.Section = "Options", .Key = "KeepMoviesPlaying",
		.Flag = &OptionsClass::KeepMoviesPlaying, .Default = false,
		.Page = DEBUG, .Group = "Movies", .Label = "Background playback",
		.Tip = "Lets a movie go on playing when the game window loses focus. Off pauses it until the window is back, as the original game does. A mod can turn it on or off for every player.",
	},
	{
		// The default is the modern interface's; the interface style load gives a classic one its own.
		.Section = "Options", .Key = "ShowDefenceRange",
		.Flag = &OptionsClass::ShowDefenceRange, .Default = true,
		.Page = DEBUG, .Group = "Defenses", .Label = "Defense range",
		.Tip = "Draws the weapon range ring of a selected defense, for your own defenses only.",
	},
	{
		.Section = "Options", .Key = "CombatSelectionFirst",
		.Flag = &OptionsClass::CombatSelectionFirst, .Default = false,
		.Page = DEBUG, .Group = "Selection", .Label = "Combat units first",
		.Tip = "A selection box or Select View that holds combat units leaves out ore miners, engineers and other unarmed units. A box with only such units still selects them. Off, the default, selects everything the box holds, as Yuri's Revenge does.",
	},
	{
		.Section = "Options", .Key = "FlatPlacementGrid",
		.Flag = &OptionsClass::FlatPlacementGrid, .Default = true,
		.Page = DEBUG, .Group = "Building placement", .Label = "Flat placement grid",
		.Tip = "Draws the squares that show where a building can go flat, at the height of the square under the pointer, instead of following slopes and cliffs. The modern interface style only; the classic style follows the ground as Yuri's Revenge does.",
		.Condition = SettingCondition::MODERN_INTERFACE,
	},
	{
		.Section = "Options", .Key = "SupportPowersTab",
		.Flag = &OptionsClass::SupportPowersTab, .Default = true,
		.Page = DEBUG, .Group = "Sidebar", .Label = "Support powers tab",
		.Tip = "Lists superweapons and support powers on a tab of their own beside the other build tabs, instead of among the defenses. The modern interface style only; a mod can set this whatever you choose.",
		.Condition = SettingCondition::MODERN_INTERFACE,
	},
	{
		.Section = "Options", .Key = "CameoLabelPlates",
		.Flag = &OptionsClass::CameoLabelPlates, .Default = true,
		.Page = DEBUG, .Group = "Sidebar", .Label = "Cameo label plates",
		.Tip = "Sets the queued unit count and the Hold and Ready labels on a dark plate, so they read over any cameo. The modern interface style only; a mod can set this whatever you choose.",
		.Condition = SettingCondition::MODERN_INTERFACE,
	},
	{
		.Section = "Options", .Key = "SidebarSorting",
		.Flag = &OptionsClass::SidebarSorting, .Default = true,
		.Page = DEBUG, .Group = "Sidebar", .Label = "Sort sidebar",
		.Tip = "Keeps the sidebar cameos in a fixed order.",
	},
	{
		.Section = "Options", .Key = "MenuBattle",
		.Flag = &OptionsClass::MenuBattle, .Default = true,
		.Page = DEBUG, .Group = "Menus", .Label = "Battle background",
		.Tip = "Plays a computer battle behind the modern menus, in place of the title art. It stops when a game starts.",
	},
	{
		.Section = "Options", .Key = "HudFramework",
		.Flag = &OptionsClass::HudFramework, .Default = false,
		.Page = "interface", .Group = "Experimental", .Label = "Movable HUD",
		.Tip = "Lets the build panel, command bar, timers, messages and frame rate counts be moved, sized, faded and hidden on this page. Takes effect at once.",
	},
	{
		// The Display page shows these two with rows of its own.
		.Section = "Options", .Key = "SidebarRows",
		.Number = &OptionsClass::SidebarRows, .Default = HUD_DEFAULT_ROWS,
		.BeforeRenderer = true,
	},
	{
		.Section = "Options", .Key = "SidebarOpacity",
		.Number = &OptionsClass::SidebarOpacity, .Default = HUD_DEFAULT_OPACITY, .Min = 0, .Max = 100,
		.BeforeRenderer = true,
	},
		{
		.Section = "Video", .Key = "ShowFPS",
		.Flag = &OptionsClass::ShowFPS, .Default = false,
	},
	{
		.Section = "Video", .Key = "ShowFrameGraph",
		.Flag = &OptionsClass::ShowFrameGraph, .Default = false,
	},
	{
		.Section = "Options", .Key = "ClassicGameSpeeds",
		.Flag = &OptionsClass::ClassicGameSpeeds, .Default = false,
		.Page = DEBUG, .Group = "Game speed", .Label = "Original game speeds",
		.Tip = "Runs a campaign or skirmish at the frame rates of Yuri's Revenge's own single player game, 62.5 to 10.4 frames a second, with one fixed speed in a campaign. Off uses the rates of a multiplayer game, 60 to 10, and a speed slider in a campaign. Multiplayer is not affected.",
	},
	{
		.Section = "Options", .Key = "HudSeparateParts",
		.Flag = &OptionsClass::HudSeparateParts, .Default = false,
		.Page = "interface", .Group = "Experimental", .Label = "Split build panel",
		.Tip = "Lists the build panel's buttons, radar, credits and power, and build area as elements of their own, so each can be moved, sized, faded and hidden apart from the panel. Needs Movable HUD and the modern interface.",
		.Needs = "HudFramework",
	},
	{
		// The Interface page shows this one with a row of its own.
		.Section = "Options", .Key = "PanelArt",
		.Number = &OptionsClass::PanelArt, .Default = PANEL_ART_MODERN, .Names = PanelArt_Names,
		.Page = "interface", .Group = "Experimental", .Label = "Classic panel art",
		.Tip = "Draws the build panel's frame, the radar's frame, the credits and power wells, the cameo slots and the command bar with the art of the side's Yuri's Revenge sidebar. The buttons, tabs and scroll arrows keep their icons. Needs Movable HUD and the modern interface.",
		.Needs = "HudFramework",
		.SwitchOn = PANEL_ART_CLASSIC,
	},
	{
		.Section = "Options", .Key = "HudScale",
		.Number = &OptionsClass::HudScale, .Default = 100, .Min = 50, .Max = 200,
		.Page = "interface", .Group = "Size", .Label = "HUD size",
		.Tip = "Draws the build panel, the command bar and the superweapon timers this much larger or smaller than UI scale gives. 100% is the default size. Needs Movable HUD and the modern interface.",
		.Needs = "HudFramework", .Unit = "%",
	},
	{
		// The Interface page shows this one with a row of its own.
		.Section = "Options", .Key = "MessageSize",
		.Number = &OptionsClass::MessageSize, .Default = 0, .Min = 0, .Max = 200,
		.Page = "interface", .Group = "Size", .Label = "Message size",
		.Tip = "Sets the size of chat, announcer and mission messages at the top left of the map, and of the chat line. Auto is 150% where UI scale is 100%, and 100% where UI scale already doubles everything, as on a 4K screen.",
		.Unit = "%", .ZeroText = "Auto",
	},
	{
		// The picker above the spectator's table shows this one.
		.Section = "Options", .Key = "SpectatorPage",
		.Number = &OptionsClass::SpectatorPage, .Default = (int)WatchPage::BASIC, .Names = SpectatorPage_Names,
	},
	{
		.Section = "Audio", .Key = "SoundMix",
		.Number = &OptionsClass::SoundMix, .Default = SOUND_MIX_MODERN, .Names = SoundMix_Names,
		.Page = DEBUG, .Group = "Sound", .Label = "Modern sound mix",
		.Tip = "The loudest moments are turned down instead of distorting, more sounds play at once, and unit replies have voices of their own that weapons and explosions cannot take. Off mixes as the original game: sixteen sounds at most, shared by effects and replies. A mod can set this for every player.",
		.Condition = SettingCondition::SOUND_MIX_FREE, .SwitchOn = SOUND_MIX_MODERN, .Off = SOUND_MIX_CLASSIC,
	},
	{
		// No row of its own here: the audio page shows it.
		.Section = "Audio", .Key = "DuckEffects",
		.Flag = &OptionsClass::DuckEffects, .Default = true,
	},
	{
		// No row of its own here: the audio page shows it.
		.Section = "Audio", .Key = "LobbyAlerts",
		.Number = &OptionsClass::LobbyAlerts, .Default = (int)LobbyAlertMode::ON, .Names = LobbyAlerts_Names,
	},
};

}


std::span<Setting<OptionsClass> const> Option_Settings(void)
{
	return(Settings);
}


std::span<SettingPresetChoice const> Option_Setting_Presets(void)
{
	return(Presets);
}


std::span<SettingPage const> Option_Setting_Pages(void)
{
	return(Pages);
}


int Setting_Screen_Size(int size, int smallest, int fallback)
{
	int const largest = 16384;
	return(size == -1 || (size >= smallest && size <= largest) ? size : fallback);
}
