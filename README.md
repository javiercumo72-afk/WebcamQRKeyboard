# WebcamQRKeyboard

C++ CMake project for Windows using OpenCV. The goal is to turn laptop webcams
into a QR reader that can later type the detected text into the active window.

Current milestone: standby mode with a global `Ctrl+Alt+Q` hotkey, a Windows
tray icon, and a floating touch-friendly `QR` button. The app waits in the
background, remembers the active target window, opens the selected webcam when
scanning is requested, detects one QR code with OpenCV, types the decoded text
into the saved window with `SendInput`, presses `Enter`, and returns to standby.

The tray icon uses a custom QR-style icon. User-facing failures such as missing
camera, cancelled scans, invalid target windows, startup conflicts, and SendInput
errors are shown as Windows notifications or startup message boxes. Notification
and menu text can be shown in Spanish, English, or German.

## Requirements

- Windows
- CMake 3.20 or newer
- A C++17 compiler
- OpenCV installed with CMake package files

## Build

If CMake cannot find OpenCV automatically, set `OpenCV_DIR` to the OpenCV build
directory that contains `OpenCVConfig.cmake`.

```powershell
cmake -S . -B build -DOpenCV_DIR="C:\opencv\build"
cmake --build build --config Release
```

By default the app is built as a Windows app without a visible console window.
For debugging with console output, configure with:

```powershell
cmake -S . -B build -DOpenCV_DIR="C:\opencv\build" -DWEBCAMQR_SHOW_CONSOLE=ON
cmake --build build --config Release
```

En esta maquina, CMake usa Visual Studio 2026 y el paquete de OpenCV instalado
trae binarios `vc16`. Si CMake no detecta OpenCV automaticamente, usa:

```powershell
cmake -S . -B build -DOpenCV_DIR="C:\opencv\build" -DOpenCV_ARCH=x64 -DOpenCV_RUNTIME=vc16
cmake --build build --config Release
```

## Run

```powershell
.\build\Release\WebcamQRKeyboard.exe
```

Point a QR code at the webcam. The decoded text is printed in the console. While
scanning, press `ESC` to cancel the scan, or close the video window with its `X`
button.

In standby mode:

1. Run the app.
2. Activate the target app, such as Excel, Word, Notepad, or a browser field.
3. Press `Ctrl+Alt+Q` to start one QR scan.
4. Point a QR code at the webcam.
5. After a QR is detected, the app types the text into the saved target window,
   presses `Enter`, and returns to standby.

When a scan starts, the camera preview window is moved near the top-left of the
screen and brought to the front so the QR code can be aimed before detection.

You can also use the tray icon:

- Double-click the tray icon to start a scan.
- Right-click the tray icon and choose `Scan QR`.
- Right-click the tray icon and choose `Show Floating Button` or
  `Hide Floating Button`.
- Right-click the tray icon and check/uncheck `Start with Windows`.
- Right-click the tray icon, open `Camera`, and choose `Auto` or `Camera 0`
  through `Camera 5`. The selected camera is saved as the default.
- Right-click the tray icon, open `Language`, and choose `Espanol`, `English`,
  or `Deutsch`.
- Right-click the tray icon and choose `Exit` to close the app.

On Windows 10/11, the tray icon may appear inside the hidden icons menu near the
clock. Click the `^` arrow in the notification area and look for
`WebcamQRKeyboard - Ctrl+Alt+Q`.

For touch screens, use the floating `QR` button. Touch/click it to start a scan,
or drag it with the mouse to move it anywhere on the screen. The floating button
does not become the target window. Its position is saved in
`%APPDATA%\WebcamQRKeyboard\settings.ini` and restored the next time the app
starts. Its visible/hidden state and selected language are saved there too.

To use a custom floating button image, save the PNG as:

```text
assets\floating_scan.png
```

The app loads that file at startup and uses it as the floating scan button. The
portable package copies the `assets` folder beside `WebcamQRKeyboard.exe`.

The app ignores its own console, tray window, floating button, and Windows shell
windows when remembering the destination. Activate the real target field once
before using the tray icon or floating button.

If the target app is running as administrator, this app may also need to run as
administrator because Windows can block synthetic input across privilege levels.

Close the console window, press `Ctrl+C`, or use the tray icon menu to exit.

Only one instance can run at a time. If you launch the app again while it is
already running, the new process exits and the existing instance shows a
notification.

## Portable Package

Create a portable folder with the executable, required OpenCV DLLs, a launcher
batch file, and a small README:

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\package_portable.ps1
```

The output is:

```text
dist\WebcamQRKeyboard-portable\
```

Run the portable app with:

```powershell
.\dist\WebcamQRKeyboard-portable\start-webcam-qr.bat
```

The portable package includes the OpenCV DLLs and the Visual C++ runtime DLLs
needed by the app.

## Installer

For quick tests on other PCs, build a self-extracting installer with the
Windows built-in IExpress tool. It installs the app for the current Windows user
in `%LOCALAPPDATA%\Programs\WebcamQRKeyboard`, creates Start Menu and desktop
shortcuts, registers an uninstaller, and launches the app:

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\build_iexpress_installer.ps1
```

The output is:

```text
dist\installer\WebcamQRKeyboardSetup-iexpress-1.1.1.exe
```

For a more polished multilingual installer, use Inno Setup 6:

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\build_installer.ps1
```

The output is:

```text
dist\installer\WebcamQRKeyboardSetup-1.1.1.exe
```

During installation, the user can optionally create a desktop shortcut and start
WebcamQRKeyboard with Windows. The installer includes the executable, the OpenCV
DLLs, the Visual C++ runtime DLLs, and the `assets` folder with
`floating_scan.png`.

If Inno Setup is already installed but not in `PATH`, pass its compiler path:

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\build_installer.ps1 -InnoCompilerPath "C:\Program Files (x86)\Inno Setup 6\ISCC.exe"
```

## Start With Windows

The tray menu can enable `Start with Windows` for the current user. This writes
the current executable path to:

```text
HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Run
```

Enable this from the portable folder if you want Windows to start the packaged
app with its OpenCV DLLs available beside the `.exe`.

## Project structure

```text
src/
  main.cpp           Program entry point.
  App.h/.cpp         Application coordinator.
  CameraScanner.h/.cpp
                     Webcam/OpenCV one-shot QR scan logic.
  HotkeyManager.h/.cpp
                     Global Ctrl+Alt+Q registration with RegisterHotKey.
  KeyboardSender.h/.cpp
                     Sends decoded QR text plus Enter with SendInput.
  AppIcon.h/.cpp     Runtime-generated QR-style tray icon.
  Localization.h/.cpp
                     Spanish, English, and German user-facing text.
  Settings.h/.cpp    Shared path helpers for settings.ini.
  FloatingButton.h/.cpp
                     Always-on-top touch button that starts a scan.
  TrayIcon.h/.cpp    Windows notification-area icon and menu.
```
