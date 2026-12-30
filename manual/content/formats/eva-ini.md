---
format_id: eva-ini
title: EVAMD.INI
summary: Lists the announcer's lines, the sample each side's voice plays for them, and how each line waits its turn.
kind: file
source_files:
- code/vox.cpp
- code/init.cpp
- code/audio/audioengine.cpp
related:
- type: system
  id: eva-speech
- type: action
  id: TACTION_PLAY_SPEECH
- type: format
  id: opents-ini
filenames:
- EVAMD.INI
---

`[DialogList]` names the announcer's lines, and each name is the section that describes that line. The game reads the file once at startup; [OPENTS.INI](/formats/opents-ini/#the-files-it-reads) can change its name. Without the file, the game speaks Tiberian Sun's `.AUD` speech files instead, as [EVA speech](/systems/eva-speech/) describes.

The game then reads the file `RA2Eva=` names, Red Alert 2's `EVA.INI` by default, and adds each line whose name the first file does not list. The added lines follow the first file's, so the numbers a mission gives its lines do not change, and a name both files list plays the first file's line.

```ini title="EVAMD.INI"
[DialogList]
1=EVA_NuclearMissileReady
2=EVA_ConstructionComplete

[EVA_NuclearMissileReady]
Allied=ceva003
Russian=csof003
Yuri=cyur003
Type=QUEUE

[EVA_ConstructionComplete]
Allied=ceva048
Russian=csof048
Yuri=cyur048
Priority=LOW
```

`[EVATypes]` lists extra voices. The text left of each `=` is ignored, and each value is a voice name, such as `Foehn`. A line's section then gives the sample for that voice under the same name. A side picks one of these voices with [`EVA.Tag`](/keys/eva.tag/).

```ini title="EVAMD.INI"
[EVATypes]
0=Foehn

[EVA_LowPower]
Allied=ceva053
Foehn=cfoe053
```

A line's position in `[DialogList]`, counting the first as 0, is the number that [Play speech...](/mapping/actions/taction-play-speech/) and the [Play speech...](/mapping/missions/tmission-play-speech/) team mission name. The order of the entries decides the positions; the numbers before the `=` do not. The game also asks for lines by name, so renaming a line it uses silences that announcement.

Each line's section takes these keys:

| Key | Meaning |
| --- | --- |
| `Allied`, `Russian`, `Yuri`, and each name under `[EVATypes]` | The sample each voice plays, without its `.WAV` extension. Only the first eight characters are used. |
| `Type` | How the line waits: `QUEUE`, `STANDARD`, `INTERRUPT` or `QUEUED_INTERRUPT`. Anything else is `STANDARD`. |
| `Priority` | `LOW`, `NORMAL`, `IMPORTANT` or `CRITICAL`. Anything else is `NORMAL`. |
| `Volume` | A multiplier for the line's volume. Without it the line plays at full volume. |
| `RepeatPause` | How many seconds must pass after the line ends before it is spoken again, from 0 to 600. Without it the line takes the `RepeatPause=` of `[General]`; see [Repeated lines](#repeated-lines). |
| `Text` | What the voice says. The game shows it among the messages when the player turns on [`AnnouncerText`](/keys/announcertext/). |
| `ObjectiveComplete` | `yes` marks the line as one that reports a completed objective, which [saves the mission](/formats/save-games/#objective-saves). `EVA_ObjectiveComplete`, `EVA_PrimaryObjectiveAchieved`, `EVA_SecondaryObjectiveAchieved`, `EVA_TertiaryObjectiveAchieved` and `EVA_QuaternaryObjectiveAchieved` are marked already, and `no` unmarks one. |

[EVA speech](/systems/eva-speech/#order) gives what `Type` and `Priority` do. `Text` is not read.

## Repeated lines

An announcement asked for again within the pause after the same line ended is dropped, so a run of losses does not say "Unit lost" over and over. The pause is 5 seconds. `[General]` sets it for the whole file, and a line's own `RepeatPause=` sets it for that line. `RepeatPause=0` under `[General]` speaks every line, as Yuri's Revenge does.

```ini title="EVAMD.INI"
[General]
RepeatPause=8

[EVA_UnitReady]
RepeatPause=3
```

The first call of a line in a match is never dropped. These lines have no pause unless their own section gives one: a line of `CRITICAL` priority, a line that reports a completed objective, and the lines `EVA_ConstructionComplete`, `EVA_UnitReady`, `EVA_NewConstructionOptions`, `EVA_PlayerDefeated`, `EVA_PlayerResigned`, `EVA_AllianceFormed` and `EVA_AllianceBroken`. [Play speech](/mapping/actions/taction-play-speech/) and the incoming-transmission call speak whatever the pause says. The lines `RA2Eva=` adds take the `[General]` of their own file.

## The voice

The voice is chosen by the player's side: its [`EVA.Tag`](/keys/eva.tag/) when it sets one, otherwise `Russian` for the second side in `[Sides]`, `Yuri` for the third and `Allied` for any other. A campaign mission's `SpeechSide` in `[Basic]` picks the side instead. A line whose sample is empty for the voice in use says nothing.

A sample is looked up as a file first, so a loose or archived `ceva003.wav` is played in place of the bag's. Otherwise it is read from the sound bag, `AUDIO.BAG` through its `AUDIO.IDX`, where Yuri's Revenge keeps its announcer.
