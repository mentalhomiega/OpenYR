#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright 2026 OpenTS contributors
#
# Starts OpenYR, a Windows program, on Linux through Proton, umu-run or Wine. It downloads nothing, needs no root
# rights and does not change the Yuri's Revenge folder. "openyr.sh --help" lists the options.

set -u

usage() {
	cat <<'EOF'
Usage: ./openyr.sh [options] [-- game options]

Starts OpenYR with your own copy of Yuri's Revenge.

  --game FOLDER     the Yuri's Revenge folder, the one with ra2md.mix and ra2.mix
  --with NAME       what runs the game: proton, umu or wine
  --proton FOLDER   the Proton folder to use, the one with a file called proton
  --prefix FOLDER   where the Windows folders of Proton or Wine go
  --list            show what was found and start nothing
  --help            show this text

Without options it looks for Yuri's Revenge in your Steam libraries and beside
this folder, and asks when it finds more than one copy. It remembers the answer.
It then takes the first of these that is installed: Proton from Steam, umu-run,
wine.
EOF
}

say() { printf '%s\n' "$*"; }
fail() {
	printf 'OpenYR: %s\n' "$1" >&2
	shift
	for line in "$@"; do printf '  %s\n' "$line" >&2; done
	exit 1
}

newline='
'

# The absolute path of a folder, with links resolved, or nothing when it cannot be entered.
real_folder() { (CDPATH='' cd -- "$1" 2>/dev/null && pwd -P); }

# has_file FOLDER NAME: whether the folder holds the file, in any letter case.
has_file() {
	[ -d "$1" ] || return 1
	[ -f "$1/$2" ] && return 0
	[ -n "$(find "$1/" -maxdepth 1 -type f -iname "$2" 2>/dev/null | head -n 1)" ]
}

is_game() { has_file "$1" ra2md.mix && has_file "$1" ra2.mix; }

# Adds a line to the list named first, unless it is empty or already there.
add_line() {
	eval "current=\$$1"
	[ -n "$2" ] || return 0
	case "$newline$current$newline" in
		*"$newline$2$newline"*) return 0 ;;
	esac
	if [ -n "$current" ]; then current="$current$newline$2"; else current=$2; fi
	eval "$1=\$current"
}

# Every folder Steam keeps games in: its own, and those libraryfolders.vdf names, such as an SD card's.
find_steam() {
	steam_roots=
	libraries=
	for root in \
		"${XDG_DATA_HOME:-$HOME/.local/share}/Steam" \
		"$HOME/.local/share/Steam" \
		"$HOME/.steam/steam" \
		"$HOME/.steam/root" \
		"$HOME/.steam/debian-installation" \
		"$HOME/.var/app/com.valvesoftware.Steam/.local/share/Steam" \
		"$HOME/.var/app/com.valvesoftware.Steam/data/Steam" \
		"$HOME/snap/steam/common/.local/share/Steam"
	do
		if [ -d "$root/steamapps" ]; then add_line steam_roots "$(real_folder "$root")"; fi
	done
	while IFS= read -r root; do
		[ -n "$root" ] || continue
		add_line libraries "$root"
		for vdf in "$root/steamapps/libraryfolders.vdf" "$root/config/libraryfolders.vdf"; do
			[ -f "$vdf" ] || continue
			# Current files name a library with "path"; older ones number it. Both start with a slash on Linux.
			found=$(tr -d '\r' < "$vdf" | sed -n -E \
				-e 's/^[[:space:]]*"(path|[0-9]+)"[[:space:]]+"(\/.*)"[[:space:]]*$/\2/p' | sed -e 's/\\\(.\)/\1/g')
			while IFS= read -r library; do
				if [ -d "$library/steamapps" ]; then add_line libraries "$(real_folder "$library")"; fi
			done <<EOF
$found
EOF
		done
	done <<EOF
$steam_roots
EOF
}

find_games() {
	games=
	for folder in "$here" "$here/.."; do
		if is_game "$folder"; then add_line games "$(real_folder "$folder")"; fi
	done
	while IFS= read -r library; do
		[ -n "$library" ] || continue
		for folder in "$library"/steamapps/common/*/ "$library"/steamapps/common/*/*/; do
			# Only a folder with a ra2md.mix is looked at closer, so a large library stays quick.
			for mix in "$folder"[Rr][Aa]2[Mm][Dd].[Mm][Ii][Xx]; do
				if [ -f "$mix" ] && is_game "$folder"; then add_line games "$(real_folder "$folder")"; fi
			done
		done
	done <<EOF
$libraries
EOF
}

# A number that grows with the Proton version: 9.0 gives 9000. Nothing for a folder that is not a numbered Proton.
proton_number() {
	printf '%s\n' "${1##*/}" | sed -n -E 's/^Proton ([0-9]+)\.([0-9]+).*$/\1 \2/p' | while read -r major minor; do
		echo $((major * 1000 + minor))
	done
}

# The newest numbered Proton from 9.0 on, else Proton Experimental, else one the player added to compatibilitytools.d,
# else an older numbered Proton.
find_proton() {
	proton=
	best=0
	experimental=
	added=
	while IFS= read -r library; do
		[ -n "$library" ] || continue
		for folder in "$library"/steamapps/common/Proton*; do
			[ -f "$folder/proton" ] || continue
			number=$(proton_number "$folder")
			if [ -n "$number" ]; then
				if [ "$number" -gt "$best" ]; then
					best=$number
					proton=$folder
				fi
			else
				case "$folder" in *Experimental*) experimental=$folder ;; esac
			fi
		done
	done <<EOF
$libraries
EOF
	while IFS= read -r root; do
		[ -n "$root" ] || continue
		for folder in "$root"/compatibilitytools.d/*; do
			if [ -f "$folder/proton" ]; then added=$folder; fi
		done
	done <<EOF
$steam_roots
EOF
	[ "$best" -ge 9000 ] || proton=${experimental:-${added:-$proton}}
}

find_wine() {
	wine=$(command -v wine || command -v wine64 || true)
}

# Asks which of the folders in $games to use. Only for a terminal; anything else gets the list and the option.
ask_game() {
	say "More than one copy of Yuri's Revenge was found:" >&2
	count=0
	while IFS= read -r folder; do
		count=$((count + 1))
		say "  $count) $folder" >&2
	done <<EOF
$games
EOF
	[ -t 0 ] || fail "which one to use is not known." "Start it once in a terminal, or add --game FOLDER."
	while :; do
		printf 'Which one? [1-%s] ' "$count" >&2
		read -r answer || exit 1
		case "$answer" in
			'' | *[!0-9]*) continue ;;
		esac
		if [ "${#answer}" -le 4 ] && [ "$answer" -ge 1 ] && [ "$answer" -le "$count" ]; then
			game=$(printf '%s\n' "$games" | sed -n "${answer}p")
			return
		fi
	done
}

# The path as a Windows program sees it: Wine and Proton show the whole system as drive Z:.
windows_path() { printf 'Z:%s\n' "$(printf '%s' "$1" | tr / '\\')"; }

option_value() { [ "$2" -ge 2 ] || fail "$1 needs a value." "See ./openyr.sh --help"; }

here=$(real_folder "$(dirname -- "$0")") || fail "its own folder cannot be read."
game=
with=
proton_folder=
prefix=
list=no
while [ $# -gt 0 ]; do
	case "$1" in
		--game) option_value "$1" $#; game=$2; shift ;;
		--game=*) game=${1#*=} ;;
		--with) option_value "$1" $#; with=$2; shift ;;
		--with=*) with=${1#*=} ;;
		--proton) option_value "$1" $#; proton_folder=$2; shift ;;
		--proton=*) proton_folder=${1#*=} ;;
		--prefix) option_value "$1" $#; prefix=$2; shift ;;
		--prefix=*) prefix=${1#*=} ;;
		--list) list=yes ;;
		--help | -h) usage; exit 0 ;;
		--) shift; break ;;
		*) fail "unknown option $1" "Options for the game itself go after --." "See ./openyr.sh --help" ;;
	esac
	shift
done
# What is left in "$@" goes to the game.

case "$with" in
	'' | proton | umu | wine) ;;
	*) fail "--with takes proton, umu or wine, not $with" ;;
esac
[ -n "${HOME:-}" ] || fail "HOME is not set."
if [ "$(id -u)" = 0 ]; then say "OpenYR: running as root is not needed. Start it as your normal user." >&2; fi

for file in OpenYRGame.exe Language.dll ui/Arimo.ttf; do
	[ -f "$here/$file" ] || fail "$file is missing beside openyr.sh." "Unpack the whole OpenYR archive again."
done

find_steam

# Yuri's Revenge: the option, the copy used last time, then a search.
remembered=$here/user/linux-game-folder.txt
if [ -n "$game" ]; then
	wanted=$game
	game=$(real_folder "$wanted") || fail "the folder $wanted cannot be opened."
	is_game "$game" || fail "$game does not hold ra2md.mix and ra2.mix." "Choose the folder of Yuri's Revenge itself."
else
	if [ -f "$remembered" ]; then
		IFS= read -r game < "$remembered" || true
		if ! is_game "$game"; then game=; fi
	fi
fi
if [ "$list" = yes ] || [ -z "$game" ]; then find_games; fi

find_proton
find_wine
umu=$(command -v umu-run || true)

if [ "$list" = yes ]; then
	say "Yuri's Revenge folders:"
	if [ -n "$games" ]; then printf '%s\n' "$games" | sed 's/^/  /'; else say "  none"; fi
	[ -z "$game" ] || say "Chosen: $game"
	say "Steam libraries:"
	if [ -n "$libraries" ]; then printf '%s\n' "$libraries" | sed 's/^/  /'; else say "  none"; fi
	say "Proton:  ${proton:-none}"
	say "umu-run: ${umu:-none}"
	say "wine:    ${wine:-none}"
	exit 0
fi

if [ -z "$game" ]; then
	case "$games" in
		'') fail "no copy of Yuri's Revenge was found." \
			"Install it in Steam, or name its folder: ./openyr.sh --game FOLDER" \
			"The folder must hold ra2md.mix and ra2.mix." ;;
		*"$newline"*) ask_game ;;
		*) game=$games ;;
	esac
fi
for file in language.mix langmd.mix; do
	has_file "$game" "$file" || fail "$file is missing from $game." "The copy of Yuri's Revenge is not complete." \
		"In Steam: Properties > Installed Files > Verify integrity of game files."
done

# What runs the game.
if [ -n "$proton_folder" ]; then
	proton=$(real_folder "$proton_folder") || fail "the folder $proton_folder cannot be opened."
	[ -f "$proton/proton" ] || fail "$proton holds no file called proton."
	[ -n "$with" ] || with=proton
fi
if [ -z "$with" ]; then
	if [ -n "$proton" ]; then with=proton
	elif [ -n "$umu" ]; then with=umu
	elif [ -n "$wine" ]; then with=wine
	else fail "Proton, umu-run and wine are all missing. One of them is needed." \
		"With Steam: install Proton 9.0 or later under Library > Tools." \
		"Without Steam: install Wine 9.0 or later from your distribution."
	fi
fi
case "$with" in
	proton)
		[ -n "$proton" ] || fail "no Proton was found in Steam." "Install Proton 9.0 or later under Library > Tools."
		command -v python3 >/dev/null || fail "python3 is missing. Proton needs it."
		version=$(proton_number "$proton")
		if [ -n "$version" ] && [ "$version" -lt 9000 ]; then
			say "OpenYR: this is ${proton##*/}. We test with Proton 9.0; an older one may not work." >&2
		fi
		runner=$proton ;;
	umu)
		[ -n "$umu" ] || fail "umu-run was not found."
		runner=$umu ;;
	wine)
		[ -n "$wine" ] || fail "wine was not found." "Install Wine 9.0 or later from your distribution."
		version=$("$wine" --version 2>/dev/null | sed -n -E 's/^wine-([0-9]+).*$/\1/p')
		if [ -n "$version" ] && [ "$version" -lt 9 ]; then
			say "OpenYR: this is Wine $version. We test with Wine 9.0; an older one may not work." >&2
		fi
		runner=$wine ;;
esac
[ -n "${DISPLAY:-}${WAYLAND_DISPLAY:-}" ] || fail "there is no graphical desktop here." "Start it from a terminal on the desktop."

# The prefix is ours alone. One kind of runner never opens the prefix of another, since each updates it its own way.
[ -n "$prefix" ] || prefix=${XDG_DATA_HOME:-$HOME/.local/share}/openyr/$with
case "$prefix" in /*) ;; *) prefix=$PWD/$prefix ;; esac
marker=$prefix/openyr-prefix.txt
if [ -e "$prefix" ] && [ ! -f "$marker" ]; then
	[ -d "$prefix" ] || fail "$prefix is not a folder."
	if [ -n "$(ls -A "$prefix" 2>/dev/null)" ]; then
		fail "$prefix was not made by OpenYR, so it is left alone." "Name an empty or a new folder with --prefix."
	fi
fi
mkdir -p "$prefix" 2>/dev/null
[ -w "$prefix" ] || fail "the folder $prefix cannot be written."
printf 'The Windows folders of OpenYR (%s). Delete this folder to remove them.\n' "$with" > "$marker"

mkdir -p "$here/user" 2>/dev/null
[ -w "$here/user" ] || fail "$here/user cannot be written." \
	"Unpack OpenYR in a folder of your own, such as your home folder."
printf '%s\n' "$game" > "$remembered"
if [ ! -f "$here/user/RA2MD.INI" ]; then
	printf '[Intro]\r\nPlay=no\r\n\r\n[Video]\r\nRenderFrameRate=240\r\n' > "$here/user/RA2MD.INI"
fi

# Whatever prefix the caller was set up for is another program's.
unset WINEPREFIX WINEARCH PROTONPATH STEAM_COMPAT_DATA_PATH
# OpenYR needs neither .NET nor a web page in Wine, so it does not offer to download them, and adds no menu entries.
export WINEDLLOVERRIDES="mscoree=;mshtml=;winemenubuilder.exe=d"
export WINEDEBUG="${WINEDEBUG--all}"

set -- "$here/OpenYRGame.exe" "-DATADIR=$(windows_path "$game")" "-USERDIR=$(windows_path "$here/user")" "$@"
case "$with" in
	proton)
		steam=$(printf '%s\n' "$steam_roots" | sed -n 1p)
		export STEAM_COMPAT_DATA_PATH="$prefix" STEAM_COMPAT_CLIENT_INSTALL_PATH="${steam:-$HOME/.steam/steam}"
		set -- "$proton/proton" run "$@" ;;
	umu)
		export WINEPREFIX="$prefix" GAMEID="${GAMEID:-umu-default}"
		# Given a Proton, umu-run does not download one of its own.
		if [ -n "$proton" ]; then export PROTONPATH="$proton"; fi
		set -- "$umu" "$@" ;;
	wine)
		export WINEPREFIX="$prefix"
		set -- "$wine" "$@" ;;
esac

log=$here/user/OpenYR-Linux.log
{
	say "OpenYR on Linux, $(date '+%Y-%m-%d %H:%M:%S')"
	say "System:  $(uname -srm)$(sed -n -E 's/^PRETTY_NAME="?([^"]*)"?$/, \1/p' /etc/os-release 2>/dev/null)"
	say "Runner:  $with, $runner"
	say "Prefix:  $prefix"
	say "Game:    $game"
	say "Command: $*"
	say
} > "$log"
say "Starting OpenYR with $with ($runner)."
say "Yuri's Revenge: $game"
say "The first start takes longer. Messages go to $log"
cd "$here" || exit 1
exec "$@" >> "$log" 2>&1
