# Builds the Release game with profile-guided optimisation, start to finish.
#
# 1. Configures the build folder with OPENTS_PGO=INSTRUMENT and builds the instrumented game.
# 2. Plays the training scenes hidden through scripts/run_autotest.ps1 in the workspace that holds this worktree
#    (the folder above the worktree, with build-<Build>). Each game that exits normally leaves one OpenYRGame!<n>.pgc file
#    beside OpenYRGame.exe.
# 3. Merges the .pgc files into the profile database OpenYRGame.pgd (pgomgr) and removes them.
# 4. Configures with OPENTS_PGO=OPTIMIZE and links the optimised game from the same objects.
#
# The profile data stays in the build folder (bin\Release\OpenYRGame.pgd and OpenYRGame!*.pgc, and a copy of the merged database
# with the list of training scenes in <build folder>\pgo-profile), never in the repository.
#
# The training scenes are the ones in the $trainingScenes table below; their scripts are in tests\pgo, apart from the menu tour,
# which is tests\autotest\menu-layout-fit.txt. Each scene needs the Mental Omega or Gedo Edition mod installed in the
# game folder the workspace's run_autotest.ps1 uses. The instrumented game runs about ten times slower than the plain
# one, so the whole run takes about half an hour.
#
# -Stage picks the steps: all (the default), instrument (step 1), train (2 and 3), optimize (4).
# -Scenes limits step 2 to the named scenes. -Build names the build folder as run_autotest.ps1 does (agentNN, modern, src).
# The plain build and the optimised build must come from the same source: after a source change run all the steps again.
#
# Usage:
#   powershell.exe -NoProfile -ExecutionPolicy Bypass -File scripts/pgo_build.ps1 -Build agent50
#   powershell.exe -NoProfile -ExecutionPolicy Bypass -File scripts/pgo_build.ps1 -Build agent50 -Stage optimize
param(
	[string]$Build = 'agent50',
	[ValidateSet('all', 'instrument', 'train', 'optimize')][string]$Stage = 'all',
	[string[]]$Scenes = @(),
	[string]$Generator = 'Visual Studio 18 2026',
	[int]$Parallel = 2
)

$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$workspace = Split-Path $root -Parent
$runner = Join-Path $workspace 'scripts\run_autotest.ps1'
$buildDir = if ($Build -eq 'src') { Join-Path $workspace 'build\src' } else { Join-Path $workspace "build-$Build" }
$bin = Join-Path $buildDir 'bin\Release'
$pgd = Join-Path $bin 'OpenYRGame.pgd'
$saved = Join-Path $buildDir 'pgo-profile'
$tests = Join-Path $root 'tests'

# The 4K settings are the ones the performance measurements use: the furthest zoom a player reaches without developer mode.
$video4k = "[Video]`r`nGpuRender=yes`r`nVSync=no`r`nFrameRateLimit=0`r`nZoomOutView=4K"
$video1080 = "[Video]`r`nGpuRender=yes`r`nVSync=no`r`nFrameRateLimit=0"
# Each scene: its name, the run_autotest.ps1 parameters, and the time limit in seconds (a game that hits it is killed and
# writes no profile, so the limit is generous).
$trainingScenes = @(
	@{ Name = 'etotal'; Seconds = 1500; Args = @('-Script', "$tests\pgo\etotal.txt", '-Campaign', '-Map', 'ETOTAL.MAP', '-Mods', 'MentalOmega', '-Width', 3840, '-Height', 2160, '-Settings', $video4k) },
	@{ Name = 'gedo'; Seconds = 1500; Args = @('-Script', "$tests\pgo\gedo.txt", '-SpawnIni', "$tests\pgo\gedo-paradox.ini", '-Mods', 'GedoEdition', '-Width', 3840, '-Height', 2160, '-Settings', $video4k) },
	@{ Name = 'campaign-all02'; Seconds = 1200; Args = @('-Script', "$tests\pgo\campaign-all02.txt", '-Campaign', '-Map', 'ALL02UMD.MAP', '-Width', 1920, '-Height', 1080, '-Settings', $video1080) },
	@{ Name = 'campaign-sov05'; Seconds = 1200; Args = @('-Script', "$tests\pgo\campaign-sov05.txt", '-Campaign', '-Map', 'SOV05UMD.MAP', '-Width', 1920, '-Height', 1080, '-Settings', $video1080) },
	@{ Name = 'mo-skirmish'; Seconds = 1200; Args = @('-Script', "$tests\pgo\mo-skirmish.txt", '-Mods', 'MentalOmega', '-Map', 'XMP08T2.MAP', '-AIPlayers', 3, '-AICountries', '5,5,5', '-Width', 1920, '-Height', 1080, '-Settings', $video1080) },
	@{ Name = 'menus'; Seconds = 300; Args = @('-Script', "$tests\autotest\menu-layout-fit.txt", '-Menus', '-MenuStyle', 'Modern', '-Width', 1920, '-Height', 1080) }
)

# The compiler's folder holds cmake's compiler and pgomgr; CMake itself is found on the path or in the Visual Studio install.
function Find-CMake {
	$found = Get-Command cmake -ErrorAction SilentlyContinue
	if ($found) { return $found.Source }
	foreach ($edition in 'Community', 'Professional', 'Enterprise', 'BuildTools') {
		foreach ($year in '18', '2022') {
			$candidate = "C:\Program Files\Microsoft Visual Studio\$year\$edition\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
			if (Test-Path -LiteralPath $candidate) { return $candidate }
		}
	}
	throw 'pgo_build: cmake not found'
}

function Find-Pgomgr {
	$info = Get-ChildItem -Path (Join-Path $buildDir 'CMakeFiles') -Filter CMakeCXXCompiler.cmake -Recurse | Select-Object -First 1
	$compiler = (Select-String -LiteralPath $info.FullName -Pattern '^set\(CMAKE_CXX_COMPILER "(.+)"\)').Matches[0].Groups[1].Value
	$tool = Join-Path (Split-Path $compiler -Parent) 'pgomgr.exe'
	if (-not (Test-Path -LiteralPath $tool)) { throw "pgo_build: no pgomgr.exe beside $compiler" }
	return $tool
}

function Invoke-Native([string]$exe, [string[]]$arguments) {
	& $exe @arguments
	if ($LASTEXITCODE -ne 0) { throw "pgo_build: $exe exited with $LASTEXITCODE" }
}

function Build-Game([string]$mode) {
	$cmake = Find-CMake
	if (Test-Path -LiteralPath (Join-Path $buildDir 'CMakeCache.txt')) {
		Invoke-Native $cmake @($buildDir, "-DOPENTS_PGO=$mode")
	} else {
		Invoke-Native $cmake @('-S', $root, '-B', $buildDir, '-G', $Generator, '-A', 'x64', "-DOPENTS_PGO=$mode")
	}
	Invoke-Native $cmake @('--build', $buildDir, '--config', 'Release', '--parallel', $Parallel)
}

function Get-ProfileFiles { @(Get-ChildItem -LiteralPath $bin -Filter 'OpenYRGame!*.pgc' -ErrorAction SilentlyContinue) }

if ($Stage -in 'all', 'instrument') {
	"pgo_build: instrumented build in $buildDir"
	# Counts from an earlier build describe other code, so start from an empty profile.
	Remove-Item -LiteralPath $pgd -Force -ErrorAction SilentlyContinue
	Get-ProfileFiles | Remove-Item -Force
	Build-Game 'INSTRUMENT'
}

if ($Stage -in 'all', 'train') {
	if (-not (Test-Path -LiteralPath $runner -PathType Leaf)) { throw "pgo_build: no run_autotest.ps1 at $runner" }
	$trained = @()
	foreach ($scene in $trainingScenes) {
		if ($Scenes.Count -gt 0 -and $Scenes -notcontains $scene.Name) { continue }
		$before = (Get-ProfileFiles).Count
		"pgo_build: training scene $($scene.Name)"
		$sceneArgs = @($scene.Args) + @('-Uncapped', '-Seconds', $scene.Seconds, '-Filter', 'ZZZNOMATCH')
		powershell.exe -NoProfile -ExecutionPolicy Bypass -File $runner -Build $Build @sceneArgs | Out-Host
		# The instrumented game writes its counts for several seconds after it exits.
		$waited = 0
		while ((Get-ProfileFiles).Count -le $before -and $waited -lt 120) { Start-Sleep 5; $waited += 5 }
		if ((Get-ProfileFiles).Count -le $before) { throw "pgo_build: scene $($scene.Name) left no .pgc file; the game did not exit normally" }
		$trained += $scene.Name
	}
	$files = Get-ProfileFiles
	"pgo_build: merging $($files.Count) profile files"
	Push-Location $bin
	try { Invoke-Native (Find-Pgomgr) @('/merge', 'OpenYRGame.pgd') } finally { Pop-Location }
	New-Item -ItemType Directory -Force $saved | Out-Null
	Copy-Item -LiteralPath $pgd -Destination $saved -Force
	@("Profile recorded $(Get-Date -Format 'yyyy-MM-dd HH:mm') from $(git -C $root rev-parse --short HEAD)", 'Scenes: ' + ($trained -join ', ')) |
		Set-Content -Encoding ascii (Join-Path $saved 'training.txt')
	# The optimising link merges every .pgc beside the database, which would count these runs twice.
	$files | Remove-Item -Force
}

if ($Stage -in 'all', 'optimize') {
	if (-not (Test-Path -LiteralPath $pgd)) { throw "pgo_build: no $pgd; run the instrument and train stages first" }
	"pgo_build: optimised build in $buildDir"
	Build-Game 'OPTIMIZE'
	"pgo_build: done, $(Join-Path $bin 'OpenYRGame.exe')"
}
