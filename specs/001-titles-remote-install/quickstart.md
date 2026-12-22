# Quickstart: build and validate tman v1

## Prerequisites

- devkitARM, libctru, citro2d, citro3d, 3ds-curl, 3ds-mbedtls, 3ds-zlib, tex3ds, bannertool, makerom, CMake, Ninja. All are installed on the development machine.
- `DEVKITPRO` and `DEVKITARM` are set.
- Azahar for UI checks. A 3DS with custom firmware for the full check.
- A small homebrew CIA for tests, and an FTP client.

## Build

```bash
mise install   # once, installs just
just build
```

Without mise and just:

```bash
cmake --preset 3ds
cmake --build build
```

Expected: `build/tman.cia` and `build/tman.3dsx`, no warnings from tman code.

## Run

| Where | Command or action |
|-------|-------------------|
| Azahar | `flatpak run org.azahar_emu.Azahar build/tman.3dsx` |
| Console, without installing | Open the Homebrew Launcher network loader, then `3dslink build/tman.3dsx` |
| Console, installed | Install `build/tman.cia` with FBI |

Azahar may need Flatpak permission to read the project folder.

## Validation

E = try in the emulator first, C = console required.

| # | Check | Expected | Where |
|---|-------|----------|-------|
| 1 | Open the app | Titles tab, progress while loading, then the complete grid | E, C |
| 2 | Compare the grid and details with FBI | Same titles and values, without system modules that have no name and icon (SC-001) | C |
| 3 | Move with buttons, tap, drag | Selection and scrolling work; top screen follows | E, C |
| 4 | Press L, R, tap tabs | Tab changes | E, C |
| 5 | Open Remote Install | Servers start; IP, 5000 and 5021 shown | E, C |
| 6 | `python3 servefiles.py <ip> <cia>` from FBI | Prompt, installation, script ends by itself (SC-003) | C |
| 7 | Send the same CIA with FBI Sender | Same result | C |
| 8 | Send while on the Titles tab | Prompt appears over the grid | C |
| 9 | Connect to port 5000 and send nothing | UI stays responsive | E, C |
| 10 | Decline a request | Nothing installed, next request works | C |
| 11 | FTP upload and download of a large file, compare `sha256sum` | Identical (SC-005) | C |
| 12 | FTP rename, delete, create folder | Work on the SD card | C |
| 13 | Change tabs during an FTP transfer | Transfer continues | C |
| 14 | Send a CIA during an FTP transfer; start an FTP transfer during an installation | The second one is refused, the first one ends correctly | C |
| 15 | Press Stop, connect, press Start | Refused, then works | E, C |
| 16 | Turn Wi-Fi off and on | State text changes, servers return | C |
| 17 | SD files: nested folder, install CIA | Installed. File still on SD after Install, deleted after "Install and delete" | C |
| 18 | Scan a QR code with each camera | Prompt, installation; the buttons respond while scanning | E, C |
| 19 | Enter URL: one link, then several, one per line | Prompt, installation | E, C |
| 20 | Cancel an installation | Stops, app usable | C |
| 21 | Launch, delete, delete with ticket on the test title | Launch starts at once; deletion asks first and the grid updates. A system title offers only Launch | E, C |
| 22 | Repeat 3-21 with buttons only | All possible (SC-007) | C |
| 23 | Review both tabs | User approves the look (SC-008) | C |
| 24 | During an installation, press HOME and return, then close and open the lid | The installation continues; the console does not sleep | C |
| 25 | Insert a DS card, press X, open its menu | Icon and name are correct; only Launch | C |
| 26 | Install a title that uses a seed, then launch it | It starts | C |
| 27 | Launch a title during an FTP transfer | A warning; No keeps the transfer, Yes launches | E, C |

Protocol and controls: [network.md](./contracts/network.md), [ui.md](./contracts/ui.md).
