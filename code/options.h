/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2025 Electronic Arts Inc.
 * Copyright 2026 OpenTS contributors
 *
 * Contains material derived from Electronic Arts source code.
 * Modified by OpenTS contributors, 2026.
 * EA's GPLv3 Section 7 additional terms and supplemental warranty
 * disclaimers apply; see LICENSE.md.
 ******************************************************************************/

/* $Header: /CounterStrike/OPTIONS.H 1     3/03/97 10:25a Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : OPTIONS.H                                                    *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : June 8, 1994                                                 *
 *                                                                                             *
 *                  Last Update : June 8, 1994   [JLB]                                         *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#pragma once

#include "custommusic.h"
#include "keyboard.h"
#include "video.h"
#include "hudlayout.h"

#include "diff.hh"
#include "netsemantic.h"

#include <string>

// Whether HDR output uses the emissive masks: Classic keeps every picture at paper white, and
// Enhanced lets light sources go brighter. Enhanced has no effect without HDR output.
enum HDRHighlightsMode {
	HDR_HIGHLIGHTS_CLASSIC,
	HDR_HIGHLIGHTS_ENHANCED
};

// What the performance overlay shows (docs/PERFORMANCE.md): Basic the frame rates and graphs, Detailed
// also the time of each phase and the counts.
enum PerfOverlayLevel {
	PERF_OVERLAY_OFF,
	PERF_OVERLAY_BASIC,
	PERF_OVERLAY_DETAILED,
	PERF_OVERLAY_LEVEL_COUNT
};

// How far out the player's own zoom may go (docs/SETTINGS.md): the most map a view shows, in map pixels, which is what
// the original game shows at that screen size. Original is 2560x1440 and 4K is 3840x2160, the most any setting allows.
enum ZoomOutViewLimit {
	ZOOM_OUT_VIEW_ORIGINAL,
	ZOOM_OUT_VIEW_4K
};

// Where the modern build panel and command bar get their frames (docs/INGAME_UI.md, "Classic panel art"): Modern draws them
// with code, Classic cuts them from the side's Yuri's Revenge sidebar art.
enum PanelArtType {
	PANEL_ART_MODERN,
	PANEL_ART_CLASSIC
};

// How the sound is mixed (docs/AUDIO_TESTING.md): Modern limits the output and keeps voices for unit voices, Classic
// shares one voice budget and soft-clips the sum as the original engine port did.
enum SoundMixType {
	SOUND_MIX_CLASSIC,
	SOUND_MIX_MODERN
};

// How GpuVoxels orders the layers of one object: Shared by their depth, Ordered as the software draws them, each
// over the ones before it (docs/GPU_DIRECT_VOXELS.md).
enum GpuVoxelLayerDepthMode {
	GPU_VOXEL_LAYER_DEPTH_SHARED,
	GPU_VOXEL_LAYER_DEPTH_ORDERED
};

// How GpuVoxels draws a cloaked object: as a plain translucent blend, or with the predator ripple the software
// applies to a cached voxel picture.
enum GpuVoxelCloakMode {
	GPU_VOXEL_CLOAK_TRANSLUCENT,
	GPU_VOXEL_CLOAK_RIPPLE
};

// Turns the emissive masks on or off from the HDR highlights setting and the debug view.
void Apply_HDR_Highlights(void);

class OptionsClass {
	public:
		enum {
			MAX_SCROLL_SETTING=7,
			MAX_SPEED_SETTING=NetSemantic::SPEED_SETTING_COUNT,
			MAX_DETAIL_SETTING=3,
			MAX_DIFFICULTY_SETTING=DIFF_COUNT,
			RENDER_FRAME_RATE_MATCH_DISPLAY=-1
		};

		OptionsClass(void);

		// The speed sliders run opposite to the frame delay: the fastest speed is delay 0 and slider position 6.
		static int Slider_From_Speed(int speed) {return((MAX_SPEED_SETTING - 1) - speed);}
		static int Speed_From_Slider(int slider) {return((MAX_SPEED_SETTING - 1) - slider);}

		void One_Time(void);

		void Fixup_Palette(void) const;
		void Set_Shuffle(bool on);
		void Set_Repeat(bool on);
		void Set_Custom_Music(CustomMusicModeType mode);
		void Set_Score_Volume(float volume, bool feedback);
		void Set_Sound_Volume(float volume, bool feedback);
		void Set_Voice_Volume(float volume, bool feedback);
		void Set_Unit_Voice_Volume(float volume, bool feedback);
		void Set_Movie_Volume(float volume, bool feedback);
		void Set_Master_Volume(float volume, bool feedback);
		void Set_Mute(bool on);
		// Gives the mixer the master volume, or silence while muted.
		void Apply_Master_Volume(void) const;
		int Normalize_Delay(int delay) const;
		int Normalize_Volume(int volume) const;
		int Get_Scroll_Method(void) const;
		int Render_Frame_Rate(void) const;

		void Hotkey_Dialog(void);

		/*
		**	File I/O routines
		*/
		void Load_Settings(void);
		void Load_Screen_Size(void);
		void Load_Menu_Style(void);
		void Load_Interface_Scale(void);
		void Load_Interface_Style(void);
		void Load_HDR_Output(void);
		void Load_Seen_Movies(void);
		void Save_Seen_Movies(void) const;
		bool Save_Settings(void);

		void Set(void);

		/*
		**	This is actually the delay between game frames expressed as 1/60 of
		**	a second. The default value is 4 (1/15 second).
		*/
		int GameSpeed;

		// The player's own GameSpeed while a match plays at the speed of its lobby, and -1 otherwise.
		int OwnGameSpeed;
		void Play_Match_At(int speed);
		void Give_Back_Game_Speed(void);

		// A campaign or skirmish runs at gamemd's own solo frame lengths: 62.5 to 10.4 frames a second, a campaign
		// always at 31.25, with no speed slider. Off, it uses the frame rates of a network game, at any game speed.
		bool ClassicGameSpeeds;

		/*
		 * This is the campaign difficulty the player has picked, expressed as the slider
		 * position (0 - 4). It sets both the scenario's difficulty and the computer's when a
		 * single player game starts; multiplay takes its difficulty from the session options.
		 */
		int Difficulty;

		/*
		 * The campaign the mission browser last selected, by its name in the battle file, so the
		 * browser selects it again. Empty when none was chosen.
		 */
		std::string LastMission;

		/*
		 * These control how the tactical map scrolls. The method (0 - 2) selects what holding
		 * the right mouse button does: 0 scrolls the map alone, while 1 and 2 also drag the
		 * mouse pointer along so that the map appears to move under it (2 reverses the sense).
		 */
		int ScrollMethod;
		int ScrollRate;					// Distance to scroll.
		bool AutoScroll;				// Does map autoscroll?

		/*
		 * If this is on, a scripted scene that takes the input or moves the camera zooms the map view to
		 * the scene's height, and the player's zoom comes back when control returns. Off leaves the zoom alone.
		 */
		bool ScriptedCameraZoom;

		/*
		 * This is how much detail the renderer is allowed to draw (0 - 2). Animations, particle
		 * systems and translucency carry a detail level of their own and are skipped when it
		 * exceeds this one, so a lower setting buys frame rate at the cost of eye candy.
		 */
		int DetailLevel;

		// The modern interface draws the map over the whole screen with the controls in panels over it.
		bool ModernInterface;

		// The interface style the settings file holds. A change takes effect when the game next starts.
		bool IsModernInterfaceChosen;

		// The cameo rows the modern build panel shows; the panel clamps it to what the screen fits.
		int SidebarRows;

		// The percent of the modern build panel's background that stays solid; the map shows through the rest. 100 is opaque.
		int SidebarOpacity;

		// The units a Shift-click queues on a unit cameo in the modern interface. A factory's queue limit caps it.
		int ShiftQueueCount;

		// Offers the tester debug cheats in single-player games; see debugmode.h.
		bool DebugMode;

		// How this machine draws player colors: 0 default, 1 color-blind safe, 2 relationship. See playerdisplay.h.
		int PlayerColorView;

		/*
		 * If each sidebar cameo is to be captioned with the name of what it builds, then this
		 * flag will be true.
		 */
		bool SidebarCameoText;

		/*
		 * If the sidebar cameos are to be sorted rather than left in the order they were
		 * offered, then this flag will be true. Clearing it stops further sorting without
		 * undoing any already done.
		 */
		bool SidebarSorting;

		/*
		 * If selected objects are to draw a line to their target, then this flag will be true.
		 */
		bool ActionLines;

		// If the marker over an object hidden behind a building is to be shown, then this flag will be true.
		bool ShowHidden;

		// If a selected defence draws its weapon range ring, then this flag will be true. It defaults on in the modern interface.
		bool ShowDefenceRange;

		// If warhead and ion blast shakes move the view, then this flag will be true. The simulation never reads it.
		bool ScreenShake;

		// If the modern interface's pulses, flashes and transitions are to be shown as steady marks instead, then this flag will be
		// true. The simulation never reads it.
		bool ReduceMotion;

		// The look of the menus: false for Yuri's Revenge art in a modern layout, true for
		// Yuri's Revenge's own screens (MenuStyle=Modern or Classic in the settings).
		bool IsClassicMenus;

		// The faction tint of the modern menus, from the MenuTheme setting.
		// The name of the tint, such as Soviet or a tint a mod adds; empty for Random, which picks one when the game starts.
		std::string MenuTheme;

		// A battle between computer players runs behind the modern menus (MenuBattle in the settings).
		bool MenuBattle;

		/*
		 * If tooltips are to pop up over the user interface, then this flag will be true.
		 */
		bool ToolTips;

		/*
		 * If true, an airborne object, such as an aircraft or a flying Kirov, is picked by the area its
		 * drawn body covers, and it wins over a building or ground unit under that area. If false, it is
		 * picked only near the point its voxel is drawn from, as gamemd does.
		 */
		bool AircraftBodyPick;

		// Does a drag selection leave out LowSelectionPriority objects when it also caught others? (Phobos PrioritySelectionFiltering)
		bool PrioritySelectionFiltering;

		// Does a deploy order follow LowDeployPriority and HighDeployPriority? (Phobos PriorityDeployFiltering)
		bool PriorityDeployFiltering;

		// Does a selection box, or Select View, that caught a combat unit leave out the unarmed ones, such as ore miners and engineers?
		bool CombatSelectionFirst;

		// Are the building placement squares drawn flat, at the height of the square under the pointer? Only the modern interface style does so.
		bool FlatPlacementGrid;

		// Does the sidebar show the power surplus and harvester counters? A mod's UIMD.INI, or the rules, can force either on.
		bool ShowSidebarCounters;

		// Does the modern sidebar list superweapons and support powers on a tab of their own? A mod's UIMD.INI, or the rules, can force it either way.
		bool SupportPowersTab;

		// Does the modern sidebar set the queued unit count and the Hold and Ready labels on a dark plate? A mod's UIMD.INI, or the rules, can force it either way.
		bool CameoLabelPlates;

		/*
		 * If true, a solo or skirmish game keeps running, silent and without input, while
		 * another program has the focus.
		 */
		bool SimulateWhileUnfocused;

		/*
		 * The palette index drawn behind each glyph of the in-game message list, or zero for
		 * none. Twelve, black, is the value the CnCNet client's chat background option writes.
		 */
		int TextBackgroundColor;

		/*
		 * Minutes of play between automatic saves of a game started from the menu, or zero for none.
		 * A launch file's own interval, in frames, takes its place.
		 */
		int AutoSaveMinutes;
		bool AutoSaveObjectives;

		// Whether a mission with ShowBriefing=yes starts with the page of its briefing (the [Phobos] key of the same name).
		bool ShowBriefing;

		// The game speed from 0 for the slowest to 6 at which a campaign mission starts (the [Phobos] key of the same name), or -1 to
		// start it at the player's own. Any other number stands for 4.
		int CampaignDefaultGameSpeed;

		/*
		 * These are the dimensions of the game screen, expressed in pixels. The tactical
		 * view, the sidebar and the tabs are all laid out against them.
		 */
		int ScreenWidth;
		int ScreenHeight;

		/*
		 * If the movies are to be stretched to fill the screen, then this flag will be true.
		 */
		bool StretchMovies;

		/*
		 * If the game is to cover the whole screen rather than sit in a window, then this
		 * flag will be true. Either way the window is borderless and the desktop keeps its
		 * own resolution; the frame is scaled to fit.
		 */
		bool Fullscreen;

		/*
		 * These are the dimensions of the window the game runs in, expressed in pixels. A
		 * negative value tracks the size of the frame instead. They have no effect while
		 * the game covers the screen.
		 */
		int WindowWidth;
		int WindowHeight;

		/*
		 * This is how the frame is filtered when the window is larger than it, as one of
		 * the VideoScaleMode values.
		 */
		int ScaleMode;

		/*
		 * If the frame may only be enlarged by whole multiples, then this flag will be
		 * true. It keeps every game pixel the same size at the cost of a wider border.
		 */
		bool IntegerScaling;

		// If the game's frame count per second is to be drawn in the corner of the game view, then this flag will be true.
		bool ShowFPS;

		// If the frame-time graph is to be drawn under the ShowFPS counts, then this flag will be true. It has no effect without ShowFPS.
		bool ShowFrameGraph;

		// Redraws a second between game frames, drawing moving objects between their positions;
		// 0 draws once per game frame, as the original game does, and a negative value matches
		// the display's refresh rate where Render_Frame_Rate allows it.
		int RenderFrameRate;

		// Caps the presents per second: zero is unlimited, and a negative value follows the display's refresh rate.
		int FrameRateLimit;

		// Draws the map view's objects on the GPU in the modern interface, on Direct3D 11.
		// Experimental; a pass the GPU cannot draw falls back to software.
		bool GpuRender;

		// With GpuRender, voxel objects are drawn from their voxels on the GPU (docs/GPU_DIRECT_VOXELS.md).
		// Experimental; the software look is the reference.
		bool GpuVoxels;

		// With GpuVoxels, an object the GPU draws from its voxels turns to its exact facing, not the nearest of 32.
		bool GpuVoxelSmooth;

		// With GpuVoxels, a moving object the GPU draws from its voxels in a zoomed-in view is placed between whole
		// map pixels, so it glides and bobs by screen pixels.
		bool GpuVoxelSubpixel;

		// With GpuVoxels, how many times finer than the map pixels the GPU draws the map, 1 to 4, or 0 to follow the zoom
		// (Gpu_Voxel_Pass_Scale).
		int GpuVoxelScale;

		// With GpuVoxels, a GpuVoxelLayerDepthMode and a GpuVoxelCloakMode.
		int GpuVoxelLayerDepth;
		int GpuVoxelCloak;
		// With GpuVoxels, the GPU leaves out the voxels that others of their layer hide, where the picture stays the same.
		bool GpuVoxelCull;
		// With GpuVoxels, a layer that stands still is drawn from the voxels of it that show, for the same picture.
		bool GpuVoxelVisibleSets;
		// With GpuVoxels, a pass draws the blits that share a state together where the picture allows.
		bool GpuBlitGrouping;
		// With GpuVoxels, voxel blits that follow each other with one render state share draw calls.
		bool GpuVoxelBatching;
		// The GPU map pass keeps the frames of shape files in registered memory without comparing them each pass.
		bool GpuKeptFrames;
		// The GPU map pass takes an object's draw from the pass before while the game frame and the object's draw key stand still.
		bool GpuKeptDraws;
		// The GPU repeats the draws of the map view's background pass into a tile layer of its own (docs/GPU_DRAW_ALL.md, stage 1).
		bool GpuTerrain;
		// The draws of the converted kinds of object read render items filled at the end of each game frame (docs/PERF_REWORKS.md, rework C).
		bool RenderItems;
		// Places a voxel object's picture on a whole pixel, so a turning object does not wobble by a pixel.
		// Off places it as the original game does, with the fraction of the scene centre cut off (docs/GPU_VOXELS.md).
		bool SteadyVoxelPlacement;

		// Off makes overlapping voxel shadows darken the ground once; on darkens it again under each, as the original game does (docs/GPU_VOXELS.md).
		bool ShadowStacking;

		// Draws stock art that the original data draws wrongly the way it was meant to look (stockartfixes.h). Read when the rules are read.
		bool StockArtFixes;

		// Draws an explosion, fire, gas or smoke on a building whole instead of cut along an upright line (effectdepth.h).
		// A mod's [AudioVisual] EffectsOverBuildings= overrides it.
		bool EffectsOverBuildings;

		// Keeps the battlefield drawn behind the in-game menus of a network match, which runs on under them.
		bool LiveMenuBackground;

		// Runs the graphics device on its own thread; read at startup (docs/RENDER_THREAD.md).
		bool RenderThread;
		bool FastestGpu;

		// Campaign and skirmish games started from the menus search unit paths in batches on
		// PathThreads threads; 0 threads picks a number for this machine (docs/PERFORMANCE.md).
		bool ParallelPaths;
		int PathThreads;

		// A PerfOverlayLevel: how much the performance overlay over the map view shows.
		int PerfOverlay;

		// Draws the in-game HUD elements that have a document (the superweapon and mission timers) with RmlUi
		// instead of with code (docs/INGAME_UI.md).
		bool HudFramework;

		// With HudFramework, each part of the modern build panel takes settings of its own and can be moved on its own.
		bool HudSeparateParts;

		// A PanelArtType, for the document-drawn HUD.
		int PanelArt;
		// The size of the modern build panel, command bar and superweapon timers in percent, on top of the interface scale and
		// each element's own Scale (docs/INGAME_UI.md, "HUD size").
		int HudScale;

		// The size of the chat, announcer and mission messages in percent of the size the interface scale gives the game's font, or
		// 0 for Auto (docs/INGAME_UI.md, "Message size").
		int MessageSize;

		// A WatchPage: the page of the spectator's table shown last (docs/INGAME_UI.md, "Spectator view").
		int SpectatorPage;

		// The player's settings for each in-game interface element, in [Hud<Element>] sections (docs/INGAME_UI.md).
		HudElementSettings HudElements[HUD_ELEMENT_COUNT];

		// A ZoomOutViewLimit: the most map the player's zoom-out shows.
		int ZoomOutView;

		// Reads GAME.FNT from the base game's archives instead of a mod's (Read_Game_Font). A mod's [Display] OriginalGameFont= overrides it.
		bool OriginalGameFont;

		// Draws the characters GAME.FNT lacks from a system TrueType font (Make_Glyph_Fallback). A mod's [Display] GlyphFallback= overrides it.
		bool GlyphFallback;
		// What a multiplayer lobby does when a player joins or leaves, a message arrives, everyone is ready or the game is about to
		// start: a LobbyAlertMode (lobbyalerts.h), sound and a flashing taskbar button, sound only, or neither. A mod's [Lobby]
		// Sounds= overrides the sound.
		int LobbyAlerts;
		// Shows that the player's airstrike is recharging when a designator marks a target (Show_Airstrike_Recharge_Cue).
		bool AirstrikeRechargeCue;

		// Keeps a movie playing while the game window is not in focus, as a movie of a network game does in gamemd, instead of pausing it
		// (Keep_Movies_Playing_In_Background). A mod's [AudioVisual] KeepMoviesPlaying= overrides it.
		bool KeepMoviesPlaying;

		// Draws a cross over each cell where the pending building cannot be placed, so placement does not rest on colour alone (Show_Blocked_Placement_Cross).
		bool BlockedPlacementCross;

		// Writes the announcer's lines among the messages, for a player who does not hear them (Show_Line_Text).
		bool AnnouncerText;

		// A right click on the radar moves the view and keeps the selection. The Classic control scheme always does so.
		bool MinimapRightClick;

		/*
		 * If presents are to wait for the display's refresh, then this flag will be true.
		 * Presents are already limited to the refresh rate without it.
		 */
		bool VSync;

		/*
		 * Whether light sources go brighter than paper white on HDR output, as an
		 * HDRHighlightsMode. It defaults to Enhanced and takes effect only while HDR output is on.
		 */
		int HDRHighlights;

		/*
		 * This is the graphics interface the renderer is asked for, as one of the
		 * BackendRenderer values. It exists to work around a driver, and is best left
		 * choosing for itself.
		 */
		int Renderer;

		/*
		 * Whether the frame is presented as HDR10, as one of the VideoHDROutput values. The
		 * setting applies when the game next starts.
		 */
		int HDROutput;

		/*
		 * The brightness, in nits, that SDR white is drawn at when HDR output is on. Zero follows
		 * the SDR content brightness Windows reports, or 200 nits when it reports none.
		 */
		int HDRPaperWhite;

		/*
		 * The brightness, in nits, of the brightest output when HDR output is on. Zero follows the
		 * peak luminance the display reports.
		 */
		int HDRPeakBrightness;

		/*
		 * The colour-blind correction for the presented frame, as a ColorBlindMode value, and how much
		 * of it applies, from 0 to 100 percent. Off applies no correction at any strength.
		 */
		int ColorBlindMode;
		int ColorBlindStrength;

		/*
		 * The brightness of the presented frame in percent, and its gamma exponent. Both are
		 * presentation only; the defaults leave the picture unchanged.
		 */
		int Brightness;
		float Gamma;

		/*
		 * This is how many times larger than its artwork the mouse pointer is drawn.
		 * Zero follows the size of the frame on screen, and a negative value leaves the
		 * pointer at the size the artwork was drawn at.
		 */
		int CursorScale;

		/*
		 * How many times larger than at the original size the in-game interface is drawn: the
		 * sidebar, command bar, tooltips and messages. The screen size is divided by it to give
		 * the size of the frame the interface is drawn in, and the map is still drawn at the
		 * screen's own resolution. Zero picks a whole number from the screen height, and a value
		 * below one acts as one.
		 */
		float InterfaceScale;

		/*
		 * Shows the system's arrow in place of cursor.png.
		 */
		bool SystemCursor;

		float SoundVolume;				// Volume for sound effects.
		float VoiceVolume;				/// Volume for voices.
		float ScoreVolume;				// Volume for scores.
		float UnitVoiceVolume;			// Volume for unit and building voice responses.
		float MovieVolume;				// Volume for movies, including the in-game radar movies.
		float MasterVolume;				// Scales every sound over the levels above.
		bool IsMuted;					// Silences every sound and keeps the levels.
		bool IsScoreRepeat;				// Score should repeat?
		bool IsScoreShuffle;			// Score list should shuffle?
		CustomMusicModeType CustomMusic;	// Whether the playlist has the stock scores, the Music folder, or both.

		// A SoundMixType. A mod's [General] SoundMix= in its sound INI overrides it.
		int SoundMix;

		// Sound effects are lowered while the announcer or a unit's reply speaks. [General] DuckEffects= overrides it.
		bool DuckEffects;

		/*
		 * This is how far ahead of the movie the sound card is assumed to be running, expressed
		 * in VQA time ticks. The audio position is backed off by it so that a software emulated
		 * sound driver stays in step with the video; a real driver has it zeroed instead.
		 */
		unsigned short SoundLatency;

		/*
		**	These are the hotkeys used for keyboard control.
		*/
		KeyNumType KeyForceMove1;
		KeyNumType KeyForceMove2;
		KeyNumType KeyForceAttack1;
		KeyNumType KeyForceAttack2;
		KeyNumType KeySelect1;
		KeyNumType KeySelect2;
		KeyNumType KeyQueueMove1;
		KeyNumType KeyQueueMove2;
		KeyNumType KeyAttackMove1;
		KeyNumType KeyAttackMove2;

		bool BitmapSystemFont;

		/*
		 * The latest Soviet and Allied campaign movie the player has seen, as its place in that
		 * campaign's list from zero, or -1 for none. The Play Movies list shows the movies up to it.
		 */
		int LastSovietMovie;
		int LastAlliedMovie;
};
