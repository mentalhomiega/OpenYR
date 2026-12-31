# The file list and the patch zips of a release, shared by the packager (scripts\package_modern.ps1 in the
# outer folder) and tests\launcher\launcher_e2e.ps1. docs/LAUNCHER.md describes the assets.

# The package files the setup installs. Keep in step with Classify in tools/setup/setup_core.cpp.
function Test-InstalledFile([string]$Relative) {
    $top = @('OpenYRGame.exe', 'OpenYR.exe', 'content.ini', 'modlist.ini', 'inicheck-catalog.tsv', 'Language.dll', 'LICENSE.md', 'TESTERS.md', 'CnCNet setup.bat')
    return ($top -contains $Relative) -or $Relative.StartsWith('ui/') -or $Relative.StartsWith('licenses/')
}

# Path, size and SHA-256 of the installed files under a package folder, with forward slashes.
function Get-InstallFileList([string]$Folder) {
    $Folder = (Resolve-Path -LiteralPath $Folder).Path.TrimEnd('\')
    $list = foreach ($item in Get-ChildItem -LiteralPath $Folder -Recurse -File) {
        $relative = $item.FullName.Substring($Folder.Length + 1).Replace('\', '/')
        if (Test-InstalledFile $relative) {
            [ordered]@{ path = $relative; size = $item.Length; sha256 = (Get-FileHash -LiteralPath $item.FullName -Algorithm SHA256).Hash.ToLower() }
        }
    }
    return @($list | Sort-Object { $_.path })
}

# The saved-game revision the sources build, from SaveVersionInfo::REVISION in code\savever.h.
function Get-SaveRevision {
    $header = Join-Path $PSScriptRoot '..\code\savever.h'
    $match = [regex]::Match((Get-Content -Raw -LiteralPath $header), 'static constexpr int REVISION = (\d+);')
    if (-not $match.Success) { throw "No save revision in $header" }
    return [int]$match.Groups[1].Value
}

# Writes OpenYR-<version>-files.json for a package folder and returns its file list.
function Write-InstallFileList([string]$Folder, [string]$Build, [string]$Commit, [string]$Path) {
    $files = Get-InstallFileList $Folder
    [ordered]@{ format = 1; build = $Build; commit = $Commit; saves = (Get-SaveRevision); files = $files } | ConvertTo-Json -Depth 4 |
        Set-Content -Encoding utf8 $Path
    return $files
}

# An older build to patch from: a files.json, a package folder, or a version name with a files.json in
# $PackagesFolder. Returns the build name and its files.
function Read-OldFileList([string]$From, [string]$PackagesFolder) {
    if (Test-Path -LiteralPath $From -PathType Container) {
        return [pscustomobject]@{ build = (Split-Path $From -Leaf); files = (Get-InstallFileList $From) }
    }
    $json = if (Test-Path -LiteralPath $From -PathType Leaf) { $From } else { Join-Path $PackagesFolder "OpenYR-$From-files.json" }
    if (-not (Test-Path -LiteralPath $json)) { throw "-PatchFrom $From is not a files.json, a package folder, or a version with a files.json in $PackagesFolder" }
    return Get-Content -Raw -LiteralPath $json | ConvertFrom-Json
}

# Writes a patch zip, deflated, holding the files of $Files that are missing from or differ in $Old.
# Returns the paths $Old has and $Files lacks, which the launcher removes.
function New-PatchZip([string]$Folder, $Files, $Old, [string]$Path) {
    $oldHash = @{}
    foreach ($entry in $Old.files) { $oldHash[[string]$entry.path] = [string]$entry.sha256 }

    Add-Type -AssemblyName System.IO.Compression, System.IO.Compression.FileSystem
    Remove-Item -LiteralPath $Path -Force -ErrorAction SilentlyContinue
    $zip = [System.IO.Compression.ZipFile]::Open($Path, 'Create')
    try {
        foreach ($entry in $Files) {
            if ($oldHash[[string]$entry.path] -ne $entry.sha256) {
                $source = Join-Path $Folder ($entry.path.Replace('/', '\'))
                [void][System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip, $source, $entry.path, 'Optimal')
            }
        }
    } finally {
        $zip.Dispose()
    }

    $names = @($Files | ForEach-Object { $_.path })
    return @($Old.files | Where-Object { $names -notcontains $_.path } | ForEach-Object { $_.path })
}
