# Runs OpenYR.exe against fake game folders and a test content.ini: the state report, the content window
# (saved as a picture by /CONTENTSHOT, which closes it) and the runs that must not show it. It starts no
# game, shows no window the script does not close, and writes only under a temporary folder.
param(
	[Parameter(Mandatory = $true)][string]$Launcher
)

$ErrorActionPreference = 'Stop'
$failures = 0

function Check([bool]$condition, [string]$what) {
	$state = if ($condition) { 'ok' } else { 'FAILED' }
	'{0,-76} {1}' -f $what, $state
	if (-not $condition) { $script:failures++ }
}

$root = Join-Path ([IO.Path]::GetTempPath()) ("openyr-content-e2e-" + $PID)
if (Test-Path $root) { Remove-Item $root -Recurse -Force }
$install = Join-Path $root 'install'
New-Item -ItemType Directory -Force -Path $install, "$root\disc\INSTALL", "$root\other" | Out-Null
Copy-Item $Launcher "$install\OpenYR.exe"
# The AddressSanitizer build keeps its runtime beside the launcher.
Copy-Item "$(Split-Path $Launcher)\clang_rt.*.dll" $install -ErrorAction SilentlyContinue

Set-Content "$root\disc\INSTALL\ra2.mix" 'a'
Set-Content "$root\disc\INSTALL\language.mix" 'b'
Set-Content "$root\other\ra2md.mix" 'c'
Set-Content "$root\other\langmd.mix" 'd'
Set-Content "$root\other\audiomd.mix" 'e'

@"
[Package.RA2]
Name=Base
Required=yes
Files=ra2.mix, language.mix
[Package.YR]
Name=Yuri
Required=yes
Files=ra2md.mix, langmd.mix, audiomd.mix|audio.mix
[Source.Disc]
Name=Test disc
Kind=folder
Folder=$root\disc
SubFolder=INSTALL
[Source.Other]
Name=Another folder
Kind=browse
[Mod.Test]
Name=Test mod
Version=1.0
Folder=TestMod
ModDB=https://www.moddb.com/mods/test
[Mod.Quiet]
Name=Quiet mod
Version=4.0.1
Folder=QuietMod
Needs=Test
Description=A mod with no download and no link.
"@ | Set-Content "$install\content.ini" -Encoding UTF8

function Run([string[]]$arguments, [string]$tag) {
	$log = "$root\$tag.log"
	$out = "$root\$tag.out"
	$process = Start-Process "$install\OpenYR.exe" -ArgumentList ($arguments + "/LOG=$log") -RedirectStandardOutput $out -PassThru -NoNewWindow
	$null = $process.Handle
	if (-not $process.WaitForExit(60000)) {
		Stop-Process -Id $process.Id -Force
		$script:failures++
		'the launcher did not exit within 60 seconds'
	}
	[pscustomobject]@{ Log = $(if (Test-Path $log) { Get-Content $log -Raw } else { '' }); Out = $(if (Test-Path $out) { Get-Content $out -Raw } else { '' }); Code = $process.ExitCode }
}

$state = Run @('/CONTENTSTATE') 'state'
Check ($state.Code -eq 0) 'the state report exits with 0'
Check ($state.Out -match 'Package RA2: Missing \(required\) missing ra2.mix missing language.mix') 'it reports the base package missing'
Check ($state.Out -match 'Source Test disc .*: not verified' -and $state.Out -match 'offers RA2 \(2 file\(s\), complete\)') 'it finds the disc source and what it offers'
Check ($state.Out -match 'Mod Test: Not installed; no download') 'it reports a mod with no download'
Check ($state.Out -match 'Mod Quiet: Not installed; needs Test mod; no download, no page \(install from file\)') 'it reports a mod with no download and no page'

$identify = Run @("/IDENTIFY=$root\disc") 'identify'
Check ($identify.Out -match 'Id=ra2.mix,\d+,[0-9a-f]{64}') '/IDENTIFY writes Id lines'

$shot = "$root\window.bmp"
$window = Run @(('/CONTENTSHOT=' + $shot), '/CONTENTTALL', '/NOGAME', '/NOPICKER') 'window'
Check ($window.Log -match 'A required package is missing, so the content window opens') 'a missing required package opens the window'
Check ((Test-Path $shot) -and (Get-Item $shot).Length -gt 10000) 'the window was drawn and saved as a picture'
Check ($window.Log -match 'The content window was closed. Nothing is started.') 'closing the window ends the run'

if ($env:OPENYR_SHOT_DIR) { Copy-Item $shot (Join-Path $env:OPENYR_SHOT_DIR 'content-window.bmp') }

$quiet = Run @('/QUIET', '/NOGAME', '/NOPICKER') 'quiet'
Check ($quiet.Log -match 'The content window is not shown on this run') '/QUIET never opens the window'

# Everything required is present: no window unless asked for.
Set-Content "$install\ra2.mix" 'a'
Set-Content "$install\language.mix" 'b'
Set-Content "$install\ra2md.mix" 'c'
Set-Content "$install\langmd.mix" 'd'
Set-Content "$install\audio.mix" 'e'
$ready = Run @('/NOGAME', '/NOPICKER') 'ready'
Check ($ready.Log -match 'All required game content is installed') 'with the required packages present the window stays closed'
$asked = Run @('/CONTENT', '/NOGAME', '/NOPICKER', "/CONTENTSHOT=$root\asked.bmp") 'asked'
Check ($asked.Log -match 'The content window opens \(/CONTENT\)' -and (Test-Path "$root\asked.bmp")) '/CONTENT opens it on demand'

# /CONTENT /NOGAME is a way in on its own: the window closes and nothing starts.
$only = Run @('/CONTENT', '/NOGAME', "/CONTENTSHOT=$root/only.bmp") 'only'
Check ($only.Code -eq 0 -and $only.Log -match 'The content window opens' -and $only.Log -match 'Nothing is started' -and $only.Log -notmatch 'Not starting OpenYRGame.exe') '/CONTENT /NOGAME ends with the window and starts nothing'

# Install from file, without the dialog: a zip with a top folder, then one that has no mod.ini.
Add-Type -AssemblyName System.IO.Compression.FileSystem
function New-Zip([string]$path, [hashtable]$files) {
	if (Test-Path $path) { Remove-Item $path }
	$zip = [IO.Compression.ZipFile]::Open($path, 'Create')
	foreach ($name in $files.Keys) {
		$entry = $zip.CreateEntry($name)
		$writer = New-Object IO.StreamWriter($entry.Open())
		$writer.Write($files[$name])
		$writer.Dispose()
	}
	$zip.Dispose()
}
$mods = Join-Path $install 'Mods/QuietMod'
New-Zip (Join-Path $root 'quiet.zip') @{ 'QuietPack/mod.ini' = "[Mod]`r`nName=Quiet mod`r`nVersion=4.0.1`r`n"; 'QuietPack/art/a.txt' = 'art' }
$filed = Run @('/CONTENT', '/NOGAME', ('/INSTALLMODFILE=Quiet,' + (Join-Path $root 'quiet.zip')), "/CONTENTSHOT=$root/filed.bmp", '/CONTENTTALL') 'filed'
Check ($filed.Log -match 'Install Quiet from .*quiet.zip: done' -and (Test-Path "$mods/mod.ini") -and (Test-Path "$mods/art/a.txt")) 'Install from file unpacks the zip into Mods/<Folder>'
Check (-not (Test-Path "$install/openyr-download.tmp")) 'and leaves no staging folder'
if ($env:OPENYR_SHOT_DIR) { Copy-Item "$root/filed.bmp" (Join-Path $env:OPENYR_SHOT_DIR 'content-window-installed.bmp') }

New-Zip (Join-Path $root 'bad.zip') @{ 'readme.txt' = 'no mod here' }
$refused = Run @('/CONTENT', '/NOGAME', ('/INSTALLMODFILE=Quiet,' + (Join-Path $root 'bad.zip')), "/CONTENTSHOT=$root/refused.bmp") 'refused'
Check ($refused.Log -match 'Install Quiet from .*bad.zip: failed' -and (Test-Path "$mods/mod.ini")) 'a zip with no mod.ini is refused and the installed mod stays'

# An install that was killed between its two moves: the old mod folder is in the staging folder and the mod
# folder is gone. Opening the window puts it back and clears the half unpack.
$staging = Join-Path $install 'Mods/openyr-download.tmp/Quiet_file'
New-Item -ItemType Directory -Force -Path "$staging/unpack" | Out-Null
Set-Content "$staging/unpack/half.bin" 'half'
Move-Item $mods "$staging/old"
$recovered = Run @('/CONTENT', '/NOGAME', "/CONTENTSHOT=$root/recovered.bmp") 'recovered'
Check ((Test-Path "$mods/mod.ini") -and (Test-Path "$mods/art/a.txt")) 'opening the window puts back the mod folder a killed install set aside'
Check (-not (Test-Path (Join-Path $install 'Mods/openyr-download.tmp'))) 'and clears the half unpack'

# No data file: the launcher goes on as before.
Remove-Item "$install\content.ini"
$none = Run @('/NOGAME', '/NOPICKER') 'none'
Check ($none.Code -eq 0 -and $none.Log -match 'No content data file') 'a missing data file is logged and the launcher goes on'

Remove-Item $root -Recurse -Force
if ($failures -ne 0) {
	"$failures check(s) failed."
	exit 1
}
'All launcher content end-to-end checks passed.'
exit 0
