[Setup]
AppId={{18F9DE01-A64A-4007-AA2D-0256597B3A9E}
AppName=Tube City - Harbor Line
AppVersion=0.2.0-dev
VersionInfoVersion=0.2.0.0
AppPublisher=Ian Rastall
AppPublisherURL=https://github.com/ianrastall/tube-city
DefaultDirName={localappdata}\Programs\Tube City - Harbor Line
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
DisableProgramGroupPage=yes
UninstallDisplayIcon={app}\TubeCityHarbor.exe
OutputDir=..
OutputBaseFilename=TubeCityHarborSetup
Compression=lzma2/fast
SolidCompression=yes
WizardStyle=modern

[Files]
Source: "..\build\TubeCityHarbor.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\LICENSE"; DestDir: "{app}"; Flags: ignoreversion
Source: "Godot-notices.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "Controls.txt"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{userprograms}\Tube City - Harbor Line"; Filename: "{app}\TubeCityHarbor.exe"; WorkingDir: "{app}"

[Run]
Filename: "{app}\TubeCityHarbor.exe"; Description: "Play Tube City - Harbor Line"; Flags: postinstall nowait skipifsilent
