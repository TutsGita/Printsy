; Instalador do Printsy. Monte com empacotar.ps1.
#ifndef Versao
  #define Versao "1.0.0"
#endif
[Setup]
AppId={{6B0B7C52-2F0B-4C0A-9E5F-3A2C7B5E91D4}
AppName=Printsy
AppVersion={#Versao}
AppVerName=Printsy {#Versao}
AppPublisher=TutsGita
AppPublisherURL=https://github.com/TutsGita/Printsy
AppSupportURL=https://github.com/TutsGita/Printsy/issues
VersionInfoVersion={#Versao}
DefaultDirName={localappdata}\Programs\Printsy
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
OutputDir=..\dist
OutputBaseFilename=Printsy-{#Versao}-Instalador
SetupIconFile=..\src\printsy.ico
UninstallDisplayIcon={app}\Printsy.exe
LicenseFile=..\LICENSE
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.17763

[Languages]
Name: "pt"; MessagesFile: "compiler:Languages\BrazilianPortuguese.isl"

[Tasks]
Name: "iniciar"; Description: "Iniciar o Printsy com o Windows"
Name: "area"; Description: "Criar atalho na área de trabalho"; Flags: unchecked

[Files]
Source: "..\dist\Printsy\*"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{userprograms}\Printsy"; Filename: "{app}\Printsy.exe"
Name: "{userdesktop}\Printsy"; Filename: "{app}\Printsy.exe"; Tasks: area

[Registry]
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Run"; ValueType: string; ValueName: "Printsy"; ValueData: """{app}\Printsy.exe"" /i"; Tasks: iniciar

[Run]
Filename: "{app}\Printsy.exe"; Description: "Abrir o Printsy agora"; Flags: nowait postinstall skipifsilent

[UninstallDelete]
Type: files; Name: "{app}\printsy.ini"

[Code]
const
  Inicio = 'Software\Microsoft\Windows\CurrentVersion\Run';
  WM_CLOSE = $0010;

// Fecha o Printsy que estiver aberto, para os arquivos poderem ser trocados ou removidos.
procedure FechaPrintsy;
var
  Janela: HWND;
  I: Integer;
begin
  Janela := FindWindowByClassName('PrintsyVigia');
  if Janela = 0 then
    Exit;
  PostMessage(Janela, WM_CLOSE, 0, 0);
  for I := 1 to 30 do
    if FindWindowByClassName('PrintsyVigia') <> 0 then
      Sleep(100);
  Sleep(300);
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
begin
  FechaPrintsy;
  Result := '';
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
var
  Comando: String;
begin
  if CurUninstallStep <> usUninstall then
    Exit;
  FechaPrintsy;
  // Só tira o "iniciar com o Windows" se ele aponta para esta instalação, e não para uma cópia portátil.
  if RegQueryStringValue(HKCU, Inicio, 'Printsy', Comando) then
    if Pos(Lowercase(ExpandConstant('{app}\Printsy.exe')), Lowercase(Comando)) > 0 then
      RegDeleteValue(HKCU, Inicio, 'Printsy');
end;
