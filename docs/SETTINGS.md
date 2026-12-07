# Settings

Settings are in the options screens (Settings in the modern menu style): the tabs Game, Display, Graphics, Audio, Keyboard, Accessibility, Performance and Mods. They are saved in `RA2MD.INI` in the user folder, or in the file `[Files] Settings=` in `OPENTS.INI` names. A change applies when the page is closed with OK, unless its tip says "Applies at the next start." Key bindings are in [KEYBINDS.md](KEYBINDS.md), and the mod list is described in [LAUNCHER.md](LAUNCHER.md#the-mod-picker).

## Settings a player looks for

| Setting | Tab | Key | Default |
|---|---|---|---|
| Show power and harvester counters | Game | `[Options] ShowSidebarCounters` | off |
| Separate tab for support powers | Game | `[Options] SupportPowersTab` | on |
| Record replays | Game | `[Options] RecordReplays` | off |
| Debug mode (for testing) | Game | `[Options] DebugMode` | off |
| Modern in-game interface | Graphics | `[Options] InterfaceStyle` (`Modern` or `Classic`) | Modern |
| Classic menu art | Graphics | `[Options] MenuStyle` (`Modern` or `Classic`) | Modern |
| Motion smoothing | Graphics | `[Video] RenderFrameRate` | Match display |
| Zoom out to a 4K view | Graphics | `[Video] ZoomOutView` (`Original` or `4K`) | `Original` |
| Show airstrike recharge | Graphics | `[Options] AirstrikeRechargeCue` | on |
| Cross on blocked building spots | Accessibility | `[Options] BlockedPlacementCross` | on |
| Original game font | Graphics | `[Options] OriginalGameFont` | on |
| Glyph fallback | Graphics | `[Options] GlyphFallback` | on |
| Colour-blind mode and strength | Accessibility | `[Video] ColorBlindMode`, `ColorBlindStrength` | off |
| Modern sound mix | Audio | `[Audio] SoundMix` (`Modern` or `Classic`) | Modern |
| Lower effects under speech | Audio | `[Audio] DuckEffects` | on |
| Render on a separate thread, Use the fastest graphics card, Parallel path searches, Path search threads | Performance | `[Video] RenderThread`, `[Video] FastestGpu`, `[Options] ParallelPaths`, `[Options] PathThreads` | off, on, off, Auto |

- Show power and harvester counters draws the power surplus and the harvesters at work beside the credits. A mod or map can show them whatever the setting says.
- Separate tab for support powers lists superweapons and support powers on a tab of their own beside the other build tabs. It applies to the modern interface only. A mod sets it for every player with `[Sidebar] SupportPowersTab=` in its rules or `UIMD.INI`, as [the manual](../manual/content/keys/supportpowerstab--ui-controls.md) describes. The tab has a command that shows it, `SupportPowersTab`, with no default key.
- Zoom out to a 4K view sets the furthest the mouse wheel zooms out. By default that is the view the original game shows at 2560x1440. With the setting on it is the view at 3840x2160, and no setting goes further. Debug mode lifts the limit in a single-player game, and scripted mission cameras are not limited.
- Show airstrike recharge keeps a steady laser line from a designator such as Boris to a target its recharging airstrike refuses, and shows "Charging..." in the messages. A mod or map can force it with `[AudioVisual] AirstrikeRechargeCue=`, as [the manual](../manual/content/keys/airstrikerechargecue--global-rules.md) describes.
- Cross on blocked building spots draws a white cross over each cell where the building being placed cannot go, so a blocked cell differs from a valid one by shape and not only by red and green. A mod or map can force it with `[AudioVisual] BlockedPlacementCross=`, as [the manual](../manual/content/keys/blockedplacementcross--global-rules.md) describes.
- Original game font reads `GAME.FNT`, the font of every message, counter, timer and cameo label, from the base game's archives, so a mod that ships a font of its own, as Mental Omega does with 43 changed glyph shapes, keeps the shapes of Yuri's Revenge. Off uses the first `GAME.FNT` the game finds, which is the mod's. Turn it off for a mod whose font has glyphs the original lacks, such as a translation into a language the original font does not cover; the glyph fallback below covers the characters the original font lacks. The font is read when the game starts, so a change applies at the next start. A mod forces the setting for every player with `[Display] OriginalGameFont=yes` or `no` in its `mod.ini`, as [the manual](../manual/content/formats/mod-ini.md) describes. The log line `Game font:` names the archive the font came from.

- Glyph fallback draws a character that `GAME.FNT` lacks from a font installed on the computer, so Chinese, Japanese, Korean, Cyrillic, Greek and accented text shows in messages, timers, counters and cameo labels instead of as question marks. Characters the game font has keep their original shape. The faces are Segoe UI, Microsoft YaHei, Yu Gothic and Malgun Gothic from the Windows fonts folder, the same ones the menus fall back on; a computer without one skips it, and a character no face has is a question mark. The font is set up when the game starts, so a change applies at the next start. A mod forces the setting for every player with `[Display] GlyphFallback=yes` or `no` in its `mod.ini`. The log lines `Game font: glyph fallback` and `Glyph fallback:` show the setting and the faces in use.
- Motion smoothing Off draws one picture for each game frame, as the original does; the other values draw extra pictures between frames to show movement smoothly. Gameplay is the same.
- Modern sound mix keeps a busy battle from distorting: a limiter turns the whole mix down where it would pass -1 dBFS, up to 48 sound effects play at once, and unit replies have 12 voices that effects cannot take. Classic mixes as before, with [`Channels=`](../manual/content/keys/channels--sounds.md) voices shared by effects and replies and the loudest peaks bent. Lower effects under speech turns the effects down by about 4 dB while EVA or a unit's reply speaks. A mod sets either for every player with `SoundMix=` or `DuckEffects=` in `[General]` of its sound file, and the page then greys the switch.
- A mod can name its own music archive with `[Archives] Theme=` in its `mod.ini`; the manual's [mod.ini page](../manual/content/formats/mod-ini.md) describes it.

## The registry

Each converted client setting is one table entry in `code/optionsettings.cpp`. From that entry the
engine reads and writes the `RA2MD.INI` key, builds its row on a settings page and greys the row.
The registry code is in `code/settingregistry.h`, and the page rows are in `code/ui/uisettingrows.h`.

Settings that are not converted stay in `OptionsClass::Load_Settings` and `Save_Settings`. The in-game interface
elements' own settings, such as `[HudTimers] OffsetX=`, are made from the HUD element table with the same `Setting`
rows ([INGAME_UI.md](INGAME_UI.md#hud-framework)); they are not entries of `Settings[]`. Settings
that affect simulation stay out of the registry: its load path is for presentation settings, and a
converted setting must keep its key, default and value format.

## Adding a setting

1. Add the member to `OptionsClass` in `code/options.h`.
2. Copy the nearest entry in `Settings[]` in `code/optionsettings.cpp` and edit it.

The fields are:

| Field | Meaning |
|---|---|
| `.Section`, `.Key` | The section and key in `RA2MD.INI`. |
| `.Flag` or `.Number` | The `bool` or `int` member that holds the value. Exactly one is set. |
| `.Default` | The value before the file is read. The constructor applies it, so `OptionsClass` needs no initializer. |
| `.Min`, `.Max` | The range a `.Number` is held to when read and on its slider. Equal values mean no range. |
| `.Names` | A table of file names for a `.Number`, saved as text. An unknown name reads as `.Default`. |
| `.Page`, `.Group`, `.Label`, `.Tip` | The settings page, the group heading, and the row's text. Without `.Label` the setting has no row. |
| `.Fold` | The name of a fold the group sits in. See [Folds and presets](#folds-and-presets). |
| `.Needs` | The key of another row on the same page. This row is greyed while that one is off or greyed. |
| `.Condition` | A reason for greying that is not a setting, such as `SettingCondition::MODERN_INTERFACE`. The page answers it. |
| `.NeedsRestart` | Adds "Applies at the next start." to the tip. |
| `.SwitchOn` | Shows a `.Names` setting as a switch: ticking it picks this value, unless the page opened on another non-off value. |
| `.Off` | The value a `.SwitchOn` switch gives when it is cleared, for a setting whose default is the switched-on value. |
| `.Unit` | The text after a slider's number, such as `%`. |
| `.ZeroText` | The text a slider shows in place of its number and unit at 0, such as `Auto`. |
| `.BeforeRenderer` | Also reads the key at startup before the renderer starts, for a setting the renderer needs at its start. |

The row kind comes from the entry: a `.Flag`, or a `.Names` setting with `.SwitchOn`, is a switch, and any other
`.Number` with a label is a slider. A declaration has no drop-down row; a preset choice is one (see below), and the `CHOICE` row kind (a drop-down over
`Items`) and a locked row with a `Note` are built by the skirmish lobby for a mod's game options (LOBBY_MODES.md).

A row whose `.Page` names a page in `Pages[]` appears on that page with no other change. A row on `graphics` appears on the Graphics page.

Add the key to the manual with `python manual/tools/manage.py scaffold key <Key>`. The catalog reads the table, so
the key is listed without any change to the manual tooling.

## Adding a page

A page made only of declared rows is one entry in `Pages[]` in `code/optionsettings.cpp`:

```cpp
constexpr SettingPage Pages[] = {
	{ .Id = PERFORMANCE, .Label = "Performance" },
};
```

`.Id` is the name the rows give in `.Page`, and `.Label` is the text of the page's tab and of its button in the
options menu. Then give each row `.Page` set to that id. The table order is the order of the tabs.

The page needs no screen code and no markup. In the modern menu style it is a tab of the Settings screen, after the
built-in tabs; in the classic style's options menu (`ui/mainopt.rml`) it is a button above Main Menu. Both open the
one generic page, `code/ui/screens/settingspage/` with `ui/settingspage.rml`, which shows:

- the page's rows under their group headings, from the shared row markup in `ui/setting-rows.rml`;
- the description panel, which shows the tip of the row the pointer or the focus is on;
- Reset to defaults, which puts back the defaults of the page on show; Back, which drops every change; and OK, which
  writes the changed rows of every declared page to `Options`. Nothing reaches `Options` before OK, and the settings
  are saved when the options close.

All declared pages share one presenter and one document. Each page keeps its pending values while the player moves
between tabs.

The classic style normally shows its own one-page options (`Classic_Options_Page` in `code/mainopt.cpp`) in place of
the options menu. Its More settings button opens the tabbed Settings screen, so every page, the declared ones too,
is reachable in both menu styles.

Some parts stay written by hand:

- The Interface page is its own screen (`code/ui/screens/hudsettings/`), like the Graphics page. Its `HudFramework`
  switch is the one row whose `.Page` is `interface`; its other controls are the generated rows of the HUD element
  settings, which `Hud_Setting_Rows` in `code/hudsettings.h` gives with labels, one set for each element that takes
  settings ([INGAME_UI.md](INGAME_UI.md#the-interface-page)). It has a tab of its own, after Graphics, with no entry in
  `Pages[]`.
- The Graphics page is its own screen (`code/ui/screens/display/`), and the rows on `graphics` are listed among its
  hand-written rows, below the preset choice and the Advanced fold. It is not in `Pages[]`.
- The built-in tabs (Game, Display, Graphics, Audio, Keyboard, Accessibility, Mods) keep their `UISettingsTab` values,
  their entries in `UI_Settings_Tab_Bar` (`code/ui/uisettingshost.cpp`, which puts Mods after the declared pages) and their presenters in `Build_Session`
  (`code/ui/uisettings.cpp`). The tab bar is built from that list: the menu style's frame holds an empty `#tabs`, and
  no tab button is written in markup.
- A tab number is held in a 32-bit mask, so at most 25 declared pages get a tab; a page past that is left out.
- The classic options menu sizes its panel by its button count in `ui/mainopt.rcss` (`.count-7` for one declared
  page). A second declared page needs a `.count-8` rule there; the modern style already has rules up to eight.

## Folds and presets

A page can fold groups of rows under a heading that opens and closes them. Give each row of those groups the same
`.Fold` text, such as `.Fold = ADVANCED`. The page shows the fold's groups together, at the place its first group
would be, under a button with the fold's name after a triangle, pointing right while they are hidden and down while they
show (`arrow-right.png` and `arrow-down.png`, by the button's `open` class).
A fold is closed each time the page opens, a hidden row cannot be tabbed to, and opening or closing a fold is not a
setting change: Reset to defaults leaves the fold as it is, and Back and OK ignore it.

A preset choice is a drop-down at the top of a page that sets several rows at once. It is declared in `Presets[]` in
`code/optionsettings.cpp` as a `SettingPresetChoice`: the page, a key, the group heading, the label and tip, and a list
of `SettingPreset`, each a label and the value it gives each of its rows. A preset names a declared row by its key. It
can also name a row the page draws by hand, by a key the page answers through `UISettingOutsideRows`
(`UI_Setting_Rows_Set_Outside`): the page reads and sets that row's pending value, and a key no row answers reads as
not held. The choice is never stored and has no key in `RA2MD.INI`. The page reads it from the rows on every change: it shows the first preset whose values every named row
holds, and "Custom" when none is. A settings file therefore reads as the right preset whatever build wrote it, and
changing any covered row by hand switches the choice to Custom. Choosing Custom changes nothing. Choosing a preset
sets its rows on the page like a hand change, so they reach `Options` on OK through the usual apply path, and Cancel
drops them. The choice greys with the condition the declaration names.

The Graphics page has one preset choice, Preset under the heading Graphics quality. Its presets name the **Modern
in-game interface** switch of the Interface group (`InterfaceStyle`, the key `ModernInterface` in the declaration) and
rows of the Advanced fold. The third preset's name is its label in `Graphics_Presets`, so one edit renames it.

| Row | Classic | Enhanced | Smooth |
|---|---|---|---|
| Modern in-game interface (`InterfaceStyle`) | off | on | on |
| Draw with the graphics card (`GpuRender`) | off | on | on |
| Draw vehicles and aircraft in 3D (`GpuVoxels`) | off | off | on |
| Smooth turning (`GpuVoxelSmooth`) | off | off | on |
| Smooth movement when zoomed in (`GpuVoxelSubpixel`) | off | off | on |
| Vehicle sharpness (`GpuVoxelScale`) | not set | not set | 4x |

Enhanced is the default of every row it names, so a settings file with none of these keys reads as Enhanced. Classic
uses the classic sidebar and draws with the processor, as Yuri's Revenge does. Enhanced adds the modern interface and drawing with the
graphics card, which leave the picture as it was. Smooth also draws vehicles and aircraft from their 3D models, turning
and moving smoothly, at four times the map's pixels. A row a preset does not name, such as the sharpness slider under
Classic and Enhanced, **Steady vehicle placement**, **Darker overlapping shadows**, the sidebar rows and opacity, the UI
font and the scaling filter, keeps its value and does not change the reading. None of the rows changes the game's
state, so every preset plays the same game and is allowed in multiplayer. A preset sets no renderer. The choice is not
greyed in the classic interface, since Enhanced and Smooth turn the modern interface back on.

## What the table order decides

A save writes each entry in table order, and `INIClass` moves a key it writes to the end of its section. The table
order is therefore the order of those keys in a saved file, and keys the table does not declare stay above them. To
keep a saved file's key order, add a converted key at the place its old `Put_` call had.

A page shows its rows grouped: each group under its `.Group` heading, in the order the table first names the group. A preset choice comes first, and the groups of a fold follow its button at the place its first group would be.
The row markup is one `data-for` block in the template `ui/setting-rows.rml`, which `ui/graphics.rml` and `ui/settingspage.rml` both insert; it needs no edit for a new row.

## Reading and greying

A key the file does not hold keeps the member's value. Unknown keys and sections in a settings
file are never touched: a save only rewrites declared keys.

`UI_Setting_Row_Execute` ignores an intent for a greyed row, the same check the row's markup shows. On the Graphics page, `Set_Declared_Settings`
writes every row back when any value changed, then calls `Apply_HDR_Highlights`.

## Converted settings

Under `[Video]`: `GpuRender`, `GpuVoxels`, `GpuVoxelSmooth`, `GpuVoxelSubpixel`, `GpuVoxelScale`, `GpuVoxelLayerDepth`, `GpuVoxelCloak`, `GpuVoxelCull`, `GpuVoxelVisibleSets`, `GpuBlitGrouping`, `GpuVoxelBatching`, `GpuKeptFrames`, `GpuKeptDraws`, `RenderItems`, `SteadyVoxelPlacement`, `ShadowStacking`, `StockArtFixes`, `RenderThread`, `FastestGpu`, `PerfOverlay`, `ZoomOutView`, `ShowFPS` and `ShowFrameGraph`. Under `[Options]`: `ParallelPaths`, `PathThreads`, `ClassicGameSpeeds`, `AirstrikeRechargeCue`, `OriginalGameFont`, `GlyphFallback`, `BlockedPlacementCross`, `HudFramework`, `HudSeparateParts`, `PanelArt`, `HudScale`, `SidebarRows` and `SidebarOpacity`. Under `[Audio]`: `SoundMix` and `DuckEffects`. The preset choice `GraphicsQuality` is declared too, with no key.

- `GpuVoxelLayerDepth`, `GpuVoxelCloak`, `GpuVoxelCull`, `GpuVoxelVisibleSets`, `GpuBlitGrouping`, `GpuVoxelBatching`, `GpuKeptFrames`, `GpuKeptDraws`, `RenderItems`, `StockArtFixes` and `ClassicGameSpeeds` have no row. The game controls dialog shows the `ClassicGameSpeeds` switch beside the speed slider, and it changes only the frame length of a solo game. `StockArtFixes` is read from the settings file only, at the next start.
- `RenderThread` and `FastestGpu` are rows of the Performance page, as are the path search keys `ParallelPaths` and `PathThreads`.
- `ZoomOutView` is the Zoom out to a 4K view switch on the Graphics page. A value the file holds that is not `Original` or `4K` reads as `Original`. [PERFORMANCE.md](PERFORMANCE.md#zoom-changes) describes the zoom limit.
- `ShowSidebarCounters` and `SupportPowersTab` are written by hand in `OptionsClass::Load_Settings`, and their rows are in the game controls dialog (`ui/gamectrl.rml`). The classic menu style's options page (`ui/classicopt.rml`) has the counters row too, and no support powers row because the classic sidebar has no fifth tab.

- `HudFramework`, `HudSeparateParts`, `PanelArt` and `HudScale` (the HUD size, 50 to 200 percent) are rows on the Interface page; the others need `HudFramework`. The page shows `HudScale` as the HUD size buttons. `SidebarRows`, `SidebarOpacity`, `ShowFPS` and `ShowFrameGraph` have no row here, since the Display page shows them with its own.

`.Names` and `.Number` cover the rest of `[Video]` and `[Options]` once each is moved beside the code that uses it.
