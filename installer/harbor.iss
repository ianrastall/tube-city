[Setup]
AppId={{18F9DE01-A64A-4007-AA2D-0256597B3A9E}
AppName=Tube City - Grand Tour
AppVersion=0.4.0
VersionInfoVersion=0.4.0.0
AppPublisher=Ian Rastall
AppPublisherURL=https://github.com/ianrastall/tube-city
DefaultDirName={localappdata}\Programs\Tube City - Grand Tour
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
DisableProgramGroupPage=yes
UninstallDisplayIcon={app}\TubeCityGrandTour.exe
OutputDir=..
OutputBaseFilename=TubeCityGrandTourSetup
Compression=lzma2/fast
SolidCompression=yes
WizardStyle=modern

[Files]
Source: "..\build\TubeCityGrandTour.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\LICENSE"; DestDir: "{app}"; Flags: ignoreversion
Source: "Godot-notices.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "Controls.txt"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{userprograms}\Tube City - Grand Tour"; Filename: "{app}\TubeCityGrandTour.exe"; WorkingDir: "{app}"

Name: "{userprograms}\Tube City - Harbor Line"; Filename: "{app}\TubeCityGrandTour.exe"; WorkingDir: "{app}"; Check: FileExists(ExpandConstant('{userprograms}\Tube City - Harbor Line.lnk'))

[Run]
Filename: "{app}\TubeCityGrandTour.exe"; Description: "Play Tube City - Grand Tour"; Flags: postinstall nowait skipifsilent
