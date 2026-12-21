[Setup]
AppId={{18F9DE01-A64A-4007-AA2D-0256597B3A9E}
AppName=Tube City - The White Line
AppVersion=0.6.0
VersionInfoVersion=0.6.0.0
AppPublisher=Ian Rastall
AppPublisherURL=https://github.com/ianrastall/tube-city
DefaultDirName={localappdata}\Programs\Tube City - The White Line
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
DisableProgramGroupPage=yes
UninstallDisplayIcon={app}\TubeCityWhiteLine.exe
OutputDir=..
OutputBaseFilename=TubeCityWhiteLineSetup
Compression=lzma2/fast
SolidCompression=yes
WizardStyle=modern

[Files]
Source: "..\build\TubeCityWhiteLine.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\LICENSE"; DestDir: "{app}"; Flags: ignoreversion
Source: "Godot-notices.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "Controls.txt"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{userprograms}\Tube City - The White Line"; Filename: "{app}\TubeCityWhiteLine.exe"; WorkingDir: "{app}"

Name: "{userprograms}\Tube City - Harbor Line"; Filename: "{app}\TubeCityWhiteLine.exe"; WorkingDir: "{app}"; Check: FileExists(ExpandConstant('{userprograms}\Tube City - Harbor Line.lnk'))

Name: "{userprograms}\Tube City - Grand Tour"; Filename: "{app}\TubeCityWhiteLine.exe"; WorkingDir: "{app}"; Check: FileExists(ExpandConstant('{userprograms}\Tube City - Grand Tour.lnk'))

[Run]
Filename: "{app}\TubeCityWhiteLine.exe"; Description: "Play Tube City - The White Line"; Flags: postinstall nowait skipifsilent
