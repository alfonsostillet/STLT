; STLT for Windows: the installer (Inno Setup 6), built by the CI from the packed folder.
;   iscc /DAppVersion=2.0.3 /DSourceDir=..\..\package\STLT /DOutputDir=..\.. stlt.iss
; It installs for the current user without asking for an administrator (or for everyone, if chosen), puts STLT in
; the Start menu, opens .stltvj compositions with a double-click, and is removed from Settings > Apps.

#ifndef AppVersion
  #define AppVersion "0.0.0"
#endif
; Windows' file version takes numbers only: 2.0.5 for 2.0.5-beta1.
#ifndef NumericVersion
  #define NumericVersion AppVersion
#endif
#ifndef SourceDir
  #define SourceDir "..\..\package\STLT"
#endif
#ifndef OutputDir
  #define OutputDir "..\.."
#endif

[Setup]
; The same id in every version: a new one installs over the old one.
AppId={{977C8E0C-F804-4F0D-B26C-5497C411D55D}
AppName=STLT
AppVersion={#AppVersion}
AppVerName=STLT {#AppVersion}
AppPublisher=STLT
AppPublisherURL=https://github.com/alfonsostillet/STLT
AppSupportURL=https://github.com/alfonsostillet/STLT/issues
AppUpdatesURL=https://github.com/alfonsostillet/STLT/releases/latest
VersionInfoVersion={#NumericVersion}
DefaultDirName={autopf}\STLT
DefaultGroupName=STLT
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir={#OutputDir}
OutputBaseFilename=STLT-windows-setup
SetupIconFile=..\resources\stlt.ico
UninstallDisplayIcon={app}\STLT.exe
UninstallDisplayName=STLT
LicenseFile=..\..\LICENSE
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
ChangesAssociations=yes
; A running STLT is closed (after asking) so its files can be replaced.
CloseApplications=yes
RestartApplications=no

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "italian"; MessagesFile: "compiler:Languages\Italian.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[InstallDelete]
; The folders that come with STLT are replaced whole, so files dropped from a version do not stay behind. The
; user's own effects, settings and compositions live elsewhere (in AppData and Documents).
Type: filesandordirs; Name: "{app}\isf"
Type: filesandordirs; Name: "{app}\plugins"
Type: filesandordirs; Name: "{app}\chaser"

[Files]
Source: "{#SourceDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{autoprograms}\STLT"; Filename: "{app}\STLT.exe"
Name: "{autodesktop}\STLT"; Filename: "{app}\STLT.exe"; Tasks: desktopicon

[Registry]
; .stltvj compositions open in STLT, with its icon.
Root: HKA; Subkey: "Software\Classes\.stltvj"; ValueType: string; ValueName: ""; ValueData: "STLT.Composition"; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Classes\.stltvj\OpenWithProgids"; ValueType: string; ValueName: "STLT.Composition"; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Classes\STLT.Composition"; ValueType: string; ValueName: ""; ValueData: "STLT composition"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\STLT.Composition\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: "{app}\STLT.exe,0"
Root: HKA; Subkey: "Software\Classes\STLT.Composition\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\STLT.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\Applications\STLT.exe\SupportedTypes"; ValueType: string; ValueName: ".stltvj"; ValueData: ""; Flags: uninsdeletekey

[Run]
Filename: "{app}\STLT.exe"; Description: "{cm:LaunchProgram,STLT}"; Flags: nowait postinstall skipifsilent
