# OpenYR on Linux

> [!WARNING]
> This is experimental. OpenYR is a Windows program, and on Linux it runs through Proton or Wine. So far we have run it
> with Wine 9.0 on one PC, on a virtual screen without a graphics card. Nobody has told us yet how it plays on a real
> Linux desktop or a Steam Deck. [What we have tried](#what-we-have-tried) has the list.

The Linux package holds the same programs as the Windows one, so Linux and Windows players can play together. It contains
no game files, so you need your own copy of Yuri's Revenge.

- [What you need](#what-you-need)
- [Install](#install)
- [Steam Deck](#steam-deck)
- [Options](#options)
- [Updates and removal](#updates-and-removal)
- [Known limits](#known-limits)
- [What we have tried](#what-we-have-tried)
- [Reporting a problem](#reporting-a-problem)

## What you need

- A 64-bit PC with a Linux desktop. Proton draws through Vulkan, so the graphics driver must support it.
- Yuri's Revenge on a disk this PC can read. In Steam it is part of Command & Conquer Red Alert 2 and Yuri's Revenge. A
  folder copied from a Windows PC works too. It must hold `ra2.mix`, `ra2md.mix`, `language.mix` and `langmd.mix`.
- One of these:
  1. Proton 9.0 or later, installed in Steam under Library > Tools. It also needs `python3`.
  2. `umu-run`, which runs Proton without Steam.
  3. Wine 9.0 or later, from your distribution.

## Install

1. Download `OpenYR-beta<N>-linux.tar.gz` from our [releases page](https://github.com/mentalhomiega/OpenYR/releases). Take
   it only from there.
2. Unpack it in a folder of your own, such as your home folder. It needs no root rights and changes nothing in your
   Yuri's Revenge folder.

   ```sh
   tar -xzf OpenYR-beta<N>-linux.tar.gz
   ```

3. Start it:

   ```sh
   cd OpenYR-beta<N>
   ./openyr.sh
   ```

`openyr.sh` looks for Yuri's Revenge beside and above its own folder and in your Steam libraries, those of Flatpak Steam
and on other drives included. When it finds several copies it asks which one to use and remembers the answer. When it
finds none, name the folder yourself:

```sh
./openyr.sh --game "/path/to/Red Alert 2"
```

It uses the first of these it finds: the newest numbered Proton in Steam from 9.0 on, another Proton in Steam, an older numbered Proton (with a warning), `umu-run`, Wine. The
first start takes longer, because Proton or Wine makes its Windows folders. `openyr.sh` downloads nothing. `umu-run` may
download its own files the first time.

Settings, saves and replays are in the `user` folder inside the OpenYR folder. The
[play-test notes](TESTERS.md#start-playing) say what to try in the game.

## Steam Deck

We have not tried a Steam Deck. This is how it should work:

1. In desktop mode, install Yuri's Revenge and Proton 9.0 or later in Steam, then unpack OpenYR in your home folder.
2. Open the folder in a terminal, run `./openyr.sh` once, and choose the copy of the game if it asks.
3. In Steam, choose Games > Add a Non-Steam Game to My Library, then Browse, and pick `openyr.sh`. Leave Steam's own
   compatibility setting for it off, because the script starts Proton itself.
4. Pick a controller layout that moves the mouse. OpenYR has no controller support.

## Options

| Option | Effect |
| --- | --- |
| `--game FOLDER` | Uses the Yuri's Revenge in that folder and remembers it |
| `--with proton`, `--with umu`, `--with wine` | Chooses what runs the game |
| `--proton FOLDER` | Uses the Proton in that folder, the one with a file called `proton` |
| `--prefix FOLDER` | Keeps the Windows folders of Proton or Wine there |
| `--list` | Shows the games, Steam libraries, Proton and Wine it finds, and starts nothing |
| `--help` | Lists the options |

What follows `--` goes to the game, for example `./openyr.sh -- -WIN` for a window.

The Windows folders are in `~/.local/share/openyr`, one for each of Proton, `umu-run` and Wine. OpenYR never uses the
prefix of another game: it refuses a `--prefix` folder that holds something else.

## Updates and removal

The Linux package gets no in-game updates. To update, unpack the new package and move your `user` and `Mods` folders into
it, or start the new `openyr.sh` and set it up again.

To remove OpenYR, delete its folder and `~/.local/share/openyr`. Your settings and saves go with the OpenYR folder, so
copy `user` first if you want to keep them.

The Windows setup also runs in Wine, and its in-game updates work there. We test the Linux package, so use that one.

## Known limits

- Network games need the same OpenYR build on every PC. Everyone needs the same mods too.
- On a local network, a firewall on Linux can hide your games from others. Open UDP port 1234, or turn the
  firewall off while you test.
- Open page... on the Mods page watches the Downloads folder of Proton's Windows folders, not yours, so the game does not see a
  finished download. Choose Install from zip and find the file on drive `Z:`, which is your whole Linux system.
- The CnCNet client page is for Windows. The game's own online lobby needs no client.
- Leave Options > Graphics > Graphics API on Auto or Direct3D 11. Auto never picks Direct3D 12 or Vulkan on Linux, which we
  have not tried there. If Direct3D 11 does not start, the game tries OpenGL.
- HDR output is not tried.

## What we have tried

With Wine 9.0 on Ubuntu 24.04, on one PC under the Windows Subsystem for Linux, with a virtual screen and drawing done by
the processor:

- the Linux package started with `openyr.sh`, full screen, the menus, mouse, keyboard and edge scrolling, and a movie;
- a skirmish, a quick save and load, a mission played to its end by a test script, and a Mental Omega skirmish;
- a 9,000-frame Yuri's Revenge skirmish and a 9,000-frame Mental Omega one, each also played on Windows: the state of the
  game was the same in all 91 comparisons of each;
- two copies that met in the LAN lobby on that PC and played a short match in sync;
- installing a mod on the Mods page, and the Windows setup with its updates.

We have not tried:

- Proton, `umu-run` and a Steam Deck. `openyr.sh` has only been checked against stand-ins for Proton and `umu-run`;
- a real graphics card, a real screen, sound, Wayland, several monitors and HDR;
- a match between a Linux PC and a Windows PC, or the online lobby from Linux;
- the speed of the game;
- a whole campaign mission played by a person.

## Reporting a problem

Report a problem as the [play-test notes](TESTERS.md#reporting-a-problem) describe, and add:

- `user/OpenYR-Linux.log`, which names your system, the Proton or Wine used and the folders;
- your distribution, desktop, graphics card and driver;
- what `./openyr.sh --list` prints.

If the game does not start at all, run `WINEDEBUG= ./openyr.sh` and send the log of that start.
