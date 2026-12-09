#define MyAppName "SammyJs Pitch Flattener"
#define MyAppVersion "3.1.1"
#define MyAppPublisher "Sammy J"
#define MyAppURL "https://github.com/samueljustice/pitchflattener"

[Setup]
; Signed on CI with Azure Artifact Signing (.github/actions/windows-signing): the workflow passes
; /DSigned "/Ssammyj=<SignTool command> $f", and Inno signs the installer and its uninstaller.
#ifdef Signed
SignTool=sammyj
SignedUninstaller=yes
#endif
AppId={{85CA9E2F-3B5A-4D1B-9C5E-8F5A7B2C3D4E}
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
OutputBaseFilename=SammyJs_Pitch_Flattener_Installer
SetupLogging=yes
Compression=lzma/fast
SolidCompression=no
ArchitecturesInstallIn64BitMode=x64
ArchitecturesAllowed=x64

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Files]
; Use the packaged VST3 from windows-vst3-package directory
Source: "windows-vst3-package\SammyJs Pitch Flattener.vst3\*"; DestDir: "{app}\SammyJs Pitch Flattener.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs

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