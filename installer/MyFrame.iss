; MyFrame Inno Setup scaffold
; Build the application first, then verify the Source path below.

#define MyAppName "MyFrame"
#define MyAppVersion "0.1.0"
#define MyAppPublisher "DelfinIbnKadafi"

[Setup]
AppId={{A1C4D4B7-73F4-4E5D-9C1B-0D2C0A0F0101}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
DefaultDirName={autopf}\MyFrame
DefaultGroupName=MyFrame
OutputDir=output
OutputBaseFilename=MyFrame-Setup-{#MyAppVersion}
ArchitecturesInstallIn64BitMode=x64
PrivilegesRequired=lowest
UninstallDisplayIcon={app}\MyFrame.exe
WizardStyle=modern

[Files]
Source: "..\build\Release\MyFrame.exe"; DestDir: "{app}"; Flags: ignoreversion

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; GroupDescription: "Additional icons:"
Name: "startup"; Description: "Start MyFrame when I sign in to Windows"; GroupDescription: "Startup:"

[Icons]
Name: "{group}\MyFrame"; Filename: "{app}\MyFrame.exe"
Name: "{autodesktop}\MyFrame"; Filename: "{app}\MyFrame.exe"; Tasks: desktopicon

[Registry]
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Run"; ValueType: string; ValueName: "MyFrame"; ValueData: """{app}\MyFrame.exe"""; Flags: uninsdeletevalue; Tasks: startup

[Run]
Filename: "{app}\MyFrame.exe"; Description: "Launch MyFrame"; Flags: postinstall nowait skipifsilent
