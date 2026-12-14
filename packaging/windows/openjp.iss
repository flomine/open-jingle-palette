; SPDX-License-Identifier: GPL-2.0-or-later
;
; Inno Setup script for the Windows installer of Open Jingle Palette.
;
; Build with:
;   ISCC /DAppVersion=1.0.0 /DSourceDir=<folder with openjp.exe and its DLLs> /O<output folder> openjp.iss

#define AppName "Open Jingle Palette"
#define AppExe "openjp.exe"
#ifndef AppVersion
  #define AppVersion "0.0.0"
#endif
#ifndef SourceDir
  #error "Pass /DSourceDir=<folder to install>"
#endif

[Setup]
; Never change AppId: Windows uses it to recognise upgrades.
AppId={{6F1C2B9E-4D3A-4E7B-9C2D-8A5F0E1B7C34}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} {#AppVersion}
AppPublisher=Open Jingle Palette contributors
AppPublisherURL=https://github.com/flomine/open-jingle-palette
AppSupportURL=https://github.com/flomine/open-jingle-palette/issues
AppUpdatesURL=https://github.com/flomine/open-jingle-palette/releases
DefaultDirName={autopf}\{#AppName}
DefaultGroupName={#AppName}
DisableProgramGroupPage=yes
LicenseFile=..\..\LICENSE
SetupIconFile=..\..\resources\openjp.ico
UninstallDisplayIcon={app}\{#AppExe}
OutputBaseFilename=OpenJinglePalette-{#AppVersion}-setup
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
; Installs for everybody by default, or for the current user only without
; administrator rights.
PrivilegesRequiredOverridesAllowed=dialog
CloseApplications=yes

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "french"; MessagesFile: "compiler:Languages\French.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Files]
Source: "{#SourceDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{autoprograms}\{#AppName}"; Filename: "{app}\{#AppExe}"
Name: "{autodesktop}\{#AppName}"; Filename: "{app}\{#AppExe}"; Tasks: desktopicon

[Run]
Filename: "{app}\{#AppExe}"; Description: "{cm:LaunchProgram,{#AppName}}"; Flags: nowait postinstall skipifsilent

[UninstallDelete]
; Settings and palettes are kept in the user's profile and are not removed.
Type: filesandordirs; Name: "{app}"
