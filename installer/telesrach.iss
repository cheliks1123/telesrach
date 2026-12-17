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
DisableDirPage=yes
DisableReadyPage=yes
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

[Files]
Source: "{#Source}\*"; DestDir: "{app}"; Excludes: "Updater.exe"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "telesrach.ico"; DestDir: "{app}"; Flags: ignoreversion

Source: "logo.bmp"; Flags: dontcopy
Source: "dot.bmp"; Flags: dontcopy

[Icons]
Name: "{group}\{#Name}"; Filename: "{app}\Telegram.exe"; Parameters: "-workdir ""{app}"""; IconFilename: "{app}\telesrach.ico"
Name: "{userdesktop}\{#Name}"; Filename: "{app}\Telegram.exe"; Parameters: "-workdir ""{app}"""; IconFilename: "{app}\telesrach.ico"

[Run]
Filename: "{app}\Telegram.exe"; Parameters: "-workdir ""{app}"""; Description: "{cm:LaunchProgram,{#Name}}"; Flags: nowait postinstall skipifsilent

[Code]
const
  GWL_EXSTYLE = -20;
  WS_EX_LAYERED = $80000;
  LWA_ALPHA = 2;
  Accent = $D99E22;
  Track = $F3EDE8;

function SetTimer(Wnd, IDEvent, Elapse, TimerFunc: Longword): Longword;
  external 'SetTimer@user32.dll stdcall';
function KillTimer(Wnd, IDEvent: Longword): Longword;
  external 'KillTimer@user32.dll stdcall';
function GetWindowLong(Wnd: HWND; Index: Integer): Longint;
  external 'GetWindowLongW@user32.dll stdcall';
function SetWindowLong(Wnd: HWND; Index: Integer; Value: Longint): Longint;
  external 'SetWindowLongW@user32.dll stdcall';
function SetLayeredWindowAttributes(Wnd: HWND; Key: Longword; Alpha: Byte; Flags: Longword): Longword;
  external 'SetLayeredWindowAttributes@user32.dll stdcall';

var
  Timer: Longword;
  Ticks, Alpha, Shown: Integer;
  WelcomeDots, InstallDots: array[0..2] of TBitmapImage;
  BarBack, BarFill: TPanel;

function NewImage(Page: TWinControl; Name: String; Left, Top, Size: Integer): TBitmapImage;
begin
  Result := TBitmapImage.Create(WizardForm);
  Result.Parent := Page;
  Result.SetBounds(Left, Top, Size, Size);
  Result.Stretch := True;
  Result.Bitmap.LoadFromFile(ExpandConstant('{tmp}\') + Name);
end;

function NewText(Page: TWinControl; Text: String; Top, Size: Integer; Color: TColor): TNewStaticText;
begin
  Result := TNewStaticText.Create(WizardForm);
  Result.Parent := Page;
  Result.Font.Name := 'Segoe UI';
  Result.Font.Size := Size;
  Result.Font.Color := Color;
  Result.Caption := Text;
  Result.Left := (Page.Width - Result.Width) div 2;
  Result.Top := Top;
end;

function NewBar(Width: Integer; Color: TColor): TPanel;
begin
  Result := TPanel.Create(WizardForm);
  Result.Parent := WizardForm.InstallingPage;
  Result.BevelOuter := bvNone;
  Result.ParentBackground := False;
  Result.Color := Color;
  Result.SetBounds(0, ScaleY(110), Width, ScaleY(4));
end;

procedure Animate(Wnd, Msg, IDEvent, Time: Longword);
var
  I, Phase, Lift, Target: Integer;
begin
  Ticks := Ticks + 1;
  if Alpha < 255 then
  begin
    Alpha := Alpha + 17;
    SetLayeredWindowAttributes(WizardForm.Handle, 0, Alpha, LWA_ALPHA);
  end;
  for I := 0 to 2 do
  begin
    Phase := (Ticks + (2 - I) * 4) mod 36;
    Lift := 0;
    if Phase < 12 then
      Lift := Phase * (12 - Phase) div 4;
    WelcomeDots[I].Top := ScaleY(250) - ScaleY(Lift);
    InstallDots[I].Top := ScaleY(70) - ScaleY(Lift);
  end;
  if WizardForm.ProgressGauge.Max > 0 then
  begin
    Target := Round((BarBack.Width * 1.0) * WizardForm.ProgressGauge.Position / WizardForm.ProgressGauge.Max);
    if Target > Shown then
      Shown := Shown + (Target - Shown + 7) div 8;
    BarFill.Width := Shown;
  end;
end;

procedure InitializeWizard;
var
  I, X: Integer;
  Page: TWinControl;
begin
  ExtractTemporaryFile('logo.bmp');
  ExtractTemporaryFile('dot.bmp');

  WizardForm.Color := clWhite;
  WizardForm.MainPanel.Color := clWhite;
  WizardForm.InnerPage.Color := clWhite;
  WizardForm.Bevel.Visible := False;
  WizardForm.Bevel1.Visible := False;

  Page := WizardForm.WelcomePage;
  WizardForm.WizardBitmapImage.Visible := False;
  WizardForm.WelcomeLabel1.Visible := False;
  WizardForm.WelcomeLabel2.Visible := False;
  NewImage(Page, 'logo.bmp', (Page.Width - ScaleX(88)) div 2, ScaleY(48), ScaleX(88));
  NewText(Page, 'Telesrach', ScaleY(150), 22, clBlack);
  NewText(Page, 'Быстро. Просто. Ваше.', ScaleY(198), 10, clGray);
  X := (Page.Width - ScaleX(44)) div 2;
  for I := 0 to 2 do
    WelcomeDots[I] := NewImage(Page, 'dot.bmp', X + I * ScaleX(18), ScaleY(250), ScaleX(8));

  Page := WizardForm.InstallingPage;
  WizardForm.ProgressGauge.Visible := False;
  WizardForm.StatusLabel.Visible := False;
  WizardForm.FilenameLabel.Visible := False;
  X := (Page.Width - ScaleX(44)) div 2;
  for I := 0 to 2 do
    InstallDots[I] := NewImage(Page, 'dot.bmp', X + I * ScaleX(18), ScaleY(70), ScaleX(8));
  BarBack := NewBar(Page.Width, Track);
  BarFill := NewBar(0, Accent);
  BarFill.BringToFront;

  WizardForm.WizardBitmapImage2.Visible := False;
  WizardForm.FinishedHeadingLabel.Left := ScaleX(48);
  WizardForm.FinishedLabel.Left := ScaleX(48);
  WizardForm.RunList.Left := ScaleX(48);
  WizardForm.FinishedHeadingLabel.Width := WizardForm.FinishedPage.Width - ScaleX(96);
  WizardForm.FinishedLabel.Width := WizardForm.FinishedPage.Width - ScaleX(96);

  SetWindowLong(WizardForm.Handle, GWL_EXSTYLE,
    GetWindowLong(WizardForm.Handle, GWL_EXSTYLE) or WS_EX_LAYERED);
  SetLayeredWindowAttributes(WizardForm.Handle, 0, 0, LWA_ALPHA);
  Timer := SetTimer(0, 0, 30, CreateCallback(@Animate));
end;

procedure DeinitializeSetup;
begin
  if Timer <> 0 then
    KillTimer(0, Timer);
end;
