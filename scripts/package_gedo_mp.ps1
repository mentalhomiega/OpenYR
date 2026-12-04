# Packages the build and the setup a group needs to play Mental Omega and Gedo Edition multiplayer through the built-in
# CnCNet lobby, as build\gedo-mp\OpenYR-GedoMP-<version>.zip. The zip is not uploaded or sent anywhere.
#
#   powershell.exe -NoProfile -ExecutionPolicy Bypass -File scripts\package_gedo_mp.ps1 [-Version <text>] [-Build modern]
#
# The zip holds only our engine (Game.exe, Language.dll, the ui folder), the licences, the mod.ini files with the lobby
# declarations that give the lobbies Mental Omega's and Gedo Edition's game modes (scripts\gedo_mp), the setup script that
# makes the mod folders out of the player's own Mental Omega install, launchers and a README. It holds no Mental Omega,
# Gedo Edition or Westwood file: each player unpacks it inside their own Mental Omega folder and runs the setup.
# -Build agent32 packages build-agent32 and src-agent32 instead of build-modern and src-modern.
# The package holds the 64-bit build, from build-<Build>-x64\bin\Release. -Arch x86 packages the 32-bit build in
# build-<Build>\bin\Release. -BinDir names another build output folder. Game.exe and Language.dll must be of that
# platform, or nothing is written.
param([string]$Version = (Get-Date -Format 'yyyy-MM-dd'), [string]$Build = 'modern',
      [ValidateSet('x64', 'x86')][string]$Arch = 'x64', [string]$BinDir = '')

$source = Split-Path $PSScriptRoot -Parent
$work = if ((Split-Path $source -Leaf) -like 'src-*') { Split-Path $source -Parent } else { $source }
$bin = if ($BinDir) { $BinDir } elseif ($Arch -eq 'x64') { Join-Path $work "build-$Build-x64\bin\Release" } else { Join-Path $work "build-$Build\bin\Release" }
$out = Join-Path $work 'build\gedo-mp'
$name = 'OpenYR-GedoMP'
$stage = Join-Path $out $name
$zip = Join-Path $out "$name-$Version.zip"
$files = Join-Path $PSScriptRoot 'gedo_mp'

foreach ($needed in 'Game.exe', 'Language.dll', 'ui') {
    if (-not (Test-Path (Join-Path $bin $needed))) { throw "No $needed in $bin. Build the Release configuration first." }
}
# Returns x64 or x86 for a Windows program or DLL, from the machine field of its PE header.
function Get-FileArch([string]$path) {
    $bytes = [System.IO.File]::ReadAllBytes($path)
    $pe = [BitConverter]::ToInt32($bytes, 0x3C)
    $machine = [BitConverter]::ToUInt16($bytes, $pe + 4)
    if ($machine -eq 0x8664) { return 'x64' }
    if ($machine -eq 0x014C) { return 'x86' }
    return ('machine 0x{0:X4}' -f $machine)
}
foreach ($program in 'Game.exe', 'Language.dll') {
    $path = Join-Path $bin $program
    if ((Get-FileArch $path) -ne $Arch) { throw "$path is $(Get-FileArch $path), not $Arch. Build that platform, or pass -Arch." }
}
# The stage and the zip are made only under build\gedo-mp.
if (Test-Path $stage) { Remove-Item -LiteralPath $stage -Recurse -Force }
if (Test-Path $zip) { Remove-Item -LiteralPath $zip -Force }
New-Item -ItemType Directory -Force $stage, (Join-Path $stage 'setup'), (Join-Path $stage 'licenses'), (Join-Path $stage 'user') | Out-Null

Copy-Item (Join-Path $bin 'Game.exe'), (Join-Path $bin 'Language.dll') $stage
Copy-Item (Join-Path $bin 'ui') $stage -Recurse
Copy-Item (Join-Path $source 'LICENSE.md') $stage
Copy-Item (Join-Path $source 'thirdparty\licenses\*') (Join-Path $stage 'licenses')

Copy-Item (Join-Path $files 'MentalOmega.mod.ini'), (Join-Path $files 'GedoEdition.mod.ini') (Join-Path $stage 'setup')
Copy-Item (Join-Path $files 'setup_gedo_mp.ps1') $stage

$commit = (& git -C $source rev-parse --short HEAD).Trim()
(Get-Content -LiteralPath (Join-Path $files 'README.txt') -Raw).Replace('{VERSION}', $Version).Replace('{COMMIT}', $commit) |
    Set-Content -Encoding ascii (Join-Path $stage 'README.txt')
"Build=$Version`r`nCommit=$commit`r`n" | Set-Content -Encoding ascii -NoNewline (Join-Path $stage 'OPENYR-BUILD.txt')

@"
[Intro]
Play=no

[Video]
RenderFrameRate=240
"@ | Set-Content -Encoding ascii (Join-Path $stage 'user\RA2MD.INI')

# The package sits inside the Mental Omega folder, which is the game data folder: the one above it, or this folder
# itself when the build was unpacked straight into the game folder.
$findData = "set DATA=%~dp0..`r`nif exist `"%~dp0ra2md.mix`" set DATA=%~dp0.`r`n"
"@echo off`r`n$($findData)start `"`" `"%~dp0Game.exe`" -DATADIR=`"%DATA%`" -USERDIR=`"%~dp0user`" -MOD=MentalOmega" |
    Set-Content -Encoding ascii (Join-Path $stage 'Play Mental Omega.cmd')
"@echo off`r`n$($findData)start `"`" `"%~dp0Game.exe`" -DATADIR=`"%DATA%`" -USERDIR=`"%~dp0user`" -MOD=GedoEdition" |
    Set-Content -Encoding ascii (Join-Path $stage 'Play Gedo Edition.cmd')
"@echo off`r`npowershell.exe -NoProfile -ExecutionPolicy Bypass -File `"%~dp0setup_gedo_mp.ps1`" %*`r`npause" |
    Set-Content -Encoding ascii (Join-Path $stage 'Set up Mental Omega.cmd')

Add-Type -AssemblyName System.IO.Compression.FileSystem
[IO.Compression.ZipFile]::CreateFromDirectory($stage, $zip, [IO.Compression.CompressionLevel]::Optimal, $true)
"Packaged the $Arch build: $zip"
Get-ChildItem -LiteralPath $stage -Recurse -File | Where-Object { $_.FullName -notlike (Join-Path $stage 'ui\*') -and $_.FullName -notlike (Join-Path $stage 'licenses\*') } |
    ForEach-Object { $_.FullName.Substring($stage.Length + 1) }
