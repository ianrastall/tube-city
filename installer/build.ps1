# Builds build\installer\TubeCitySetup.exe from the Release preset.
# Run inside D:\titania\toolchain\Enter-Toolchain.ps1 after building windows-msvc-release.
param([string] $Preset = 'windows-msvc-release')

$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'app.ps1')
$root = Split-Path -Parent $PSScriptRoot
$build = Join-Path $root "build\$Preset"

Push-Location -LiteralPath $root
try {
    $rustSysroot = & rustc --print sysroot
    if ($LASTEXITCODE -ne 0) { throw 'Could not locate the pinned Rust toolchain.' }
} finally {
    Pop-Location
}
$rustNotices = Join-Path $rustSysroot 'share\doc\rust'

& (Join-Path (Get-TitaniaUiRoot $build) 'tools\Build-TitaniaInstaller.ps1') @App `
    -BuildDir $build `
    -Files @('TubeCity.exe', 'tube-city-cli.exe', 'tubecity_c.dll') `
    -SetupIcon (Join-Path $root 'app\resources\app.ico') `
    -OutputDir (Join-Path $root 'build\installer') `
    -Notices @(
        (Join-Path $root 'LICENSE')
        (Join-Path $root 'THIRD_PARTY.md')
        (Join-Path $root 'docs\announcement-recording.md')
        (Join-Path $rustNotices 'COPYRIGHT-library.html')
        (Join-Path $rustNotices 'licenses')
    )
