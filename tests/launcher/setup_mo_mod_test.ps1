# Runs scripts/setup_mo_mod.ps1 on fake folders under a temporary folder: a re-run keeps an unchanged file
# and replaces a file that changed without changing its size.
param(
	[Parameter(Mandatory = $true)][string]$Script
)

$ErrorActionPreference = 'Stop'
$failures = 0

function Check([bool]$condition, [string]$what) {
	$state = if ($condition) { 'ok' } else { 'FAILED' }
	'{0,-76} {1}' -f $what, $state
	if (-not $condition) { $script:failures++ }
}

$root = Join-Path ([IO.Path]::GetTempPath()) ("openyr-setup-mo-test-" + $PID)
if (Test-Path $root) { Remove-Item $root -Recurse -Force }
$source = Join-Path $root 'source'
$dest = Join-Path $root 'dest'
New-Item -ItemType Directory -Force -Path $source | Out-Null

try {
	Set-Content "$source\rulesmo.ini" 'Value=1' -NoNewline
	Set-Content "$source\artmo.ini" 'Same=1' -NoNewline

	& powershell.exe -NoProfile -ExecutionPolicy Bypass -File $Script -Source $source -Dest $dest | Out-Null
	Check ((Get-Content "$dest\rulesmo.ini" -Raw) -eq 'Value=1') 'first run copies the rules file'

	# The same size, new content and a newer write time, as after a hotfix.
	Set-Content "$source\rulesmo.ini" 'Value=2' -NoNewline
	(Get-Item "$source\rulesmo.ini").LastWriteTimeUtc = (Get-Date).ToUniversalTime().AddMinutes(5)
	$output = & powershell.exe -NoProfile -ExecutionPolicy Bypass -File $Script -Source $source -Dest $dest
	Check ((Get-Content "$dest\rulesmo.ini" -Raw) -eq 'Value=2') 'a changed file of the same size is replaced'
	Check (($output -join ' ') -match '1 files written, 1 already there') 'the unchanged file is kept and counted'
}
finally {
	Remove-Item $root -Recurse -Force -ErrorAction SilentlyContinue
}

if ($failures -gt 0) { Write-Error "$failures checks failed"; exit 1 }
'all checks passed'
