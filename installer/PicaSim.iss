; PicaSim Falconry - Inno Setup script
; Builds the Windows installer of PicaSim Falconry, an unofficial modified version of PicaSim, by Danny Chapman.
; Its source is the CMake install folder: cmake --install build/windows-x64 --config Release
; puts the program in ..\dist\PicaSimFalconry-<version>\ (see README.md).

#define MyAppName "PicaSim Falconry"
#ifndef MyAppVersion
  #define MyAppVersion "1.0.0"
#endif
#define MyAppPublisher "TheBillyBits"
#define MyAppURL "https://github.com/TheBillyBits/PicaSim_Falconry"
#define MyAppExeName "PicaSim.exe"

; Version directory name (matches CMake install dir)
#define MyAppVersionDir MyAppVersion

[Setup]
; NOTE: The AppId uniquely identifies this application: it is PicaSim Falconry's own, not the original PicaSim's,
; so installing one never replaces or uninstalls the other. Do not use the same AppId in other installers.
AppId={{DBF30C8C-7779-4743-B9FA-48E7433449E3}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppVerName={#MyAppName} {#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppPublisherURL={#MyAppURL}
AppSupportURL={#MyAppURL}/issues
AppUpdatesURL={#MyAppURL}/releases
AppComments=Unofficial modified version of PicaSim, by Danny Chapman
UninstallDisplayName={#MyAppName} {#MyAppVersion}
; Installed for the current user only, without administrator rights (in %LOCALAPPDATA%\Programs\PicaSim Falconry)
PrivilegesRequired=lowest
DefaultDirName={autopf}\{#MyAppName}
DefaultGroupName={#MyAppName}
AllowNoIcons=yes
LicenseFile=..\LICENSE.txt
OutputDir=..\dist
OutputBaseFilename=PicaSimFalconry-{#MyAppVersion}-Setup
SetupIconFile=..\resources\PicaSimFalconry.ico
UninstallDisplayIcon={app}\{#MyAppExeName}
Compression=lzma
SolidCompression=yes
WizardStyle=modern
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible

[Languages]
Name: "spanish"; MessagesFile: "compiler:Languages\Spanish.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "french"; MessagesFile: "compiler:Languages\French.isl"
Name: "german"; MessagesFile: "compiler:Languages\German.isl"
Name: "portuguese"; MessagesFile: "compiler:Languages\Portuguese.isl"

[Messages]
spanish.WelcomeLabel2=Se instalará [name/ver] en el equipo.%n%nPicaSim Falconry es una versión modificada y no oficial de PicaSim, de Danny Chapman, hecha por TheBillyBits. No está afiliada a su autor ni respaldada por él.%n%nSe recomienda cerrar todas las demás aplicaciones antes de continuar.
english.WelcomeLabel2=This will install [name/ver] on your computer.%n%nPicaSim Falconry is an unofficial modified version of PicaSim, by Danny Chapman, made by TheBillyBits. It is not affiliated with or endorsed by PicaSim's author.%n%nIt is recommended that you close all other applications before continuing.
french.WelcomeLabel2=Cet assistant va installer [name/ver] sur votre ordinateur.%n%nPicaSim Falconry est une version modifiée et non officielle de PicaSim, de Danny Chapman, réalisée par TheBillyBits. Elle n'est ni affiliée à son auteur ni approuvée par lui.%n%nIl est recommandé de fermer toutes les autres applications avant de continuer.
german.WelcomeLabel2=Dieser Assistent installiert [name/ver] auf Ihrem Computer.%n%nPicaSim Falconry ist eine inoffizielle, veränderte Version von PicaSim von Danny Chapman, erstellt von TheBillyBits. Sie steht in keiner Verbindung zu dessen Autor und wird nicht von ihm unterstützt.%n%nSie sollten alle anderen Anwendungen beenden, bevor Sie fortfahren.
portuguese.WelcomeLabel2=Este assistente irá instalar [name/ver] no seu computador.%n%nO PicaSim Falconry é uma versão modificada e não oficial do PicaSim, de Danny Chapman, feita por TheBillyBits. Não está afiliada ao seu autor nem é apoiada por ele.%n%nRecomenda-se que feche todas as outras aplicações antes de continuar.

[CustomMessages]
spanish.CleanInstall=Instalación limpia (borrar antes los archivos de una instalación anterior)
spanish.CleanUserData=Borrar los datos y ajustes del usuario durante la instalación
spanish.InstallOptions=Opciones de instalación:
spanish.DeleteUserData=¿Quiere borrar sus datos y ajustes?
spanish.Location=Ubicación:
english.CleanInstall=Clean install (remove previous installation files first)
english.CleanUserData=Delete user data and settings during install
english.InstallOptions=Installation options:
english.DeleteUserData=Do you want to delete your user data and settings?
english.Location=Location:
french.CleanInstall=Installation propre (supprimer d'abord les fichiers d'une installation précédente)
french.CleanUserData=Supprimer les données et réglages de l'utilisateur pendant l'installation
french.InstallOptions=Options d'installation :
french.DeleteUserData=Voulez-vous supprimer vos données et réglages ?
french.Location=Emplacement :
german.CleanInstall=Saubere Installation (Dateien einer früheren Installation zuerst entfernen)
german.CleanUserData=Benutzerdaten und Einstellungen während der Installation löschen
german.InstallOptions=Installationsoptionen:
german.DeleteUserData=Möchten Sie Ihre Benutzerdaten und Einstellungen löschen?
german.Location=Ort:
portuguese.CleanInstall=Instalação limpa (remover primeiro os ficheiros de uma instalação anterior)
portuguese.CleanUserData=Apagar os dados e definições do utilizador durante a instalação
portuguese.InstallOptions=Opções de instalação:
portuguese.DeleteUserData=Quer apagar os seus dados e definições?
portuguese.Location=Localização:

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked
Name: "cleaninstall"; Description: "{cm:CleanInstall}"; GroupDescription: "{cm:InstallOptions}"; Flags: unchecked
Name: "cleanuserdata"; Description: "{cm:CleanUserData}"; GroupDescription: "{cm:InstallOptions}"; Flags: unchecked

[Files]
; Install all files from the versioned dist directory (the program, its data, LICENSE.txt, VERSIONS.txt and
; THIRD_PARTY_NOTICES.md)
Source: "..\dist\PicaSimFalconry-{#MyAppVersionDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
; The program runs from its installation folder, where its data folders are (SystemData, SystemSettings, Menus, Fonts)
Name: "{group}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; WorkingDir: "{app}"
Name: "{group}\{cm:ProgramOnTheWeb,{#MyAppName}}"; Filename: "{#MyAppURL}"
Name: "{group}\{cm:UninstallProgram,{#MyAppName}}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; WorkingDir: "{app}"; Tasks: desktopicon

[UninstallDelete]
; Written by the program into its own folder at run time (Dear ImGui's window layout)
Type: files; Name: "{app}\imgui.ini"

[Run]
Filename: "{app}\{#MyAppExeName}"; WorkingDir: "{app}"; Description: "{cm:LaunchProgram,{#StringChange(MyAppName, '&', '&&')}}"; Flags: nowait postinstall skipifsilent

[Code]
// PicaSim Falconry keeps its settings and data in %APPDATA%\PicaSimFalconry (FileSystem::GetPrefPath), apart from
// the original PicaSim's, which this installer never touches
procedure CurStepChanged(CurStep: TSetupStep);
begin
  if CurStep = ssInstall then
  begin
    // Clean install: remove previous installation files if task selected
    if WizardIsTaskSelected('cleaninstall') then
    begin
      DelTree(ExpandConstant('{app}'), True, True, True);
    end;
    // Delete user data and settings if task selected
    if WizardIsTaskSelected('cleanuserdata') then
    begin
      DelTree(ExpandConstant('{userappdata}\PicaSimFalconry'), True, True, True);
    end;
  end;
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
var
  UserDataPath: String;
begin
  if CurUninstallStep = usPostUninstall then
  begin
    UserDataPath := ExpandConstant('{userappdata}\PicaSimFalconry');
    if DirExists(UserDataPath) then
    begin
      // In a silent uninstall (/SUPPRESSMSGBOXES) the answer is No: the user's data is kept
      if SuppressibleMsgBox(CustomMessage('DeleteUserData') + #13#10 + #13#10 +
                CustomMessage('Location') + ' ' + UserDataPath, mbConfirmation, MB_YESNO, IDNO) = IDYES then
      begin
        DelTree(UserDataPath, True, True, True);
      end;
    end;
  end;
end;
