; Justex for Windows: the VST3 plug-in, in Common Files\VST3.
; Built by .github/workflows/build-release_justex.yml, which passes the version:
;   iscc /DMyAppVersion=1.2.3 installer.iss
#ifndef MyAppVersion
  #define MyAppVersion "1.0.1"
#endif
#define MyAppName "Justex"
#define MyAppPublisher "Sammy J"
#define MyAppURL "https://sweetjusticesound.com"
#define MyBundle "Justex.vst3"

[Setup]
; Signed on CI with Azure Artifact Signing (.github/actions/windows-signing): the workflow passes
; /DSigned "/Ssammyj=<SignTool command> $f", and Inno signs the installer and its uninstaller.
#ifdef Signed
SignTool=sammyj
SignedUninstaller=yes
#endif
; Never change the AppId: it is how an update finds and replaces the installed copy (and how the
; combined Sammy J installer finds this one to remove it first). The test builds' installer used it too.
AppId={{EE76D704-A6F5-436A-A770-8F9FB6A006BF}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppVerName={#MyAppName} {#MyAppVersion}
VersionInfoVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppPublisherURL={#MyAppURL}
AppSupportURL={#MyAppURL}
AppUpdatesURL={#MyAppURL}
DefaultDirName={commoncf64}\VST3
; The test builds' installer kept its uninstaller in Program Files\Sammy J Plugins\Justex: don't reuse that folder.
UsePreviousAppDir=no
DisableDirPage=no
DirExistsWarning=no
AppendDefaultDirName=no
DefaultGroupName={#MyAppName}
DisableProgramGroupPage=yes
LicenseFile=LICENSE
OutputDir=.
OutputBaseFilename=Justex_Installer
SetupLogging=yes
Compression=lzma2
SolidCompression=yes
; x64compatible also covers Windows on Arm, where x64 hosts run under emulation.
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
WizardStyle=modern

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[InstallDelete]
; The old copy goes first, so files a newer version no longer has don't linger.
Type: filesandordirs; Name: "{app}\{#MyBundle}"
Type: filesandordirs; Name: "{commoncf64}\VST3\{#MyBundle}"
; What the test builds' installer left behind.
Type: filesandordirs; Name: "{autopf}\Sammy J Plugins\Justex"
Type: dirifempty; Name: "{autopf}\Sammy J Plugins"

[Files]
Source: "windows-package\vst3\{#MyBundle}\*"; DestDir: "{app}\{#MyBundle}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\{cm:UninstallProgram,{#MyAppName}}"; Filename: "{uninstallexe}"
