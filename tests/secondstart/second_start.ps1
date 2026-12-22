# Starts two hidden copies of the game without -MULTIINSTANCE: the second must find the first one's
# window, leave it hidden and end. Run from the folder that holds game\, with no game running:
#   powershell.exe -NoProfile -ExecutionPolicy Bypass -File <src>/tests/secondstart/second_start.ps1 -Build agentNN
param([Parameter(Mandatory = $true)][string]$Build, [string]$Root = (Get-Location).Path)

$bin = Join-Path $Root "build-$Build\bin\Release"
$exe = Join-Path $bin 'OpenYRTest.exe'
Copy-Item (Join-Path $bin 'OpenYRGame.exe') $exe -Force
$failures = 0

function Start-Copy([string]$name, [string]$script) {
    $user = Join-Path $Root "build\$Build-secondstart-$name"
    New-Item -ItemType Directory -Force $user | Out-Null
    "[Intro]`r`nPlay=no`r`n[Options]`r`nReportUpload=never`r`n[Video]`r`nScreenWidth=800`r`nScreenHeight=600`r`nFullscreen=no`r`n[Audio]`r`nSoundVolume=0`r`nVoiceVolume=0`r`nScoreVolume=0`r`n" |
        Set-Content -Encoding ascii (Join-Path $user 'RA2MD.INI')
    $arguments = @("-DATADIR=`"$(Join-Path $Root 'game')`"", "-USERDIR=`"$user`"", '-WIN', "-AUTOTEST=`"$(Join-Path $PSScriptRoot $script)`"")
    $process = Start-Process -FilePath $exe -WorkingDirectory $bin -ArgumentList $arguments -PassThru
    $null = $process.Handle
    return $process
}

function Test-Result([bool]$ok, [string]$what) {
    "{0,-72} {1}" -f $what, $(if ($ok) { 'ok' } else { 'FAILED' })
    if (-not $ok) { $script:failures++ }
}

# The lines of the logs written since `from` that hold the text.
function Find-Line([datetime]$from, [string]$text) {
    Get-ChildItem (Join-Path $bin 'Debug\*.LOG') | Where-Object { $_.LastWriteTime -ge $from } | ForEach-Object {
        $stream = [IO.File]::Open($_.FullName, 'Open', 'Read', 'ReadWrite')
        $reader = New-Object IO.StreamReader($stream)
        $reader.ReadToEnd() -split "`n" | Where-Object { $_.Contains($text) }
        $reader.Dispose()
    }
}

$from = Get-Date
$first = Start-Copy 'a' 'first.txt'
try {
    $deadline = (Get-Date).AddSeconds(60)
    while (-not (Find-Line $from 'title menu stands') -and (Get-Date) -lt $deadline -and -not $first.HasExited) { Start-Sleep -Milliseconds 500 }
    Test-Result ([bool](Find-Line $from 'title menu stands')) 'the first copy reaches the title menu'

    $second = Start-Copy 'b' 'second.txt'
    $ended = $second.WaitForExit(30000)
    if (-not $ended) { Stop-Process -Id $second.Id -Force }
    Test-Result $ended 'the second copy ends by itself'
    $lines = @(Find-Line $from "first copy's window")
    $lines
    Test-Result (@($lines -match 'found, hidden').Count -eq 1) 'the second copy finds the window of the first'
    Test-Result ([bool](Find-Line $from 'AUTOTEST box: OpenYR is already running.')) 'it says OpenYR is already running'
    Test-Result (-not $first.HasExited) 'the first copy runs on'
} finally {
    if (-not $first.WaitForExit(60000)) { Stop-Process -Id $first.Id -Force }
}

if ($failures -eq 0) { 'all passed' } else { "FAILED: $failures" }
exit $failures
