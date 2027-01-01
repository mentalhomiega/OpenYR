---
format_id: missionmd-ini
title: MISSIONMD.INI
summary: Names each campaign mission's written briefing and the picture and text of its loading screen.
kind: file
filenames:
  - MISSIONMD.INI
source_files:
  - code/loadscreen.cpp
  - code/restate.cpp
  - code/scenario.cpp
related:
  - type: system
    id: loading-screens
  - type: key
    id: Brief
  - type: format
    id: csf
  - type: format
    id: shp
---

Each campaign mission has a section named after the map file the mission is started with, such as `[ALL01UMD.MAP]`. The game reads the file each time a campaign mission loads and each time the objectives screen opens, so an edit applies the next time either happens.

A value that names text is a label of the game's [string table](/formats/csf/). A label the table does not have shows as `MISSING:'<label>'`.

| Key | Value |
| --- | --- |
| `Briefing=` | The label of the written briefing on the objectives screen. [`Brief`](/keys/brief/) covers that screen and what it shows without this key. |
| `UIName=` | The label of the mission's name. A campaign save is described by this text. A label the table lacks is ignored. |
| `LSLoadMessage=` | The label of the line printed in the loading screen's title bar. Omitted, the title bar has no text. |
| `LSLoadBriefing=` | The label of the text printed over the loading picture. Omitted, the picture has no text. |
| `LS800BkgdName=` | The loading picture, a [SHP](/formats/shp/) file. Write the file name with its extension. |
| `LS640BkgdName=` | The loading picture on a screen 640 pixels wide. |
| `LS800BkgdPal=` | The palette file the 800 by 600 picture is drawn with. The 640 by 480 picture uses its side's loading palette instead. |
| `LSWideBkgdName=` | An OpenYR key: a picture for screens wider than 4:3, a PNG, JPEG, PCX or [SHP](/formats/shp/) file. Write the file name with its extension. Omitted, or when the game cannot read the file, the loading screen fills the bars beside the layout [as usual](/systems/loading-screens/#a-wide-screen). |
| `LSWideBkgdPal=` | The palette file a SHP `LSWideBkgdName=` is drawn with. The other kinds have their own colours. |
| `LS800BriefLocX=`, `LS800BriefLocY=` | Where the loading briefing's top-left corner sits, in pixels right of and below the picture's top-left corner. Each is `0` when omitted. |
| `LS640BriefLocX=`, `LS640BriefLocY=` | The same position for the picture on a screen 640 pixels wide. |
| `LoadScreenText.Color=` | A scheme from the rules `[Colors]` section for the title bar and briefing text, in place of the campaign's color. A name that matches no scheme is ignored. An Ares key; [Loading screens](/systems/loading-screens/) gives the color without it. |
| `ShowBriefing=` | `yes` opens the page of the briefing when the mission starts. The map's `[Basic]` section can say so too and goes before this one. The player can turn it off on the Debug page. |
| `BriefingTheme=` | The music of that page. The map's `[Basic]` section goes before it, and a side's section in the rules stands in for both. Without any, the music of the loading screen goes on. |
| `Ranking.ParTimeEasy=`, `Ranking.ParTimeMedium=`, `Ranking.ParTimeHard=` | The par times of the score screen, as `hh:mm:ss`, in place of those in the map's `[Ranking]` section. |
| `Ranking.UnderParTitle=`, `Ranking.UnderParMessage=`, `Ranking.OverParTitle=`, `Ranking.OverParMessage=` | The labels of the score screen's texts, in the same way. |

A `[Defaults]` section gives `DefaultLS640BkgdName`, `DefaultLS800BkgdName` and `DefaultLS800BkgdPal` for a mission that names no file or a missing one, and `DefaultLS640BriefLocX`, `DefaultLS640BriefLocY`, `DefaultLS800BriefLocX` and `DefaultLS800BriefLocY` for one that sets no place.

[Loading screens](/systems/loading-screens/#a-campaign-mission) covers where the picture and the texts appear, their color, and the older screen a mission shows when its picture or palette is missing.

```ini title="MISSIONMD.INI"
[ALL01UMD.MAP]
Briefing=Brief:All01md
UIName=Name:All01md
LSLoadMessage=LoadMsg:All01md
LSLoadBriefing=LoadBrief:All01md
LS640BriefLocX=20
LS640BriefLocY=20
LS800BriefLocX=20
LS800BriefLocY=20
LS640BkgdName=LS640A01.SHP
LS800BkgdName=LS800A01.SHP
LS800BkgdPal=LS800A01.PAL
```
