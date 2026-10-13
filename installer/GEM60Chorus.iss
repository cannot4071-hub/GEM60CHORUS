; GEM 60 CHORUS installer (Inno Setup 6). Works under Wine.
; Compile:  iscc [/DHAVE_VST2] installer\GEM60Chorus.iss
; Expects:  installer\payload\vst3\GEM 60 CHORUS.vst3\...   (always)
;           installer\payload\vst2\GEM 60 CHORUS.dll        (only with /DHAVE_VST2)

#define AppName "GEM 60 CHORUS"
#define AppVersion "0.1.0"

[Setup]
AppId={{B7A1D2E4-5C3F-4E8A-9A11-0C6E60A60C01}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher=OpenDSP
DefaultDirName={commonpf64}\{#AppName}
DisableDirPage=yes
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
OutputDir=Output
OutputBaseFilename=GEM_60_CHORUS_Setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern

[Types]
Name: "full";   Description: "Full installation"
Name: "custom"; Description: "Custom installation"; Flags: iscustom

[Components]
Name: "vst3"; Description: "VST3 plugin (.vst3)"; Types: full custom
#ifdef HAVE_VST2
Name: "vst2"; Description: "VST2 plugin (.dll)";  Types: full custom
#endif

[Files]
Source: "payload\vst3\GEM 60 CHORUS.vst3\*"; DestDir: "{code:GetVst3Dir}\GEM 60 CHORUS.vst3"; \
    Components: vst3; Flags: recursesubdirs createallsubdirs ignoreversion
#ifdef HAVE_VST2
Source: "payload\vst2\GEM 60 CHORUS.dll"; DestDir: "{code:GetVst2Dir}"; \
    Components: vst2; Flags: ignoreversion
#endif

[Code]
var
  Vst3Page: TInputDirWizardPage;
#ifdef HAVE_VST2
  Vst2Page: TInputDirWizardPage;
#endif

procedure InitializeWizard;
begin
  Vst3Page := CreateInputDirPage(wpSelectComponents,
    'VST3 folder', 'Where should the VST3 be installed?',
    'Pick the folder your host scans for VST3 plugins (default works for FL Studio).',
    False, '');
  Vst3Page.Add('');
  Vst3Page.Values[0] := ExpandConstant('{commoncf64}\VST3');
#ifdef HAVE_VST2
  Vst2Page := CreateInputDirPage(Vst3Page.ID,
    'VST2 folder', 'Where should the VST2 .dll be installed?',
    'Pick a folder your host scans for VST2 plugins. In FL Studio add it under Options > Manage plugins if needed.',
    False, '');
  Vst2Page.Add('');
  Vst2Page.Values[0] := ExpandConstant('{commonpf64}\VSTPlugins');
#endif
end;

function ShouldSkipPage(PageID: Integer): Boolean;
begin
  Result := False;
  if PageID = Vst3Page.ID then
    Result := not WizardIsComponentSelected('vst3');
#ifdef HAVE_VST2
  if PageID = Vst2Page.ID then
    Result := not WizardIsComponentSelected('vst2');
#endif
end;

function GetVst3Dir(Param: String): String;
begin
  Result := Vst3Page.Values[0];
end;

#ifdef HAVE_VST2
function GetVst2Dir(Param: String): String;
begin
  Result := Vst2Page.Values[0];
end;
#endif
