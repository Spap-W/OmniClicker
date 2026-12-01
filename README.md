# OmniClicker

A fast, native auto clicker for **Windows 10/11**, **Linux X11**, and **Wayland** desktops.

OmniClicker is built with C++ and Qt 6. It has no Electron, no browser engine, and no background telemetry. The Windows build uses the native `SendInput` API; the Linux build uses X11/XTest, `/dev/uinput`, or evdev depending on your session.

![OmniClicker main window](data/app_screenshot.png)

> Türkçe dokümantasyon: [README.tr.md](README.tr.md)

## Features

- Native **Windows** backend using `SendInput` (no extra drivers)
- Native **Linux** support for X11, KDE Plasma, GNOME, Hyprland, Niri, and Sway
- Left, right, and middle mouse clicks, plus any supported keyboard key
- Single or double click mode
- Configurable interval from milliseconds to hours
- Optional interval randomization (jitter)
- Hold-down duration for mouse buttons and keys
- Click limit or run until stopped
- Up to 8 independent profiles (tabs)
- Global hotkey per profile, with a focused-window fallback
- Start minimized / run in the system tray
- Click-through "autoclicker active" overlay
- High-DPI aware, single-instance application
- Clean Qt 6 interface; no web technologies

## Download and run

### Windows (recommended)

1. Open the [Releases](../../releases) page.
2. Download **`OmniClicker-Windows-x64.zip`**.
3. Extract the zip anywhere (for example `C:\Tools\OmniClicker`).
4. Run **`OmniClicker.exe`**.

No installer or administrator rights are required for normal use. The zip already contains Qt and the required runtime DLLs.

> **SmartScreen:** the executable is not code-signed, so Windows may show "Windows protected your PC". Click **More info → Run anyway**. You can also build it yourself with the instructions below.

### Linux

Download the Linux tarball from [Releases](../../releases), or build from source. From the repository folder:

```bash
./scripts/build-linux.sh
cmake --install build
```

> Distribution packages named `omniclicker` may still point to the older
> Linux-only upstream release. Build from this repository to get the Windows
> backend and the latest fixes.

## How to use

1. Choose the click interval and unit.
2. Choose the mouse button (or **Custom key**) and single/double click type.
3. Optionally enable **Hold**, set a click **Limit**, or enable **Randomize**.
4. Set a **Hotkey** and press **Apply**.
5. Press **Start clicking**, or use the global hotkey from any application.
6. Press the same hotkey again to stop.

Each tab is an independent profile with its own settings and hotkey. Use the **+** button to add a profile (maximum 8) and the tab close button to remove one.

### Settings that apply to all profiles

- **Start minimized**
- **Keep running in background with tray icon**
- **Show overlay when clicking**

### Command line

```text
OmniClicker.exe --start-minimized    # Windows
omniclicker --start-minimized        # Linux

OmniClicker.exe --toggle             # Windows
omniclicker --toggle                 # Linux
```

The options are useful for desktop shortcuts and automation. If OmniClicker is already running, the second launch sends the command to the existing instance.

## Windows notes and limitations

- **Elevated apps:** Windows blocks synthetic input from a normal process to an administrator/elevated process. If you need to click inside an elevated app, run OmniClicker as administrator too.
- **Games and anti-cheat:** many anti-cheat systems block `SendInput`. OmniClicker is intended for normal desktop automation and accessibility use, not for bypassing anti-cheat or game rules.
- **Exclusive fullscreen:** the overlay may not appear over exclusive-fullscreen games. Use borderless/windowed fullscreen if you want the overlay.
- **Global hotkeys:** Windows does not deliver `RegisterHotKey` hotkeys while an elevated window has focus unless OmniClicker is elevated as well. If a hotkey is already owned by another application, choose a different one.
- **Custom keys:** keys are sent as physical keys. The character produced depends on your active keyboard layout.
- **SmartScreen:** the build is unsigned, so the warning is expected. Build from source if you prefer.

## Build from source

### Windows

Requirements:

- Windows 10 or 11 (64-bit)
- Visual Studio 2022 with **Desktop development with C++** (or MinGW-w64 64-bit)
- CMake 3.20+
- Ninja
- Qt 6.4+ for MSVC 2022 64-bit (or the matching MinGW kit)

Open **Developer PowerShell for VS 2022** and run:

```powershell
cmake -S . -B build -G Ninja `
  -DCMAKE_BUILD_TYPE=Release `
  -DCMAKE_PREFIX_PATH="C:\Qt\6.8.3\msvc2022_64"

cmake --build build
cmake --build build --target deploy
```

`deploy` creates a portable folder in `build\dist` with `windeployqt`.

Or use the helper script, which builds and creates the release zip:

```powershell
.\scripts\build-windows.ps1 -QtDir "C:\Qt\6.8.3\msvc2022_64"
```

Output:

```text
build\dist\OmniClicker.exe
build\OmniClicker-Windows-x64.zip
```

### Linux

Dependencies:

- CMake, a C++17 compiler, Qt 6.4+
- X11 and libXtst
- Optional: LayerShellQt + wayland-client for the native Wayland overlay
- Optional: KGlobalAccel for the KDE native hotkey backend

**Debian / Ubuntu**

```bash
sudo apt install cmake build-essential qt6-base-dev libx11-dev libxtst-dev libxext-dev
```

**Arch**

```bash
sudo pacman -S cmake gcc qt6-base libx11 libxtst layer-shell-qt
```

**Fedora**

```bash
sudo dnf install cmake gcc-c++ qt6-qtbase-devel libX11-devel libXtst-devel layer-shell-qt
```

**openSUSE**

```bash
sudo zypper install cmake gcc-c++ libqt6-qtbase-devel libX11-devel libXtst-devel layer-shell-qt
```

Build and install:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$HOME/.local"
cmake --build build -j"$(nproc)"
cmake --install build
```

Or simply:

```bash
./scripts/build-linux.sh
```

After a system-wide install (prefix `/usr`), load the `uinput` module and reload udev:

```bash
sudo modprobe uinput
sudo udevadm control --reload-rules
sudo udevadm trigger --name-match=uinput
```

If you installed under `~/.local`, copy the included `lib/udev/rules.d/40-omniclicker-uinput.rules` to `/etc/udev/rules.d/` and `lib/modules-load.d/omniclicker-uinput.conf` to `/etc/modules-load.d/`, then reload udev. A re-login may be needed before the `uaccess` ACL applies.

### Tests

```bash
ctest --test-dir build --output-on-failure
```

## Configuration

OmniClicker stores profiles and settings in a single INI file:

| Platform | Path |
| --- | --- |
| Windows | `%LOCALAPPDATA%\omniclicker\Omni Clicker\config.ini` |
| Linux | `~/.config/omniclicker/Omni Clicker/config.ini` |

Delete the file while OmniClicker is closed to reset all settings.

## Troubleshooting

**Nothing is clicked**
- Make sure the target window is not running as administrator when OmniClicker is not.
- Some games ignore synthetic input. Try borderless/windowed mode.
- On Linux Wayland, check the backend shown in the Status panel. `/dev/uinput` may need the included udev rule and a re-login.

**The global hotkey does nothing**
- Another program may already own the key. Try `F6` or `Ctrl + F8`.
- On Windows, both apps must run at the same elevation level.
- The focused-window shortcut still works while the OmniClicker window is active.

**The overlay is missing**
- On Windows, exclusive fullscreen games can cover it. Use borderless fullscreen.
- On Wayland, the overlay needs Qt 6.8+ and a compositor with `zwlr_layer_shell_v1`.

**The app does not start on Windows**
- Extract the whole zip; do not run the EXE from inside the zip viewer.
- Install the Microsoft Visual C++ Redistributable if `windeployqt` did not copy it, or use the release zip.

## Project structure

```text
src/                    Application source
  backends/             Input backends (Windows SendInput, X11, uinput, evdev)
  hotkeys/              Global hotkey backends
  overlay/              Wayland layer-shell overlay
data/                   Icons, desktop entry, AppStream metadata
resources/              Windows icon, manifest, version resource
tests/                  Qt tests
scripts/                Windows and Linux build helpers
.github/workflows/      CI: Windows + Linux builds and releases
```

## Credits and license

OmniClicker is based on the original [omniclicker](https://github.com/limonyx/omniclicker) project by **limonyx**. This repository adds a native Windows backend, portable Windows packaging, and cross-platform build/CI support while keeping the original Linux backends.

Licensed under the **GNU General Public License v3.0 or later**. See [LICENSE](LICENSE).

If you find the project useful, consider supporting the original author: <https://ko-fi.com/limonyx>.
