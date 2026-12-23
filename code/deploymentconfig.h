/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <optional>
#include <string>
#include <vector>

class INIClass;

// A colour written #rrggbb or as red,green,blue from 0 to 255, as 0xRRGGBB; nothing when the text is neither.
std::optional<unsigned> Parse_Accent(std::string const & text);

/*
 * What a deployment asks of the game in its own OPENTS.INI, as against RA2MD.INI, which holds
 * a player's settings. Reading cannot fail: an unwritten key keeps its default.
 */
class DeploymentConfigClass
{
	public:
		// The folders its files are searched in, in the order written; a written list replaces this.
		std::string SearchPaths = "INI,MIX,Maps";

		// The mods read when the player's RA2MD.INI gives no list, in the order they are read; the command line can add more.
		std::string Mods = "";

		// The game data directory and the user directory, for a copy kept apart from its data. The game
		// takes them only from the file beside it, and only where the command line names neither.
		std::string DataDirectory = "";
		std::string UserDirectory = "";

		// Whether a save carries the scenario file it was played from, which enlarges a save by half again.
		bool CarryScenarioFile = false;

		// The files the game reads its rules, artwork and text from. Whether the expansion is
		// installed at all is decided by looking for the rules expansion.
		std::string RulesFile = "RULESMD.INI";
		std::string RulesExpansionFile = "";
		std::string ArtFile = "ARTMD.INI";
		std::string ArtExpansionFile = "";
		// Red Alert 2's art file, whose movie list the missions of its campaigns index.
		std::string RA2ArtFile = "ART.INI";
		// Red Alert 2's rules file, whose [Countries] order numbers the houses its missions name.
		std::string RA2RulesFile = "RULES.INI";
		// Red Alert 2's announcer file, whose lines its missions speak.
		std::string RA2EvaFile = "EVA.INI";
		// Red Alert 2's sample archive, whose announcer lines its missions speak and Yuri's Revenge's sample archive lacks.
		std::string RA2AudioFile = "AUDIO.MIX";
		std::string AIFile = "AIMD.INI";
		std::string AIExpansionFile = "";
		std::string SoundFile = "SOUNDMD.INI";
		std::string SoundExpansionFile = "";
		std::string ThemeFile = "THEMEMD.INI";
		std::string ThemeExpansionFile = "";
		std::string EvaFile = "EVAMD.INI";
		std::string BattleFile = "BATTLEMD.INI";
		std::string BattleExpansionFile = "";
		std::string LanguageRulesFile = "LANGRULE.INI";
		std::string LanguageRulesExpansionFile = "";
		std::string MultiplayerRulesFile = "MPLAYER.INI";
		std::string MultiplayerRulesExpansionFile = "";
		std::string TutorialFile = "TUTORIAL.INI";
		std::string UIFile = "UIMD.INI";
		std::string MissionFile = "MISSIONMD.INI";
		std::string MapSelectFile = "MAPSELMD.INI";
		// The tile set file of a theater is <Root><TheaterSuffix>.INI, such as TEMPERATMD.INI.
		std::string TheaterSuffix = "MD";

		// The archives that add to or replace the game's own, as the prefixes of numbered files:
		// "EXPANDMD" probes EXPANDMD99.MIX down to EXPANDMD00.MIX. Prefixes are comma separated; the
		// files of an earlier prefix are searched before those of a later one. Cache archives are
		// found anywhere in the game's file system, expansion archives only loose.
		std::string ExpandPrefixes = "EXPANDMD";
		std::string CachePrefixes = "ECACHE";

		// A score archive mounted ahead of THEMEMD.MIX, such as the THEMEMO.MIX of Mental Omega; empty for none.
		std::string ThemeArchive;

		// Does the title menu follow the button actions of the UI file's [UISettings]? A mod written
		// for a launcher that supplies its own menus can turn this off to keep every button.
		bool FollowMenuButtons = true;

		// A mod's [Display] OriginalGameFont=: yes or no forces the player's "Original game font" setting on or off, and
		// nothing leaves it to the player.
		std::optional<bool> OriginalGameFont;

		// A mod's [Display] SidebarOpacity=: a percent from 0 to 100 forces the Sidebar opacity setting to that value, 100 for
		// a solid panel and 0 for a clear one, and nothing leaves it to the player.
		std::optional<int> SidebarOpacity;

		// The faction tints the mods in force add to the modern menus, in the order the mods name them: each mod's
		// [Menu] Tints= lists the names, and a section [MenuTint.<name>] gives the accent colour, the label and a logo
		// picture. A name the game knows (Epsilon, Foehn) needs no section.
		struct MenuTintConfig
		{
			std::string Id;
			std::string Name;
			std::string Logo;
			std::optional<unsigned> Accent;
		};
		std::vector<MenuTintConfig> MenuTints;

		// A mod's [Display] GlyphFallback=: yes or no forces the player's "Glyph fallback" setting on or off, and nothing
		// leaves it to the player.
		std::optional<bool> GlyphFallback;

		// A mod's [Lobby] Sounds=: yes or no forces the player's "Lobby sounds" setting on or off, and nothing leaves it to the
		// player. SoundJoin=, SoundLeave=, SoundMessage= and SoundStart= name the sound each lobby cue plays instead of the
		// rules' own, "none" for silence; an empty name keeps the rules' sound. Indexed by UILobbyCue.
		std::optional<bool> LobbySounds;
		std::string LobbySoundNames[4];

		// A mod's [Lobby] MapFavorites= and Presets=: no turns the map favourites and the lobby presets off, and nothing
		// leaves them on.
		std::optional<bool> MapFavorites;
		std::optional<bool> LobbyPresets;
		// [Lobby] Spectators=yes or no forces whether people may join a match to watch; absent leaves it to the host.
		std::optional<bool> LobbySpectators;
		// [Lobby] LateSpectatorDelay= is how many seconds a late spectator sees the match behind the players.
		static constexpr int LATE_SPECTATOR_DELAY_MAX = 3600;
		int LateSpectatorDelay = 180;

		// A mod's [LoadScreen] SideFill=, SideFillBlur= and SideFillBrightness=: no turns off the blurred copy of the picture that
		// fills the bars beside a loading screen on a wide screen; the blur is a percent of the picture's width and the brightness
		// a percent of the picture's own.
		bool LoadScreenSideFill = true;
		int LoadScreenFillBlur = 7;
		int LoadScreenFillBrightness = 50;

		// A mod's [LoadScreen] HiResPictures=: no stops the loading screen looking for converted high-resolution copies of its
		// picture in the user directory's HiRes/LoadScreens folder.
		bool LoadScreenHiRes = true;

		// A mod's [LoadScreen] NativeBars= and NativeFlags=: no leaves the title bar and progress bars, or the country flags, to the layout,
		// which enlarges them with it, under the modern menu style, which draws them at the screen's resolution otherwise.
		bool LoadScreenNativeBars = true;
		bool LoadScreenNativeFlags = true;

		// A mod's [Missions] Progress=: no turns the mission progress counts off.
		std::optional<bool> MissionProgress;

		// A mod's [Missions] RedAlert2=: yes or no forces whether OpenYR lists the Red Alert 2 missions, and nothing lists them
		// while the game reads Yuri's Revenge's own rules and battle files.
		std::optional<bool> RA2Missions;

		// A mod's [Missions] YurisRevenge=, the same for the missions of ui/yrcampaigns.ini.
		std::optional<bool> YRMissions;

		// A mod's [Missions] RedAlert2Rules=: yes or no forces whether a Red Alert 2 mission gets the rules in ui/ra2rules.ini, and
		// nothing gives them while the game reads Yuri's Revenge's own rules file.
		std::optional<bool> RA2MissionRules;

		// The file a player's own settings are read from and written back to.
		std::string SettingsFile = "RA2MD.INI";

		// The file the hotkeys are read from and the keyboard dialog saves them to.
		std::string KeyboardFile = "KEYBOARDMD.INI";

		// The palettes in force until a theater is loaded, which the theater roster cannot name
		// because they are read before the rules that declare it.
		std::string SchemePaletteFile = "UNITSNO.PAL";
		std::string GamePaletteFile = "TEMPERAT.PAL";

		void Read_INI(INIClass const & ini);

		/*
		 * Reads the keys a mod's mod.ini may replace: [Files], [Palettes] and [Archives]. A key the
		 * mod does not write keeps its present value, so each active mod is applied in turn.
		 */
		void Read_Mod_INI(INIClass const & ini);

		// Whether OpenYR lists the Red Alert 2 missions, and whether it changes the rules for them. Both are off for a total
		// conversion, which names its own rules file, unless its mod.ini turns them on.
		bool Offers_RA2_Missions(void) const;
		bool Offers_YR_Missions(void) const;
		bool Gives_RA2_Mission_Rules(void) const;

		/*
		 * Returns every setting to its default and reads the file from the directory named,
		 * empty or separator-terminated, or from its INI or MIX folder; false when there is none.
		 */
		bool Read_File(char const * directory);
};
