#define AppName "Easy SRT Input"
#define AppVersion "1.0.0"
#define PluginId "easy-srt-input"

[Setup]
AppId={{6B1E7C52-3A44-4D0B-9E0B-5C3F0A1D7A91}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher=Easy SRT Input contributors
DefaultDirName={code:GetObsDir}
DisableDirPage=yes
UsePreviousAppDir=no
DisableProgramGroupPage=yes
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=..\out
OutputBaseFilename=easy-srt-input-setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
LicenseFile=..\LICENSE
UninstallDisplayName={#AppName}
CloseApplications=no

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "brazilianportuguese"; MessagesFile: "compiler:Languages\BrazilianPortuguese.isl"

[Files]
Source: "..\dist\{#PluginId}\{#PluginId}.dll"; DestDir: "{app}\obs-plugins\64bit"; Flags: ignoreversion
Source: "..\dist\{#PluginId}\data\*"; DestDir: "{app}\data\obs-plugins\{#PluginId}"; Flags: ignoreversion recursesubdirs createallsubdirs

[InstallDelete]
Type: filesandordirs; Name: "{commonappdata}\obs-studio\plugins\{#PluginId}"
Type: files; Name: "{app}\obs-plugins\64bit\obs-input-srt.dll"
Type: filesandordirs; Name: "{app}\data\obs-plugins\obs-input-srt"
Type: filesandordirs; Name: "{commonappdata}\obs-studio\plugins\obs-input-srt"

[Code]
function GetObsDir(Param: String): String;
begin
  if not RegQueryStringValue(HKLM64, 'SOFTWARE\OBS Studio', '', Result) then
    Result := ExpandConstant('{autopf64}\obs-studio');
end;

function ObsIsRunning: Boolean;
var
  Res: Integer;
begin
  Result := Exec(ExpandConstant('{sys}\cmd.exe'),
    '/C tasklist /FI "IMAGENAME eq obs64.exe" | find /I "obs64.exe"',
    '', SW_HIDE, ewWaitUntilTerminated, Res) and (Res = 0);
end;

function InitializeSetup: Boolean;
begin
  Result := True;
  if not FileExists(AddBackslash(GetObsDir('')) + 'bin\64bit\obs64.exe') then
  begin
    MsgBox('OBS Studio was not found. Install OBS Studio first.', mbError, MB_OK);
    Result := False;
    Exit;
  end;
  if ObsIsRunning then
    Result := MsgBox('OBS Studio is running. Close it before installing (the plugin loads at OBS start).' + #13#10 +
      'Continue anyway?', mbConfirmation, MB_YESNO) = IDYES;
end;

function InitializeUninstall: Boolean;
begin
  Result := True;
  if ObsIsRunning then
    Result := MsgBox('OBS Studio is running. Close it before uninstalling. Continue anyway?',
      mbConfirmation, MB_YESNO) = IDYES;
end;
