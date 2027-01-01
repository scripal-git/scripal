; Inno Setup script for the Scripal Windows installer: scripal-setup-<version>.exe
;
; build (Inno Setup 6, https://jrsoftware.org/isinfo.php), from the repository root:
;   iscc /DAppVersion=1.0.11 /DBinDir=<folder with scripal.exe, scripal.dll, scripal.lib> /DOutputDir=<folder> win\installer\scripal.iss
; the Windows workflow (.github/workflows/windows-build.yml) builds and tests it, ship/deployScripal.sh
; adds it to the GitHub release
;
; silent install:   scripal-setup-<version>.exe /VERYSILENT /CURRENTUSER /TASKS=addtopath /COMPONENTS=main,dev
;                   (/ALLUSERS instead of /CURRENTUSER installs for all users, needs admin rights)
; silent uninstall: "<install folder>\unins000.exe" /VERYSILENT

#ifndef AppVersion
  #error AppVersion is missing: iscc /DAppVersion=1.0.11 ...
#endif
#ifndef BinDir
  #define BinDir "..\x64\Release\out"
#endif
#ifndef OutputDir
  #define OutputDir "."
#endif
#define RepoURL "https://github.com/scripal-git/scripal"
; scripal.dll is built with the DLL runtime (/MD) and needs the Visual C++ Redistributable 2015-2022,
; scripal.exe is linked statically and runs without it
#define VCRedistURL "https://aka.ms/vs/17/release/vc_redist.x64.exe"

[Setup]
; the AppId identifies Scripal for upgrades and the uninstaller: never change it
AppId={{6587D5B1-65A0-407A-90A9-0D6ECC3CEF6D}
AppName=Scripal
AppVersion={#AppVersion}
AppVerName=Scripal {#AppVersion}
AppPublisher=Scripal
AppPublisherURL={#RepoURL}
AppSupportURL={#RepoURL}/issues
AppUpdatesURL={#RepoURL}/releases
VersionInfoVersion={#AppVersion}
; per user without admin rights ({autopf} = %LOCALAPPDATA%\Programs) or for all users
; (Program Files): the installer asks, /CURRENTUSER and /ALLUSERS choose on the command line
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog commandline
DefaultDirName={autopf}\Scripal
DefaultGroupName=Scripal
DisableProgramGroupPage=yes
LicenseFile=..\..\LICENSE
OutputDir={#OutputDir}
OutputBaseFilename=scripal-setup-{#AppVersion}
Compression=lzma2/max
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
ChangesEnvironment=yes
UninstallDisplayIcon={app}\scripal.exe
UninstallDisplayName=Scripal {#AppVersion}
WizardStyle=modern

[Types]
Name: "full"; Description: "Full installation"
Name: "compact"; Description: "Command line tool and DLL only"
Name: "custom"; Description: "Custom installation"; Flags: iscustom

[Components]
Name: "main"; Description: "Command line tool (scripal.exe) and library (scripal.dll)"; Types: full compact custom; Flags: fixed
Name: "dev"; Description: "Developer files: C/C++ headers (include) and static library (lib\scripal.lib)"; Types: full

[Tasks]
Name: "addtopath"; Description: "Add Scripal to the PATH (run scripal in cmd and PowerShell)"

[Files]
Source: "{#BinDir}\scripal.exe"; DestDir: "{app}"; Components: main; Flags: ignoreversion
Source: "{#BinDir}\scripal.dll"; DestDir: "{app}"; Components: main; Flags: ignoreversion
Source: "..\..\LICENSE"; DestDir: "{app}"; DestName: "LICENSE.txt"; Components: main; Flags: ignoreversion
Source: "{#BinDir}\scripal.lib"; DestDir: "{app}\lib"; Components: dev; Flags: ignoreversion
Source: "..\..\inc\*"; DestDir: "{app}\include"; Components: dev; Flags: ignoreversion recursesubdirs

[Icons]
Name: "{group}\Scripal command line"; Filename: "{cmd}"; Parameters: "/k ""{app}\scripal.exe"" -?"; WorkingDir: "{userdocs}"
Name: "{group}\Scripal documentation"; Filename: "{#RepoURL}#readme"
Name: "{group}\Uninstall Scripal"; Filename: "{uninstallexe}"

[Code]
// PATH of the user (per user installation) or of the system (all users)
function PathRoot: Integer;
begin
  if IsAdminInstallMode then
    Result := HKEY_LOCAL_MACHINE
  else
    Result := HKEY_CURRENT_USER;
end;

function PathKey: String;
begin
  if IsAdminInstallMode then
    Result := 'SYSTEM\CurrentControlSet\Control\Session Manager\Environment'
  else
    Result := 'Environment';
end;

procedure AddToPath(Dir: String);
var
  Paths: String;
begin
  if not RegQueryStringValue(PathRoot, PathKey, 'Path', Paths) then
    Paths := '';
  if Pos(';' + Uppercase(Dir) + ';', ';' + Uppercase(Paths) + ';') > 0 then
    exit;
  if (Paths <> '') and (Copy(Paths, Length(Paths), 1) <> ';') then
    Paths := Paths + ';';
  RegWriteExpandStringValue(PathRoot, PathKey, 'Path', Paths + Dir);
end;

procedure RemoveFromPath(Dir: String);
var
  Paths: String;
  P: Integer;
begin
  if not RegQueryStringValue(PathRoot, PathKey, 'Path', Paths) then
    exit;
  Paths := ';' + Paths + ';';
  P := Pos(';' + Uppercase(Dir) + ';', Uppercase(Paths));
  if P = 0 then
    exit;
  Delete(Paths, P, Length(Dir) + 1);
  RegWriteExpandStringValue(PathRoot, PathKey, 'Path', Copy(Paths, 2, Length(Paths) - 2));
end;

// the Visual C++ runtime DLLs scripal.dll needs
function HasVCRuntime: Boolean;
begin
  Result := FileExists(ExpandConstant('{sys}\vcruntime140.dll')) and
            FileExists(ExpandConstant('{sys}\vcruntime140_1.dll')) and
            FileExists(ExpandConstant('{sys}\msvcp140.dll'));
end;

procedure CurStepChanged(CurStep: TSetupStep);
var
  ErrorCode: Integer;
begin
  if (CurStep = ssPostInstall) and WizardIsTaskSelected('addtopath') then
    AddToPath(ExpandConstant('{app}'));
  if (CurStep = ssDone) and not HasVCRuntime then begin
    Log('Visual C++ Redistributable missing: scripal.dll needs it, download: {#VCRedistURL}');
    if not WizardSilent then
      if MsgBox('scripal.exe is ready to use.' + #13#10#13#10 +
                'scripal.dll (used by the Python, Java, JavaScript, C# and MCP wrappers) needs the ' +
                'Microsoft Visual C++ Redistributable 2015-2022 (x64), which is not installed on this computer.' + #13#10#13#10 +
                'Download it now?', mbConfirmation, MB_YESNO) = IDYES then
        ShellExec('open', '{#VCRedistURL}', '', '', SW_SHOWNORMAL, ewNoWait, ErrorCode);
  end;
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
begin
  if CurUninstallStep = usPostUninstall then
    RemoveFromPath(ExpandConstant('{app}'));
end;
