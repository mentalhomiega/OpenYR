# Runs OpenYR-Setup.exe with /SHOTDIR against a fake package and Yuri's Revenge folder in a temporary folder: the
# pages are saved without a window being shown, an install folder that cannot be used ends the run with one log line
# and no message box, and an argument the setup does not know (for example a switch that a shell rewrote to a path)
# stops it before anything is drawn or written. Safety: the setup is only started with /NOSHORTCUTS.
param(
	[Parameter(Mandatory = $true)][string]$Setup
)

$ErrorActionPreference = 'Stop'
$failures = 0

function Check([bool]$condition, [string]$what) {
	$state = if ($condition) { 'ok' } else { 'FAILED' }
	'{0,-82} {1}' -f $what, $state
	if (-not $condition) { $script:failures++ }
}

$root = Join-Path ([IO.Path]::GetTempPath()) ("openyr-setup-shot-" + $PID)
if (Test-Path $root) { Remove-Item $root -Recurse -Force }
New-Item -ItemType Directory -Force -Path "$root\payload\ui", "$root\yuri" | Out-Null
foreach ($name in 'OpenYRGame.exe', 'OpenYR.exe', 'content.ini', 'Language.dll', 'LICENSE.md', 'TESTERS.md', 'ui\theme.txt') { Set-Content "$root\payload\$name" 'x' }
Set-Content "$root\payload\OPENYR-BUILD.txt" "Build=test`r`nCommit=abc1234"
Set-Content "$root\yuri\ra2md.mix" 'x'
Set-Content "$root\yuri\ra2.mix" 'x'

function Run([string[]]$arguments, [string]$tag) {
	if ($arguments -notcontains '/NOSHORTCUTS') { throw 'SAFETY: the setup must run with /NOSHORTCUTS.' }
	$log = "$root\$tag.log"
	$quoted = $arguments | ForEach-Object { if ($_ -match '=') { $name, $value = $_ -split '=', 2; "$name=`"$value`"" } else { $_ } }
	$env:OPENYR_UI_DPI = '96'
	$process = Start-Process $Setup -ArgumentList ($quoted + "/LOG=`"$log`"") -PassThru
	$exited = $process.WaitForExit(60000)
	if (-not $exited) { Stop-Process -Id $process.Id -Force; $script:failures++; 'the setup did not exit within 60 seconds (a message box may be open)' }
	[pscustomobject]@{ Code = $process.ExitCode; Log = $(if (Test-Path $log) { Get-Content $log -Raw } else { '' }); Exited = $exited }
}

$good = Run @('/NOSHORTCUTS', "/DIR=$root\install", "/YR=$root\yuri", "/PAYLOAD=$root\payload", "/SHOTDIR=$root\shots") 'good'
Check ($good.Exited -and $good.Code -eq 0) 'a picture run walks every page and exits with 0'
foreach ($page in '1-welcome', '2-find', '3-location', '4-progress', '5-done', '6-failed') {
	Check ((Test-Path "$root\shots\$page.png") -and (Get-Item "$root\shots\$page.png").Length -gt 5000) "the picture $page is saved"
}

$bad = Run @('/NOSHORTCUTS', '/DIR=relative\path', "/YR=$root\yuri", "/PAYLOAD=$root\payload", "/SHOTDIR=$root\badshots") 'bad'
Check ($bad.Exited -and $bad.Code -eq 6) 'an install folder that cannot be used ends the run with exit code 6'
Check (([regex]::Matches($bad.Log, 'cannot be used')).Count -eq 1) 'and writes one log line, with no message box'
Check (-not (Test-Path "$root\relative")) 'and installs nothing'

$unknown = Run @('/NOSHORTCUTS', 'C:/Program Files/Git/NOSHORTCUTS', "/DIR=$root\install2", "/YR=$root\yuri", "/PAYLOAD=$root\payload", "/SHOTDIR=$root\unknownshots") 'unknown'
Check ($unknown.Exited -and $unknown.Code -eq 2 -and $unknown.Log -match 'Unknown argument') 'an argument the setup does not know stops a picture run with exit code 2'
Check (-not (Test-Path "$root\unknownshots") -and -not (Test-Path "$root\install2")) 'before anything is drawn or installed'

Remove-Item $root -Recurse -Force
if ($failures -ne 0) {
	"$failures check(s) failed."
	exit 1
}
'All setup picture-run checks passed.'
exit 0
