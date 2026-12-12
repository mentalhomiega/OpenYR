# Makes the Mental Omega and Gedo Edition mod folders OpenYR plays from, out of the player's own Mental Omega install.
#
#   powershell.exe -NoProfile -ExecutionPolicy Bypass -File setup_gedo_mp.ps1 [-Source <Mental Omega folder>] [-Gedo <Gedo Edition folder>] [-Mods Both|MentalOmega|GedoEdition] [-Copy]
#
# -Source is the Mental Omega folder, the one that holds gamemd.exe, ra2md.mix and the expandmo*.mix archives. It is also where
# the mod folders go, in <Source>\Mods. Without -Source it is the folder above this package's, or this package's own
# folder when the package was unpacked straight into the Mental Omega folder.
# -Gedo is the folder Gedo Edition was unpacked in. Without it, the Mental Omega folder is looked in, since Gedo Edition is
# usually unpacked over a Mental Omega install; the Gedo Edition mod is made only when the folder holds GedoRules.ini.
# The big archives are hard links to the install's files, which cost no space, and are copied when the folder cannot take
# a link; -Copy always copies. Nothing in the install is changed or removed, and no program of it is copied.
#
# The mod.ini files come from the setup folder beside this script. Each names the client's lobby files, which the setup copies
# into the mod folder in their own folders: INI\MentalOmegaMaps.ini, INI\Map Code, INI\Game Options and Resources\GameOptions.ini.
# That is what gives the skirmish lobby and the CnCNet room their game modes and options. INI\BattleClient.ini, the client's mission
# list, is copied too; the mission browser finds it there and groups the missions as the client does.
param(
	[string]$Source = '',
	[string]$Gedo = '',
	[ValidateSet('Both', 'MentalOmega', 'GedoEdition')][string]$Mods = 'Both',
	[switch]$Copy
)

$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$manifests = Join-Path $here 'setup'
if (-not (Test-Path -LiteralPath $manifests -PathType Container)) { $manifests = $here }

if (-not $Source) {
	# The package is unpacked inside the Mental Omega folder, or straight into it, as the Play launchers allow.
	$Source = Split-Path -Parent $here
	if (Test-Path -LiteralPath (Join-Path $here 'ra2md.mix') -PathType Leaf) { $Source = $here }
}
if (-not (Test-Path -LiteralPath (Join-Path $Source 'ra2md.mix') -PathType Leaf)) {
	Write-Error "No ra2md.mix in $Source or in this package's folder. Unpack this package inside your Mental Omega folder, or pass its folder as -Source."
	exit 1
}
$source = (Resolve-Path -LiteralPath $Source).Path
if (-not @(Get-ChildItem -LiteralPath $source -File -Filter 'expandmo*.mix').Count) {
	Write-Error "No expandmo*.mix in $source, so this is not a Mental Omega folder."
	exit 1
}
$gedoSource = $null
foreach ($candidate in @($Gedo, $source)) {
	if ($candidate -and (Test-Path -LiteralPath (Join-Path $candidate 'GedoRules.ini') -PathType Leaf)) { $gedoSource = (Resolve-Path -LiteralPath $candidate).Path; break }
}
if ($Gedo -and -not $gedoSource) { Write-Error "No GedoRules.ini in $Gedo."; exit 1 }

$linked = 0
$copied = 0
# Puts a file in the mod folder: a hard link, or a copy when it cannot be linked. A file already there is replaced.
function Put-File([string]$from, [string]$to, [switch]$AlwaysCopy) {
	New-Item -ItemType Directory -Force -Path (Split-Path -Parent $to) | Out-Null
	if (Test-Path -LiteralPath $to) { Remove-Item -LiteralPath $to -Force }
	if (-not $AlwaysCopy -and -not $Copy) {
		try { New-Item -ItemType HardLink -Path $to -Target $from -ErrorAction Stop | Out-Null; $script:linked++; return } catch { }
	}
	Copy-Item -LiteralPath $from -Destination $to
	$script:copied++
}

# The loose data files the game reads ahead of any archive. Only data files are taken, never a program.
$looseData = '^(rules|art|ai|sound|eva|theme|battle|mission)mo\.ini$', '^ra2md\.csf$', '^stringtable\d\d\.csf$', '^Gedo(Rules|Art|Sound)\.ini$', '^game\.fnt$', '^uimd\.ini$'
$archives = '^expandmo\d\d\.mix$', '^ecachemo\d\d\.mix$', '^thememo\.mix$'

function Put-Matching([string]$folder, [string[]]$patterns, [string]$dest, [switch]$AlwaysCopy) {
	foreach ($file in Get-ChildItem -LiteralPath $folder -File) {
		foreach ($pattern in $patterns) {
			if ($file.Name -match $pattern) { Put-File $file.FullName (Join-Path $dest $file.Name) -AlwaysCopy:$AlwaysCopy; break }
		}
	}
}

# A map goes flat into the mod folder, which is how a skirmish names it. A later map of the same name replaces an earlier one.
function Put-Maps([string]$folder, [string]$dest, [hashtable]$prefer = @{}) {
	if (-not (Test-Path -LiteralPath $folder -PathType Container)) { return }
	foreach ($map in Get-ChildItem -LiteralPath $folder -Recurse -File -Filter '*.map') {
		$key = $map.Name.ToLowerInvariant()
		if ($prefer.ContainsKey($key) -and (Split-Path -Leaf $map.DirectoryName) -ne $prefer[$key]) { continue }
		Put-File $map.FullName (Join-Path $dest $map.Name)
	}
}

# The lobby files keep their folders, because the client's files name one another by those paths.
function Put-Lobby([string]$folder, [string]$dest) {
	$files = @('INI\MentalOmegaMaps.ini', 'INI\BattleClient.ini', 'Resources\GameOptions.ini')
	foreach ($sub in 'INI\Map Code', 'INI\Game Options') {
		$full = Join-Path $folder $sub
		if (Test-Path -LiteralPath $full -PathType Container) {
			$files += @(Get-ChildItem -LiteralPath $full -File -Filter '*.ini' | ForEach-Object { Join-Path $sub $_.Name })
		}
	}
	$found = 0
	foreach ($relative in $files) {
		$from = Join-Path $folder $relative
		if (Test-Path -LiteralPath $from -PathType Leaf) { Put-File $from (Join-Path $dest $relative) -AlwaysCopy; $found++ }
	}
	return $found
}

# The mod.ini, with the modes the client lets any map be played in taken from the client's own file when it has them.
function Write-Manifest([string]$name, [string]$dest, [string]$clientFolder) {
	$text = Get-Content -LiteralPath (Join-Path $manifests "$name.mod.ini") -Raw
	$definitions = Join-Path $clientFolder 'Resources\ClientDefinitions.ini'
	if (Test-Path -LiteralPath $definitions -PathType Leaf) {
		$line = Select-String -LiteralPath $definitions -Pattern '^\s*AllowedCustomGameModes\s*=\s*(.*?)\s*$' | Select-Object -First 1
		if ($line -and $line.Matches[0].Groups[1].Value) { $text = $text -replace '(?m)^CustomMapModes=.*$', ('CustomMapModes=' + $line.Matches[0].Groups[1].Value) }
	}
	Set-Content -LiteralPath (Join-Path $dest 'mod.ini') -Value $text -Encoding ascii
}

$modsFolder = Join-Path $source 'Mods'
if ($gedoSource -eq $source -and $Mods -ne 'GedoEdition') {
	Write-Warning 'Gedo Edition is unpacked over this Mental Omega folder, so its rules, art and sound are the ones Mental Omega is made from here too.'
}

if ($Mods -ne 'GedoEdition') {
	$dest = Join-Path $modsFolder 'MentalOmega'
	New-Item -ItemType Directory -Force -Path $dest | Out-Null
	Put-Matching $source $archives $dest
	Put-Matching $source $looseData $dest
	Put-Maps (Join-Path $source 'MapsMO') $dest
	$lobbyFiles = Put-Lobby $source $dest
	Write-Manifest 'MentalOmega' $dest $source
	# Our grouping of the missions by faction and act; the client's own list does not carry the epilogue maps.
	$groups = Join-Path $manifests 'MentalOmega.missiongroups.ini'
	if (Test-Path -LiteralPath $groups -PathType Leaf) {
		New-Item -ItemType Directory -Force -Path (Join-Path $dest 'INI') | Out-Null
		Copy-Item -LiteralPath $groups -Destination (Join-Path $dest 'INI\MissionGroups.ini') -Force
	}
	"Mental Omega: $dest ($lobbyFiles lobby files)"
}

if ($Mods -ne 'MentalOmega') {
	if (-not $gedoSource) {
		Write-Warning 'No Gedo Edition found (no GedoRules.ini in the Mental Omega folder or in -Gedo), so only Mental Omega was set up.'
	} else {
		$dest = Join-Path $modsFolder 'GedoEdition'
		New-Item -ItemType Directory -Force -Path $dest | Out-Null
		# Mental Omega's archives first, then Gedo Edition's. Archives are searched from 99 down, so Gedo's expandmo69 sits
		# below the 95 to 99 that both hold.
		Put-Matching $source $archives $dest
		if ($gedoSource -ne $source) { Put-Matching $gedoSource $archives $dest }
		Put-Maps (Join-Path $source 'MapsMO') $dest
		# Four map names occur in two of Gedo Edition's folders; the one the client's map list names wins.
		$prefer = @{ 'coop_repeat.map' = 'Mission'; 'coop_xlshc.map' = 'SandBox'; 'coop_xlshf.map' = 'SandBox'; 'coop_xlshsh.map' = 'SandBox' }
		Put-Maps (Join-Path $gedoSource 'MapsMO') $dest $prefer
		Put-Maps (Join-Path $gedoSource 'Maps') $dest $prefer
		# The loose data files that make it Gedo Edition's rules, art and sound.
		Put-Matching $source $looseData $dest
		if ($gedoSource -ne $source) { Put-Matching $gedoSource $looseData $dest -AlwaysCopy }
		# The lobby files: Mental Omega's, then Gedo Edition's over them.
		$lobbyFiles = Put-Lobby $source $dest
		if ($gedoSource -ne $source) { $lobbyFiles = Put-Lobby $gedoSource $dest }
		Write-Manifest 'GedoEdition' $dest $gedoSource
		"Gedo Edition: $dest ($lobbyFiles lobby files)"
	}
}

"setup_gedo_mp: $linked linked, $copied copied, in $modsFolder"
