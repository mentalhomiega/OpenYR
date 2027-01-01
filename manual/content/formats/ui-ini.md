---
format_id: ui-ini
title: UIMD.INI
summary: Sets how a selected object's order lines, a firing vehicle's sighting laser and a control group number are drawn, which title menu buttons are shown, and which player colors the lobbies offer.
kind: file
source_files:
  - code/uicontrol.cpp
  - code/init.cpp
filenames:
  - UIMD.INI
key_scopes:
  - file: ui.ini
    section:
      kind: literal
      name: Ingame
  - file: ui.ini
    section:
      kind: literal
      name: Pips
related:
  - type: system
    id: action-lines
  - type: format
    id: opents-ini
  - type: using
    id: configuration-files
---

The file is optional and every key has a default, so a file names only what it changes. The order-line and sighting-laser keys go in `[Ingame]`, and the control group number keys go in `[Pips]`. The values below are examples.

```ini title="UIMD.INI"
[Ingame]
AlwaysShowActionLines=yes
MovementLineDashed=yes
MovementLineColor=0,255,0
NavComQueueLineThick=yes

[Pips]
UnitWithPipGroupNumberOffset=-4,-15
```

Write a color as three numbers from 0 to 255 for red, green and blue, separated by commas. A color value that does not start with three comma-separated numbers keeps the default. Anything after the third number is ignored. [Action lines](/systems/action-lines/) explains what each line is and when it is drawn.

## Title menu buttons

`[UISettings]` changes what the title menu buttons do. Each key names one button and takes an action. A key that is absent, or any other value, leaves the button as it is.

| Key | Menu | Button |
| --- | --- | --- |
| `SinglePlayerButton` | Main | Single Player |
| `NetworkButton` | Multiplayer | Local network (LAN) |
| `MoviesAndCreditsButton` | Main | Movies (Movies & Credits in the classic menu style) |
| `CampaignButton` | Single Player | Campaign |
| `SkirmishButton` | Single Player | Skirmish |
| `SneakPeeksButton` | Movies | Sneak Peeks |
| `PlayMoviesButton` | Movies | Play Movies |
| `ViewCreditsButton` | Credits screen | Original Credits |

| Action | Effect |
| --- | --- |
| `default` | The button works as usual. |
| `disable` | The button stays in the menu and cannot be clicked. |
| `hide` | The button is left out of the menu. |
| `message` | A click shows a message box with the string table text `TXT_<KEY>_MSG`, where the key is the button's key in capitals, such as `TXT_VIEWCREDITSBUTTON_MSG`, and the menu shows again. |
| `credits` | A click starts the credits. |
| `sneakpeek` | A click starts the sneak peek movie. |

```ini title="UIMD.INI"
[UISettings]
CampaignButton=hide
ViewCreditsButton=message
```

The menus read the actions each time the player enters them, from the file read last. A mod's [`FollowMenuButtons=no`](/formats/mod-ini/) makes the menus ignore them. The CnCNet button has no key, and a key for the Westwood Online button, `WWOnlineButton`, is read but there is no such button to change.

## Campaign list

`[UISettings]` also changes the campaign list. [`ShowDebugCampaigns`](/keys/showdebugcampaigns/) adds the campaigns marked `DebugOnly=yes` to it. When a campaign in `BATTLEMD.INI` has a [`Summary`](/keys/summary/#scope-campaign), the list shows its text under the difficulty unless [`ShowSummary=no`](/keys/showsummary/) turns that off. [`CampaignListSize`](/keys/campaignlistsize/) sets how many campaigns the list shows without scrolling.

## Briefing page

The page that a mission with [`ShowBriefing=yes`](/formats/missionmd-ini/) opens with takes two labels from `[UISettings]`, as with Phobos: `ShowBriefingResumeButtonLabel` for its button, `GUI:Resume` when omitted, and `ShowBriefingResumeButtonStatusLabel` for the button's tip, `STT:BriefingButtonReturn` when omitted.

## Dialog colors

`[UISettings]` also sets the colors of the controls in the classic dialogs, as Ares does. A key the file leaves out keeps the color of the dialog's color scheme. Each value is written like the other colors, as red, green and blue from 0 to 255.

| Key | Effect |
| --- | --- |
| `Color.Border1` | The light edge of a box: the top and left edge of a raised box, the bottom and right edge of a pressed one, and the outline of a list or dialog box. Disabled controls keep their grey edges. |
| `Color.Border2` | The dark edge of a box: the bottom and right edge of a raised box and the top and left edge of a pressed one. A list or dialog box has no dark edge to change. |
| `Color.Text` | The color of the text on buttons, lists, edit boxes and dropdown lists. The in-game messages keep the color of the house they are about. The text is printed in the palette color nearest to it. A dropdown list in observer mode never takes it. |
| `Color.Selection` | The background of the selected entry of a list or dropdown list. A dropdown list in observer mode never takes it. |
| `Color.<kind>.Selection` | The selected-entry background for one kind of control, in place of `Color.Selection`. The kind is `List`, `Combobox` or `Observer`. `Observer` is read, but no observer dropdown uses it yet. |
| `Color.Disabled` | The text color of a disabled list or dropdown list. Disabled buttons and observer dropdowns never take it. A disabled control without a color keeps the one its scheme gives it. |
| `Color.<kind>.Disabled` | The text color of a disabled control of one kind, in place of `Color.Disabled`, and the only way to color a disabled button or observer dropdown. The kind is `Button`, `Label`, `List`, `Checkbox`, `Combobox`, `Observer` or `Slider`. `Label`, `Checkbox`, `Observer` and `Slider` are read, but no control of those kinds prints text with them yet. |
| `Color.<kind>.Text` | The text color for one kind of control, in place of `Color.Text`. The kind is `Button`, `Label`, `List`, `Checkbox`, `Combobox` (dropdown lists), `Observer` (dropdown lists in observer mode), `Groupbox`, `Slider` or `Edit`. `Label`, `Checkbox`, `Observer`, `Groupbox` and `Slider` are read, but no control of those kinds prints text with them yet. |

```ini title="UIMD.INI"
[UISettings]
Color.Border1=167,190,197
Color.Border2=104,122,128
Color.Text=255,255,0
Color.Selection=255,0,0
Color.Disabled=159,0,0
```

## Lobby colors

`[Colors]` lists the colors the skirmish and network lobbies offer. Without the section the lobbies offer the eight stock colors. `Count` is the number of colors listed, from 8 to 16, and a value outside that range is held to it. Slot `N`, from 1 to `Count`, takes three keys:

| Key | Effect |
| --- | --- |
| `SlotN.ColorScheme` | The scheme from the rules' `[Colors]` that a player who picks the slot is drawn in. |
| `SlotN.DisplayColor` | The swatch the lobby shows, as red, green and blue from 0 to 255. |
| `SlotN.Tooltip` | A string table label for the name the lobby shows. |

`Observer.ColorScheme` sets the scheme of a spectator. A key left out keeps the default for its slot. The first eight slots default to the stock colors, their swatches and their names. Slots 9 to 14 default to the schemes `NeonBlue`, `LightBlue`, `Yellow`, `Green`, `Red` and `Grey`, and slots 15 and 16 to `LightGrey`. Without a tooltip or a scheme of their own, slots 9 to 16 are named Lilac, Light blue, Yellow, Emerald, Brown, Grey, Light grey and Dark blue. A slot with a scheme and no tooltip is named after the scheme, with its words apart, so `LightBlue` shows as Light Blue. A scheme the rules do not define leaves the slot in the stock scheme for its position.

```ini title="UIMD.INI"
[Colors]
Count=14
Slot1.ColorScheme=Teal
Slot1.DisplayColor=0,128,128
Slot2.ColorScheme=Red
Slot2.DisplayColor=255,0,0
```

The lobbies, the color picker and the game use the same list, so a color index means the same slot everywhere. The color-blind safe view replaces only the first eight slots; a later slot keeps its own scheme.

## Control group numbers

An object whose pips are drawn also shows its group number when its group is one of the ten the player's control groups use. The number is the group's key, `1` to `9`, or `0` for the tenth group, printed in a black box edged in the owner's color. Eight `[Pips]` keys set where it is printed, one pair for each kind of object:

| Object | Without pips | With pips |
| --- | --- | --- |
| Vehicle | [`UnitGroupNumberOffset`](/keys/unitgroupnumberoffset/) | [`UnitWithPipGroupNumberOffset`](/keys/unitwithpipgroupnumberoffset/) |
| Infantry | [`InfantryGroupNumberOffset`](/keys/infantrygroupnumberoffset/) | [`InfantryWithPipGroupNumberOffset`](/keys/infantrywithpipgroupnumberoffset/) |
| Structure | [`BuildingGroupNumberOffset`](/keys/buildinggroupnumberoffset/) | [`BuildingWithPipGroupNumberOffset`](/keys/buildingwithpipgroupnumberoffset/) |
| Aircraft | [`AircraftGroupNumberOffset`](/keys/aircraftgroupnumberoffset/) | [`AircraftWithPipGroupNumberOffset`](/keys/aircraftwithpipgroupnumberoffset/) |

An object uses the "with pips" key when its type's pip row, which [`MaxPips`](/keys/maxpips/) describes, has a length other than zero. A type with [`PipScale=Ammo`](/keys/pipscale/) and the default unlimited [`Ammo`](/keys/ammo/) counts as having pips even though it draws none.

Each value is two whole numbers, a horizontal and a vertical offset in pixels, separated by a comma. Positive values move the number right and down. The offset is measured from the point the object's pips are laid out from, and the number's top-left corner is placed there:

- for a structure, or a vehicle with [`IsCoreDefender=yes`](/keys/iscoredefender/#scope-unittype), that point is the left-hand corner of its footprint at ground level;
- for any other object, it is 10 pixels left of and 10 pixels below the object's position.

The defaults are `-4,-36` for vehicles, structures and aircraft and `-4,-39` for infantry, whether or not the type has pips, which puts the number beside the left end of the health bar. A value that does not start with two comma-separated numbers keeps the default, and anything after the second number is ignored.

Vinifera reads the same eight keys from `[Ingame]`, so move them to `[Pips]` when reusing a Vinifera file. Setting all eight to `-8,-33` gives the position Twisted Insurrection uses.

## When the file is read

The game reads the file at startup, after it registers the game archives. It reads the file again each time a scenario or saved game loads, after mounting the archives of the player's side, so a copy inside a side's archive applies to games played as that side. It reads the file once more when a match ends and the menus return, after mounting the [no-side archives](/formats/mix/#theater-side-and-speech-archives). Each read starts from the defaults, so only the keys in the copy read last take effect.

The file is opened through the game's file search, so it may be a loose file in any folder the game searches or be inside an archive. A loose copy is used ahead of an archived one. [OPENTS.INI](/formats/opents-ini/#the-order-files-are-searched-for-in) lists the folders and the order they are searched in, and its [`[Files]` section](/formats/opents-ini/#the-files-it-reads) can change the file name.
