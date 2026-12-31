# Modern interface

This page describes the modern in-game interface: the map fills the screen, and the controls sit in
compact framed panels over it, in the style of OpenRA. The classic Yuri's Revenge sidebar stays
available as an option. The classic menus are hidden until we rework them. [Settings](SETTINGS.md)
lists the options.

## Layout

At 1920x1080:

- The map fills the whole screen. There is no sidebar column and no strip kept for the command
  bar; panels draw over the map, and the map scrolls under them. The view stops at the map's
  edges, so the panel covers the map's top-right corner when we scroll fully right. A view that passed the edge would show a black strip below the panel.
- The build panel sits in the top-right corner, 250 pixels wide, framed in the side's colour
  (blue for the Allies, red for the Soviets, purple for Yuri). From the top:
  - a row of buttons: place beacon, sell, power down (only when the rules set `TogglePowerAllowed=yes`) and repair, then the Players and options buttons. Place
    beacon toggles beacon placement, as the `PlaceBeacon` command does; in a single-player or
    skirmish game it does nothing, as in gamemd. Power down toggles power-down mode, as the
    `TogglePower` command does. The Players button opens the [Players window](#players-window); with
    `TogglePowerAllowed=yes` the power button has its place;
  - the radar, whose map picture fills its box as far as the map's shape allows;
  - the credits on the left and the power used and the power made on the right, each after a small
    symbol: a gold dollar sign, and a green lightning bolt that turns red and breaks in two when the
    base uses more power than it makes;
  - the build area: the power bar on the left edge, the category tabs in a column beside it, and
    the cameos of the chosen tab in a grid of three columns. Each cameo carries its name and, while
    it builds, the countdown shading. The grid has the number of rows that `[Options] SidebarRows` sets (default 4, at least 1),
    cut to what the screen allows, with the scroll buttons under it. The panel grows and shrinks
    with the grid.
- The command bar is a slim framed strip in the bottom-left corner, holding the [AdvancedCommandBar]
  buttons as icons in the same style as the panel's buttons. It is only as wide as the buttons the
  list names, and it has no end cap, so it cannot be closed. A button's tooltip, its `Tip:` label
  from the string table as in Yuri's Revenge, shows just above the bar.
- Superweapon timers and the mission timer stack in the bottom-left corner, above the command
  bar, one line each in the colour of the player it belongs to.
- Messages (chat, EVA and trigger text) stand at the top left of the map. A line stops at the
  panel's left edge and wraps there, so no text prints under the panel. The superweapon column's
  hover label prints on a row below the messages, and below the ShowFPS counts, when beside its
  cameo it would overlap them.
- Tooltips for the build panel show on the map to the panel's left, level with the pointer,
  in a frame of the side's colour. A cameo's tooltip has the name, the price, a structure's power, the build
  time and, for a dark cameo, what it waits for (`Cameo_Block` in `sidebar.cpp`, which the drawing uses too).
  The time is `TechnoTypeClass::Time_To_Build_For` through `FactoryClass::Frames_For_Time`, the functions production uses.

A tab with nothing to build is shown dimmed, as in Yuri's Revenge, and a tab whose cameo has
finished building flashes. Each tab has a tooltip from the string table (`Tip:Tab1` to `Tip:Tab5`).
With the support powers tab on, the five tabs close their gaps from 4 to 2 pixels at 3 rows; at 1 or
2 rows they stand in a row above the grid.

A cameo's queued unit count prints light on a dark plate over the clock shading, so it reads on any
cameo. The classic interface prints it plain, as Yuri's Revenge does.

The column holds a fifth tab, icon code `T4` (a lightning bolt in a ring), for superweapons and
support powers. It is on unless the player turns off the `SupportPowersTab` option or a mod forces
it off (`[Sidebar] SupportPowersTab=` in UIMD.INI, the rules or a map). With it off, or in the
classic interface, which has no room for a fifth button, the superweapons stay on the defense tab.
A `ui` folder without `T4` shows the power button's icon on it.

## How it is built

The engine draws the screen in two layers. The tactical map is drawn into the composite
surface, and while the map is zoomed the presenter draws the map underneath the composite at the
window's own resolution, with the map's part of the composite keyed out. The modern interface uses
the same arrangement whether or not the map is zoomed:

1. View size. With the modern interface on, the tactical view is the whole screen
   (`Set_View_Dimensions` with the full visible rectangle), and the surfaces are allocated for it.
   The sidebar surface becomes the build panel's own surface, sized to the panel.
2. Drawing. `SidebarClass::Draw_It`, `RadarClass`, `PowerClass` and `TabClass` keep drawing into
   the sidebar surface, laid out for the panel instead of the classic column. After the map's
   foreground pass, `GScreenClass::Render` copies the panel onto the composite at its place in the
   top-right corner, so it sits over the map in both layers. The command bar and the superweapon
   timers draw straight onto the composite after the map. The classic `Blit_Sidebar` copy to the
   visible surface is skipped.
3. Frames. With `PanelArt=Classic` they are cut from the sidebar shapes instead ([Classic panel art](#classic-panel-art)).
   Otherwise the panel frames are drawn by code (filled boxes, borders and corner cuts in the
   side's colours from a small table), not from SIDEGDI shapes, so they fit any panel size. The
   cameos, power pips and radar keep the game's own art. The tab, button and scroll icons are
   PNG sheets in the `ui` folder, one set per side, named `HUD` plus the side letter (`A`, `S`
   or `Y`) and the icon's code, such as `HUDSPW.png` for the Soviet power-down button. The command
   bar's codes are `C1` to `C3` for the teams, then `TS`, `DP`, `AM`, `GD`, `BC`, `ST`, `PL` and `CH`
   in [AdvancedCommandBar] order; the beacon shares the panel's sheet. Each sheet
   holds three square frames: normal, pressed and disabled ([Icon sheets](#icon-sheets)).
   `tools/hudicons/make_hud_icons.py` draws the current set. A panel button whose sheet is missing
   keeps Yuri's Revenge's art; the command bar keeps Yuri's Revenge's art for every button unless
   each listed button has a sheet.
4. Input. The panel and the command bar are hit-tested before the map: a click inside a panel's
   rectangle goes to the panel's buttons and never reaches the map, and the mouse over a panel shows
   the normal arrow. Edge scrolling stays at the screen edges.
5. Layout. The HUD layout computes every panel rectangle from the screen size, and everything
   else reads those rectangles, so a resize or a change of side only reruns it (see "HUD framework").

## Option

`[Options] InterfaceStyle=Modern|Classic` in the user settings. The default is Modern. The
settings screen has a matching switch. A change from the main menu applies when the settings
close; one made in a game applies on the way back to the main menu.

## Keys window

`code/ui/screens/keys` lists the commands that have a key, by group, from the Keys button of the pause menu, in every kind of
game and both menu styles. `UI_Keys_Rows` takes its rows from the state of the Keyboard page's presenter, so the groups, the
order and the keys in force are that page's. The window changes nothing. The script `keys-window` opens it.

## Players window

`code/ui/screens/players` lists the houses of a skirmish or network match: the colour and its name, the player's name (a
computer player has the name of its AI), the country, the relation to the local player, and whether the player is playing, defeated, gone or an
observer. It opens from three places:

- the build panel's button between the wrench and the gear (`DiplomacyButton`, icon code `PR`). A mod with
  `TogglePowerAllowed=yes` has its power button in that place, so there the pause menu is the way in;
- the Players button of the pause menu, which in a skirmish stands where a mission has Restate Briefing;
- the classic sidebar's Diplomacy button. In a campaign, and in a classic-style Cooperative match against other machines, that
  button opens the briefing, as Yuri's Revenge does.

The window reads the game (`UIPlayersEngineServiceClass`) and changes nothing in it. Its alliance button calls `Queue_Alliance`
(`code/queue.h`), which the alliance key calls too, so the change travels as an `ALLY` event and every machine makes it on one
frame. The window stays open and up to date while a network match goes on under it.

It shows only what the player can know:

- an enemy computer's country reads "Unknown" when the lobby left it to chance, and after a saved game is loaded, since the
  save does not keep the lobby's choice;
- an alliance offer shows when a person makes it, since the game announces those. A computer's one-sided alliance does not;
- an observer reads team numbers in place of relations, and sees everything.

The colour's name is the one the lobby gives it, in every player colour view, so players can use it when they talk to each
other. The square beside it has the colour this machine draws the house in.

## Briefing window

`code/ui/screens/briefing` shows a mission's briefing in the modern menu style: from Restate Briefing, from the classic
sidebar's briefing button, and before a mission that opens with its written briefing (Red Alert 2's). `Show_Text` in
`code/restate.cpp` picks between it and the paged screen of the classic style (`code/ui/screens/restate`). Restate Briefing
leaves the mission on the screen behind the window and Back leads to the pause menu again; before a mission the button reads
Start.

`UI_Briefing_Rows` splits the text into lines. A line that starts with "Objective", or with a number and a mark ("1.", "1)",
"1:"), gets the objective's box, with the mark set apart in bold; no other line is taken for one. Text with Chinese or
Japanese letters may break anywhere, since it has no spaces to break at. The window is as tall as its text needs up to a
limit, and the text scrolls beyond it (a `scroll` list, so the keys work as in the Keys window). `mission-briefing-window.txt`
checks it.

## Mission score

`code/ui/screens/missionscore` is the score of a won campaign mission in the modern menu style. `ScoreClass::Presentation`
(`code/score.cpp`) collects the figures, plays the side's score theme and draws the side's blurred art behind the window, then
`UI_Mission_Score_Dialog` shows it and returns the choice: Continue, Replay Mission or Main Menu. `Do_Win` (`code/scenario.cpp`)
acts on it. The emblem animation is the side's `CampaignScore.Animation` shape with its dark blue background left out
(`ScoreStageClass::Keyed_Picture`), and it steps every tenth of a second as in Yuri's Revenge.

Enter continues. Escape does nothing, as on the original screen, so a player who skips the win movie with it still sees the
score. The classic menu style keeps the drawn screen of the interface style, and the modern style falls back to its
three panels if the window cannot open.

## Loading notice

With the modern menus, a long load shows the loading notice: the wait box at the centre of the
screen, with a line of text naming the part of the load under way and a bar below it whose filled
length shows how far the load has come, against an outlined track. At start-up it stands on the
menu backdrop. During a scenario load it stands over the loading picture, and the screen shows one
bar only: where the picture draws its own bar along the bottom, the notice is a short line with no
bar, and where nothing draws one (the Red Alert 2 mission picture of a single-player game, which
prints only lines of text) the notice has the bar. It never covers the art: under the three
portraits of a campaign picture, a one-line caption in the strip below the map preview on a
match's picture (skirmish, LAN, online), and at the foot of the window under a Red Alert 2
picture. With the classic menus nothing is shown, and the loading screens keep only their own
bars.

Start-up, scenario loading (missions, skirmish and network games) and saved game loading use it.
Other code uses `code/loadprogress.h`:

- `Load_Progress_Begin(text, backdrop, kind)` (`kind` is `LoadNoticeKind`, the picture under the notice) and `Load_Progress_End()` show and hide the notice, or
  `LoadProgressScopeClass` does both for its lifetime. Pairs nest: the outermost pair shows and
  hides the notice, and an inner pair shares it, so a saved game loaded from a dialog that already
  shows the notice keeps one box. The notice leaves the screen under it in view; with `backdrop`
  set, as at start-up, the menu backdrop is drawn behind it instead.
- `Load_Progress_Step(text, fraction)` names the part that starts now and moves the bar to
  `fraction`, from 0 to 1. It does nothing while no notice is shown. It redraws the notice and
  presents it once; it runs no game logic and handles no window messages, so it is cheap enough to
  call between any two parts of a load.
- `LoadProgressMuteClass` leaves the notice as it stands for its lifetime, for a load nested in
  another whose steps would mislead, such as the menu battle loading under the start-up notice.

Set each step's fraction to the share of the load's time that the steps before it take for a large
mod, so the bar moves at an even pace. The autotest command `loadsteps` logs each step and can save
a picture of each ([AUTOTEST.md](AUTOTEST.md)).

## Document-drawn HUD (trial)

`[Options] HudFramework=yes` draws the superweapon and mission timers, the messages, the replay label, the ShowFPS counts,
the modern command bar and the modern build panel from RmlUi documents in `ui/`, shows the classic sidebar, the classic command strip and the classic credits through documents, and
places the frame graph and the performance overlay by their element settings. The default `no` loads no document and draws as before. The switch is on the Interface page
of the settings ([below](#the-interface-page)), and a change takes effect on the next interface pass.

| Element | Kind | Document | What shows |
|---|---|---|---|
| `timers` | document | `hudtimers.rml` | The lines of `Tactical::Super_Timer_Lines`, which both drawing paths read, in the owner's colors. |
| `messages` | document | `hudmessages.rml` | The lines of `MessageListClass::Display_Lines`: the chat line being typed first, then the messages, each in its owner's color. |
| `replay-label` | document | `hudreplay.rml` | The text of `Replay_Label_Text`, centred at the top of the map. It is up only while a replay plays. |
| `perf-overlay` | game | none | The Dear ImGui overlay, still drawn by the game, in the box the layout gives it. |
| `fps` | document | `hudfps.rml` | The two texts of `Hud_Frame_Rate_Lines`, which the code-drawn counts print too. It is up only while `ShowFPS` is on. |
| `frame-graph` | game | none | The graph of `Draw_Frame_Graph`, still drawn on the frame, in the box the layout gives it under the counts. |
| `command-bar` | document | `hudcommandbar.rml` | The buttons of the [AdvancedCommandBar] list in the modern interface. |
| `command-bar` (classic) | document | `hudcommandstrip.rml` | The classic command strip as the game draws it on a surface of its own ([below](#the-classic-command-strip)). |
| `build-panel` | document | `hudpanel.rml` | The modern build panel: its frame, background, buttons, readouts, tabs and scroll buttons, with the radar, the power bar and the cameo grid as the game draws them. |
| `sidebar` | game | `hudsidebar.rml` | The classic sidebar as the game draws it on the sidebar surface ([below](#the-classic-sidebar)), without the credits' rows. |
| `credits` (classic) | document | `hudcredits.rml` | The classic credits readout as the game draws it on a surface of its own ([below](#the-classic-credits)). |

The messages, the timers, the replay label and the counts share `UIHudLinesClass` (`code/ui/hud/uihudlines.h`) and `ui/hudlines.rcss`: a subclass gives its
lines, and the base class places them at the element's anchor, held to the edges its rules hold it to. A list held by its bottom
edge grows upward and one held by its right edge has right-aligned text, and one held by the centre of its box has centred text. In the modern style each document keeps a dark plate behind each line: one layer of plates and a second layer of text over it,
so that a plate never covers the line above it. In the classic style `ui/hud.rcss` draws the lines as the old code does: the
plate layer is the glyphs again in black, one pixel right and below (a document marked `boxed`, the messages, has a solid black
box as wide as the text instead), and the text colour is the scheme's colour as the frame's 565 pixel holds it (`Hud_Frame_Color`). With the framework on the counts are at the layout's `fps` rectangle, at the same place as the code-drawn
counts, and their text starts where the old text does.

### Text size and font

All HUD documents size and name their text by one rule.

- Size. Text is as high as the old drawing's text at the same screen size: the game font's line height
  (`UI_Hud_Text_Height` of the print style the old drawing uses, 16 frame pixels for the game's font), times the frame's scale
  (the interface scale, Auto included), times the element's own Scale setting. The code sets `font-size` on the document's text
  container to that height, and the document sets its line height to it, so a glyph box stands where the old glyph box did.
  The step from one line to the next is the old drawing's (16 for the timers, 10 for the counts, the font's own for the tooltip).
  A tooltip's box is the box `CCToolTip::Update` measured with the game font, and its lines are the lines that function
  wrapped, so a long text breaks where the old tooltip broke it.
- Font. `ui/hud.rcss` names the font once, by the class the host gives each document. In the classic interface style the
  class is `hud-classic` and the font is `hud-game`: the game's own bitmap font (`GAME.FNT`), loaded as a raster family by
  `UI_Game_Font_Strike` (`code/ui/rml/rmlfontgame.h`), so that the glyphs are those of the old drawing, drawn at the frame's
  scale. In the modern interface style the class is `hud-modern`: the shipped interface face (`hud-sans`, Arimo) in its bold
  weight, at 0.8 of the box height and a hair lower, so that its capitals stand as tall as the game font's (nine pixels at scale 1)
  and on the same baseline. The face is wider than the bitmap font, which matters only where a box is measured with the bitmap font,
  as the tooltip's is: there the text takes the semi-bold weight at 0.73 of the box height, a little smaller than the other
  texts, and stays inside the box. If the game has no such font file, the modern face is used in both styles.
- Readouts. The credits and the power numbers of the modern build panel follow the modern menus instead of the bitmap
  font: the same face at the menus' text size, 14 frame pixels ([UI_CONSISTENCY.md](UI_CONSISTENCY.md#tokens)), in the
  semi-bold weight (`.readout` in `ui/hudpanel.rcss`). Every digit of the face has one width, and the number starts at a
  fixed place 20 frame pixels from the well's left edge, right of its symbol, so no digit moves while the credits count.

The scripts `hud-text-size` and the `hudtexts` step log each text's glyph height in window pixels (`font`), so a change of the
rule shows in the logs. The `hudfont` step logs the family, weight and size of the readouts and where their text starts
(`hud-look-720`, `hud-look-1080`, `hud-look-2160`). At 1280x720 and 1920x1080 the counts and timers log `font 16` in the classic style and `font 12` in the
modern style; at 3840x2160 with the interface scale at Auto the scale is 1.875 and they log 30 and 24.

The message list keeps its own logic. `MessageListClass` still wraps a line at the width of the map view, expires it after its
timeout, drops the oldest line at six, and takes the keyboard for the chat line, so the document shows the same lines in the same
order at the same 14 pixel spacing as the list draws without it. In the modern style each line has a dark plate, which is nearly
solid for a color with a contrast below 3 on the see-through plate over snow (`UI_Hud_Line`),
and a line's owner is told by its color and by the name that begins it, as before. The list holds no caret in a chat line; a line that has
one shows it after the text. A message does not fade. Both interface styles show the document. The autotest steps `message`,
`messageedit` and `messagelines` put lines on the list and log it, so the scripts `hud-messages-off` and `hud-messages-on`
compare the list with the framework off and on and, with it on, the texts and boxes of the document.

The replay label's box is 400 frame pixels wide, centred on the map, 6 pixels below its top; its text is centred in it, and the
document is up only while a replay plays. The performance overlay's box is the part of the map the overlay may cover: it
starts 6 pixels from the map's top left, and ends 6 pixels short of the build panel (the sidebar in the classic style) and of the
bottom. The overlay's window is still at most that large and starts at its top left; a command bar that stands there lowers the bottom. Its
settings move the box, scale the overlay's font and everything sized from it, fade it, and hide it. With `HudFramework=no`
the label and the overlay stand at those default places, as before.

The frame graph's box follows the element's settings. A scale of 200 percent draws columns two pixels wide and twice as high.
Below 100 percent opacity the black plate is left out, so the map shows through, and the columns are that share of white; the
frame holds a key colour where the map shows, so the graph cannot blend with what it covers. The "40 ms" label keeps its size
and stands right of the box. A graph with `Visible=no` is not drawn. With `HudFramework=no` the graph stands at 4,26 and
ignores its settings.

The command bar document is up in the modern interface when the bar has an icon sheet for every button it lists. Otherwise
the game draws the old command bar.
The buttons are the same list, with the same icons: each button shows the normal, pressed or disabled frame of its
`HUD<side><code>.png` sheet, hue-turned to the side's colour as the gadget's sheet is. A button under the pointer shows
the thin ring of the build panel's buttons; a pressed or disabled button shows its own frame instead of the ring, and the
frames differ in shape and brightness, not in colour alone. The buttons' places come from `TabClass::Command_Bar_Buttons`, so the
game's tooltips (the `Tip:` labels, above the bar by the element's tooltip rule) and the autotest step `commandbutton` find the
same rectangles as the document. A click reaches the document, not the map or a gadget: the bar's element takes clicks in the
table, so `Point_Over_Map` is false over it, and the shell gives the document the mouse where one of its elements is under the pointer. The document
queues a `command` intent with the button's number, and the host runs `TabClass::Press_Command_Button` at the next interface
pass, which is the call the gadget's click makes. A disabled button does nothing.

### The build panel document

With the framework on, the build panel document stands where the layout puts the `build-panel` element and follows its settings
(below). The game keeps drawing the whole panel on the sidebar surface as before, and its gadgets keep their places; only what
the screen shows changes.

- Drawn by the document: the frame in the side's colours, the background at the `SidebarOpacity` percent, the strip behind
  the top row of buttons, the radar's frame, the wells of the readouts and of the power bar, the column behind the tabs, the
  slots of the cameo grid, the top row of buttons (place beacon, sell, power down when the rules set `TogglePowerAllowed=yes`,
  repair, players in a match, options), the credits and the power readout, the tabs and the shown strip's scroll buttons
  ([The look of the panels](#the-look-of-the-panels)). The buttons, tabs and scroll buttons show the normal, pressed or disabled
  frame of their sheets ([Icon sheets](#icon-sheets)): a mode button whose mode is on shows its pressed frame, and a button
  under the pointer is lighter inside a thin ring, on the normal frame only. The shown tab shows its pressed frame inside a
  thin outline in the lightened side colour; a tab that holds a finished item blinks a white outline two frame pixels wide at
  the game's rate; a tab with nothing to build shows its disabled frame. A scroll button of a strip with nothing further to
  scroll to shows its disabled frame; its gadget still takes the click and does nothing.
- Readouts: the credits show the count the game shows (`CreditClass::Current`), so they count up and down at the game's own
  pace, and the document changes only when the number does. The power readout shows the power used and the power made. Both
  numbers are the same size and start at the same distance from their symbol ([Text size and font](#text-size-and-font)). While the base uses more power than it makes, the lightning bolt is in two pieces and red, and the
  numbers are red, so the shortage shows by shape as well as colour. The symbols are the pictures `ui/hudglyph-*-large.png`,
  resized to their size on the screen as the icons are. The readouts also carry the status cues ([below](#status-cues)).
- Drawn by the game: the radar, the power bar's pips and the cameos (pictures, names, countdown shading, queue counts, hold
  and ready text) stay the game's own drawing. After each frame's drawing the document copies each of these three parts whose
  pixels changed and shows it in a `<surface>` element. The power bar and the cameo grid are parts of the sidebar surface at
  its own resolution, stretched over their boxes ([What a changed picture costs](#what-a-changed-picture-costs)); the radar is
  drawn at the size of its box in window pixels ([below](#the-radar-at-screen-resolution)). The
  overlay samples them as the presenter samples the frame: with point sampling, unless the frame's scaling mode is the smooth
  (linear) one. At a whole `InterfaceScale` and a panel scale of 100 percent the cameos are as sharp as with the framework off;
  at a fractional panel scale such as 150 percent, the pixel art scaling filter keeps them even ([HUD size](#hud-size)); the nearest filter leaves pixels of uneven size. The
  pictures of the power bar and the cameo grid leave out the pixels the game drew in the background colour, the well colour
  and the well's line colour, since the document draws the wells and slots under them; a cameo pixel of exactly one of those
  three colours shows the slot behind it. The radar is opaque, as with the framework off.
- Clicks: a click on a button, a tab or a scroll button reaches the document, which queues a `press` intent with the gadget's
  id. The game's next input takes it as that gadget's click (`Hud_Press_Button` in `code/hud.h`), so the sidebar's own code runs
  it, with the same sounds and events; a disabled gadget ignores it. The rest of the panel takes no pointer in the document, so
  clicks on the cameo grid and the radar, right clicks included, reach their gadgets as before, and the mouse wheel, the hover
  cursor and the keys work as before.
- Scale: the gadgets stay at their natural size at the panel's moved place. `Hud_Panel_Input_Point` turns a point the shown
  panel covers into the point of the laid-out panel under it, for the gadget list, the radar, the button hover and the tooltip
  search; a point of the laid-out panel that the screen does not show becomes one no gadget holds. Tooltips stand left of the
  shown panel.

The panel takes the cameo rows the screen height allows at its natural size, so a panel moved down or scaled up can run past the
bottom of the screen. With `Visible=no` nothing of the panel is drawn and no part of it takes a click: the map takes clicks
where it stood, and the tab and command keys still work. With the framework off, the old drawing stands at its default place
and ignores the settings.

### The look of the panels

The build panel, the command bar and the modern tooltip share one chrome, which the rules of `ui/hud.rcss` (`.chrome`) draw from
the colours the game gives. Every state below differs in brightness or shape, not in colour alone.

The frame is the "Bracket" frame of the modern menus ([UI_CONSISTENCY.md](UI_CONSISTENCY.md#the-bracket-theme)): a cut-corner outline, with the
top right and bottom left corners taken off, with a clear middle. It is a nine-slice sprite of `ui/pframes.png` (`hud-line`), drawn by
`tools/uitheme/make_frames.py`, so it comes from no game file and stays sharp at every size.

| Layer, from the outside in | What shows |
|---|---|
| Fill | A sprite of the frame's shape (`hud-fill`) that the model colours with the panel's background colour at the Sidebar opacity percent, so the setting works and the fill stays inside the cut corners. |
| Frame | The `hud-line` sprite coloured with the side's colour: a two pixel line, a dark gap and an inner line, with the corners cut. It reaches one frame pixel beyond the panel's box. |
| Trim | Empty in the shipped look. A look gives it a sprite that keeps its own colours. |

The side's colour and the background colour come from the game as before (`hud.ini` `[Colors]`, or a side's own interface colour), and
`data-style-image-color` on the layers of `hudpanel.rml` and `hudcommandbar.rml` gives them to the sprites. The tooltip's frame
is a plain border in the side's colour.

**Sidebar opacity.** The setting is a percent from 0 to 100 and starts at 40, so the map shows through most of the panel. A mod forces the
value for every player with `SidebarOpacity=` in the `[Display]` section of its `mod.ini` (`Sidebar_Opacity_Forced`, `Sidebar_Opacity_In_Force`
in `hud.h`); 100 gives a solid panel and 0 a clear one. The Graphics page then shows the mod's value on a greyed slider. The game's own code
reads the value in force, never `Options.SidebarOpacity`, so every drawing of the panel agrees. The fill of the two readout wells and of
the power bar's well never goes below 70 percent, so the numbers keep their contrast over a clear panel. The figures also have a black
outline, which the panel drawn by code gets from `Outline_Hud_Readout`.

**The look.** What stands inside the panel is the look, `ui/hudlook.rcss` with its sprites in `ui/hudframes.png`. Both documents read it
after `hud.rcss` and their own sheet. `tools/uitheme/make_hud_look.py` writes both files, and the shipped look is its `bracket`:

| Part | What shows |
|---|---|
| Top row | The buttons on the panel itself, over a faint light line from margin to margin. |
| Radar | A line in the side's colour two frame pixels outside the picture, black between them. |
| Readouts | A chip with the frame's cut corners: the well colour inside a one pixel line in the side's colour. |
| Power bar | A plain well: the well colour inside the well's line colour. |
| Tabs | The tab icons on the panel itself. |
| Cameo slot with a cameo | A near-black line round the picture. |
| Empty cameo slot | A faint dark fill with a short mark at each corner, so the slots the shown tab does not fill read as places for cameos without drawing the eye. |

The layers a look styles:

| Element | Layers | Colour the model gives |
|---|---|---|
| `.chrome` (each frame of the panel, and the command bar) | `.chrome-fill`, `.chrome-edge`, `.chrome-trim` | Background at the Sidebar opacity, side's colour, none |
| `.well` (each readout) and `#power-well` | `.well-fill`, `.well-edge`, `.well-accent`, `.well-trim` | Well colour, well's line colour, side's colour, none |
| `#header`, `#rail` (`.strip`) | The element itself | None |
| `.cell`, `.cell.empty` | The element and `.cell-socket` | None |
| `#bezel` | The element and four `.bracket` corners | Side's colour, lightened side's colour |

The generator holds two more looks for comparison, which the game does not ship. `python tools/uitheme/make_hud_look.py --look plate --out <folder>`
writes a look into a folder as a mod, with its icon sheets, and `-MOD=<folder>` shows it:

| Look | What differs |
|---|---|
| `plate` | One thin line round the panel. The top row, the tabs and the readouts stand on dark plates with the frame's cut corners, each readout with a bar in the side's colour at its left, and the tabs are dark tiles with bright symbols. |
| `steel` | The panel stands in a band of brushed steel, after the rims of the buttons, with a line in the side's colour inside it. The readouts and the radar are sunk and the cameo slots raised, each by a one pixel bevel. |

A button's three frames are a glossy tile in the side's colour inside a steel rim with a recessed symbol (normal), the same tile lit
and one pixel lower (pressed, a mode that is on, the shown tab) and a dark tile in the side's hue without the gloss, whose symbol is a
dim shade of the hue (disabled). The tabs use the same tiles as the buttons.

The chrome's lengths are in em, and the document sets the font size of each chrome box to its unit: one pixel of the game's
frame at the part's scale, in whole window pixels (`UI_Hud_Unit`). A half rounds down, so the unit is 1 pixel at 1920x1080 at a
HUD size of 100, 125 and 150 percent and 2 pixels at 3840x2160 with the interface scale at Auto, and the lines stay sharp at
every size. The look's nine-slices give their edges in em too.

The script `hud-design-shots` takes pictures of the panel, the command bar and a tooltip for a look at the design: the radar under
the shroud and revealed, a button under the pointer, a flashing tab, a mode that is on and a base short of power. Run it for each
side at 1920x1080 and 3840x2160, with `HudScale` 100 and 150 and with `PanelArt=Classic`. The script `hud-panel-cells` logs the
classes of the cameo slots, the tabs and the scroll buttons, and the `hud-look` scripts log the readouts' font, the frames and the
layout at three screen sizes.

### Icon sheets

Each icon of the panel and the command bar has three files in `ui`, drawn by `tools/hudicons/make_hud_icons.py`:

| File | Size of a frame | Used by |
|---|---|---|
| `HUD<side><code>.png` | 28 pixels, 24 for the scroll arrows | The gadgets of the code-drawn panel and command bar (`HudFramework=no`), whose size is the frame's. |
| `HUD<side><code>-large.png` | Three times that | The documents. |
| `HUD<side><code>-classic-large.png` | Three times that | The documents with the classic panel art: the same glossy tile, after Yuri's Revenge's buttons, with a grey disabled frame. |

The generator's `--style` and `--tabs` options draw the modern sheets in another style (`gloss`, the shipped one, `glass` or `flat`), and
`--out` writes them into another folder.

A document shows a sheet resized to the button's height in window pixels, so a pixel of the picture is a pixel of the window
at every HUD size and interface scale. It asks for the sheet by a name with the height in it, such as `HUDSPW~H42.png`, and the
picture loader (`UI_Load_Image`) makes it: each pixel is the average of the pixels of the larger sheet it covers
(`Hud_Art_Resized`). The loader reads `<name>-large.png` when that file stands in the folder the plain `<name>.png` was found
in, or when there is no plain file, and the plain file otherwise.

- A mod that ships only `HUDSPW.png` therefore sees its own sheet in the documents, resized from 28 pixels.
- A mod that ships `HUDSPW-large.png` beside it gets the sharper picture. The large sheet may be any size; its frames are a
  third of its width.
- With the classic panel art the documents ask for `HUDSPW-classic`, which has no plain file. A mod changes those icons with its
  own `HUDSPW-classic-large.png`.

The readout symbols are single pictures used the same way: `hudglyph-credits-large.png`, `hudglyph-power-large.png`,
`hudglyph-power-short-large.png` (the bolt in two pieces), `hudglyph-up-large.png` and `hudglyph-down-large.png`.

### Status cues

In the modern interface style the build panel marks the states a player must not miss. Each shows by brightness, shape or text,
never by colour alone. The document shows the readout cues, so they need `HudFramework=yes`; the cameo mark is the game's own
drawing and shows in the modern style with the framework on or off. The classic style is unchanged.

| State | When | What shows |
|---|---|---|
| Short of power | The base uses more power than it makes. | The power numbers and the bolt in two pieces pulse in brightness, from 45 to 100 percent and back once a second. |
| Power changes | The base goes short of power or recovers. | A strong outline, two frame pixels wide, round the power well for 450 ms, with the readout at full brightness; the pulse starts after it. |
| Waiting for money | One of the player's factories stands still because the house cannot pay the next production step (`FactoryClass::Is_Waiting_For_Money`). | The credits and their symbol pulse as above. The cameo being built shows the credits symbol struck through and "No funds" across its middle, where a cameo on hold shows "On Hold". |
| Credits move fast | The count shown is 50 credits or more away from the money. | A white arrow up or down at the right end of the credits well, which stays until the count reaches the money. |

Waiting for money is the state the classic sidebar shows only by a countdown that stops and the EVA line "Insufficient funds":
production does not go on hold, and it carries on by itself at the next step the house can pay for. A cameo the player put on hold
keeps its "On Hold" text and shows no money mark. Yuri's Revenge has no full silos: delivered ore is paid out at once with no
storage limit (`HouseClass::Harvested`), so there is no cue for it.

The option **Reduce motion** on the Accessibility page (`[Options] ReduceMotion=yes`, default `no`) shows each pulse as a thin
steady outline round its well instead, and drops the flash. The arrows and the cameo mark do not move, so they stay.

A pulse sets the opacity of the readout's text and symbol in steps of 0.05, about twenty changes a second, and only while its
state holds; a cue that starts or stops sets a class. Neither lays the document out again. The script `hud-cues` plays each
state and logs every change of a cue (`hudcue` lines) and the classes the document shows (`hudclasses`), and `hud-cues-steady`
does the same with Reduce motion on.

### The radar at screen resolution

With the build panel document up, the game draws the radar at the size of its box on the screen, in window pixels, so the
map picture stays sharp at any window size and interface scale. With `HudFramework=no`, and in the classic interface style,
the radar is drawn on the sidebar surface as before, and its pixels are the same as before.

- What it shows. The same picture as the radar on the sidebar surface: the terrain colour of each cell, the shroud, a
  blip in its owner's colour for each unit and structure the player may see, the view outline, the radar events and the
  beacons. The number of pixels differs, and the shroud and the outline round the map below. The map is fitted into the box and centred as before, with one cell spread over
  more pixels, and the box has the map's shape ([below](#the-radar-box)); on a large map, where several cells share a pixel of the sidebar picture, each pixel now averages fewer cells.
- Line width. The view outline, the outline round the map picture, the radar event boxes and a unit's blip are as many
  pixels wide as one pixel of the frame covers, rounded (`ScreenLine`): 1 at 1280x720 and 1920x1080, 2 at 3840x2160 with the
  interface scale at Auto. They therefore stand as large on the screen as before, without the blur or uneven steps of a
  stretched picture. A structure covers its footprint, as before. The view outline is white, the brightest colour on the
  radar, so it shows by brightness, not by hue. The outline round the map picture is a dim grey here, since the panel's own
  frame stands round the radar; on the sidebar surface it stays white.
- Shroud. A shrouded cell is near black with faint diagonal lines, one every sixth line width, where the sidebar picture
  has plain black. A map still under the shroud therefore reads as covered ground, not as an empty well, and the empty well
  (below) has no lines.
- Radar events. An event's box closes in at the same number of frames as before: the rules' `RadarEventSpeed` and
  `RadarEventMinRadius` are taken in pixels of the frame and scaled with the picture. A beacon's marker is drawn with each of
  its pixels as a square as wide as the outlines, so it stands as large on the screen as on the sidebar surface.
- No radar, opening and closing. While the radar shows no map, the game draws the well by code on the picture instead of the
  radar animation's art ([below](#the-radar-well)).
- Names and movies. The player names and the radar movies are drawn on the sidebar surface as before, and the picture
  shows them scaled to the box.
- Clicks. A click is first a point of the frame, as before. The radar takes the top left corner of that frame pixel in its
  own picture, so a click lands on the cell the frame pixel stands for. It can land one cell away from where the sidebar picture
  takes it, since the two pictures round the map's edges to whole pixels differently. The script `hud-minimap-clicks` clicks
  the same places of the radar with the framework on and off.
- Size changes. When the box changes size (a new window size, interface scale or panel or radar `Scale`), or the
  document goes or comes back, the game builds the radar picture again at the start of the next draw and places every blip
  and radar event on it again.
- Saved games. A game saved with one picture loads with the other. The load drops the radar pixels the save listed for
  redrawing, since the whole radar is redrawn after a load, and places each structure's blip and each radar event on the
  picture the radar now draws. The script `hud-minimap-saveload` saves and loads across the two.
- Simulation. Building the picture again touches only the radar: its picture, its blips and the radar positions the
  objects keep for it. It does not set the map's local area again, so no object is locked or looks around from a draw.
- Zoom. The radar has no zoom levels: in both styles the map is fitted into the box (`RadarScale` is set for large maps
  but nothing reads it). There is nothing to carry over.

In the modern interface style the box itself takes the map's shape ([The radar box](#the-radar-box)), so the fitted picture fills it.

How it is built: the radar's entry in the panel's picture list (`code/ui/hud/uihudpanel.cpp`) names a screen source,
`Radar_Screen_Picture`, instead of a part of the sidebar surface. `UIHudPictureClass` asks the source for the picture at the
size of its `<surface>` element; `RadarClass::Screen_Picture` keeps that size, and the radar's next draw moves its drawing to a
surface of that size (`RadarClass::Apply_Screen_Size`). Until the radar has drawn at that size the element shows the sidebar
part, as before. The element shows the picture pixel for pixel, sends only the rows that changed, and reads nothing on a frame
where the game drew nothing on the picture. The radar keeps its own updates by cell and pixel: a frame redraws only the pixels
of the cells, blips and outlines that changed.

The scripts `minimap-shots-small` (New Heights, 46 by 45 cells) and `minimap-shots-large` (Bay of Pigs, 127 by 129 cells) take
pictures at each window size, `minimap-classic-shots` takes the pictures that must not change, and `bench-minimap-perf` measures
the cost ([PERFORMANCE.md](PERFORMANCE.md#radar-at-screen-resolution)).

### The radar box

In the modern interface style the radar's box takes the aspect ratio of the map's radar picture, so the picture fills the box
inside its outline and leaves no dark bars. The panel's width is fixed, so a wide map gives a wide, low box and a square map a
square one, centred in the panel; the parts below the radar move up or down with it.

| Limit | Value (interface units) | Where it applies |
|---|---|---|
| Widest | The panel's width less two 6 unit margins (238) | A wide map; the box is that wide and as high as the map's shape gives. |
| Shortest | 64 | A map wider than 238 to 64 (3.7 to 1) leaves bars above and below the picture. |
| Tallest | 150 | A tall map gives a box 150 high and as wide as its shape gives. |
| Narrowest | 64 | A map narrower than 64 to 150 (0.43 to 1) leaves bars at the sides. |

The side's emblem and the shutter that opens over it are drawn for the classic housing (`RADAR.SHP`, or `RADARY.SHP`). The sidebar
surface clears the box and draws them as large as fits, centred, as it does a transmission. The script `radar-box` checks this.

With no map loaded the box is 238 by 112, as it was before the box followed the map. The limits are values of the `radar`
element's rules in `code/hudelements.cpp`: the vertical rule's `Min` and `Max` and the horizontal rule's `Min`, in the
layout file's keys (`Y.Min`, `Y.Max`, `X.Min`) when a mod sets `Length=map` ([below](#the-layout-file)). The limits are in
interface units and follow the panel's scale, so the shape is the same at every HUD size.

- Shape. The shape is the size of the radar picture in radar cells, which `RadarClass::Fit_Radar_To_Local` works out for the
  local map (`RadarClass::Radar_Shape`). The layout reads it as `HudLayoutInput::MapWidth` and `MapHeight`, so the box changes
  when a map loads or its local area changes, and the build panel, its gadgets and the radar are laid out again at the next
  frame. The natural layout (`Hud_Layout`) and the layout with the player's settings share the shape, so the radar's
  gadget, its clicks, the well, the radar animation and the see-through test of the panel use the same box.
- Frame. The radar's border is the outline of the well at `ScreenLine` pixels; the picture fills the box inside it. The
  box's rounding can leave a one pixel gap on one side.
- Clicks. The radar's gadget covers the whole box, so a click anywhere on the picture moves the view or orders the
  selection to the cell under it. The script `hud-radar-shape-clicks` clicks the same places of a wide map at two HUD sizes.
- Classic style. The classic sidebar's radar keeps its box, and the picture is fitted and centred in it.

The scripts `hud-radar-shape-wide` and `hud-radar-shape-tall` log the box and the picture for a wide and a tall map.

### The radar well

While the radar draws at screen resolution and shows no map, the game draws the well by code at the size of its box, so it is
as sharp as the map. The radar animation keeps its frames and its pace on the system clock (32 frames of 4 ticks, about two
seconds), so the radar becomes usable, takes clicks and plays its sounds and EVA lines when it did before; only the picture of
each frame differs.

| What the radar does | What the well shows | Label |
|---|---|---|
| No radar structure, or the radar shows nothing | The empty well with a ring, a dot at its centre and a line striking it through. | No radar |
| Opening, frames 0 to 28 | The ring and dot with a sweep line instead of the strike, and a bar under it that fills as the frames pass. | Radar starting |
| Opening, frames 28 to 32 | The map picture wiping in from the centre line, between two white lines that move apart, over about 270 ms. | none |
| Closing, frames 32 to 28 | The map wiping out to the centre line the same way. | none |
| Closing, frames 28 to 0 | The empty well as with no radar. | No radar |

The mark is light grey on the dark well. Its ring and the line through it are twice as wide as the radar's outlines
(`ScreenLine`), and the bar's outline is as wide as they are. The label is a text
of the panel document in the readouts' font, centred in a band from 68 percent of the well's height down. The well is drawn
again only when the state, the opening frame or the wipe changes. With Reduce motion (`[Options] ReduceMotion=yes`) there is no
wipe: the opening shows the mark and bar until the radar becomes usable, and the closing shows the empty well at once.

With `HudFramework=no`, and in the classic interface style, the radar draws on the sidebar surface, and its well shows the radar
animation's art as before. The player names and the radar movies keep their drawing in both.

The script `hud-radar-well` logs each state (`radarwell`) and the label's classes, holds the animation at a frame for the
pictures (`radaranim`), and places a beacon for the marker's size.

### Moving the panel's parts

`[Options] HudSeparateParts=yes` lets each of the build panel's four parts be moved, sized, faded and hidden on its own, in the
modern interface style with `HudFramework=yes`. The default `no` keeps the panel one element: the parts take no settings, the
Interface page does not list them, and the screen, the logs and the settings file are the same as without the switch. The switch
is under Advanced on the Interface page, labelled as experimental; it is off by default while we try it out.

| Part | Settings section | What it carries |
|---|---|---|
| `button-row` (Buttons) | `[HudButtonRow]` | Place beacon, sell, power down and repair, and the options button. |
| `radar` (Radar) | `[HudRadar]` | The radar in its well. |
| `readouts` (Credits and power) | `[HudReadouts]` | The credits and the power readout, one strip. |
| `build-area` (Build area) | `[HudBuildArea]` | The power bar, the column of tabs, the cameo grid and the scroll buttons. The power bar belongs here, since it runs down the left of the tabs from the top of the grid to the bottom of the scroll buttons. |

The keys are those of every element (`OffsetX`, `OffsetY`, `Scale`, `Opacity`, `Visible`; see [Settings](#settings)), and a
part's keys are written to the settings file only when they differ from the defaults.

- Place. A part's offset counts from its place in the panel, so Reset part puts it back in the panel. The panel stays the
  group: moving or scaling the panel moves and scales every part, and a part moved on its own keeps its offset from its place in the
  panel. A part's `Scale` multiplies the panel's, held at the panel's top right corner. The panel's `Opacity` and `Visible` apply to
  every part on top of the part's own.
- Out of the panel. A part whose offset is not zero, whose scale is not 100 percent or that is hidden stands on its own. A part
  that is only faded stays in the panel.
- Frames. The panel draws one frame round each run of neighbouring parts left in it, and each part out of the panel draws a
  frame of its own. A part's frame is its strip of the panel: the panel's width, from 6 pixels above the part to 6 below it (to the
  panel's top edge for the buttons and its bottom edge for the build area), moved and scaled with the part. With every part in the
  panel, the one frame is the panel's own box, so the picture is the same as with the switch off. We chose this over giving every
  part a frame and merging the borders of neighbours: frames appear only where the screen shows a gap, and the default picture is
  the old one by construction. All frames come from one list in `hudpanel.rml`, with the same markup and the `ui/hud.rcss` rules
  (`.chrome`) for each; the frame of a part out of the panel takes the part's stacking order, opacity and visibility.
- Gaps. Where a part stood before it was moved, the map shows and takes clicks.
- Band selection. A press on a part or a frame starts no band and gives no order. A band started on the map continues over
  the pieces and ends where the button is released, as it does over the whole panel: it skips the units under a piece
  (`Under_Opaque_Panel`) and selects those in a gap, since the map shows there. A hidden panel covers nothing. A right click
  on a piece does nothing, and edge scrolling follows the screen's edge wherever it is, as it does over the classic sidebar. The
  scripts `hud-parts-band` and `hud-panel-band-hidden` test it.
- Opacity. The background of every frame is at the `SidebarOpacity` percent. A part's own `Opacity` fades its frame and what
  it shows; a part left in the panel fades only what it shows.
- Order. Parts out of the panel are drawn over the panel's frames, the buttons lowest and the build area highest.
- Clicks. The game keeps its gadgets and the sidebar surface where the panel holds every part (`Hud_Layout`). `Hud_Panel_Place`
  lists the pieces the screen shows, topmost first: each part out of the panel, then the frames left in it. A point inside a
  piece becomes the point of the laid-out panel under it, and reaches a gadget only inside that part; a frame left in the panel
  never reaches the gadgets of a part out of it, and a point the screen shows no piece at reaches the map. The classic sidebar and
  the panel with the switch off are a single piece, so the same code serves them. Clicks, right clicks, the wheel, the hover cursor
  and the keys therefore work on a moved part as on the panel: the radar moves the view or orders the selection, a right click on
  a cameo holds and cancels, and the tab and command keys work.
- Tooltips. A tooltip of a part stands beside the frame under the pointer, on its left, or on its right when the screen has
  no room on the left.
- Rows. The cameo grid shows the most rows that fit above the bottom of the screen at the build area's frame, wherever the
  build area stands.
- Mods. A mod's `hud.ini` may give a part default settings in its section, such as `[radar]` `DefaultOffsetY=564`. They apply
  only while the switch is on; with it off the part stays in the panel.
- Classic style. The classic sidebar stays one element. The Interface page lists the parts there, with the switch on, with the
  reason "The classic sidebar moves as one element, so these settings do not apply."

The cost, from `hud-panel-perf` uncapped with production running, three alternating runs each, with the radar on its own
against the switch off: the game frame rate stayed within the run-to-run spread (median 251 against 247 game frames a second at
1920x1080, 256 against 253 at 3840x2160, all runs near the display's 240 presents a second), and the CPU time of `frame.ui` and
`draw.hud` rose by about 0.02 ms each, together about 1 percent of a frame.

The autotest step `panelframes` writes the frames. The scripts `hud-parts-radar` (the radar alone in the bottom right corner),
`hud-parts-moved` (the buttons at the left edge, the readouts moved, scaled and faded, the build area hidden), `hud-parts-rows`,
`hud-parts-mod` and `hud-parts-mod-off`, `hud-parts-page` (the Interface page) and `hud-parts-clicks` (every part in the panel, with
the log of `hud-panel-clicks`) test it.

### What a changed picture costs

The game's own drawing reaches a document through `UIHudPictureClass`, which the build panel (radar, power bar, cameo grid) and
the classic sidebar (eight bands), the classic command strip and the classic credits (one picture each) share. After each frame's drawing it does the following, and stops at the first step that has
nothing to do:

1. `UIHudSurfaceWatchClass` compares the change count of the sidebar surface, or of the command strip's (`DSurface::Change_Count`, which every lock, blit
   and fill moves) with the count taken after the last read. When the game drew nothing since, no part is read. The count is
   taken again after each read, since reading locks the surface; a change of what the pictures are made with (the sidebar
   opacity, the colours, the frame's widening, a part that moved or changed size, or a document loaded again) makes the next
   frame read them all.
2. `Hud_Surface_Picture` compares each part with the 565 pixels last sent, row by row, and updates its copy only in the rows that
   differ. It gives the first and the last changed row, widens those rows alone and leaves the rest of the picture as it was.
3. `UIRmlSurfaceElementClass::Update_Rows` copies those rows into the element and sends them to the picture's texture in place
   (`UIRmlRenderClass::Update_Streamed_Texture`, a sub-texture update). A texture is made again only when the picture's size
   changes or the renderer released its textures. Neither the element's geometry nor the document's layout is touched.

A cameo's countdown therefore sends the rows of its own cell: about 8 KB a change in the classic sidebar, where a whole band was
about 90 KB. The script `hud-surface-update-shots` takes pictures of a countdown, a soldier walking on the radar and the power bar after a plant is lost, on fixed game frames, so a rectangle that was not updated shows when the framework-off and framework-on pictures are compared. The Perf counters `ui upload bytes` and `ui uploads` count what the documents send to textures
([PERFORMANCE.md](PERFORMANCE.md#document-drawn-hud)).

### The classic sidebar

In the classic interface style with the framework on, the `sidebar` element is the whole classic column: the credits, the radar,
the buttons, the tabs, the cameos and the power bar, 168 frame pixels wide and as tall as the screen, at its right edge. The game
keeps drawing the column on the sidebar surface, and its gadgets keep their places in the column. The document `hudsidebar.rml`
shows the surface where the layout puts the element, in eight `<surface>` elements, each a band of its rows below the credits' 16 (the credits' document shows those), and sends a band
again only when its pixels changed, so a cameo's countdown sends the rows of one cell. The pixels are widened to 8 bits a channel as the presenter widens the frame's at that moment (`Video_Frame_Replicates_Bits`:
the GPU repeats each channel's top bits, but a frame drawn over a map layer is widened as `Rgb565_Widen` does) and sampled by point, so at the
default settings the screen is the same pixel for pixel as with the framework off; the script `classic-sidebar-shots` takes the
pictures to compare. At a fractional scale, point sampling leaves pixels of uneven size, as for the modern panel.

- Map: at the default settings (no offset, 100 percent size and opacity, shown) the map keeps the classic layout, with the
  column on the right and the command strip at the bottom outside it. Any other setting of the sidebar or of the command strip
  makes it float: the map takes the whole screen, and the sidebar and the strip stand over it, the strip as wide as before, so
  the map shows right of it. The view is laid out again between frames when either starts or stops floating, so a preview on
  the Interface page moves the map at once. While one floats, a rubber band passes over it as over the modern panel.
- Clicks: a point the shown sidebar covers is taken as the point of the column under it (`Hud_Panel_Input_Point`), so a click
  lands on the gadget the screen shows there, with the same sounds and events. A point of the column where the screen no longer
  shows the sidebar reaches the map. With `Visible=no` no part of the sidebar takes a click, and the tab and command keys still work.
- Parts: the radar, the buttons, the tabs, the cameo grid and the power bar are placed by the old code; the layout reports
  their rectangles where the screen shows them inside the sidebar, so `hudlayout` and `panelparts` give where a click lands.
- Tooltips: a sidebar gadget's tooltip is shown at the point of the column, so it moves and scales with the sidebar. The
  `tooltip` step logs its box in the column's pixels.

The timers, the messages, the tooltip, the command strip ([below](#the-classic-command-strip)) and the credits
([below](#the-classic-credits)) are documents in both styles, and at the default settings the classic screen is pixel-identical to the framework off, except that the picture of a tooltip at a fractional interface scale (such as 1.875 at 3840x2160 in a window
smaller than the screen) differs from the old drawing's by a pixel at the edges of the glyphs and the border, because the
document scales the text and the border itself where the old drawing's frame was scaled as a picture.

### The classic command strip

In the classic interface style with the framework on, the `command-bar` element is the strip along the bottom of the screen that
holds the [AdvancedCommandBar] buttons: 32 frame pixels high, as wide as the screen less the sidebar's column, at the left edge.
The game draws the strip on a surface of its own (`CommandStripSurface`, the strip's natural size) and only when something on it
changed: its layout, the end cap that opens or closes it, or a button that was drawn, pressed, released, enabled or disabled
since. The document `hudcommandstrip.rml` shows that surface in one `<surface>` element where the layout puts the element,
and sends it as the sidebar's bands are sent ([What a changed picture costs](#what-a-changed-picture-costs)): rows that
changed, widened as the presenter widens the frame, sampled by point. At the default settings the screen is the same pixel for
pixel as with the framework off; the script `classic-strip-shots` takes the pictures to compare.

- Buttons: the end cap and the command buttons stay gadgets at their natural places in the strip and in the input list, and
  draw onto the strip's surface (`ShapeButtonClass::Canvas`). `Command_Bar_Buttons` gives each button's box where the screen
  shows it, so `commandbuttons`, `commandbutton` and `hudclick command-<Name>` find it there.
- Place: the layout places the element like any other: its left edge at the screen's, its bottom edge at the screen's, and
  its width the screen's less the sidebar's column. Its size setting holds the bottom left corner. A mod's `[command-bar.Classic]`
  may place it with the axis keys; `Absent=yes` is refused, since the game draws the strip when its document is not up. The map
  changes its size only for the player's settings, so a strip a mod moved leaves its old row empty.
- Clicks: the strip is a second place beside the sidebar's in `Hud_Panel_Input_Point` (`Hud_Strip_Place`). A point the shown
  strip covers becomes the point of the strip where its gadgets stand, so a click lands on the button the screen shows there,
  with the same sounds and events. A point of the strip's natural place that the screen no longer shows it at reaches the map,
  and the buttons do not take it. Where the sidebar and the strip overlap, the sidebar takes the click, as it is drawn over the
  strip. With `Visible=no` no part of the strip takes a click.
- Map: the shown strip takes clicks away from the map (`Point_Over_Map`). A rubber band skips the units under it
  (`Under_Opaque_Panel`) and selects the units where it used to stand, and a band, a left release or a right click that
  starts or ends over it gives no order, as over the sidebar.
- Tooltips: the regions stay where the gadgets stand. The box of a strip button's tooltip is placed at the natural strip, and
  `Hud_Tooltip_Shown_Rect` moves and scales it with the strip, as the sidebar's tooltips are.
- Layers: the strip's document stands under the timers, the messages and the tooltip, as the old strip was drawn under them,
  and under the sidebar's.

The scripts `classic-strip-layout`, `classic-strip-clicks`, `classic-strip-scaled-clicks`, `classic-strip-tooltip`,
`classic-strip-tooltip-scaled`, `classic-strip-map`, `classic-strip-hidden` and `interface-page-classic-strip` test it, and
`classic-strip-perf` measures its cost ([PERFORMANCE.md](PERFORMANCE.md#classic-command-strip-document)).

### The classic credits

In the classic interface style with the framework on, the `credits` element is the readout in the top 16 rows of the sidebar's
column: the plate and the count of credits, 168 frame pixels wide, or the elapsed time of an observer. The game draws it on a
surface of its own (`CreditsSurface`, 168 by 16), and only when the count moves, when a mission timer runs, or when the surface
is made again. `CreditClass` still counts the display up and down and plays the tick sounds as before. The document
`hudcredits.rml` shows the surface in one `<surface>` element where the layout puts the element, and sends it as the sidebar's
bands are sent ([What a changed picture costs](#what-a-changed-picture-costs)). At the default settings the screen is the same
pixel for pixel as with the framework off; the script `classic-credits-shots` takes the pictures to compare.

- Place: the layout places the element like any other: its top left corner at the sidebar's, 168 by 16 frame pixels, at the
  sidebar's scale. Its offset, size, opacity and visible settings (`[HudCredits]`) apply in the classic style only. The modern
  build panel shows the credits inside its `readouts` part, and the Interface page lists the element there with the reason. The
  credits' opacity and visibility come on top of the sidebar's, so a faded or hidden sidebar fades or hides them too. A mod's
  `[credits.Classic]` may place the element with the axis keys; `Absent=yes` is refused, since the game draws the credits on the
  sidebar when their document is not up.
- Sidebar: the sidebar's document shows the rows below the readout, so a moved, scaled or hidden readout leaves a gap there
  where the map shows. Any setting of the credits other than the defaults makes the map float, as one of the sidebar or the
  command strip does ([the classic sidebar](#the-classic-sidebar)).
- Clicks: the readout has no gadget. A point it covers reaches none (`Hud_Credits_Place`), and nothing under it takes a
  click or a band; with `Visible=no` it covers nothing. The sidebar's own piece leaves out its top rows, so a click in the
  gap goes to the map (`Point_Over_Map`) and a rubber band over it selects what stands there. A shown readout takes clicks
  away from the map and a rubber band skips the units under it (`Under_Opaque_Panel`).
- Layers: the credits' document stands over the sidebar's.

The scripts `classic-credits-layout`, `classic-credits-moved`, `classic-credits-clicks`, `classic-credits-scaled-clicks`,
`classic-credits-hidden`, `classic-credits-map`, `interface-page-classic-credits` and `hud-mod-classic-credits` test it, and
`classic-credits-perf` and `classic-credits-idle-perf` measure its cost
([PERFORMANCE.md](PERFORMANCE.md#classic-credits-document)).

The tooltip is a document with `HudFramework=yes` in both interface styles. `HudFramework=no` keeps the
old drawing, which `CCToolTip::Draw` leaves out while the document is up. The tooltip manager keeps the timing as before: the
tooltip appears after the pointer has rested for the hover delay, and it goes at the next mouse move or click, or after its
lifetime. `CCToolTip::Update` still chooses the text and its box, from the `Tip` rule of the element under the pointer (beside
the build panel, level with the pointer, or just above the command bar). In the modern style the document shows that box with
the frame of the build panel in the side's colours. In the classic style it shows the old drawing's box: black in a one pixel
border of green or of the side's `ToolTipColor` (`CCToolTip::Classic_Colors`), with the text in the matching scheme, and each
line after the first starts at the box's edge, as the old print starts it. A classic tooltip of the sidebar is shown through
`Hud_Panel_Shown_Rect`, so it moves and scales with the sidebar; one that crosses the sidebar's left edge is not shown, as before.
The text stands at the height of the game font's line, one line each 16 frame pixels apart
(see "Text size and font"). A line of the model changes only when the tooltip's text, box or
colours change, and the document holds no text while no tooltip is up. The autotest step `tooltip` brings one up for a frame
point, so the scripts `hud-tooltip` compare the text and box with the framework off and on, and `classic-tooltip-shots` saves
pictures of four classic tooltips for a comparison of the old drawing with the document.

`code/ui/hud/` holds the host. `UIHud` loads each element in its `Entries` table while a match is on screen, the setting is on
and the element's kind in the interface style is `document`, hides it at the menus, and calls the element's `Update` before every
interface pass. An entry may name a `Wanted` function that must also return true. An element is a subclass of
`UIHudElementClass` with its data model, plus a document in `ui/`. A model's name is its document's own, because a context
holds one model of each name. The host applies the element's Visible and Opacity settings to the whole document; `Update` places the
document from the layout and assigns model variables through `Assign`, which marks a variable changed only when its value differs,
and returns true when something changed; only then does the host mark the overlay dirty, from the draw (`Present_Changes`) so
that the draw's own present shows it. An element that shows what the game drew, as the build panel does, reads it in `Drawn`,
which the draw calls before it marks the overlay.

A HUD document does not count as an open screen: it has the class `hud`, `pointer-events: none` on its body, and never takes the keyboard
focus or any key. An element whose table entry takes clicks also gets the mouse where its document has an element with
`pointer-events: auto` under the pointer; every other mouse event stays with the game, and the overlay is drawn again only
when the hover changes.

The autotest commands `hudtexts`, `commandbuttons` and `commanddisable` log what the documents show ([AUTOTEST.md](AUTOTEST.md)).

### Classic panel art

`[Options] PanelArt=Modern|Classic` (default `Modern`) chooses where the modern interface's frames come from. Modern draws them with
code as above. Classic cuts them from the Yuri's Revenge sidebar shapes of the player's side, so the panel and the command bar look
like the classic sidebar while keeping the modern layout, icons and cameo grid. The Interface page shows the key as the Classic panel
art switch above the selected part. It needs `HudFramework=yes` and the modern interface style, since the document draws the frames;
without them the switch is greyed and the code-drawn frames stay.

The pieces are cut at the places of Yuri's Revenge's shapes. A mod that redraws the sidebar, as Mental Omega does, keeps other art at
those places, so the edges, the wells and the slots show parts of its sidebar that were drawn for another layout. Leave the switch off
with such a mod.

The game reads the shapes from the side's mounted archives (`SIDEC01.MIX` for the Allies, `SIDEC02.MIX` for the Soviets and for Yuri,
whose own `SIDEC02MD.MIX` adds only the radar logo), so a mod that replaces a shape or an archive changes the art. Palette index 0
is transparent. The pieces below are frame 0 of the shape, cut to the part given:

| Piece | Shape and part | Covers | Fit |
|---|---|---|---|
| `interior` | `SIDE2.SHP`, the pixel at 54,25 | The panel's background between its parts. | One colour |
| `frame-left` | `SIDE2.SHP`, 0,0 6x50 | The panel's left edge, 6 pixels wide. | Tiled down |
| `frame-right` | `SIDE2.SHP`, 160,0 8x50 | The right edge, 8 pixels wide. | Tiled down |
| `frame-top` | `SIDE1.SHP`, 0,0 168x6 | The top edge, 6 pixels tall. | Nine-slice, ends of 12, stretched across |
| `frame-bottom` | `SIDE1.SHP`, 0,0 168x6, upside down | The bottom edge, 6 pixels tall. | Nine-slice, ends of 12, stretched across |
| `radar-frame` | `SIDE2.SHP`, the cameo slot at 22,0 64x50 | A bevel 3 pixels outside the radar's box. | Nine-slice, corners of 4 |
| `readout-well` | `CREDITS.SHP`, 0,0 168x16 | The credits well and the power readout well. | Nine-slice, ends of 7 and rows of 4 |
| `button-row` | `CREDITS.SHP`, 0,0 168x16 | The strip behind the top row of buttons, from margin to margin. | Nine-slice, ends of 7 and rows of 4 |
| `cameo-slot` | `SIDE2.SHP`, 22,0 64x50 | Each cell of the cameo grid, as the classic sidebar lays the slot out. | One copy per cell |
| `command-bar` | `BTTNBKGD.SHP`, 0,0 52x32 | The command bar's plate. | Nine-slice, rows of 4, stretched across |

The pieces are composed into one picture of the panel at its natural size, which the document shows in its `art` surface under every
other box, scaled as the cameos are: by point sampling at a whole scale, and by the pixel art scaling filter at a fractional one such
as a HUD size of 150 percent ([HUD size](#hud-size)). The radar frame follows the radar box, which takes the map's shape, so the
picture is composed again when that box changes. The command bar's plate is composed at the bar's natural size too. The command bar's document does the same
with its own plate. The frame group (`interior` and the four edges) replaces the code-drawn frame and fill only when all five pieces
are found, and `button-row` is drawn with it; `readout-well` replaces the code-drawn wells. A piece whose shape is missing or smaller
than its part is logged as missing and its code-drawn counterpart stays. The top and bottom edges keep their end caps and stretch
between them, so the 168 pixel piece shows no seam on the wider panel.

The classic shapes have no piece that fits these, so they are our own drawing:

| Piece | Why |
|---|---|
| `buttons` | The classic sell and repair buttons are 52 to 64 pixels wide with their own art. The row's buttons are our icons in the classic look ([Icon sheets](#icon-sheets)). |
| `tabs` | The classic tab buttons are 27 to 28 pixels tall with their own icons, where the panel's tabs are 28 square. The tabs are our icons in the classic look. |
| `scroll-arrows` | The classic scroll buttons are 46 pixels wide and the panel's arrows 24 pixels square. The arrows are our icons in the classic look. |
| `power-bar` | The bar is the game's own pips (`POWERP.SHP`), which already cover its box. |

The art's background follows the Sidebar opacity setting, so units under the panel show at the percent the player chose: the
interior colour, the fill of the button strip, the fill of the two wells and the fill of each cameo slot that holds no cameo (the last
three inside a 3 pixel bevel that stays opaque). The frame's edges, the radar's frame, the buttons, the tabs, the icons, the text and
the slots that hold a cameo stay opaque. The panel's picture is composed again when the number of filled slots changes, since the empty
slots fade. The split is `ART_TRIM` and the piece list in `code/hudart.cpp`. With the art shown, the document leaves
out its strips, the radar's frame, the power bar's well and the cameo slots, which the art shows instead. The active tab's outline, the flash and the status cues keep the
side's colours. The classic art is not tinted for Yuri, who shares the Soviet shapes in the classic sidebar too. The art is drawn
only while the build panel stays in one piece: with `HudSeparateParts` and a part moved, the frames are code-drawn. A mod's
replacement `hudpanel.rml` or `hudcommandbar.rml` wins over the built-in documents, and the layout file's placement and colours apply
as before.

The map takes clicks and bands through the panel with the classic art wherever it does with the modern art: the interior, the empty
cameo slots and the gaps between the parts. The radar, the buttons, the tabs, the readouts, the power bar, the scroll buttons, the
slots that hold a cameo and the frame's outer 2 pixels take them, and at a Sidebar opacity of 100 the whole panel does
(`Panel_Blocks_Point`). The scripts `panel-art-see-through` and `panel-art-see-through-150` put units under each kind of part at
HudScale 100 and 150, log what a click and a band select with the art on and off, then click a button and a cameo.

The script `hud-classic-art` logs each piece with its shape, frame and part (`hudart piece`), the pieces that stay code-drawn
(`hudart fallback`) and what the panel and bar pictures cover, with the setting on, previewed off and reverted. Its pictures at
1920x1080 and 3840x2160 show the panel for each side. The unit test `hudartslice` pins the tiling and nine-slice fit.

## HUD framework

Every in-game interface element is one entry of the table in `code/hudelements.cpp`. One layout, `HudLayoutClass` in
`code/hudlayout.h`, turns that table, the frame size, the interface style, the cameo rows and the player's settings into
rectangles in frame pixels. The build panel's rectangles (`Hud_Layout_For_Frame`), the code-drawn timer list
(`Tactical::Super_Timer_Layout`) and the timers document all read it. At the default settings it gives the rectangles
the hand-written layout gave, in both interface styles and at 640x480, 1280x720, 1920x1080 and 3840x2160; the scripts
`hud-layout-modern` and `hud-layout-classic` pin them.

The scripts `tests/autotest/classic-*.txt` pin the classic sidebar and command bar for the Allied, Soviet and Yuri art at 800x600
and 1920x1080: the element rectangles and tooltip regions, the tabs, cameo clicks, strip scrolling, repair and sell, the radar, the
power bar and credits, the command bar buttons and the clicks and edge scrolling around the sidebar. Each `classic-fw-*` script plays
the matching one with `HudFramework=yes` through an `include` step, and its log is the same.

### The element table

An entry holds data only, so that a mod file can later replace an entry by its name. Its fields:

| Field | Meaning |
|---|---|
| `Id` | The element's `HudElementId`; the table lists the elements in id order. |
| `Name` | The stable name, also the element's name in the `hudlayout` log, such as `build-panel`. |
| `Kind` | `DOCUMENT` (an RmlUi document), `GAME` (the game's own drawing, kept on purpose: the map, the radar, the power bar, the cameo grid, the frame graph) or `OLD` (code not yet converted). |
| `ClassicKind` | The kind in the classic interface style, when it differs: the build panel is a document in the modern style and `OLD` in the classic one. |
| `Modern`, `Classic` | The placement in each interface style, below. |
| `Settings` | The settings the player can give the element: offset, scale, opacity, visible. |
| `Layer` | The drawing order; a higher layer draws over a lower one. |
| `Parent` | The element this one is a part of. A part takes its parent's scale for its lengths and its offsets from its anchor, and its parent's opacity and visibility, so the build panel's parts move and scale with the panel. A part whose rectangle the old code reports stands where the parent's box shows the parent's default box. In a style where the parent is absent, the part follows nothing. |
| `Part` | One of the build panel's parts that `HudSeparateParts` lets the player move on its own ([above](#moving-the-panels-parts)). Its own offset and scale move it, and the elements whose parent it is, after the layout places it in the panel; the rules of other elements never see them. |
| `PartOnly` | The element only groups others into a part, as `build-area` does. The `hudlayout` log leaves it out while `HudSeparateParts` is off. |
| `Audience` | Who sees the element in the modern style: `ALL`, `PLAYER` for a person who plays, or `SPECTATOR` for one who watches ([below](#spectator-view)). |
| `ClassicParent` | The parent in the classic style, when it differs: the build panel's parts are parts of the classic `sidebar` there. |
| `TakesClicks` | A click inside the element goes to it and never reaches the map. `Point_Over_Map` reads it for every element, and a document element with the flag gets the mouse from the shell. |
| `FollowsHudScale` | In the modern style the layout multiplies the element's `Scale` by the HUD size ([below](#hud-size)). The build panel, the command bar and the timers have it. |

A placement's `Place` says how the element stands in that style:

| Place | Meaning |
|---|---|
| `LAYOUT` | The layout places it from its `X` and `Y` rules. |
| `REPORTED` | Old code places it, and the layout reports the rectangle that code uses (`Report` names which). |
| `OWN` | Old code places it inside its drawing, with no rectangle to report. |
| `WORLD`, `POINTER` | It follows objects on the map, or the mouse pointer. |
| `SCREEN` | It is a screen or dialog of its own over the game. |
| `ABSENT` | The style does not show it. |

A placement's `Tip` says where the element's tooltips show: left of the build panel, just above the element, or under
the pointer.

Each axis rule (`X`, `Y`) holds one edge of the element (`Edge`: start, centre or end) a number of pixels (`Offset`)
from an edge of a target (`Target`: the screen or another element, `TargetEdge`). It gives the element's length one of
five ways: a fixed size, a size per cameo row, the length of another element plus some pixels (the screen's length taken at
the element's scale), up to another element's edge, or measured from what the element shows. The held edge does not move when the element changes size, so the
timers, held by their bottom edge, grow upward. An element anchored to another element moves with it.

The table lists the map; the build panel and its parts (`button-row`, `panel-buttons`, `options-button`, `radar`,
`readouts`, `credits`, `power-readout`, `build-area`, `power-bar`, `tabs`, `cameo-grid`, `scroll-arrows`); the classic `sidebar`; the
`command-bar`; the `timers`; the `messages`, `tooltip`, `fps`, `frame-graph`, `replay-label` and `perf-overlay`; the
`object-marks`, `beacons` and `cursor`; the screens `briefing`, `game-menus`, `score` and `loading-notice`; and the
spectator's elements, whose names start with `watch-`. The
layout places the build panel, its parts, the classic sidebar and credits, the command bar in both styles, the timers, the messages, the replay label,
the counts, the frame graph and the performance overlay. The classic sidebar's parts, other than the credits, are reported from the old code; the rest
have no rectangle yet.

### Adding an element

1. Add its id to `HudElementId` in `code/hudlayout.h` and its entry to the table at the same place.
2. Give it a placement for each interface style, its settings, its layer and whether it takes clicks.
3. For a document, write the `UIHudElementClass` subclass and list it with its id in `Entries` in
   `code/ui/hud/uihud.cpp`; its `Update` places the document from the `HudLayoutClass` it is given. For code drawing,
   read the rectangle from `Hud_Place(id)`, or from one `HudLayoutClass` when several elements are needed in a frame.
4. Run the `hudlayout` scripts at the sizes above and record their logs.

### Settings

Each setting an element takes is a key in its own section of `RA2MD.INI`, named `Hud` and the element's name in camel
case, so the timers' keys are in `[HudTimers]`:

| Key | Values | Default |
|---|---|---|
| `OffsetX`, `OffsetY` | Interface units to move the element right and down, -4096 to 4096. | 0 |
| `Scale` | The element's size in percent of its natural size, 25 to 400. | 100 |
| `Opacity` | Percent, 0 to 100. | 100 |
| `Visible` | `yes` or `no`. | `yes` |

The defaults leave the interface as it was. The keys are made from the table with the settings registry's `Setting`
rows ([SETTINGS.md](SETTINGS.md)) and held in `Options.HudElements`. Each key is also a settings preview named after its
section and key, such as `HudTimers.OffsetX`: a preview changes the layout at once, and a revert, as Cancel on a
settings screen does, puts back the saved value. `HudFramework` has a preview of its own. The autotest commands
`hudpreview` and `hudrevert` do the same. The Interface page shows these keys.

An interface unit is a pixel of the frame before `InterfaceScale` magnifies it: one unit is `InterfaceScale` window
pixels. The layout works in these units, so one offset gives the same layout at 1080 and 2160 lines, where the
automatic scale is 1 and 2 (`hud-offset-units`). A change of the `InterfaceScale` setting changes the frame, and the
panels with it, so an offset keeps its size relative to them.

The timers, the messages, the replay label, the counts, the frame graph, the performance overlay, the modern command bar, the build
panel and the classic sidebar take settings, and with `HudSeparateParts=yes` the build panel's four parts do too. With `HudFramework=yes` the documents follow them, and the graph and the overlay follow them as far as they can (see above). With `HudFramework=no` the old drawing
ignores them and stands at its default place, while `hudlayout` still reports the rectangle the settings give. The build panel's
`Opacity` applies to the whole panel; the opacity of its background stays the `SidebarOpacity` key, and its rows the
`SidebarRows` key.

### HUD size

`[Options] HudScale=` (50 to 200, default 100) makes the modern build panel, the command bar and the superweapon timers larger or
smaller than the interface scale makes them, and the Interface page's **HUD size** buttons set it to 100%, 125%, 150% and 200%.
The value multiplies each of those elements' own `Scale` after the layout has applied the player's settings
(`HudLayoutClass::Applied_Settings`), so the panel's parts, its text, the command bar's buttons and the timers' lines all follow, and
`Hud_Panel_Input_Point`, `Panel_Blocks_Point`, the tooltips and the band selection see the shown size through the same layout
that places the panel's document. The elements are the ones whose table entry has `FollowsHudScale`.

- Relative to the interface scale. The layout works in frame pixels, so 150 percent at a frame scale of 1 (1920x1080) and
  at a frame scale of 2 (3840x2160) shows the same layout; the panel is 375 frame pixels wide at 150 percent.
- Rows. The panel shows the most cameo rows that fit above the bottom of the screen at its size (`Hud_Rows`), down to one.
- Sampling. With the pixel art scaling filter (the Graphics page's Scaling filter), a picture the game draws that the panel
  shows larger by a fraction, such as the cameo grid, the power bar and the credits and power symbols at 125 and 150 percent, is
  made at the next whole multiple of its pixels (`UIRmlSurfaceElementClass::Wanted_Magnification`) and sampled smoothly, as the
  filter does for the frame, so its pixels are of even size and its edges stay sharp. A whole scale, such as 100 and 200 percent
  at a whole frame scale, keeps point sampling, and so does the nearest filter. The button and tab icons and the readout
  symbols are resized to their size in window pixels ([Icon sheets](#icon-sheets)), and the chrome's lines are whole pixels
  ([The look of the panels](#the-look-of-the-panels)), so both are sharp at every size. The radar picture is drawn at the size
  of its box in window pixels, so it stays sharp at every size.
- Map. The map takes the whole screen, whatever the size; nothing of it is drawn at a lower resolution.
- Modern style only. The classic sidebar, the classic command strip and the classic credits ignore the value, as does the
  layout with no player settings (`HudLayoutInput::PlayerSettings` false), which the code-drawn counts and timers use.
- Without the framework. The value needs `HudFramework=yes`: the old drawing ignores it. The buttons are greyed while the
  switch is off. A change is previewed at once, undone by Back and kept by OK. Reset all parts leaves it as it is.

The script `hud-scale-layout` logs the layout at 100 and 150 percent, and `hud-scale-clicks` the panel's clicks and the band selection.

### Message size

`[Options] MessageSize=` (50 to 200 percent, or 0 for Auto, the default) sets the size of the message list at the top left of the
map: the chat, the announcer's and the mission's lines, and the chat line while it is typed. The Interface page's **Message size**
buttons set it to Auto, 100%, 150% and 200%. Auto draws each pixel of the game's font at least 1.5 screen pixels high, so it is
150 percent at an interface scale of 1 (1366x768, 1920x1080) and 100 percent at a scale of 1.5 or more (3840x2160).

- With and without the framework, and in both interface styles. The code draws the list at 100 percent only, so at any other
  size `UIHudClass::Update` puts the message document up, with `HudFramework=no` too. The value multiplies the element's own
  `Scale` (`HudLayoutClass::Applied_Settings`).
- Wrapping. The list breaks its lines by the width the document gives each letter (`UI_Hud_Message_Char_Width`), since the
  modern style's letters are wider than the game's own, so a line ends left of the build panel at every size. A line that was
  broken stays broken when a smaller size is picked while it shows.
- The classic interface style prints in the game's font. A size that is no whole multiple of the font uses a copy of it
  enlarged smoothly, so that its strokes keep one width.

The scripts `message-size`, `message-size-classic` and `message-size-4k` log the lines, their places and the panel's edge.

### The Interface page

The Interface page of the settings screen arranges the HUD by dragging. It is made from the element table and the presets
table (`Hud_Layout_Presets` in `code/hudelements.cpp`); no element has code of its own on it. It is a tab of the Settings
screen in the modern menu style. In the classic menu style it opens from the Interface layout button of the options page at
the main menu, and from the Interface button of the in-game Options. The page is a stage, where the elements
are moved, and a panel at the right edge.

#### The stage

In a game the stage is the screen itself, over the real HUD. At the main menu it is a mock of the screen at the current frame
size, in the interface style the page has chosen, fitted into the room between the tab column and the panel: each element
that takes settings is a filled box, the elements that take none are darker boxes, and an element that covers more than a
quarter of the screen, such as the performance overlay's area, is an outline only.

Each element that takes settings and is listed (below) is a box on the stage. The boxes stand in table order, so a part of the
build panel stands over the panel and takes the press, except that an element covering more than a quarter of the screen
stands under the rest, and the picked element stands over all of them, so a press on it drags it even where one of its parts
lies over it. Every state reads without colour:

| State | How it shows |
|---|---|
| Pointed at, or holding the keyboard | A solid white outline on a black edge, and the element's name in a framed tag as wide as the text. |
| Picked | A dashed rectangle with a bracket at each corner, drawn in white with a black edge; the name tag with a thicker frame and bold text; a square handle at one corner. |
| Locked (its settings do nothing now) | Dimmer, and the name ends with "(locked)". It takes no drag and has no handle. |
| Lined up during a drag | A white guide line with a black edge across the stage, and the panel names the line. |

The name tag stands 9 dp clear of the element, so it never covers the handle: above the element, under it within 34 dp of
the stage's top, or inside an element taller than half the screen. It starts at the element's left edge, or ends at its right
edge when the element's centre is in the right half of the screen, so it stays on the stage.

- Press and drag. A press on a box picks the element and starts a drag. The offsets follow the pointer in whole interface
  units, at the mock's scale at the menu. An edge or the centre of the element lines up with a line of the screen within 6
  units and with a line of another element within 4: an edge of the screen with the same edge of the element and the screen's
  centre with its centre, and the edges and the centre of every other element on the stage, except those inside the dragged
  one, which move with it. The 4 units are less than the 6 the built-in layout leaves between elements, so an element dragged
  from its own place does not jump onto its neighbour, and an axis the pointer has not moved along does not line up. Either edge of the element meets either
  edge of another, so two elements can line up or meet; a centre meets only a centre. At least 16 units of the element (or all
  of a smaller one) stay on the screen. A part of the build panel is outlined and dragged by its frame, so the frame lines up.
- Resize. The handle stands at the corner away from the edges the element's place is held by, so the timers, held by
  their bottom left corner, have it at the top right. Dragging it changes the element's `Scale` by the share its box grew along
  the axis the pointer moved further, in steps of 5 percent, within the setting's limits; the held edges stay where they are.
- Keys. Tab moves the keyboard from box to box in the order above, and the box that takes it is picked. The arrow keys move
  the picked element 1 unit, and 10 with Shift; plus and minus change its size by 5 percent, and 25 with Shift. Keys move
  without lining up.
- Small elements. An element with no size now, such as the timers with none running, is a box of 48 by 14 units held to
  the same edge.

The Classic panel art switch (`PanelArt`, [above](#classic-panel-art)) stands in the panel above the selected part, greyed until the
document-drawn HUD is on. A change previews at once and reverts on Back.

#### The panel

While the `HudFramework` switch is off, only the Layout, the Movable HUD row and Message Size show, with the Back and OK buttons:
nothing else on the page does anything then. The stage shows where the parts of the chosen layout stand, and none of them can
be picked. HUD size is among the hidden controls because only the documents scale; the code draws its panel at one size.

From the top, with the switch on:

- a line on how to drag, resize and use the keys;
- Layout: a button for each preset, with "In use" under the name of the one in use and a thicker frame, or "Apply". A line
  under them says "In use:" and the preset, or that the layout is the player's own and in which interface style. In a game, a
  second line says when the chosen interface style takes over (below);
- while the `HudFramework` switch is off, a **Movable HUD** row with an Enable button that ticks the switch;
- HUD size: the buttons 100%, 125%, 150% and 200%, each with "In use" or "Apply" under it and a thicker frame on the one in
  use ([HUD size](#hud-size));
- Message Size: the buttons Auto, 100%, 150% and 200%, in the same form ([Message size](#message-size));
- Selected part: the picked element's name, its description (the table's `Description`), the reason its settings do
  nothing when they do nothing, a line with its place in interface units, size and opacity, such as "Left 6, top 654 of
  1280 x 720, size 100%, opacity 100%.", and after a drag that lined up, which line it lined up with. Then its size, opacity
  and shown controls, each only when the element's `Settings` field names it, from the same generated rows the settings file
  keys are made from; then the **Position** fold, closed when the page opens, with the horizontal and vertical position;
  then Reset part and Reset all parts;
- All parts: the elements whose `Settings` field is not empty, in table order, named by `Label` (an entry without one gets
  its `Name` with the dashes turned to spaces). An element whose settings do nothing is dimmer and tagged "locked"; its reason shows only under Selected part.
  The build panel's parts are listed only while the `HudSeparateParts` switch on the page is ticked, under the build panel,
  indented and marked by a bar at their left; unticking it takes them off the list and the stage and picks the build panel if a
  part was picked;
- the **Advanced** fold, closed when the page opens, with the `HudFramework` and `HudSeparateParts` switches, each labelled as
  experimental, from their rows in `Settings[]`; the second is greyed while the first is off;
- the description of the control under the pointer, and Reset to defaults, Back and OK.

The reasons are "Turn on Movable HUD to use these settings." while the switch on the page is off, a note that the
classic interface draws the element itself when its kind in the interface style is `old`, and a note that the interface style
does not show the element when it is absent there, as the classic sidebar is in the modern style. The credits' settings apply
in the classic style only, and the modern page gives the reason that the build panel shows them as part of its readouts.

Reset part puts back the picked element's defaults, and Reset all parts puts back every element's and every part's,
whatever the list shows: the parts of the build panel and the elements the interface style does not show are reset too.
Neither changes the two switches or the interface style.

Reset to defaults puts back all the page shows: every element, the HUD size, the message size, the panel art, the two switches
and the interface style. While the movable HUD is off it leaves the elements, the HUD size, the panel art and the parts switch
alone, as the page hides them. It changes no setting of another page, apart from the interface style, which the
Graphics page shows too. A reset is kept by OK and undone by Back, like any other change on the page.

#### Presets

| Preset | Interface style | Elements |
|---|---|---|
| Modern compact | Modern | Every element at its defaults. |
| Classic sidebar | Classic | Every element at its defaults. |

A preset puts every element back as Reset all parts does and picks its interface style. A preset reads as in use while the
chosen style is its style and every element is at its defaults; a mod's defaults count as the defaults. The interface style is
the choice of the Graphics page's Modern interface box, so a preset changes that box and that page's quality preset
follows it. The Interface page opened on its own, in the classic menu style, keeps the choice itself and OK writes it. The
style takes effect as a change of that box does: when the settings close at the main menu, where the mock shows the chosen
style at once, and on the way back to the main menu in a game, where the page says so and the stage keeps the running style.

#### Live changes, saving and fit

The sliders' ranges change with the element picked, and a slider that clamps a value its document gave it reports a change. The
page's view drops changes reported while the shell updates the document or before the page is shown (`IgnoreModelChanges`), so
opening the page or picking an element never rewrites a stored setting (`interface-page-open-keeps`).

Each change goes through the settings preview hook: the page previews the changed key, so the element moves, grows or
fades on the screen as the control moves or the box is dragged, and Back reverts every preview. OK keeps the settings of every
element and the switches, and the settings are saved when the Settings screen closes.

In a game in the modern menu style the page is a tab column at the left edge and the settings panel at the right. When the
picked element reaches under the tab column, both go to the right edge, the tab column beside the panel; when it reaches
under the panel, both go to the left edge, the panel beside the tab column. An element under both leaves the page where
it is (`interface-page-dock`). An element under the panel that is not picked is reached from the list.

The page fits at 1280x720, 1920x1080 and 3840x2160, in the menu and in a game: the Back and OK buttons stand at the
panel's bottom edge, each slider's value stays inside the panel, and the element list takes the height the rest leaves, down
to three rows. Below that the part above the footer scrolls. `interface-page-fit` and `interface-page-fit-ingame` pin the
boxes with `ui inside`.

The scripts `interface-reset-moved`, `interface-reset-parts-toggled`, `interface-reset-stored`, `interface-reset-dragged` and
`interface-reset-drag-end` pin Reset all parts and Reset part, with the parts switch ticked, unticked after the moves and
off while the settings file already holds moved parts.

The autotest menu steps `ui hudlayout`, `ui drag` and `ui settingsfile` check the page ([AUTOTEST.md](AUTOTEST.md)); the
scripts are `interface-page-menu`, `interface-page-disabled`, `interface-page-ingame`, `interface-page-classic` and
`interface-page-classic-ingame`, `interface-page-classic-sidebar`, `interface-page-dock`, `interface-arrange-menu` (a drag and
a resize on the mock, Reset part and the presets with the Graphics page's box) and `interface-arrange-keys` (the keys,
Tab and a drag that lines up with the command bar, in a game) in `tests/autotest/`, and the presenter's unit test in
`tests/uishell`.

## Restyling the HUD from a mod

A mod changes where the HUD's elements stand and how they look from data alone. Everything here applies only with
`HudFramework=yes`; with it off the built-in table, defaults and colours are used, whatever a mod ships. A mod that ships
nothing of this changes nothing.

### The layout file

The game reads `hud.ini` from the data directory first, then the file each active mod names with `Hud=` under `[Mod]` in
its `mod.ini` (a path relative to the mod's folder, such as `Hud=hud.ini`), in mod order. A later file overrides an
earlier one key by key, and every file overrides the built-in table. The files are read once, when the mods are installed
at start-up, and mods change only at a restart, so nothing reads them while a game runs. They never reach the simulation,
saves, replays or the network, and the mod signature a lobby compares leaves them out.

An element's section is its table name, such as `[command-bar]`. Names and values are not case sensitive.

| Section | Keys |
| --- | --- |
| `[<element>]` | `Layer` (0 to 200): the drawing order. `DefaultOffsetX`, `DefaultOffsetY` (-4096 to 4096), `DefaultScale` (25 to 400), `DefaultOpacity` (0 to 100), `DefaultVisible` (`yes` or `no`): the element's settings before the player changes them, only for the settings the element takes. |
| `[<element>.Modern]`, `[<element>.Classic]` | The placement in that interface style: `Absent`, `Tip` and the axis keys below. |
| `[Colors]` | `Fill`, `Well`, `WellLine`, `Flash`, and `Side0Border`, `Side0Shade`, `Side1Border`, `Side1Shade`, `Side2Border`, `Side2Shade` for the Allies, Soviets and Yuri, each as `red,green,blue` from 0 to 255. A side whose rules give it an interface colour keeps that colour. |

Each axis key starts with `X.` or `Y.`:

| Key | Values | Meaning |
| --- | --- | --- |
| `Target` | `screen` or an element name | What the element is anchored to. |
| `TargetEdge` | `start`, `center`, `end` | The edge of the target. |
| `Edge` | `start`, `center`, `end` | The element's own edge held there. |
| `Offset` | -4096 to 4096 | Interface units from the target's edge. |
| `Length` | `fixed`, `match`, `to`, `map` | How the length is found: `Size` pixels, the length of `SizeTarget` plus `Size`, up to `SizeEdge` of `SizeTarget` plus `Size`, or the map's shape. The built-in measured and per-row lengths cannot be chosen, but `Length=fixed` replaces one. |
| `Size`, `SizeTarget`, `SizeEdge` | -4096 to 4096, as for `Target`, as for `TargetEdge` | The numbers `Length` uses. A measured length takes `Size` only after `Length` is set. `match` needs an element for `SizeTarget`. |
| `Min`, `Max` | 0 to 4096 | The limits of a `map` length ([The radar box](#the-radar-box)). `Length=map` needs both axes of the element to use it: on the horizontal axis `SizeTarget` and `Size` give the widest the element is and `Min` the narrowest; on the vertical axis `Min` and `Max` give the shortest and the tallest, and `Size` the height while no map is loaded. |

`Absent=yes` takes the element out of that style. It works for an element the game draws as a document in that style and
the layout places, such as `messages`, `timers`, `fps`, `replay-label` and the modern `command-bar`; a settings page
lists it with the reason "This interface style does not show this element". `Absent=no` puts back the built-in placement. `Tip` is `none`,
`left-of-panel`, `above-element`, `above-hover-text` (one height of the element further up) or `under-pointer`.

Only an element the built-in table places by the layout in a style takes axis keys there, and only such an element can be
a `Target` or `SizeTarget`. The classic sidebar element (kind `game`, placed by the table) takes axis keys in `[sidebar.Classic]` like any other, and so does the classic command strip in `[command-bar.Classic]` and the classic credits in `[credits.Classic]`; the elements the old code places, such as the other parts of the sidebar, keep their placement. `Absent=yes` is refused for the sidebar, since `Absent` works only for document elements, and for the classic command strip and the classic credits, since the game draws them when their documents are not up.

A key or section the reader does not know, a value out of its range or of the wrong form, and a rule that cannot work
is logged as an `INI check:` line naming the file, section, key and value, and the built-in value stays. A rule that
anchors an element to itself or round a loop of elements is put back to the built-in rule for the elements the file
changed, and logged. A file larger than 64 KB, more than 160 sections, or more than 64 keys in a section is cut off at
that limit. The log lists the first 100 findings of a file. The key list is checked by the reader, not by
`inicheck-catalog.tsv`. The test mods in `tests/autotest/hud-mod-*` show each case.

The settings the player sees stand on top of the mod's defaults. A key the player has not changed takes the mod's
default, Reset part on the Interface page returns the mod's default, and a saved settings file leaves out a value
that equals the mod's default, so a mod's change of default reaches a player who never moved the element. A player's
own value, including one equal to the built-in default, stays in the file.

The build panel's parts (`button-row`, `radar`, `readouts`, `build-area`) take the `Default` keys too. Their defaults apply only
while `HudSeparateParts` is on; with it off every part stays in the panel ([Moving the panel's parts](#moving-the-panels-parts)).

### Documents and styles

The HUD documents and their rules go through the same file search as the menu documents. A file in a mod's folder with the
name of one in `ui/`, such as `hud.rcss`, `hudlines.rcss`, `hudtimers.rml` or an image, is read in its place, a later mod's
ahead of an earlier one's. The replacement stands in for the whole file, so a mod copies ours and changes it. A document
keeps the data model names it binds. The default documents keep shapes and symbols beside colour, and a mod that restyles
them should as well.

The panels' chrome is in `hud.rcss` (`.chrome` and its layers, and the buttons' states under `.key`), the places of the build
panel's own parts and the readouts' text are in `hudpanel.rcss` (`.readout`, `.mark`), and what the parts show is in `hudlook.rcss`
(`.strip`, `.well` and its layers, `.cell`, `#bezel`, `.bracket`; [The look of the panels](#the-look-of-the-panels)). A mod that
only wants another look replaces `hudlook.rcss` and `hudframes.png`. Their lengths are in em
of the chrome's unit ([The look of the panels](#the-look-of-the-panels)), so a restyled line keeps whole pixels at every HUD
size. The icons are replaced by their files ([Icon sheets](#icon-sheets)).
### Elements a mod adds

Not built. The plan is a section such as `[Element:<name>]` with `Document=<file>.rml`, placed by the same keys, whose
document binds a fixed read-only data model: the credits, the power made and used, the game time, the superweapon timer
lines, and the player's side and colour. It would take no scripts and write nothing to the game. The table would need room
for entries beyond `HudElementId`, which its arrays and the settings sections do not have yet.

## Spectator view

A person who watches gets an interface of their own in the modern interface style, in place of the build panel and the command bar. `Is_Watching_Match` (`code/watchview.h`) says who that is: a person in a Spectator's seat in a skirmish, a LAN game or the online room, anyone while a replay plays, and a player who was beaten or surrendered in a network match that others play on, once no person allied with them is left in it. While an ally plays, the tables would tell their side the enemy's money and production, so the beaten player keeps the build panel and the whole map. The match's last defeat changes nothing, since the score follows. A player beaten in coach mode keeps the build panel and the allies' view. The classic interface style keeps its sidebar for a spectator.

| Part | Element | Where |
|---|---|---|
| Options button | `watch-options` | Top left. It opens the options as the build panel's button does. |
| Page picker | `watch-pages` | Right of the Options button. |
| Table | `watch-table` | Under both, one row for each player. |
| Match clock | `watch-clock` | Top centre, with the replay label at its right while a replay plays. |
| Skip buttons | `watch-skip` | Left of the match clock while a replay plays: `-1 min`, `+1 min`, `+5 min` and `Go to`, which reads `Cancel` during a skip. Those that find no room right of the page picker are left out, `Go to` last. [REPLAYS.md](REPLAYS.md#skipping-ahead) says what they do. |
| Timeline | `watch-timeline` | Bottom centre while a recording plays: the time played, a track that a click or a drag sends to another moment, and the length of the match. [REPLAYS.md](REPLAYS.md#going-back) says what its parts are. A match watched live has none. |
| Minimap | `watch-panel`, `watch-radar` | Top right. The radar is always on. |
| View menu | `watch-views` | Under the minimap: Whole map, or one player. A list that would run past the bottom of the frame shows what fits, and the wheel scrolls the rest. |
| Values | `watch-values` | Under the view menu: what the selected objects cost, for each owner. |
| Notice | `watch-out` | Bottom centre, only for a player who is out: "You are out", "Watching the match" and a Leave Match button, which opens the leave question. |
| Card | `watch-card` | Bottom right: the picture, name, kind, owner, cost and strength of one selected object. |

A player who is out without this interface, because of the classic style, coach mode or an ally who still plays, reads "You are out. To leave: Options, Leave Match" at the top of the map for the rest of the match, in the place of the replay label (`Match_Label_Text`).

The elements are entries of the element table whose `Audience` is `SPECTATOR`; the elements a watcher does not get have the audience `PLAYER`, and `HudLayoutClass::Place` answers `ABSENT` for an element of the other audience. One document, `ui/hudwatch.rml`, draws them all, also with `HudFramework=no`; the tooltip's document is then up too, so that a tooltip stands over the table. With `HudFramework=yes` they follow the HUD size. The messages and the frame rate counts stand under the table.

### The table

A row shows a mark in the player's colour, the country's flag, the name and the figures, on the player's colour darkened as far as white text on it needs (a contrast of at least 5.5, `Watch_Row_Color`). Players who share a name, as computer players do, get a number. The name of a beaten player is struck through, and the row of the player whose view is shown has a white edge.

| Page | Columns |
|---|---|
| None | No table |
| Basic | Cash, Power (used/made, with "!" when the base uses more than it makes), Kills, Losses, Score, APM, Camera |
| Economy | Income/min, Harvested, Spent, Harvesters, Refineries, Oil derricks |
| Combat | Destroyed and Lost (what the objects cost), Units killed, Units lost, Bldgs killed, Bldgs lost, Army value |
| Army | A picture with a count for each kind of unit the player has, the most valuable kind first, and "+3" for kinds that find no room |
| Production | Buildings, Defense, Infantry, Vehicles, Ships, Aircraft: a picture of what each queue builds, or a dash |
| Support powers | A picture for each superweapon and support power the player has |

On the Production page a picture reads the percent built, "Hold", "No cash" or "Ready", has a bar under it as far as the item is built, and counts at its corner the items that wait behind it, as "+2". A player builds with one factory for each queue. A computer player builds with one on each producing structure, so the item furthest along shows and the others count as waiting. On the Support powers page a picture reads the time left, "Ready", "Hold" (low power or a lost structure) or "Active", with a bar as far as it is charged. A power that has no cameo (`SW.ShowCameo=no`) is left out, and the page is as wide as the longest list, up to 16. The words tell the states apart, so none rests on a colour.

`Watch_Pages` in `code/watchtable.cpp` holds the pages. A new page is a value of `WatchPage`, an entry there with its columns (each a text or a picture) or its list of pictures, and a name for the settings file in `code/optionsettings.cpp`. The page shown last is kept as `[Options] SpectatorPage`.

The table takes at most two fifths of the screen's height. Players who do not fit are reached with the mouse wheel over the table, and a bar at its right edge shows the place in the list: at 1280x720 the text pages show 12 players at a time, and at 1920x1080 all 16.

What the figures count:

- Kills, losses, score and money spent are the figures the game keeps for each house, as the score screen reads them. An object taken over counts as a loss of its old owner and a kill of its new one, as there.
- Harvested, income, the values destroyed and lost and the APM are counted by `code/watchstats.cpp` from the calls `Watch_Note_Harvest`, `Watch_Note_Income`, `Watch_Note_Kill`, `Watch_Note_Loss` and `Watch_Note_Event` in every match but a campaign mission's, so a player who is beaten finds the figures of the whole match. They are not saved, so after a saved game is loaded they start from zero.
- Income is the ore delivered and other money earned (oil derricks, crates, theft, bounties) in the last minute. Money returned for a sale or a cancelled order is not income.
- APM is the person's orders in the last minute. An order to a group is one, and a computer player shows "-", since its orders are not events.
- Camera is the person's camera moves in the last minute: scrolls, clicks on the minimap and jumps to a group, a bookmark, an event or the base. A scroll that goes on is one move. Each machine counts its own player's (`code/cameramoves.h`) and sends the number at most every 60 frames as a `CAMERA_MOVES` event, which does nothing but add it to the table. A replay keeps the event. Moves are not counted into APM.
- Army value leaves out ore miners and construction vehicles. Units inside transports and buildings count.

The match clock follows the frames in a skirmish and a replay, at the length the game speed (in a network match's replay the frame rate) gives a frame, so a replay played fast shows the time of the match. In a network game it is the time played.

### Whose view the screen shows

`View_House` is the house whose shroud, fog, sensors and spies the screen shows: the player the view menu names, else the local player. `View_Sees_All` holds for a watcher of the whole map and for a player who has been given the map. Drawing, the radar, the pointer and positional sounds ask these; the simulation must not. The game keeps the shroud of every house on every machine, so the view of a player is that house's own shroud, and a view changes nothing in the match. Two limits remain: a gap generator does not shroud the map for a computer player, so its view shows none, and with the fog of war on, buildings remembered under the fog are not drawn in another player's view.

A watcher selects the units of any players together with a selection box. Selecting gives no orders and springs no triggers.

### Checks

`tests/watchtable` pins the pages, the text, the sizes at four screen sizes and with 2 to 16 players, the colours and the rates. `spectator-view-pages` and `spectator-view-16` open every page and save pictures, `spectator-view-clicks` works the menus, the minimap and a selection box by mouse, `spectator-view-refused` and `spectator-view-coach-beaten` check that a person who plays gets none of it, not even beaten in coach mode, `spectator-view-net-watch` runs a spectator in a network match, `spectator-view-out-beaten` beats a player whom others outlive, `lan-out-host` has a LAN player surrender and watch, and `tests/replay/playback-spectator-view.txt` changes pages, views and the selection during a replay that must still match its recording.

## Debug console

The debug console is a window over the running game that works the cheats of `code/debugmode.cpp`. It opens only while `Debug_Mode_Active()` holds, which is single-player games with the Debug mode setting on, and it closes when that stops. The game keeps running behind it, and `Point_Over_Map` takes no map click inside it. The key command `DebugConsole` (Ctrl+Shift+C), its X button and the Open debug console button on the Debug tab of the settings open and close it; the button shows only while a game runs, and acts as OK on the page before it opens the window.

| Part | File | What it does |
|---|---|---|
| Action table | `code/debugactions.cpp` | One row for each switch, button or choice, with its tab, group, label, tip and the functions that read and run it. The window, the keys' cheats and the tests use the same rows. |
| Presenter | `code/debugconsole.cpp` | Builds the view of the shown tab, answers the window's clicks (`show`, `run`, `choose`, `step`, `yes`, `no`, `alloff`, `page`, `pick`, `search`, `aibuild`, `aiattack`, `aigive`, `close`) and keeps the tab, the page, the window's place and the search text for the session. It has no engine types, so `tests/debugconsole` runs it alone. |
| Lists | `code/debuglists.cpp` | What the Superweapons, Unit spawner and AI tabs list, how each cameo is drawn, and what a click does. |
| Spawner | `code/debugspawn.cpp` | The filter, owner, count and armed type. `Debug_Spawn_Click` places the type; the map's left click, right click and Escape go to it first while a type is armed. |
| Window | `code/ui/hud/uihuddebug.cpp`, `ui/huddebug.rml`, `ui/huddebug.rcss` | The document in the Bracket look, 460x440 frame pixels, placed from the model and dragged by its title bar. It is not an entry of the HUD element table, so a mod's `hudlayout` file cannot move it. |

The tabs are General, Combat, Superweapons, Unit spawner and AI. A switch shows its state as the word ON or OFF and by which half of its badge is lit, and a chosen preset by a bar and a brighter face, never by colour alone. The footer shows `Active:` and the cheats that are on, or the answer to the last click on a list, or the reason a placement was refused. Reset All turns every switch off and the multiplier to 1x.

Cameos are drawn from the game's own cameo shapes or PCX pictures onto one sheet of eight slots and sent to the document's picture elements, so they follow the palette and the interface scale. The sheet is redrawn when the page or the tab changes.

The console keeps nothing in saves, and `Debug_Cheats_Reset` clears it on a new game and a load. With every switch off no new random number is drawn and no checksum changes: the damage multiplier returns early at 1x, and the AI checks return early while no computer player is stopped.

At interface scales that are not whole numbers the document uses the next whole pixel size for its lengths, so the window is somewhat wider in frame pixels than 460 and is clamped to the frame as before.

## Checks

We check the interface in game with screenshots from the autotest runner (`-ShotDir`) at 1920x1080
and at 1280x720, plus the campaign wins, since every mission is played through it.

## Open questions

- Cameo size. The game's cameos are 60x48, so three columns make a panel 250 pixels wide.
  `[Video] InterfaceScale=` enlarges the panels with the rest of the frame (2x at 2160 lines), while
  the map keeps the screen's own detail. Whether 1080p wants a 1.5x panel, closer to OpenRA's look,
  is still open.
