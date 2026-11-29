# AI Control (Ares)

Sources: the Ares [keyboard commands](https://ares-developers.github.io/Ares-docs/ui-features/keyboardcommandshotkeys.html) and [command line arguments](https://ares-developers.github.io/Ares-docs/ui-features/commandlinearguments.html) pages.

Not implemented. The Map Snapshot, Dump Types and Dump AI Base Plan commands, the other ones `DebugKeysEnabled` covers, are in `code/init.cpp`.

## What the pages say

- The command is only offered when the game starts with `-AI-CONTROL`; the pages call it a tool for offline testing and AI design, not officially supported.
- `[GlobalControls] DebugKeysEnabled=no` turns it into the `TXT_COMMAND_DISABLED` message, as the other debug commands.
- Nothing else: neither page says what happens to the player's house, whether pressing the key again hands control back, which difficulty the computer plays at, or what happens in a multiplayer game.

## How it would fit

The event list has the extension point it needs. Our own events (`DETONATE`, `ALL_CHEER`, `PLAN_ORDER`, `PLAN_COMMIT`, `BEACON_*`) are appended before `LAST_EVENT` in `code/event.h`, each with an `EventLength` and `EventNames` entry and a case in `EventClass::Execute`. An `AI_CONTROL` event would go the same way: the command queues it for the sending house, and every machine runs it on the same frame, so the simulation stays in step.

What the event would do is the open part. A house is computer-controlled when `HouseClass::Is_Human_Player()` is false: `IsHuman` outside campaigns, `Is_Player_Control()` in a campaign. Turning a human house over needs at least:

1. a difficulty for its AI (`HouseClass::Difficulty` and the AI's IQ),
2. a base plan, which human houses never build (`HouseClass::Base` stays empty for them),
3. a decision on the sidebar, the player's selection and queued production,
4. whether the change can be undone, and what the house keeps from the AI when it is.

## What settles it

A short black-box run of the real game with Ares and `-AI-CONTROL` in a skirmish: press the key, watch whether the player's base starts building on its own, press it again, and note the difficulty the AI plays at. Until then the key stays out, and `DebugKeysEnabled` covers only the three commands we have.
