; Instalador de Windows (Inno Setup 6). Uso: ISCC /DAppVersion=x.y.z installer\texturr.iss
#define Plugin "..\build\texturr_artefacts\Release\VST3\texturr.vst3"

[Setup]
AppId={{7B0B6E0C-52C9-4D0B-9D0C-5A5C1E7A7E31}
AppName=texturr
AppVersion={#AppVersion}
AppPublisher=AsthomHB
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
DisableProgramGroupPage=yes
DisableWelcomePage=no
UninstallFilesDir={commonpf64}\AsthomHB\texturr
LicenseFile=LICENSE.txt
WizardStyle=modern
WizardImageFile=art\wizard.bmp
WizardSmallImageFile=art\wizard_small.bmp
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
PrivilegesRequired=admin
OutputDir=..\dist
OutputBaseFilename=texturr-{#AppVersion}-Windows

[Languages]
Name: "es"; MessagesFile: "compiler:Languages\Spanish.isl"
Name: "en"; MessagesFile: "compiler:Default.isl"

[Files]
Source: "{#Plugin}\*"; DestDir: "{commoncf64}\VST3\texturr.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs

[UninstallDelete]
Type: dirifempty; Name: "{commoncf64}\VST3\texturr.vst3"
