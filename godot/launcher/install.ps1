$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$build = Join-Path $root 'build'
New-Item -ItemType Directory -Path $build -Force | Out-Null
New-Item -ItemType File -Force -Path (Join-Path $build '.gdignore') | Out-Null
$exe = Join-Path $build 'LaunchLatest.exe'
& cl.exe /nologo /EHsc /std:c++latest /O2 /MT /W4 /utf-8 "$PSScriptRoot\latest.cpp" "/Fo$build\latest.obj" "/Fe$exe" /link /subsystem:windows user32.lib version.lib
if ($LASTEXITCODE) { throw 'Failed to compile the Tube City launcher.' }
$path = Join-Path ([Environment]::GetFolderPath('Programs')) 'Tube City.lnk'
$shell = New-Object -ComObject WScript.Shell
$link = $shell.CreateShortcut($path)
if ((Test-Path -LiteralPath $path) -and $link.TargetPath -ne $exe) {
    $backups = Join-Path $env:LOCALAPPDATA 'Tube City\Launcher backups'
    New-Item -ItemType Directory -Force -Path $backups | Out-Null
    Copy-Item -LiteralPath $path -Destination (Join-Path $backups ("Tube City - " + (Get-Date -Format yyyyMMdd-HHmmss) + '.lnk'))
}
$link.TargetPath = $exe
$link.WorkingDirectory = $build
$link.Arguments = ''
$link.Description = 'Play the latest local Godot build of Tube City'
$link.Save()
