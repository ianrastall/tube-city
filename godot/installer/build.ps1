param([string]$Godot = 'godot', [string]$Iscc = "$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe")
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    New-Item -ItemType Directory -Force -Path build | Out-Null
    New-Item -ItemType File -Force -Path build\.gdignore | Out-Null
    & $Godot --headless --import
    if ($LASTEXITCODE) { throw 'Godot import failed' }
    & $Godot --headless --script res://tests/roundabout.gd
    if ($LASTEXITCODE) { throw 'Route tests failed' }
    & $Godot --headless --export-release 'Windows Desktop' 'build/TubeCityHarbor.exe'
    if ($LASTEXITCODE) { throw 'Windows export failed' }
    & $Iscc /Qp installer\harbor.iss
    if ($LASTEXITCODE) { throw 'Setup compilation failed' }
    Compress-Archive -LiteralPath 'build\TubeCityHarbor.exe','LICENSE','installer\Controls.txt','installer\Godot-notices.txt' -DestinationPath 'TubeCityHarbor-Windows-x64.zip' -Force
} finally {
    Pop-Location
}
