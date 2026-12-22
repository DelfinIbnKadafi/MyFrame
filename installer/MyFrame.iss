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
PrivilegesRequired=admin
UninstallDisplayIcon={app}\MyFrame.exe
WizardStyle=modern

[Files]
Source: "..\build\MyFrame.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\build\sensor-helper\*"; DestDir: "{app}\sensor-helper"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\external\LibreHardwareMonitor-MPL-2.0.txt"; DestDir: "{app}\licenses"; Flags: ignoreversion
Source: "..\external\LibreHardwareMonitor-THIRD-PARTY-NOTICES.txt"; DestDir: "{app}\licenses"; Flags: ignoreversion

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; GroupDescription: "Additional icons:"
Name: "startup"; Description: "Start MyFrame when I sign in to Windows"; GroupDescription: "Startup:"

[Icons]
Name: "{group}\MyFrame"; Filename: "{app}\MyFrame.exe"
Name: "{autodesktop}\MyFrame"; Filename: "{app}\MyFrame.exe"; Tasks: desktopicon

[Registry]
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Run"; ValueType: none; ValueName: "MyFrame"; Flags: deletevalue

[UninstallRun]
Filename: "{sys}\schtasks.exe"; Parameters: "/Delete /TN ""MyFrame Startup"" /F"; RunOnceId: "RemoveMyFrameStartupTask"; Flags: runhidden waituntilterminated

[Run]
Filename: "{app}\MyFrame.exe"; Description: "Launch MyFrame"; Flags: postinstall nowait skipifsilent; Check: not IsTaskSelected('startup')

[Code]
procedure CurStepChanged(CurStep: TSetupStep);
var
  Parameters: String;
  ResultCode: Integer;
begin
  if CurStep = ssPostInstall then
  begin
    if IsTaskSelected('startup') then
    begin
      Parameters := '/Create /SC ONLOGON /TN "MyFrame Startup" /TR "\"' +
        ExpandConstant('{app}\MyFrame.exe') + '\"" /RL HIGHEST /IT /F';
      if not Exec(ExpandConstant('{sys}\schtasks.exe'), Parameters, '', SW_HIDE,
        ewWaitUntilTerminated, ResultCode) then
        RaiseException('Unable to start schtasks.exe to register MyFrame startup (error ' +
          IntToStr(ResultCode) + ').');
      if ResultCode <> 0 then
        RaiseException('Unable to register MyFrame startup (schtasks.exe exit code ' +
          IntToStr(ResultCode) + ').');

      if not Exec(ExpandConstant('{sys}\schtasks.exe'),
        '/Run /TN "MyFrame Startup"', '', SW_HIDE,
        ewWaitUntilTerminated, ResultCode) then
        RaiseException('Unable to start schtasks.exe to launch MyFrame startup (error ' +
          IntToStr(ResultCode) + ').');
      if ResultCode <> 0 then
        RaiseException('Unable to launch MyFrame startup (schtasks.exe exit code ' +
          IntToStr(ResultCode) + ').');
    end
    else
    begin
      if not Exec(ExpandConstant('{sys}\schtasks.exe'),
        '/Query /TN "MyFrame Startup"', '', SW_HIDE,
        ewWaitUntilTerminated, ResultCode) then
        RaiseException('Unable to start schtasks.exe to check MyFrame startup (error ' +
          IntToStr(ResultCode) + ').');
      if ResultCode = 0 then
      begin
        if not Exec(ExpandConstant('{sys}\schtasks.exe'),
          '/Delete /TN "MyFrame Startup" /F', '', SW_HIDE,
          ewWaitUntilTerminated, ResultCode) then
          RaiseException('Unable to start schtasks.exe to remove MyFrame startup (error ' +
            IntToStr(ResultCode) + ').');
        if ResultCode <> 0 then
          RaiseException('Unable to remove MyFrame startup (schtasks.exe exit code ' +
            IntToStr(ResultCode) + ').');
      end;
    end;
  end;
end;
