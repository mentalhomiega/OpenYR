#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright 2026 OpenTS contributors
#
# Runs openyr.sh against made-up Steam folders and stand-ins for Proton, umu-run and Wine. No game and no Wine needed:
#   sh scripts/linux/test_openyr.sh
# TEST_SHELL=bash runs openyr.sh with another shell.
# Every path holds spaces, an apostrophe and a letter outside ASCII, since a player's may.

set -u
script=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)/openyr.sh
work=$(mktemp -d) || exit 1
trap 'rm -rf "$work"' EXIT
failures=0
checks=0

check() {
	checks=$((checks + 1))
	if [ "$2" != "$3" ]; then
		failures=$((failures + 1))
		printf 'FAIL: %s\n  expected: %s\n  got:      %s\n' "$1" "$2" "$3"
	fi
}
check_has() {
	checks=$((checks + 1))
	case "$3" in
		*"$2"*) ;;
		*)
			failures=$((failures + 1))
			printf 'FAIL: %s\n  expected to find: %s\n  in: %s\n' "$1" "$2" "$3" ;;
	esac
}

make_game() {
	mkdir -p "$1"
	for mix in RA2MD.MIX ra2.mix Language.mix langmd.MIX; do : > "$1/$mix"; done
}
# A stand-in that writes its name, the settings the script gives it and one argument per line to $OUT.
make_runner() {
	mkdir -p "$(dirname "$1")"
	cat > "$1" <<'EOF'
#!/bin/sh
if [ "${1:-}" = --version ]; then echo "${WINE_VERSION:-wine-9.0 (Test)}"; exit 0; fi
{
	echo "runner=$0"
	echo "prefix=${WINEPREFIX:-}"
	echo "compat=${STEAM_COMPAT_DATA_PATH:-}"
	echo "client=${STEAM_COMPAT_CLIENT_INSTALL_PATH:-}"
	echo "protonpath=${PROTONPATH:-}"
	echo "folder=$PWD"
	for argument in "$@"; do printf 'arg=%s\n' "$argument"; done
} > "$OUT"
EOF
	chmod +x "$1"
}
# A fresh home, an unpacked OpenYR and a PATH with only what the script needs.
new_home() {
	rm -rf "${work:?}/"*
	HOME="$work/Ann's hôme"
	OUT="$work/out.txt"
	tools="$work/bin"
	steam="$HOME/.local/share/Steam"
	openyr="$HOME/Games/Open YR"
	mkdir -p "$HOME" "$tools" "$openyr/ui"
	for tool in sh bash sed grep find head tr dirname cat id uname date mkdir ls python3 printf; do
		ln -s "$(command -v "$tool")" "$tools/$tool" 2>/dev/null
	done
	: > "$openyr/OpenYRGame.exe"; : > "$openyr/Language.dll"; : > "$openyr/ui/Arimo.ttf"
	cp "$script" "$openyr/openyr.sh"
	export HOME OUT
	unset XDG_DATA_HOME WINEPREFIX PROTONPATH STEAM_COMPAT_DATA_PATH WINE_VERSION
}
run() { text=$(PATH="$tools" DISPLAY=:9 "${TEST_SHELL:-sh}" "$openyr/openyr.sh" "$@" 2>&1 < /dev/null); status=$?; }
started() { sed -n "s/^$1=//p" "$OUT" 2>/dev/null; }
windows() { printf 'Z:%s' "$1" | tr / '\\'; }

# One copy in a second library on another drive, and a numbered Proton beside Experimental.
new_home
card="$work/run/media/SD card"
make_game "$card/steamapps/common/Command & Conquer Red Alert II"
mkdir -p "$steam/steamapps/common/Other game" "$steam/config"
cat > "$steam/steamapps/libraryfolders.vdf" <<EOF
"libraryfolders"
{
	"0"
	{
		"path"		"$steam"
		"apps"
		{
			"228980"		"1234"
		}
	}
	"1"
	{
		"path"		"$card"
	}
	"2"
	{
		"path"		"$work/not mounted"
	}
}
EOF
make_runner "$steam/steamapps/common/Proton 8.0/proton"
make_runner "$steam/steamapps/common/Proton 9.0 (Beta)/proton"
make_runner "$card/steamapps/common/Proton 10.0/proton"
make_runner "$steam/steamapps/common/Proton - Experimental/proton"
mkdir -p "$steam/steamapps/common/Proton EasyAntiCheat Runtime"
make_runner "$tools/wine"
make_runner "$tools/umu-run"
WINEPREFIX="$HOME/another game" STEAM_COMPAT_DATA_PATH="$HOME/another game"
export WINEPREFIX STEAM_COMPAT_DATA_PATH
run -- -SPAWN "two words"
check "starts" 0 "$status"
check "the newest Proton runs it" "$card/steamapps/common/Proton 10.0/proton" "$(started runner)"
check "its own prefix" "$HOME/.local/share/openyr/proton" "$(started compat)"
check "no inherited Wine prefix" "" "$(started prefix)"
check "the Steam folder" "$steam" "$(started client)"
check "the arguments" "run
$openyr/OpenYRGame.exe
-DATADIR=$(windows "$card/steamapps/common/Command & Conquer Red Alert II")
-USERDIR=$(windows "$openyr/user")
-SPAWN
two words" "$(started arg)"
check "the working folder" "$openyr" "$(started folder)"
check_has "default settings" "RenderFrameRate=240" "$(cat "$openyr/user/RA2MD.INI")"
check_has "the log names the runner" "Proton 10.0" "$(cat "$openyr/user/OpenYR-Linux.log")"
echo "Mine=yes" > "$openyr/user/RA2MD.INI"
run
check "settings are kept" "Mine=yes" "$(cat "$openyr/user/RA2MD.INI")"
run --with umu
check "umu-run by name" "$tools/umu-run" "$(started runner)"
check "a prefix for umu-run" "$HOME/.local/share/openyr/umu" "$(started prefix)"
check "umu-run gets the Proton" "$card/steamapps/common/Proton 10.0" "$(started protonpath)"
run --with=wine
check "wine by name" "$tools/wine" "$(started runner)"
check "a prefix for wine" "$HOME/.local/share/openyr/wine" "$(started prefix)"
run --proton "$steam/steamapps/common/Proton 8.0"
check "a Proton by folder" "$steam/steamapps/common/Proton 8.0/proton" "$(started runner)"
mkdir -p "$HOME/other prefix"; : > "$HOME/other prefix/system.reg"; rm -f "$OUT"
run --with wine --prefix "$HOME/other prefix"
check "a prefix of another program is refused" 1 "$status"
check "and nothing starts" "" "$(started runner)"
check_has "and says why" "was not made by OpenYR" "$text"
run --with wine --prefix "$HOME/my prefix"
check "a new prefix" "$HOME/my prefix" "$(started prefix)"

# Two copies: no question without a terminal, then the option, which is remembered.
make_game "$steam/steamapps/common/Collection/RA2"
rm -f "$openyr/user/linux-game-folder.txt" "$OUT"
run
check "two copies stop it" 1 "$status"
check_has "both are listed" "2) $card" "$text"
check_has "and the option named" "--game" "$text"
run --game "$steam/steamapps/common/Collection/RA2"
check "the named copy starts" 0 "$status"
run
check_has "and is remembered" "Collection\\RA2" "$(started arg)"
run --list
check_has "the list" "$steam/steamapps/common/Collection/RA2" "$text"

# The question itself, answered through a terminal where script(1) is there to make one.
if command -v script >/dev/null; then
	rm -f "$openyr/user/linux-game-folder.txt" "$OUT"
	printf 'x\n9\n2\n' | PATH="$tools:$PATH" DISPLAY=:9 script -qec "sh \"$openyr/openyr.sh\"" /dev/null > /dev/null 2>&1
	check_has "the second copy is chosen" "SD card" "$(started arg)"
fi

# An old numbered Proton comes after everything newer, and says that it is old.
new_home
make_game "$steam/steamapps/common/RA2"
make_runner "$steam/steamapps/common/Proton 7.0/proton"
make_runner "$steam/steamapps/common/Proton 8.0/proton"
run
check "an old Proton starts when there is no other" "$steam/steamapps/common/Proton 8.0/proton" "$(started runner)"
check_has "with a warning" "this is Proton 8.0" "$text"
make_runner "$steam/compatibilitytools.d/GE-Proton9-20/proton"
run
check "an added Proton comes before it" "$steam/compatibilitytools.d/GE-Proton9-20/proton" "$(started runner)"
make_runner "$steam/steamapps/common/Proton - Experimental/proton"
run
check "and Experimental before that" "$steam/steamapps/common/Proton - Experimental/proton" "$(started runner)"

# Flatpak Steam with the old library file, Windows line ends and only an added Proton; then an unpack in the game folder.
new_home
steam="$HOME/.var/app/com.valvesoftware.Steam/.local/share/Steam"
mkdir -p "$steam/steamapps" "$steam/compatibilitytools.d"
make_game "$work/games/steamapps/common/Red Alert 2"
printf '"LibraryFolders"\r\n{\r\n\t"TimeNextStatsReport"\t\t"123"\r\n\t"1"\t\t"%s"\r\n}\r\n' "$work/games" > "$steam/steamapps/libraryfolders.vdf"
make_runner "$steam/compatibilitytools.d/GE-Proton9-20/proton"
run
check "Flatpak Steam" "$steam/compatibilitytools.d/GE-Proton9-20/proton" "$(started runner)"
check_has "the old library file" "Red Alert 2" "$(started arg)"
new_home
make_game "$HOME/Games"
make_runner "$tools/wine"
run
check "unpacked inside the game folder" 0 "$status"
check_has "the folder above is the game" "-DATADIR=$(windows "$HOME/Games")" "$(started arg)"
WINE_VERSION=wine-8.0.2; export WINE_VERSION
run
check_has "an old Wine is named" "Wine 8" "$text"

# What is missing is said.
new_home
make_runner "$tools/wine"
run
check "no game" 1 "$status"
check_has "no game is named" "no copy of Yuri's Revenge was found" "$text"
mkdir -p "$work/empty"
run --game "$work/empty"
check_has "a wrong folder" "does not hold ra2md.mix" "$text"
make_game "$HOME/game"
rm "$HOME/game/langmd.MIX"
run --game "$HOME/game"
check_has "an incomplete copy" "langmd.mix is missing" "$text"
make_game "$HOME/game"
rm "$tools/wine"
run --game "$HOME/game"
check_has "nothing to run it with" "are all missing" "$text"
run --game "$HOME/game" --with wine
check_has "no wine" "wine was not found" "$text"
run --game
check_has "an option without its value" "needs a value" "$text"
run --bogus
check_has "an unknown option" "unknown option --bogus" "$text"
rm "$openyr/Language.dll"
run
check_has "a file missing from the package" "Language.dll is missing" "$text"

printf '%s checks, %s failed\n' "$checks" "$failures"
[ "$failures" = 0 ]
