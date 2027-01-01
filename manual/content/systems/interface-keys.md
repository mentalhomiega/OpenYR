---
title: Interface keys from Phobos
summary: "Phobos keys for tooltips, sidebar counters, timers, structure placement, selection, commands and mission texts."
category: interface-controls
keys:
  - WarheadParticleAlphaImageIsLightFlash
  - LightFlashAlphaImageDetailLevel
  - Particle.AlphaImageIsLightFlash
related:
  - type: system
    id: sidebar
  - type: system
    id: superweapons
---

These keys follow the Phobos documentation. They change what one player sees and no object of the match, apart from the repair switch. A key says so when it works in the classic interface alone.

## The settings file of the player

Phobos reads some choices of the player from `[Phobos]` in the settings file. They work here too. A mod can bring a file of the same name in its folder, and its `[Phobos]` section gives the defaults. Keys that show more than the original game are off without a line: `ShowPlacementPreview` is on, but needs the key of the mod.

| Key | Effect |
|---|---|
| `ToolTipDescriptions`, `ToolTipBlur` | The descriptions in tooltips, and the blur behind them. |
| `ShowPowerDelta`, `ShowHarvesterCounter`, `ShowWeedsCounter` | With `no`, the counter of the mod stays hidden. |
| `ShowPlacementPreview`, `ShowDesignatorRange`, `ShowPowerPlantEnhancerRange` | The pictures and circles below. |
| `ShowGameTime`, `ShowGameTime.BoardOpacity` | The length of the match at the top right of the map. |
| `RealTimeTimers`, `RealTimeTimers.Adaptive` | Superweapon timers and tooltips count real seconds at the chosen speed, or at the speed the game reaches. |
| `ShowFlashOnSelecting` | A selected object flashes. |
| `SuperWeaponSidebar.RequiredSignificance` | The lowest significance that the superweapon column lists. |
| `HideLightFlashEffects`, `HideLaserTrailEffects`, `HideShakeEffects` | Hide flashes of light, laser trails and the shaking of the screen. |
| `SaveGameOnScenarioStart` | Saves a mission when it begins, once the opening scene gives the player control. |
| `MessageDisplayInCenter` and its keys | [Mission texts](#mission-texts). |

## Tooltips

These go in `[ToolTips]` of UIMD.INI unless the table says otherwise.

| Key | Effect |
|---|---|
| `ExtendedToolTips` | The tooltip of a cameo has the price, the time and the power on one line. |
| `CostLabel`, `TimeLabel`, `PowerLabel`, `PowerBlackoutLabel`, `SWShotsFormat` | String table labels in front of the numbers, and the text for the shots of a superweapon. |
| `MaxWidth` | The widest line in pixels. |
| `AnchoredToolTips` | The tooltip stands left of the sidebar. |
| `UIDescription` on an object type or a superweapon | The string table label of a description under the other lines. |
| `ToolTip.Background.Color`, `ToolTip.Background.Opacity`, `ToolTip.Background.BlurSize` in `[AudioVisual]` or a side | The box of the classic tooltip. |
| `MissingCameo` in `[AudioVisual]` | The cameo of a type that has none, as a shape or a PCX file. |

The modern interface keeps its own tooltip and adds the description. The blur shows where the game draws the map itself. Where the graphics card draws the map, the box is see-through without the blur.

## Sidebar

| Key | Effect |
|---|---|
| `WeedsCounter.Show` in `[Sidebar]` of UIMD.INI | A third counter, for stored weeds. |
| `Sidebar.PowerDelta.*`, `Sidebar.HarvesterCounter.*`, `Sidebar.WeedsCounter.*` on a side | `Offset`, the colors, and for power `Align`. `HideMaxValue` and `OnlyMaxValue` write one of the two harvester numbers. |
| `Harvester.Counted` | The counter counts this type, or leaves it out. |
| `ProducingProgress.Show` in `[Sidebar]` of UIMD.INI | A bar on each tab for what it builds. The mod brings TAB00PP.SHP to TAB03PP.SHP. Classic interface. |
| `Sidebar.ProducingProgress.Offset` on a side | The place of the bars. |
| `Sidebar.GDIPositions` on a side | The side has the button places of the first side. Classic interface. |
| `CreditsIndicator.Smooth`, `CreditsIndicator.MaxStep` in `[Sidebar]` of UIMD.INI | How the credits run to a new amount. |
| `SetTabBySelectingFactory` in `[General]`, `SetTabBySelecting` on a structure | Selecting a factory shows its tab. |
| `SuperWeaponSidebar.Significance` on a superweapon | Compared with the number the player asks for. |
| `DisableEmptySpawnPositions` in `[LoadingScreen]` of UIMD.INI | The loading screen has no black marks on free start positions. |

## Battlefield

| Key | Effect |
|---|---|
| `PlacementPreview` in `[AudioVisual]` and on a structure | A see-through picture of the structure stands at the placement cursor. |
| `PlacementPreview.Shape`, `.ShapeFrame`, `.Offset`, `.Remap`, `.Palette`, `.Translucency` on a structure | The picture. |
| `PlacementGrid.Translucency`, `PlacementGrid.TranslucencyWithPreview` in `[AudioVisual]` | The grid without and with a picture. |
| `ShowDesignatorRange` in `[AudioVisual]` and on a superweapon | While a superweapon is aimed, circles show its designators and the enemy inhibitors in plain view. |
| `ShowPowerPlantEnhancerRange` in `[AudioVisual]` | While a power plant is placed, circles show the structures near the pointer that raise its output. |
| `SelectionFlashDuration` in `[AudioVisual]` | The frames that a selected object flashes. |
| `SuperWeaponTimer.Percentage` in `[AudioVisual]`, `ShowTimer.Percentage` on a superweapon | The timer shows how far the charge is, in percent. |
| `ShowTimer.Priority` on a superweapon | Timers with a higher number come first. |
| `ShowGameTime` in `[General]` | With `no`, players cannot show the length of the match. |
| `WarheadParticleAlphaImageIsLightFlash`, `LightFlashAlphaImageDetailLevel` in `[AudioVisual]`, `Particle.AlphaImageIsLightFlash` on a warhead | Which glows count as flashes of light that a player can hide, and the detail level they need. |

Phobos shows the circle of every enemy inhibitor. Here the circle of one that the player cannot see stays hidden.

## Commands

These go in `[GlobalControls]`. With `yes`, the command is in the list of keyboard commands. Phobos lists them without the key.

| Key | Command |
|---|---|
| `CycleSelectionKeyEnabled` | Selects the objects of the selection one after another. |
| `CycleTypeSelectionKeyEnabled` | Selects the types of the selection one after another, by their `TypeCyclePriority`. `CycleTypeSelectionPrintSummary` writes their number and price. |
| `DeselectObjectKeysEnabled` | Takes one or five objects out of the selection. |
| `NextIdleHarvesterKeyEnabled` | Goes to the next harvester without work. |
| `SelectCapturedKeyEnabled` | Selects the mind-controlled units on screen. |
| `ToggleDesignatorRangeKeyEnabled`, `ToggleDigitalDisplayKeyEnabled`, `ToggleMessageListKeyEnabled` | Show or hide the circles, the numbers on objects and the list of mission texts. |
| `QuickSaveKeyEnabled` | With `no`, the quick save command is gone. |

`ExtendedPlayerRepair=yes` in `[General]` makes the repair button start and stop the repair of all structures of the player. `AllowChatBoxInSinglePlayer=yes` in `[General]` opens the chat line in a mission.

## Mission texts

With `MessageDisplayInCenter=yes` in `[Phobos]` of the settings file, the texts of mission triggers show over a dark plate in the lower middle of the map. A click on the plate opens the list of all texts of the match, which the mouse wheel scrolls.

| Key | Effect |
|---|---|
| `MessageDisplayInCenter.BoardOpacity` | How dark the plate is, in percent. |
| `MessageDisplayInCenter.LabelsCount` | The most lines at once. |
| `MessageDisplayInCenter.RecordsCount` | The lines of the open list. |
| `MessageApplyHoverState` | Lines stay while the pointer is over them. |

## Music at the end

`IngameScore.WinTheme` and `IngameScore.LoseTheme` on a side name the music that starts when the player has won or lost.
