param([string]$Godot = 'godot', [string]$Iscc = "$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe")
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    New-Item -ItemType Directory -Force -Path build | Out-Null
    New-Item -ItemType File -Force -Path build\.gdignore | Out-Null
    & $Godot --headless --import
    if ($LASTEXITCODE) { throw 'Godot import failed' }
    & $Godot --headless --script res://tests/white_line.gd
    if ($LASTEXITCODE) { throw 'White Line tests failed' }
    & $Godot --headless --export-release 'Windows Desktop' 'build/TubeCityWhiteLine.exe'
    if ($LASTEXITCODE) { throw 'Windows export failed' }
    $log = Join-Path $PWD 'build\startup.log'
    $check = Start-Process -FilePath "$PWD\build\TubeCityWhiteLine.exe" -WindowStyle Hidden -PassThru -Wait -ArgumentList "--headless --quit-after 6 --log-file `"$log`""
    if ($check.ExitCode -or !(Test-Path $log) -or (Select-String -Path $log -Pattern 'ERROR:')) {
        throw "Exported game failed its startup check. See $log"
    }
    & $Iscc /Qp installer\harbor.iss
    if ($LASTEXITCODE) { throw 'Setup compilation failed' }
    Compress-Archive -LiteralPath 'build\TubeCityWhiteLine.exe','LICENSE','installer\Controls.txt','installer\Godot-notices.txt' -DestinationPath 'TubeCityWhiteLine-Windows-x64.zip' -Force
} finally {
    Pop-Location
}
