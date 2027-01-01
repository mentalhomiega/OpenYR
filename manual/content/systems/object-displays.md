---
title: Numbers and boxes on objects
summary: "Phobos keys for the numbers, shape bars and selection boxes that show on objects, and for their health bars."
category: interface-controls
keys:
  - Palette
  - Translucency
  - PipScale
related:
  - type: system
    id: sidebar
---

These keys follow the Phobos documentation. They only change the picture. Both interface styles show them on the battlefield.

## Number displays

A section listed in `[DigitalDisplayTypes]` describes one number: what it counts, where it stands and when it shows. Players see the numbers with `DigitalDisplay.Enable=yes` in `[Phobos]` of their settings file, which a mod can set for them, or after the Toggle Digital Display command.

| Key | Effect |
|---|---|
| `InfoType` | What the number is: health, shield, ammo, cargo, spawns, ore, a charge, a superweapon timer and the others that Phobos lists. The default is health. |
| `InfoIndex` | Which one of several, such as one kind of ore or one state of the spawned aircraft. |
| `Offset`, `Offset.ShieldDelta` | The place in pixels from the anchor, and what a shield adds to it. |
| `Align`, `Anchor.Horizontal`, `Anchor.Vertical`, `Anchor.Building` | The alignment of the text and the point of the object it starts from. |
| `Text.Color`, `Text.Color.ConditionYellow`, `Text.Color.ConditionRed`, `Text.Background` | The colors by the share of the value, and a dark plate behind the text. |
| `Percentage`, `HideMaxValue`, `ValueScaleDivisor`, `ValueAsTimer` | How the value is written. |
| `Shape`, `Palette`, `Shape.Spacing`, `Shape.PercentageFrame` | A shape file with digits in place of the text, or with one frame for each share of the value. |
| `ShowType` | When it shows: selected, hovered, idle or all. |
| `VisibleToHouses`, `VisibleToHouses.Observer`, `VisibleInSpecialState` | Who sees it, and whether it stays under the Iron Curtain or a chrono beam. |

`Infantry.DefaultDigitalDisplayTypes`, `Vehicles.DefaultDigitalDisplayTypes`, `Aircraft.DefaultDigitalDisplayTypes` and `Buildings.DefaultDigitalDisplayTypes` in `[AudioVisual]` give the lists of all types. A type replaces its list with `DigitalDisplayTypes`, or has none with `DigitalDisplay.Disable=yes`. `DigitalDisplay.Health.FakeAtDisguise`, in `[AudioVisual]` or on a type, makes a disguised soldier show the strength of the disguise.

A text color is the nearest one in the palette that text is drawn with.

## Selection boxes

A section listed in `[SelectBoxTypes]` describes a picture that shows on a selected soldier, vehicle or aircraft. Players see it with `EnableSelectBox=yes` in `[Phobos]` of their settings file.

| Key | Effect |
|---|---|
| `Shape`, `Palette`, `Frames`, `Offset`, `Translucency` | The picture, and its frames at green, yellow and red health. |
| `DrawAboveTechno` | The picture covers the object in place of lying behind it. |
| `GroundShape`, `GroundPalette`, `GroundFrames`, `GroundOffset` | A second picture on the ground below. |
| `GroundLine`, `GroundLineColor`, `GroundLine.Dashed` | A line from the object down to the ground. The color has forms for yellow and red health. |
| `Ground.AlwaysDraw` | The ground picture and the line show for an object on the ground too. |
| `VisibleToHouses`, `VisibleToHouses.Observer` | Who sees it. |

`DefaultInfantrySelectBox` and `DefaultUnitSelectBox` in `[AudioVisual]` give the box of all types. A type sets `SelectBox`, or has none with `HideSelectBox=yes`.

## Health bars

| Key | Effect |
|---|---|
| `HealthBar.HidePips` | The bar has no health pips. |
| `HealthBar.Permanent` | The bar shows at all times. |
| `HealthBar.Permanent.PipScale` | The pips of `PipScale` and the group number show with it. |
