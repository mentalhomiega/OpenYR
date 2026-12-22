# Three starts with a mod that stops the game: the first fails, the second offers to start without mods
# and reaches the title menu, and the third, after a finished start, is not asked. Run from the folder
# that holds scripts/run_autotest.ps1:
#   powershell.exe -NoProfile -ExecutionPolicy Bypass -File <src>/tests/modstart/start_offer.ps1 -Build agentNN
param([Parameter(Mandatory = $true)][string]$Build, [string]$Root = (Get-Location).Path)

$mod = Join-Path $PSScriptRoot 'Broken Mod'
$user = Join-Path $Root "build\$Build-autotest-user"
$mark = Join-Path $user 'ModStart.txt'
$failures = 0

function Start-TestGame([string]$script) {
    & powershell.exe -NoProfile -ExecutionPolicy Bypass -File (Join-Path $Root 'scripts\run_autotest.ps1') -Build $Build -Script (Join-Path $PSScriptRoot $script) -Menus -Width 800 -Height 600 -Seconds 90 -Settings "[Options]<newline>Mods=$mod" -Filter 'AUTOTEST box|\[Mods\]|title menu stands|Exception'
}

function Test-Result([bool]$ok, [string]$what) {
    "{0,-72} {1}" -f $what, $(if ($ok) { 'ok' } else { 'FAILED' })
    if (-not $ok) { $script:failures++ }
}

Remove-Item -LiteralPath $mark -ErrorAction SilentlyContinue

$first = @(Start-TestGame 'fail.txt')
$first
Test-Result (@($first -match 'AUTOTEST box: OpenYR cannot start').Count -eq 1) 'the broken mod stops the first start'
Test-Result (@($first -match 'title menu stands').Count -eq 0) 'the first start does not reach the title menu'
Test-Result (Test-Path -LiteralPath $mark) 'the first start leaves its mark'

$second = @(Start-TestGame 'offer.txt')
$second
Test-Result (@($second -match 'with Broken test mod did not finish').Count -eq 1) 'the second start names the mod'
Test-Result (@($second -match 'AUTOTEST box: OpenYR did not finish starting').Count -eq 1) 'the second start makes the offer'
Test-Result (@($second -match 'title menu stands').Count -ge 1) 'the second start reaches the title menu'
Test-Result ([bool](Select-String -LiteralPath (Join-Path $user 'RA2MD.INI') -Pattern '^Mods=,' -Quiet)) 'the settings keep the mods turned off'
Test-Result (Test-Path -LiteralPath (Join-Path $mod 'ra2md.csf')) 'the mod folder is left alone'
Test-Result (-not (Test-Path -LiteralPath $mark)) 'a finished start leaves no mark'

$third = @(Start-TestGame 'fail.txt')
$third
Test-Result (@($third -match 'did not finish starting').Count -eq 0) 'no offer after a start that finished'
Remove-Item -LiteralPath $mark -ErrorAction SilentlyContinue

if ($failures -eq 0) { 'all passed' } else { "FAILED: $failures" }
exit $failures
