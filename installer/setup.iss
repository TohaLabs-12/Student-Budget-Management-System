[Setup]
AppId=TohaLabs.StudentBudgetManager
AppName=Student Budget Manager
AppVersion=5.0.1
VersionInfoVersion=5.0.1.0
DefaultDirName={localappdata}\Programs\StudentBudgetManager
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
MinVersion=10.0.22000
DisableWelcomePage=no
DisableProgramGroupPage=yes
DisableDirPage=yes
WizardStyle=modern
SetupIconFile=budget.ico
UninstallDisplayIcon={app}\StudentBudgetManager.exe
OutputDir=..\dist
OutputBaseFilename=StudentBudgetManagerSetup
Compression=lzma2
SolidCompression=yes
CloseApplications=yes
RestartApplications=no

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; GroupDescription: "Shortcuts"

[Files]
Source: "..\build\package\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs

[Icons]
Name: "{userprograms}\Student Budget Manager"; Filename: "{app}\StudentBudgetManager.exe"; WorkingDir: "{app}"
Name: "{userdesktop}\Student Budget Manager"; Filename: "{app}\StudentBudgetManager.exe"; WorkingDir: "{app}"; Tasks: desktopicon

[Run]
Filename: "{app}\StudentBudgetManager.exe"; Description: "Launch Student Budget Manager"; Flags: nowait postinstall skipifsilent
