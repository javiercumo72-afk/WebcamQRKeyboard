#define MyAppName "WebcamQRKeyboard"
#define MyAppVersion "1.1.1"
#define MyAppPublisher "WebcamQRKeyboard"
#define MyAppExeName "WebcamQRKeyboard.exe"
#define PortableDir "..\dist\WebcamQRKeyboard-portable"

[Setup]
AppId={{C7D79D1C-4E70-4A1D-8C2B-292C9DC8B517}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
DefaultDirName={localappdata}\Programs\{#MyAppName}
DefaultGroupName={#MyAppName}
DisableProgramGroupPage=yes
OutputDir=..\dist\installer
OutputBaseFilename=WebcamQRKeyboardSetup-{#MyAppVersion}
Compression=lzma
SolidCompression=yes
WizardStyle=modern
PrivilegesRequired=lowest
MinVersion=10.0
CloseApplications=yes
RestartApplications=no
UninstallDisplayIcon={app}\{#MyAppExeName}

[Languages]
Name: "spanish"; MessagesFile: "compiler:Languages\Spanish.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "german"; MessagesFile: "compiler:Languages\German.isl"

[CustomMessages]
english.DesktopGroup=Shortcuts
english.CreateDesktopIcon=Create a desktop shortcut
english.StartupGroup=Startup
english.StartWithWindows=Start WebcamQRKeyboard with Windows
spanish.DesktopGroup=Accesos directos
spanish.CreateDesktopIcon=Crear acceso directo en el escritorio
spanish.StartupGroup=Inicio
spanish.StartWithWindows=Iniciar WebcamQRKeyboard con Windows
german.DesktopGroup=Verknuepfungen
german.CreateDesktopIcon=Desktop-Verknuepfung erstellen
german.StartupGroup=Autostart
german.StartWithWindows=WebcamQRKeyboard mit Windows starten

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:DesktopGroup}"; Flags: unchecked
Name: "startup"; Description: "{cm:StartWithWindows}"; GroupDescription: "{cm:StartupGroup}"; Flags: unchecked

[Files]
Source: "{#PortableDir}\WebcamQRKeyboard.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#PortableDir}\opencv_world4120.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#PortableDir}\opencv_videoio_ffmpeg4120_64.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#PortableDir}\vcruntime140.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#PortableDir}\vcruntime140_1.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#PortableDir}\msvcp140.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#PortableDir}\msvcp140_1.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#PortableDir}\msvcp140_2.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#PortableDir}\msvcp140_atomic_wait.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#PortableDir}\msvcp140_codecvt_ids.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#PortableDir}\concrt140.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#PortableDir}\start-webcam-qr.bat"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#PortableDir}\README.txt"; DestDir: "{app}"; Flags: ignoreversion isreadme
Source: "{#PortableDir}\assets\*"; DestDir: "{app}\assets"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{autoprograms}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; WorkingDir: "{app}"; IconFilename: "{app}\assets\app.ico"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; WorkingDir: "{app}"; IconFilename: "{app}\assets\app.ico"; Tasks: desktopicon

[Registry]
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Run"; ValueType: string; ValueName: "{#MyAppName}"; ValueData: """{app}\{#MyAppExeName}"""; Tasks: startup; Flags: uninsdeletevalue

[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "{cm:LaunchProgram,{#MyAppName}}"; Flags: nowait postinstall skipifsilent
