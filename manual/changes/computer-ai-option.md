---
title: Computer AI option
category: feature
release: 0.2.0
targets:
- type: key
  id: ComputerAI
  effect: added
- type: system
  id: skirmish-setup
  effect: changed
- type: system
  id: ai-base-building
  effect: changed
- type: system
  id: base-attacked
  effect: changed
- type: system
  id: ai-team-production
  effect: changed
- type: system
  id: ai-team-execution
  effect: changed
- type: system
  id: garrisons
  effect: changed
- type: system
  id: tiberium
  effect: changed
- type: system
  id: players-window
  effect: changed
credit: [MentalHomiega]
---

A Computer AI choice in the skirmish lobby and in LAN and online rooms sets how each computer player thinks. Classic, the default, plays them as before. Improved fixes blind spots of the original computer player. The host of a room decides, a launch file can set it too, and replays and saves keep the choice. A preset from a version without the choice takes the AI that `MPComputerAI` names, which is Classic by default. Campaign missions and co-op maps play Classic.

An Improved computer player differs from a Classic one in these points:

- **Base defenses:** It picks them by what its enemies own, places the next one on the side where it lost the most structures lately, and plans more anti-aircraft defenses while its enemies have more aircraft than it has. It stays within the defense counts of the rules and within its own money.
- **Defenders:** Free units that can shoot at aircraft answer an air attack on the base, and others go to the object that launched a missile at it. A harvester calls for help when a hit takes it below half strength.
- **Production:** It forms its next team early when its war factories or barracks have nothing to build and it has the money. It rebuilds its last war factory or refinery at once, also under attack. It gets no extra money and builds at the same speed.
- **Base:** It places structures and walls where its miners, tanks and soldiers can still pass, and its troops leave the place of a new structure. On maps that start every player on ground without room to build, such as the Land Grab maps of Mental Omega, its construction vehicle drives to the nearest free place.
- **Teams:** Under fire from aircraft, only the members that can shoot back from where they are do so. Engineers and spies pick a structure they can walk to, and a soldier that cannot enter the structure it was to garrison goes hunting.
- **Movement:** A unit whose path is blocked tries again. Two groups of soldiers that meet in a passage one cell wide change places after [`BlockagePathDelay`](/keys/blockagepathdelay/), which also frees the slaves of a slave miner. A miner beside a busy refinery unloads as soon as the refinery is free, and damaged tanks no longer wait at a naval yard for repairs.

A computer player seated in a lobby is named after its AI: Classic, Improved or Tactician, also when a game mode chooses the AI. A number follows only when the same AI is there more than once, such as "Classic 1" and "Classic 2". The lobby, the match, the score screen, the messages, the spectator view and replays show the same names. A match recorded or saved with an earlier version keeps the names it had.
