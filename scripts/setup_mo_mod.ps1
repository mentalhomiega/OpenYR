# Makes a mod folder for Mental Omega from an installed copy of the mod. The install is only read.
#
#   powershell.exe -NoProfile -File scripts\setup_mo_mod.ps1 -Source "D:\Games\Mental Omega" -Dest "<DataDir>\Mods\MentalOmega"
#
# It copies the mod's data files and writes a mod.ini that names them:
#   expandmo*.mix, ecachemo*.mix, thememo.mix   the mod's archives (-Link links them instead of copying)
#   rules, art, AI, sound, eva, theme and battle INI files, ra2md.csf and stringtable*.csf, when they sit loose in the install
#   with -Maps, the .map files under MapsMO, flat into the folder, so a skirmish can name them
#   the client's game modes and game options: INI\MentalOmegaMaps.ini, INI\Map Code\*.ini, INI\Game Options\*.ini and
#   Resources\GameOptions.ini, kept in their folders, and a [Lobby] section in mod.ini that names them (docs/LOBBY_MODES.md)
#   the client's mission list, INI\BattleClient.ini, which the mission browser finds in the mod folder without a mod.ini key, and
#   our own INI\MissionGroups.ini (scripts\gedo_mp\MentalOmega.missiongroups.ini), which groups the missions by faction and act
# The mod's uimd.ini hides the Single Player and Skirmish buttons, which suits the launcher the mod is played through, so mod.ini
# sets FollowMenuButtons=no to keep them. Remove that line to follow the mod's menu.
#   the client's look for our menus (docs/UI_CONSISTENCY.md, the manual's mod.ini page): its colours file, Resources\DTACnCNetClient.ini,
#   and its logo, button pictures and a click sound, copied flat under the names mt-*.png and mt-*.wav, with a [MenuTheme] section in mod.ini. A missing
#   file is left out and its key with it, so that menu part keeps the default look. The art stays in the player's own data folder.
# It never copies a DLL, an EXE, a save or any client file but the lobby files above. The base game's archives (ra2md.mix, langmd.mix and so on)
# stay in the data directory; the mod needs its own copy of the game, as Mental Omega does.
#
# The mod is then chosen with Mods=MentalOmega in [Options] of RA2MD.INI, with -MOD=MentalOmega, or on the Mods screen,
# and takes effect at the next start.
param(
	[Parameter(Mandatory = $true)][string]$Source,
	[Parameter(Mandatory = $true)][string]$Dest,
	[switch]$Link,
	[switch]$Maps
)

$ErrorActionPreference = 'Stop'

if (-not (Test-Path -LiteralPath $Source -PathType Container)) {
	Write-Error "setup_mo_mod: no folder $Source"
	exit 1
}
$sourceFull = (Resolve-Path -LiteralPath $Source).Path
New-Item -ItemType Directory -Force -Path $Dest | Out-Null
$destFull = (Resolve-Path -LiteralPath $Dest).Path

# Only data files of these kinds are taken, so that no program of the install can be copied by mistake.
$wanted = @(
	'^expandmo\d\d\.mix$', '^ecachemo\d\d\.mix$', '^thememo\.mix$',
	'^(rules|art|ai|sound|eva|theme|battle)mo\.ini$',
	'^ra2md\.csf$', '^stringtable\d\d\.csf$'
)

$copied = 0
$kept = 0
function Install-File([System.IO.FileInfo]$file, [string]$target) {
	if (Test-Path -LiteralPath $target) {
		# A hotfix can change a file without changing its size, so the write time must match as well.
		$have = Get-Item -LiteralPath $target
		if ($have.Length -eq $file.Length -and $have.LastWriteTimeUtc -eq $file.LastWriteTimeUtc) {
			$script:kept++
			return
		}
	}
	if (Test-Path -LiteralPath $target) { Remove-Item -LiteralPath $target -Force }
	if ($Link) {
		New-Item -ItemType HardLink -Path $target -Target $file.FullName | Out-Null
	} else {
		Copy-Item -LiteralPath $file.FullName -Destination $target
	}
	$script:copied++
}

foreach ($file in Get-ChildItem -LiteralPath $sourceFull -File) {
	foreach ($pattern in $wanted) {
		if ($file.Name -match $pattern) {
			Install-File $file (Join-Path $destFull $file.Name)
			break
		}
	}
}

# The lobby files keep their folders, because the client's files name one another by those paths.
$lobby = @('INI\MentalOmegaMaps.ini', 'INI\BattleClient.ini', 'Resources\GameOptions.ini')
foreach ($folder in @('INI\Map Code', 'INI\Game Options')) {
	$full = Join-Path $sourceFull $folder
	if (Test-Path -LiteralPath $full -PathType Container) {
		$lobby += @(Get-ChildItem -LiteralPath $full -File -Filter *.ini | ForEach-Object { Join-Path $folder $_.Name })
	}
}
$lobbyFound = $false
foreach ($relative in $lobby) {
	$file = Join-Path $sourceFull $relative
	if (-not (Test-Path -LiteralPath $file -PathType Leaf)) { continue }
	$target = Join-Path $destFull $relative
	New-Item -ItemType Directory -Force -Path (Split-Path -Parent $target) | Out-Null
	Install-File (Get-Item -LiteralPath $file) $target
	if ($relative -eq 'INI\MentalOmegaMaps.ini') { $lobbyFound = $true }
}

# The client's look. Each entry is the file in the install and the name it takes in the mod folder.
$themeFiles = [ordered]@{
	'Resources\splashScreen.png' = 'mt-logo.png'
	'Resources\110pxbtn.png' = 'mt-button.png'
	'Resources\110pxbtn_c.png' = 'mt-button-hover.png'
	'Resources\button.wav' = 'mt-click.wav'
}
$themeHave = @{}
foreach ($relative in $themeFiles.Keys) {
	$file = Join-Path $sourceFull $relative
	if (Test-Path -LiteralPath $file -PathType Leaf) {
		Install-File (Get-Item -LiteralPath $file) (Join-Path $destFull $themeFiles[$relative])
		$themeHave[$themeFiles[$relative]] = $true
	}
}
$themeClient = Join-Path $sourceFull 'Resources\DTACnCNetClient.ini'
$themeClientFound = Test-Path -LiteralPath $themeClient -PathType Leaf
if ($themeClientFound) {
	New-Item -ItemType Directory -Force -Path (Join-Path $destFull 'Resources') | Out-Null
	Install-File (Get-Item -LiteralPath $themeClient) (Join-Path $destFull 'Resources\DTACnCNetClient.ini')
}

# The mission grouping (faction and act of each mission, and the epilogue maps) is ours, not the client's: the file beside this script.
$groups = Join-Path $PSScriptRoot 'gedo_mp\MentalOmega.missiongroups.ini'
if (Test-Path -LiteralPath $groups -PathType Leaf) {
	$target = Join-Path $destFull 'INI\MissionGroups.ini'
	New-Item -ItemType Directory -Force -Path (Split-Path -Parent $target) | Out-Null
	Copy-Item -LiteralPath $groups -Destination $target -Force
}

# The modes the client also offers for maps its list does not name.
$customModes = ''
$definitions = Join-Path $sourceFull 'Resources\ClientDefinitions.ini'
if (Test-Path -LiteralPath $definitions -PathType Leaf) {
	$line = Select-String -LiteralPath $definitions -Pattern '^\s*AllowedCustomGameModes\s*=\s*(.*?)\s*$' | Select-Object -First 1
	if ($line) { $customModes = $line.Matches[0].Groups[1].Value }
}

if ($Maps) {
	$mapRoot = Join-Path $sourceFull 'MapsMO'
	if (Test-Path -LiteralPath $mapRoot -PathType Container) {
		foreach ($file in Get-ChildItem -LiteralPath $mapRoot -Recurse -File -Filter *.map) {
			Install-File $file (Join-Path $destFull $file.Name)
		}
	}
}

$manifest = @"
[Mod]
Name=Mental Omega
Description=Mental Omega, an Ares based Yuri's Revenge mod. Needs the game's own data in the data directory.

[Files]
Rules=RULESMO.INI
Art=ARTMO.INI
AI=AIMO.INI
Sound=SOUNDMO.INI
Theme=THEMEMO.INI
Eva=EVAMO.INI
Battle=BATTLEMO.INI
TheaterSuffix=MO
Mission=MISSIONMO.INI
MapSelect=MAPSELMO.INI

[Archives]
ExpandPrefix=EXPANDMO,EXPANDMD
Theme=THEMEMO.MIX

[Menu]
FollowMenuButtons=no
"@
if ($lobbyFound) {
	$manifest += @"


[Lobby]
Maps=INI\MentalOmegaMaps.ini
Options=Resources\GameOptions.ini
CustomMapModes=$customModes
"@
}
# The accent is the purple of the mod's logo; the client's INI has no accent. Its DisabledButtonColor is red, which reads as an error on a
# disabled control, so Disabled= takes the grey of its LockedGameColor instead.
if ($themeHave.Count -gt 0 -or $themeClientFound) {
	$manifest += "`r`n`r`n[MenuTheme]`r`nName=Mental Omega`r`nAccent=#b232dc`r`nDisabled=138,118,118"
	if ($themeClientFound) { $manifest += "`r`nClientIni=Resources\DTACnCNetClient.ini" }
	foreach ($pair in @(@('Logo', 'mt-logo.png'), @('ButtonArt', 'mt-button.png'), @('ButtonHoverArt', 'mt-button-hover.png'), @('ClickSound', 'mt-click.wav'))) {
		if ($themeHave.ContainsKey($pair[1])) { $manifest += "`r`n$($pair[0])=$($pair[1])" }
	}
}
Set-Content -LiteralPath (Join-Path $destFull 'mod.ini') -Value $manifest -Encoding ascii

"setup_mo_mod: $copied files written, $kept already there, mod.ini written in $destFull"
$present = @(Get-ChildItem -LiteralPath $destFull -File -Filter 'expandmo*.mix').Count
if ($present -eq 0) { Write-Warning 'no expandmo*.mix found in the source; the mod will have no rules' }
