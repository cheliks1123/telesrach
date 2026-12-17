#define Name "Telesrach"
#ifndef Source
  #define Source "..\app"
#endif

[Setup]
AppId={{8C1F4B0E-6D2A-4E57-9A3B-71C5D0E2F9A4}
AppName={#Name}
AppVersion=1.0
AppPublisher={#Name}
DefaultDirName={localappdata}\Programs\{#Name}
DefaultGroupName={#Name}
DisableProgramGroupPage=yes
DisableWelcomePage=no
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
WizardStyle=modern
WizardImageFile=wizard.bmp
WizardSmallImageFile=wizard-small.bmp
SetupIconFile=telesrach.ico
UninstallDisplayIcon={app}\telesrach.ico
OutputDir=..\out
OutputBaseFilename=TelesrachSetup-x64
Compression=lzma2
SolidCompression=yes
CloseApplications=yes

[Languages]
Name: "ru"; MessagesFile: "compiler:Languages\Russian.isl"
Name: "en"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"

[Files]
Source: "{#Source}\*"; DestDir: "{app}"; Excludes: "Updater.exe"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "telesrach.ico"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{group}\{#Name}"; Filename: "{app}\Telegram.exe"; Parameters: "-workdir ""{app}"""; IconFilename: "{app}\telesrach.ico"
Name: "{userdesktop}\{#Name}"; Filename: "{app}\Telegram.exe"; Parameters: "-workdir ""{app}"""; IconFilename: "{app}\telesrach.ico"; Tasks: desktopicon

[Run]
Filename: "{app}\Telegram.exe"; Parameters: "-workdir ""{app}"""; Description: "{cm:LaunchProgram,{#Name}}"; Flags: nowait postinstall skipifsilent
