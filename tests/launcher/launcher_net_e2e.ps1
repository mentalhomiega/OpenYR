# The launcher's network code against a local server that misbehaves on purpose: it drops a download
# part-way, stalls, redirects to another host name, refuses, and is busy for a while. The checks cover
# the retries, the resume by range request, the redirect, the wording of the errors and the install log.
#
# Safety: the server listens on 127.0.0.1 only, the probe and the update copy get http://127.0.0.1 or
# http://localhost addresses (accepted only with OPENYR_TEST_LOOPBACK_HTTP=1), and every file is written
# under a temporary folder that the script removes. Nothing is downloaded from the internet. The update
# copy runs with /QUIET /NOGAME /NOSHORTCUTS against a dummy install folder in that temporary folder.
#
# Usage: launcher_net_e2e.ps1 -Probe <LauncherNetProbe.exe> -Launcher <OpenYR.exe>
# Exit code 0 when every check passes, 1 when one fails, 77 when no Python 3 is found.

param(
	[Parameter(Mandatory = $true)][string]$Probe,
	[Parameter(Mandatory = $true)][string]$Launcher
)

$ErrorActionPreference = 'Stop'
$Probe = (Resolve-Path -LiteralPath $Probe).Path
$Launcher = (Resolve-Path -LiteralPath $Launcher).Path
$script:Failures = 0

function Check([bool]$ok, [string]$what) {
	Write-Output ('{0,-84} {1}' -f $what, $(if ($ok) { 'ok' } else { 'FAILED' }))
	if (-not $ok) { $script:Failures++ }
}

# The Python 3 command, or nothing. The Store's python.exe stub prints a hint and fails, so the version is asked.
function Find-Python {
	foreach ($candidate in @(@('py', '-3'), @('python'))) {
		$command = Get-Command $candidate[0] -ErrorAction SilentlyContinue
		if ($null -eq $command) { continue }
		$extra = @($candidate | Select-Object -Skip 1)
		$text = & $command.Source @extra --version 2>&1
		if ($LASTEXITCODE -eq 0 -and "$text" -match '^Python 3') { return @($command.Source) + $extra }
	}
	return $null
}

$python = Find-Python
if ($null -eq $python) {
	Write-Output 'Python 3 was not found; the network test is skipped.'
	exit 77
}

$root = Join-Path ([IO.Path]::GetTempPath()) ('OpenYR-NetTest-' + [Guid]::NewGuid().ToString('N').Substring(0, 8))
New-Item -ItemType Directory -Force $root | Out-Null
$requestLog = Join-Path $root 'requests.log'
$expected = Join-Path $root 'expected.bin'
$serverScript = Join-Path $PSScriptRoot 'launcher_net_server.py'

$listener = New-Object System.Net.Sockets.TcpListener([Net.IPAddress]::Loopback, 0)
$listener.Start()
$port = $listener.LocalEndpoint.Port
$listener.Stop()
$deadPort = 0
$dead = New-Object System.Net.Sockets.TcpListener([Net.IPAddress]::Loopback, 0)
$dead.Start(); $deadPort = $dead.LocalEndpoint.Port; $dead.Stop()

$stallSeconds = 65
$env:OPENYR_TEST_LOOPBACK_HTTP = '1'
$server = $null

function Get-Requests([string]$path) {
	if (-not (Test-Path -LiteralPath $requestLog)) { return @() }
	return @([IO.File]::ReadAllLines($requestLog) | Where-Object { $_ -like ('GET ' + $path + ' *') })
}

# Runs the probe and returns its parsed output.
function Run-Probe([string[]]$arguments) {
	$lines = @(& $Probe @arguments 2>&1 | ForEach-Object { "$_" })
	$result = [ordered]@{ Lines = $lines; Ok = $false; Error = ''; Bytes = 0; Log = ($lines -join "`n") }
	foreach ($line in $lines) {
		if ($line -eq 'RESULT=ok') { $result.Ok = $true }
		elseif ($line -like 'ERROR=*') { $result.Error = $line.Substring(6) }
		elseif ($line -like 'BYTES=*') { $result.Bytes = [int64]$line.Substring(6) }
	}
	return [pscustomobject]$result
}

function Same-As-Expected([string]$file) {
	return (Test-Path -LiteralPath $file) -and ((Get-FileHash -LiteralPath $file).Hash -eq (Get-FileHash -LiteralPath $expected).Hash)
}

function Download([string]$name, [string]$extra = '') {
	$file = Join-Path $root ('got-' + $name)
	Remove-Item -LiteralPath $file -ErrorAction SilentlyContinue
	$arguments = @('download', ('http://127.0.0.1:' + $port + '/' + $name), $file)
	if ($extra -ne '') { $arguments += $extra }
	$run = Run-Probe $arguments
	$run | Add-Member -NotePropertyName File -NotePropertyValue $file
	return $run
}

try {
	$server = Start-Process -FilePath $python[0] -ArgumentList ((@($python | Select-Object -Skip 1) + @('-I', ('"' + $serverScript + '"'), $port, ('"' + $requestLog + '"'), $stallSeconds, ('"' + $expected + '"'))) -join ' ') -WindowStyle Hidden -PassThru
	$ready = $false
	for ($tries = 0; $tries -lt 100 -and -not $ready; $tries++) {
		try {
			$client = New-Object System.Net.Sockets.TcpClient('127.0.0.1', $port)
			$client.Close()
			$ready = $true
		} catch { Start-Sleep -Milliseconds 100 }
	}
	if (-not $ready) { throw 'The test server did not start.' }

	$size = 3 * 1024 * 1024

	# A plain download.
	$run = Download 'ok.bin'
	Check ($run.Ok -and $run.Bytes -eq $size -and (Same-As-Expected $run.File)) 'a plain download completes and matches the served bytes'

	# A redirect to another host name: followed one hop at a time and logged.
	$run = Download 'redirect.bin'
	Check ($run.Ok -and (Same-As-Expected $run.File)) 'a redirect to another host is followed'
	Check ($run.Log -match 'Redirect 302 from 127\.0\.0\.1 to http://localhost:\d+/ok\.bin') 'the log names both hosts of the redirect'

	# A redirect target that fails is reported under its own host and status, not under the first host.
	$run = Download 'redirect-dead.bin'
	Check (-not $run.Ok -and $run.Error -match 'localhost' -and $run.Error -match '404' -and $run.Error -notmatch 'No answer') 'a failing redirect target is named in the error, with its status'
	Check ((Get-Requests '/gone.bin').Count -eq 1) 'and a 404 is not retried'

	$run = Download 'redirect-http.bin'
	Check (-not $run.Ok -and $run.Error -match 'redirect was refused') 'a redirect to plain http is refused, and the error says so'
	Check ((Get-Requests '/redirect-http.bin').Count -eq 1) 'and is not retried'

	# A download cut part-way continues with a range request.
	$run = Download 'drop.bin'
	$requests = Get-Requests '/drop.bin'
	Check ($run.Ok -and (Same-As-Expected $run.File)) 'a download cut at 1 MB completes and matches'
	Check ($requests.Count -eq 2 -and $requests[1] -match 'bytes=1048576-') 'the second try asked for the rest by range'
	Check ($run.Log -match 'Try 1 failed: host 127\.0\.0\.1, while downloading') 'the log names the failed try, its host and its step'

	# A server that ignores the range sends the whole file; the file is restarted, not appended to.
	$run = Download 'drop-norange.bin'
	Check ($run.Ok -and $run.Bytes -eq $size -and (Same-As-Expected $run.File)) 'a server that ignores Range restarts the file and it matches'

	# Connections closed without an answer, then a busy server: both are retried.
	$run = Download 'reset.bin'
	Check ($run.Ok -and (Get-Requests '/reset.bin').Count -eq 3 -and (Same-As-Expected $run.File)) 'two dropped connections are retried and the third try works'
	$run = Download 'busy.bin'
	Check ($run.Ok -and (Get-Requests '/busy.bin').Count -eq 3 -and $run.Log -match 'HTTP status 503') 'a busy server (503 twice) is retried, and the log shows the status'

	# Refusals are not retried and say what happened.
	$run = Download 'limit.bin'
	Check (-not $run.Ok -and $run.Error -match '403' -and $run.Error -match 'rate limit' -and (Get-Requests '/limit.bin').Count -eq 1) 'a 403 is reported as a rate limit and not retried'
	$run = Download 'missing.bin'
	Check (-not $run.Ok -and $run.Error -match '404' -and $run.Error -match 'missing\.bin' -and (Get-Requests '/missing.bin').Count -eq 1) 'a 404 names the file and is not retried'

	# A caller that asked to resume continues a part that is already there.
	$resumed = Join-Path $root 'got-resume.bin'
	$bytes = [IO.File]::ReadAllBytes($expected)
	[IO.File]::WriteAllBytes($resumed, $bytes[0..(1024 * 1024 - 1)])
	$run = Run-Probe @('download', ('http://127.0.0.1:' + $port + '/ok.bin'), $resumed, 'resume')
	$requests = Get-Requests '/ok.bin'
	Check ($run.Ok -and (Same-As-Expected $resumed) -and $requests[$requests.Count - 1] -match 'bytes=1048576-') 'a part on disk is continued by a range request when Resume is set'

	# A feed on a port with nothing behind it: two tries, then the host and the cause.
	$run = Run-Probe @('feed', ('http://127.0.0.1:' + $deadPort + '/feed.json'))
	Check (-not $run.Ok -and $run.Error -match '127\.0\.0\.1' -and $run.Error -match 'refused or blocked') 'a feed with nothing listening names the host and says the connection was refused'
	Check (([regex]::Matches($run.Log, 'Feed try \d of 2')).Count -eq 2) 'and the feed was tried twice'
	$run = Run-Probe @('feed', ('http://127.0.0.1:' + $port + '/feed.json'))
	Check ($run.Ok -and $run.Bytes -gt 20) 'a feed on a working server is read'

	# The update copy as the launcher starts it: a server that stays busy gives a message with the host and status.
	$install = Join-Path $root 'install'
	New-Item -ItemType Directory -Force $install | Out-Null
	$helper = Join-Path $root 'helper'
	New-Item -ItemType Directory -Force $helper | Out-Null
	Copy-Item -LiteralPath $Launcher -Destination (Join-Path $helper 'OpenYR-Update.exe')
	$log = Join-Path $root 'update.log'
	$base = 'http://127.0.0.1:' + $port
	$arguments = '/UPDATE=beta23 /SETUPURL="' + $base + '/always503.bin" /SUMURL="' + $base + '/ok.bin" /FOLDER="' + $install + '" /YR="' + $install + '" /LOG="' + $log + '" /NOGAME /QUIET /NOSHORTCUTS'
	$process = Start-Process -FilePath (Join-Path $helper 'OpenYR-Update.exe') -ArgumentList $arguments -WindowStyle Hidden -Wait -PassThru
	$text = if (Test-Path -LiteralPath $log) { [IO.File]::ReadAllText($log) } else { '' }
	Check ($process.ExitCode -eq 1 -and $text -match 'was not installed: 127\.0\.0\.1 is having trouble \(status 503\)') 'the update copy says which host failed and with what status'
	Check ($text -match 'Tried 4 times' -and ([regex]::Matches($text, 'Network: Try \d failed')).Count -eq 4 -and (Get-Requests '/always503.bin').Count -eq 4) 'it tried four times, and each try is in the install log'
	Check ($text -match 'Details are in') 'and the message points to the log'

	# A full-setup download that needs a retry still finishes; the checksum step then judges it (the "checksum" is the 3 MB file, so it is refused).
	$log = Join-Path $root 'update2.log'
	$arguments = '/UPDATE=beta23 /SETUPURL="' + $base + '/drop2.bin?again" /SUMURL="' + $base + '/ok.bin" /FOLDER="' + $install + '" /YR="' + $install + '" /LOG="' + $log + '" /NOGAME /QUIET /NOSHORTCUTS'
	$process = Start-Process -FilePath (Join-Path $helper 'OpenYR-Update.exe') -ArgumentList $arguments -WindowStyle Hidden -Wait -PassThru
	$text = if (Test-Path -LiteralPath $log) { [IO.File]::ReadAllText($log) } else { '' }
	Check ($text -match 'checksum file is not a SHA-256 digest' -and $text -notmatch 'was not installed: .*(host|stopped)') 'a setup cut once and finished by the retry reaches the checksum step'

	# Cancel while the server stalls mid-body: the blocked read is aborted at once, not after the 60 s receive timeout.
	$clock = [Diagnostics.Stopwatch]::StartNew()
	$run = Download 'stallcancel.bin' 'cancel=2000'
	$clock.Stop()
	Check (-not $run.Ok -and $run.Error -match 'Cancelled' -and $clock.Elapsed.TotalSeconds -lt 20 -and (Get-Requests '/stallcancel.bin').Count -eq 1) 'a cancel aborts a download blocked on a stalled server within seconds, without a retry'

	# The long cases last: a stall past the receive timeout, and a body that is always short.
	$run = Download 'stall.bin'
	$requests = Get-Requests '/stall.bin'
	Check ($run.Ok -and (Same-As-Expected $run.File) -and $requests.Count -eq 2 -and $requests[1] -match 'bytes=' -and $run.Log -match 'WinHTTP error 12002') 'a stall past the idle timeout is retried and continued by range'

	$run = Download 'short.bin'
	Check (-not $run.Ok -and $run.Error -match 'stopped before it was complete' -and $run.Error -match 'Tried 4 times' -and -not (Test-Path -LiteralPath $run.File)) 'a body that is always short fails after four tries and leaves no file'
}
finally {
	if ($null -ne $server -and -not $server.HasExited) {
		Stop-Process -Id $server.Id -ErrorAction SilentlyContinue
	}
	Remove-Item Env:\OPENYR_TEST_LOOPBACK_HTTP -ErrorAction SilentlyContinue
	if ((Split-Path $root -Leaf) -like 'OpenYR-NetTest-*') {
		Remove-Item -LiteralPath $root -Recurse -Force -ErrorAction SilentlyContinue
	}
}

if ($script:Failures -ne 0) {
	Write-Output ("{0} check(s) failed." -f $script:Failures)
	exit 1
}
Write-Output 'All launcher network checks passed.'
exit 0
