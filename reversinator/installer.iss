#define MyAppName "SammyJs Reversinator"
; CI passes /DMyAppVersion=<version from CMakeLists.txt>; this is the local fallback.
#ifndef MyAppVersion
  #define MyAppVersion "2.1.0"
#endif
#define MyAppPublisher "Sammy J"
#define MyAppURL "https://www.sweetjusticesound.com"

[Setup]
; Signed on CI with Azure Artifact Signing (.github/actions/windows-signing): the workflow passes
; /DSigned "/Ssammyj=<SignTool command> $f", and Inno signs the installer and its uninstaller.
#ifdef Signed
SignTool=sammyj
SignedUninstaller=yes
#endif
AppId={{A5D8E3F2-4C6B-5E2D-8F6C-9B3A5D1E7F8B}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppPublisherURL={#MyAppURL}
AppSupportURL={#MyAppURL}
AppUpdatesURL={#MyAppURL}
DefaultDirName={commoncf64}\VST3
DisableDirPage=no
DirExistsWarning=no
AppendDefaultDirName=no
DefaultGroupName={#MyAppName}
DisableProgramGroupPage=yes
LicenseFile=LICENSE
OutputDir=.
OutputBaseFilename=SammyJs_Reversinator_Installer
SetupLogging=yes
Compression=lzma/fast
SolidCompression=no
; x64compatible also covers Windows on Arm, where x64 hosts run under emulation.
ArchitecturesInstallIn64BitMode=x64compatible
ArchitecturesAllowed=x64compatible

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Files]
; Use the packaged VST3 from windows-vst3-package directory
Source: "windows-vst3-package\SammyJs Reversinator.vst3\*"; DestDir: "{app}\SammyJs Reversinator.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\{cm:UninstallProgram,{#MyAppName}}"; Filename: "{uninstallexe}"

[Code]
function InitializeSetup(): Boolean;
begin
  Result := True;
  if not Is64BitInstallMode then
  begin
    MsgBox('This plugin requires a 64-bit version of Windows.', mbError, MB_OK);
    Result := False;
  end;
end;