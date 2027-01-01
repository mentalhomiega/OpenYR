---
title: Phobos trigger and script numbers
summary: "The trigger actions, trigger events and team script lines that Phobos numbers from 500 and from 10000, with their parameters."
category: maps-scenarios
keys: []
related:
  - type: format
    id: scripts
  - type: system
    id: ai-team-execution
  - type: system
    id: trigger-springing
  - type: action
    id: TACTION_CREATE_AUTOSAVE
---

A map made for Phobos can use trigger actions from `500`, trigger events from `500` and script lines from `10000`. The engine runs all that Phobos documents. A number that nothing here or in the lists of [actions](/mapping/actions/), [events](/mapping/events/) and [missions](/mapping/missions/) names has no effect, and the log names it with its trigger or script when the map loads.

## Variables

A local or global variable of the map holds a whole number from `-2147483648` to `2147483647`. The original [Set Local](/mapping/actions/taction-set-local/) and Clear Local actions write `1` and `0`, and the original events treat every number but `0` as set. A variable the map does not list in `[VariableNames]` still works when its index is `0` or more. Saved games keep every variable.

The operations below serve actions `501`, `504` and `606` and the script lines `18000` to `18071`.

| Operation | Result |
| --- | --- |
| `0` | the number |
| `1` to `5` | variable plus, minus, times, divided by the number, and the remainder of that division |
| `6`, `7` | variable shifted left or right by the number |
| `8` | every bit of the variable reversed; the number is not used |
| `9`, `10`, `11` | variable exclusive-or, or, and the number |

Division by `0` leaves the variable as it was.

## Trigger actions

`P1` to `P6` are the six fields after the action's number, and `P7` is the waypoint letter at the end. The country or house number in a field is counted as in the other actions.

| Action | Fields | Effect |
| --- | --- | --- |
| `500` | `P2` text label, or `0` for none | Saves the game, as [Create Autosave](/mapping/actions/taction-create-autosave/) does, with the text in the description of the save. |
| `501` | `P2` variable, `P3` operation, `P4` number, `P5` `1` for a global variable | Changes a variable. |
| `502` | `P2` variable, `P3` lowest, `P4` highest, `P5` `1` for a global variable | Gives a variable a random number between the two, both included. |
| `503` | `P2` variable, `P3` `1` for a global variable | Shows the variable as a message. |
| `504` | `P2` variable, `P3` operation, `P4` second variable, `P5` and `P6` `1` when the first and the second are global | Changes a variable by another one. |
| `505` | `P3` super weapon, `P4` house, `P5` and `P6` cell | Fires a super weapon at a cell. |
| `506` | `P3` super weapon, `P4` house, `P5` waypoint number | Fires a super weapon at a waypoint. |
| `510` | `P3` `1` or `0` | Turns Re-Deployable MCV on or off for the rest of the match. The lobby option stays as it was. In a campaign it starts off, unless the map has `MCVRedeploys=yes` in `[Basic]`. |
| `511` | `P1` `-10`, `P2` structure type or `<All>`, `P3` house, `P7` waypoint | Turns the house's structures back into their vehicles, which drive to the waypoint. |
| `512` | `P3` index of the follower in `[Units]` | Has that vehicle follow the vehicle the trigger is attached to. |
| `513` | `P3` form, `P4` base or variable, `P5` `1` to count up | Changes how the mission timer is written. The timer itself runs as before. |
| `600` | `P2` `1` to set, `0` for no crate, `-1` for what the object's type says, `P3` crate content | Has the objects the trigger is attached to leave a crate when they are destroyed. |
| `606` | `P2` house or `-1` for all, `P3` operation, `P4` number | Changes the anger of the trigger's house at that house. A computer house takes the house it is most angry at as its enemy. |
| `607` | `P2` house or `-1` for all | Sets that anger to `0`. |
| `608` | `P3` house | Gives the trigger's house a fixed enemy. `-1` lets its anger choose again, and `-2` leaves it without one. |
| `609` | `P3` mode | Radar of the trigger's house: `0` needs a radar structure and power, `1` needs power only, `2` is always on, `3` is always off. |
| `610` | `P3` frames | The time between two teams of the trigger's house. A negative number returns to [`TeamDelays`](/keys/teamdelays/). |
| `611` | `P2` map file | The mission that follows this one in a campaign. The map needs [`SkipMapSelect=yes`](/keys/skipmapselect/). |
| `800`, `801` | `P2` banner type, `P3` ID, `P4` and `P5` place across and down in percent, `P6` variable | Shows a [banner](#banners) with that ID, in place of the one that had it. `800` reads a local and `801` a global variable. |
| `802` | `P2` ID | Takes the banner away. |

Actions `505` and `506` do not need the house to own the super weapon, and its charge stays as it is. In `P4`, `-1` is a random house that still plays, `-2` the first neutral house, and `-3` a random human player. Action `505` draws a negative coordinate at random within the playable area.

The forms of action `513` are `0` hours, minutes and seconds, `1` a percentage of the base, `2` a plain number of seconds, and `3` and `4` the local or global variable that `P4` names.

Two actions of the original game take more fields, as with Phobos. [Play Animation](/mapping/actions/taction-play-anim/) makes a real animation of the trigger's house, which does its damage, when `P3` is above `0`. With Ares rules, [Create Building](/mapping/actions/taction-create-building/) lets the structure build up unless `P3` is above `0`, and in a campaign `P4` above `0` has a computer house repair the structure and build it again.

## Banners

A banner is a picture, a shape or a text over the map. `[BannerTypes]` in the rules lists the kinds, and each has a section.

| Key | Value |
| --- | --- |
| `PCX=`, `SHP=`, `CSF=` | The picture, the shape or the text label. The first of the three that is there is shown. |
| `SHP.Palette=` | The palette file of the shape. `palette.pal` when omitted. |
| `SHP.RefreshAfterDelay=` | `yes` starts the shape at its first frame each time the banner comes back. |
| `CSF.Color=` | The text's color, as red, green and blue. The side's message color when omitted. |
| `CSF.Background=` | `yes` puts the text on black. |
| `CSF.VariableFormat=` | `variable` shows the number alone, `prefix` before and `suffix` after the text, and `none`, the default, leaves it out. |
| `Duration=`, `Delay=` | The game frames the banner is shown and then stays away, in turns. A negative `Duration` shows it for good, and after a negative `Delay` it does not come back. Both are `-1` when omitted. |
| `Horizontal=`, `Vertical=` | Which part of the banner stands on its place: `left`, `center` or `right`, and `top`, `center` or `bottom`. |
| `ClampToScreen=` | `no` lets the banner leave the view. |

The place is a percentage of the map's view, less the part that the build panel covers. A banner keeps its place when the view changes its size, and saved games keep it.

## Trigger events

| Event | Fields | Holds when |
| --- | --- | --- |
| `500` to `505` | `2`, variable, number | A local variable compares with a number. |
| `506` to `511` | `2`, variable, number | A global variable compares with a number. |
| `512` to `517` | `2`, variable, second variable | A local variable compares with a local variable. |
| `518` to `523` | `2`, variable, second variable | A global variable compares with a local variable. |
| `524` to `529` | `2`, variable, second variable | A local variable compares with a global variable. |
| `530` to `535` | `2`, variable, second variable | A global variable compares with a global variable. |
| `600` | `2`, `0`, `0` | The [shield](/systems/shields/) of the attached object breaks. |
| `601`, `602` | `2`, house, type | The house owns at least one object of the type, or none. |
| `604` | `2`, house, type | An object of the type enters the cell. |
| `605` | `2`, house, list | An object whose type is in the list of `[AITargetTypes]` enters the cell. |
| `606` | `2`, `0`, effect type | The [attached effect](/systems/attached-effect-types/) reaches the attached object, or is renewed on it. |

The six events of each group compare with greater than, less than, equal, at least, at most, and "shares a bit with", in that order. For `604` and `605`, house `-1` is any house and `-2` the trigger's own.

## Team script lines

### Targets

Lines `10000` to `10017` attack. A line that repeats looks for the next target after each kill and ends when none is left. The others end when a member has destroyed the target.

| Argument is a target type | Argument is a list of `[AITargetTypes]` | Picks one type of the list by chance | Prefers | Repeats |
| --- | --- | --- | --- | --- |
| `10000` | `10002` | `10004` | closer | yes |
| `10001` | `10003` | | closer | no |
| `10005` | `10007` | `10009` | farther | yes |
| `10006` | `10008` | | farther | no |
| `10010` | `10012` | | closer, higher threat | yes |
| `10011` | `10013` | | closer, higher threat | no |
| `10014` | `10016` | | farther, higher threat | yes |
| `10015` | `10017` | | farther, higher threat | no |

Lines `10050` to `10061` move the team to a target without attacking it.

| Argument is a target type | Argument is a list | Picks one type by chance | Goes to |
| --- | --- | --- | --- |
| `10050` | `10051` | `10052` | the closest enemy |
| `10053` | `10054` | `10055` | the closest friend |
| `10056` | `10057` | `10058` | the farthest enemy |
| `10059` | `10060` | `10061` | the farthest friend |

`[AITargetTypes]` in the rules or the map holds the lists, numbered from `0`, each a line of object types with commas between them. A list that does not exist ends the line at once.

The target types are: `1` anything, `2` structures, `3` ore miners, `4` infantry, `5` vehicles, `6` factories, `7` base defenses, `8` whatever threatens the team's house, `9` power plants, `10` garrisoned structures, `11` tech structures, `12` refineries, `13` mind controllers, `14` aircraft and jumpjets, `15` naval, `16` disruptors, `17` ground vehicles, `18` economy, `19` barracks, `20` war factories, `21` airfields, `22` radars, `23` tech labs, `24` naval yards, `25` super weapon structures, `26` construction yards, `27` neutral objects, `28` cloak and gap generators, `29` radar jammers, `30` inhibitors, `31` naval units, `32` everything that moves, `33` structures that can be captured, `34` enemies in the leader's guard range, `35` war factories and naval yards, `36` structures that are no defense, `37` repair huts of broken bridges.

### Other lines

| Line | Argument | Effect |
| --- | --- | --- |
| `10100` | seconds | Guards the area for that time. |
| `10101` | `0` | Waits until every member that carries ammunition is full. |
| `10102` | seconds | Gathers around the team's leader for that time. With `0` the line ends when every member is as near as [`CloseEnough`](/keys/closeenough/) or line `12001` says. |
| `10103` | `0` | Loads the members into the team's transports. |
| `10104` | extra cells | Chronoshifts the team to the enemy base, as [Chronoshift to structure](/mapping/missions/tmission-chrono-prep-abwp/) does. |
| `12000` | tries | How many times, a second apart, the attack lines after it look for a target again before they end. `0` waits for good. |
| `12001` | cells | How near the next move line has to bring the team, in place of [`CloseEnough`](/keys/closeenough/). |
| `12002` | `0`, `1`, `2` | The next move line ends when the leader, any one member, or every member is that near. |
| `14000` | weight | Added to the weight of the team's AI triggers for each kill of an attack line. |
| `14001`, `14002` | weight | Raises or lowers the weight of the team's AI triggers now. |
| `14003` | `0` | The team no longer counts as a success. |
| `14004` | `-1`, `0`, `1`, `2` | Whether attack and move lines of the whole house look at its main enemy only: as each team type says, never, always, or by chance. |
| `16000` | seconds | Starts the next line again each time this time has passed. |
| `16001` | seconds | Leaves the line being run when this time has passed. |
| `16002` | `0` | Stops both of those. |
| `16003` | percent | Skips the next line with that chance. |
| `16004` | list | Changes to a random script of a list in `[AIScriptsList]`, which is written like `[AITargetTypes]`. |
| `16005` | `0` | Returns to the line after the `16004` that led here. |

The lines `46`, `47`, `56` and `58` of the original game, which take a structure type's number, can name the type: `47,NAPOWR,far`. The word after the name is `low` or `high` for the least or most threat, or `near` or `far`. Without it the nearest structure is meant.

Lines `18000` to `18071` change variables. The argument is the variable's number plus `65536` times the operand, so the argument `196613` works on variable `5` with `3`. The last two digits count the operations of the table [above](#variables) twice, first for local and then for global variables.

| Lines | Changes | By |
| --- | --- | --- |
| `18000` to `18011`, `18012` to `18023` | a local, a global variable | a number from `-32768` to `32767` |
| `18024` to `18035`, `18036` to `18047` | a local, a global variable | a local variable |
| `18048` to `18059`, `18060` to `18071` | a local, a global variable | a global variable |
