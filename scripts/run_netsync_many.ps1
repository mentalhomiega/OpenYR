# Runs N copies of one build's game (OpenYRGame.exe) on this machine as an N-person network match over loopback,
# each with -SYNCLOG, then compares the frame check values every copy logged. run_netsync.ps1 runs two or three
# copies; this runs up to 16, for the LAN limit. People count 2 to 16 and AI the computer players, together at most 16.
#
# -People is how many copies start, -AI the computer players every copy seats. -Seconds is how long the copies run
# before they are stopped. -MinTicks is the least number of common ticks that counts as a pass. The copies bind
# 127.0.0.1, run hidden and muted, and share the build's Debug folder, so the runner takes the build's lock and as
# many of the four game slots as it can get. Only the PIDs this runner started are stopped.
#
# Exit codes: 0 every copy in sync over the common ticks and at least MinTicks of them; 3 a desync was reported or
# the check values differ; 4 too few common ticks; 1 the runner could not start.
param(
    [ValidateRange(2, 16)][int]$People = 9,
    [ValidateRange(0, 14)][int]$AI = 0,
    [int]$Seconds = 120,
    [int]$MinTicks = 1500,
    [string]$Map = 'XMP29U2.MAP',
    [ValidatePattern('^(src|modern|cloud|agent[0-9]*)$')][string]$Build = 'src',
    [string[]]$Mods = @(),
    [string[]]$SettingsLines = @(),
    [switch]$Uncapped,
    # Allies every person with every other person and every computer player, so an idle copy is not defeated and a long
    # match runs on while the computer players fight each other.
    [switch]$AlliedHumans,
    [int]$Seed = 1,
    [ValidateRange(0, 6)][int]$GameSpeed = 1,
    [ValidateRange(1024, 65000)][int]$PortBase = 24701,
    [int]$Width = 640,
    [int]$Height = 480,
    # A copy that leaves at this time (seconds after the start) is stopped, to test one person leaving a big match; 0 keeps all.
    [int]$LeaveAtSeconds = 0,
    # Which copy (1 is the host, 2 and up the guests) leaves at -LeaveAtSeconds.
    [int]$LeavingCopy = 0,
    [string]$KeepDir = ''
)

if ($People + $AI -gt 16) { "netsync-many: $People people and $AI computer players are more than 16 houses"; exit 1 }
$root = Split-Path $PSScriptRoot -Parent
switch -Wildcard ($Build) {
    'modern' { $bin = Join-Path $root 'build-modern\bin\Release' }
    'cloud' { $bin = Join-Path $root 'build-cloud\bin\Release' }
    'agent*' { $bin = Join-Path $root "build-$Build\bin\Release" }
    default { $bin = Join-Path $root 'build\src\bin\Release' }
}
$logs = Join-Path $bin 'Debug'
$exe = Join-Path $bin 'OpenYRGame.exe'
foreach ($needed in 'OpenYRGame.exe', 'Language.dll') {
    if (-not (Test-Path -LiteralPath (Join-Path $bin $needed) -PathType Leaf)) { "netsync-many: no $needed in $bin"; exit 1 }
}
# A copy of the game under another name, so the NVIDIA overlay does not treat it as a game.
$test = Join-Path $bin 'OpenYRTest.exe'
$built = Get-Item -LiteralPath $exe
$copy = Get-Item -LiteralPath $test -ErrorAction SilentlyContinue
if (-not $copy -or $copy.Length -ne $built.Length -or $copy.LastWriteTimeUtc -ne $built.LastWriteTimeUtc) {
    try { Copy-Item -LiteralPath $exe -Destination $test -Force -ErrorAction Stop } catch { $test = $exe }
}

$lockMinutes = 30
$buildLock = New-Object System.Threading.Mutex($false, "Global\OpenYRAutotest-$Build")
$locked = $false
try { $locked = $buildLock.WaitOne([TimeSpan]::FromMinutes($lockMinutes)) } catch [System.Threading.AbandonedMutexException] { $locked = $true }
if (-not $locked) { "netsync-many gave up: another runner held build $Build"; exit 1 }

$gameSlots = 0..3 | ForEach-Object { New-Object System.Threading.Mutex($false, "Global\OpenYRAutotestGame$_") }
$held = @()
$exitCode = 1
$procs = @()
try {
    $slotsNeeded = [Math]::Min($People, 4)
    $slotDeadline = (Get-Date).AddMinutes($lockMinutes)
    while ($held.Count -lt $slotsNeeded) {
        foreach ($m in $gameSlots) {
            if ($held -contains $m) { continue }
            $got = $false
            try { $got = $m.WaitOne(0) } catch [System.Threading.AbandonedMutexException] { $got = $true }
            if ($got) { $held += $m; if ($held.Count -eq $slotsNeeded) { break } }
        }
        if ($held.Count -lt $slotsNeeded) {
            if ((Get-Date) -gt $slotDeadline) { "netsync-many gave up: no free game slots"; exit 1 }
            Start-Sleep -Seconds 2
        }
    }

    # Ports in steps of 100 until every one is free.
    $ports = @()
    for ($shift = 0; $shift -lt 1600 -and $ports.Count -eq 0; $shift += 100) {
        $try = @(0..($People - 1) | ForEach-Object { $PortBase + $shift + $_ })
        if (@(Get-NetUDPEndpoint -LocalPort $try -ErrorAction SilentlyContinue).Count -eq 0) { $ports = $try }
    }
    if ($ports.Count -eq 0) { "netsync-many: no free ports from $PortBase"; exit 1 }

    $modeLine = ''
    foreach ($line in ($SettingsLines | ForEach-Object { $_ -split ',' } | Where-Object { $_.Trim() })) { $modeLine += "$($line.Trim())`r`n" }

    $aiBlock = ''
    if ($AlliedHumans) {
        $ordinals = 'One', 'Two', 'Three', 'Four', 'Five', 'Six', 'Seven', 'Eight', 'Nine', 'Ten', 'Eleven', 'Twelve', 'Thirteen', 'Fourteen', 'Fifteen', 'Sixteen'
        $houseCount = $People + $AI
        for ($h = 0; $h -lt $houseCount; $h++) {
            $allies = @(0..($houseCount - 1) | Where-Object { $_ -ne $h -and ($_ -lt $People -or $h -lt $People) })
            $aiBlock += "[Multi$($h + 1)_Alliances]`r`n" + (($allies | ForEach-Object -Begin { $i = 0 } -Process { "HouseAlly$($ordinals[$i++])=$_" }) -join "`r`n") + "`r`n`r`n"
        }
    }
    $names = @(0..($People - 1) | ForEach-Object { "Sync$([char](65 + $_))" })
    $sides = @(0..($People - 1) | ForEach-Object { $_ % 9 })
    $users = @(0..($People - 1) | ForEach-Object { Join-Path $root "build\$Build-netsyncmany-$_-user" })

    $muted = @"
[Intro]
Play=no

[Options]
GameSpeed=$GameSpeed
MenuStyle=Modern
InterfaceStyle=Classic
ReportUpload=never

[Video]
ScreenWidth=$Width
ScreenHeight=$Height
Fullscreen=no
StretchMovies=no
RenderFrameRate=0
WindowWidth=0
WindowHeight=0

[Audio]
SoundVolume=0.000000
VoiceVolume=0.000000
ScoreVolume=0.000000
InGameMusic=no
"@

    for ($i = 0; $i -lt $People; $i++) {
        New-Item -ItemType Directory -Force $users[$i] | Out-Null
        Set-Content -Encoding ascii (Join-Path $users[$i] 'RA2MD.INI') $muted
        $ini = @"
[Settings]
Scenario=$Map
Name=$($names[$i])
Side=$($sides[$i])
Color=$i
Port=$($ports[$i])
Host=$(if ($i -eq 0) { 'yes' } else { 'no' })
BindAddress=127.0.0.1
AIPlayers=$AI
$modeLine
Credits=10000
UnitCount=0
GameSpeed=$GameSpeed
Seed=$Seed
ShortGame=no

$aiBlock
"@
        $n = 1
        for ($j = 0; $j -lt $People; $j++) {
            if ($j -eq $i) { continue }
            $ini += "[Other$n]`r`nName=$($names[$j])`r`nSide=$($sides[$j])`r`nColor=$j`r`nIp=127.0.0.1`r`nPort=$($ports[$j])`r`n`r`n"
            $n++
        }
        Set-Content -Encoding ascii (Join-Path $users[$i] 'SPAWN.INI') $ini
        Set-Content -Encoding ascii (Join-Path $users[$i] 'netsync-side.txt') @("0 log NETSYNC_SIDE_$($names[$i])")
    }

    Remove-Item (Join-Path $logs 'DEBUG_*.LOG') -ErrorAction SilentlyContinue
    Remove-Item (Join-Path $logs 'SYNC_*.LOG') -ErrorAction SilentlyContinue

    "netsync-many: build $Build, map $Map, seed $Seed, $People people + $AI computer players, ports $($ports[0])-$($ports[-1])"
    $start = Get-Date
    for ($i = 0; $i -lt $People; $i++) {
        $gameArgs = @("-DATADIR=`"$(Join-Path $root 'game')`"", "-USERDIR=`"$($users[$i])`"", '-SPAWN', '-WIN', '-MULTIINSTANCE',
            "-AUTOTEST=`"$(Join-Path $users[$i] 'netsync-side.txt')`"", '-SYNCLOG')
        if ($Uncapped) { $gameArgs += '-AUTOTEST-UNCAPPED' }
        $Mods | ForEach-Object { $_ -split ',' } | Where-Object { $_.Trim() } | ForEach-Object { $gameArgs += "-MOD=`"$($_.Trim())`"" }
        $procs += Start-Process -FilePath $test -WorkingDirectory $bin -PassThru -ArgumentList $gameArgs
    }
    "netsync-many: started $($procs.Count) copies, pids $((($procs | ForEach-Object { $_.Id }) -join ', '))"

    $deadline = $start.AddSeconds($Seconds)
    $left = $false
    while ((Get-Date) -lt $deadline -and @($procs | Where-Object { -not $_.HasExited }).Count -gt 0) {
        if ($LeaveAtSeconds -gt 0 -and -not $left -and (Get-Date) -gt $start.AddSeconds($LeaveAtSeconds)) {
            $p = $procs[$LeavingCopy - 1]
            if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue; "netsync-many: copy $LeavingCopy (pid $($p.Id)) was stopped at $LeaveAtSeconds s" }
            $left = $true
        }
        Start-Sleep -Milliseconds 500
    }
    $exits = @()
    foreach ($p in $procs) {
        if (-not $p.HasExited) {
            Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue
            $p.WaitForExit(10000) | Out-Null
            $exits += "stopped after $Seconds s"
        } else {
            $exits += "exited with $($p.ExitCode)"
        }
    }
    for ($i = 0; $i -lt $People; $i++) { "netsync-many: copy $($i + 1) $($names[$i]) $($exits[$i])" }

    function Read-SharedLines([string]$path) {
        $lines = New-Object System.Collections.Generic.List[string]
        $share = [System.IO.FileShare]::ReadWrite -bor [System.IO.FileShare]::Delete
        $stream = [System.IO.File]::Open($path, [System.IO.FileMode]::Open, [System.IO.FileAccess]::Read, $share)
        try {
            $reader = New-Object System.IO.StreamReader($stream)
            while (-not $reader.EndOfStream) { $lines.Add($reader.ReadLine()) }
        } finally { $stream.Dispose() }
        return [string[]]$lines.ToArray()
    }

    $candidates = @(Get-ChildItem (Join-Path $logs 'DEBUG_*.LOG') -ErrorAction SilentlyContinue)
    $tickSets = @()
    $desyncLines = @()
    $found = 0
    for ($i = 0; $i -lt $People; $i++) {
        $log = $null
        foreach ($f in $candidates) { if (Select-String -LiteralPath $f.FullName -Pattern "NETSYNC_SIDE_$($names[$i])" -Quiet) { $log = $f.FullName; break } }
        $ticks = @{}
        if ($log) {
            $found++
            foreach ($line in (Read-SharedLines $log)) {
                if ($line -match 'SYNC frame (\d+) crc ([0-9a-fA-F]{8})') { $ticks[[int]$Matches[1]] = $Matches[2].ToLowerInvariant() }
                if ($line -match 'has gone out of sync on frame') { $desyncLines += "copy $($i + 1): $($line.Trim())" }
            }
            if ($KeepDir) { New-Item -ItemType Directory -Force $KeepDir | Out-Null; Copy-Item -LiteralPath $log -Destination (Join-Path $KeepDir "copy$($i + 1)-$([IO.Path]::GetFileName($log))") }
        }
        $tickSets += , $ticks
        $frames = @($ticks.Keys | Sort-Object)
        if ($frames.Count -gt 0) { "netsync-many: copy $($i + 1): $($ticks.Count) ticks, frames $($frames[0])-$($frames[-1])" } else { "netsync-many: copy $($i + 1): no SYNC lines" }
    }

    # Copies that were stopped on purpose are compared over the frames they played; the rest over all common frames.
    $stoppedOn = if ($LeaveAtSeconds -gt 0 -and $LeavingCopy -gt 0) { $LeavingCopy - 1 } else { -1 }
    $common = $null
    for ($i = 0; $i -lt $People; $i++) {
        if ($i -eq $stoppedOn) { continue }
        $keys = @($tickSets[$i].Keys)
        if ($null -eq $common) { $common = $keys } else { $common = @($common | Where-Object { $tickSets[$i].ContainsKey($_) }) }
    }
    $common = @($common)
    $firstDiff = -1
    foreach ($frame in ($common | Sort-Object)) {
        $reference = $null
        foreach ($i in 0..($People - 1)) {
            if ($i -eq $stoppedOn) { continue }
            $v = $tickSets[$i][$frame]
            if ($null -eq $reference) { $reference = $v } elseif ($v -ne $reference) { $firstDiff = $frame; break }
        }
        if ($firstDiff -ge 0) { break }
    }
    "netsync-many: $($common.Count) common ticks over $($People - $(if ($stoppedOn -ge 0) { 1 } else { 0 })) copies"
    if ($desyncLines.Count -gt 0) { "netsync-many: the game reported an out-of-sync match:"; $desyncLines | Select-Object -First 6 | ForEach-Object { "  $_" } }
    if ($found -lt $People) {
        "RESULT: NO LOG for $($People - $found) copies"
        $exitCode = 4
    } elseif ($firstDiff -ge 0 -or $desyncLines.Count -gt 0) {
        "RESULT: DESYNC (first differing frame $firstDiff)"
        $exitCode = 3
    } elseif ($common.Count -lt $MinTicks) {
        "RESULT: TOO FEW TICKS ($($common.Count) < $MinTicks)"
        $exitCode = 4
    } else {
        "RESULT: IN SYNC ($($common.Count) ticks, $People people, $AI computer players)"
        $exitCode = 0
    }
} finally {
    foreach ($p in $procs) { if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue } }
    foreach ($m in $held) { try { $m.ReleaseMutex() } catch {} }
    try { $buildLock.ReleaseMutex() } catch {}
}
exit $exitCode
