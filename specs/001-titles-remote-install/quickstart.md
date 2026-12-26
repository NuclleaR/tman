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

## Test in a separate emulator

Every change that is visible on the screen is checked this way before its task is ticked and before a release. A build that compiles is not a check. The emulator has its own profile and SD card in `build/emu` and runs on an invisible screen, so it does not touch your own Azahar or desktop.

Needed: the Azahar Flatpak, `kwin_wayland`, Xwayland, `dbus-run-session`, `xprop`, and `import` and `montage` from ImageMagick.

1. Copy the sources to a temporary folder. Never put scripted input into the project itself.

   ```bash
   mkdir -p /tmp/tman-test
   git ls-files -z | rsync -a --from0 --files-from=- ./ /tmp/tman-test/
   ```

   New files must be known to git (`git add -N <file>`).

2. In the copy, add `#include <iterator>` to `src/ui/input.cpp` and put this before `return input;` in `InputReader::read()`. The steps are the scenario to check. `wait` is in frames; Azahar can run at 30 or 60 frames per second.

   ```cpp
   struct Step { u32 key; float tap_x = 0; float tap_y = 0; int wait = 45; };
   static constexpr Step kSteps[] = {
       {KEY_R}, {KEY_R}, {KEY_L}, {0, 60, 14}, {0, 228, 14},
   };
   static int frame = 0;
   static int next_frame = 120;
   static std::size_t step = 0;
   input = {};
   if (++frame >= next_frame && step < std::size(kSteps)) {
       const Step& now = kSteps[step++];
       next_frame = frame + now.wait;
       input.pressed = now.key;
       input.repeated = now.key;
       if (now.tap_y > 0) {
           input.tap = Point{now.tap_x, now.tap_y};
       }
   }
   ```

3. Build only the 3DSX of the copy. The Flatpak cannot see `/tmp`, so the file goes to `build/emu`.

   ```bash
   cmake --preset 3ds -S /tmp/tman-test
   cmake --build /tmp/tman-test/build --target tman_3dsx
   mkdir -p build/emu/shots build/emu/data/azahar-emu/sdmc
   cp /tmp/tman-test/build/tman.3dsx build/emu/test.3dsx
   ```

   Put test files into `build/emu/data/azahar-emu/sdmc`, which is the SD card.

4. Save this as `build/emu/run.sh`. It takes a screenshot every 0.3 seconds, and stops only the emulator that it started.

   ```bash
   #!/bin/bash
   E=$PWD/build/emu
   flatpak run --instance-id-fd=3 --socket=x11 --nosocket=wayland --filesystem="$E" --env=QT_QPA_PLATFORM=xcb \
       --command=bash org.azahar_emu.Azahar -c "export XDG_DATA_HOME=$E/data XDG_CONFIG_HOME=$E/config \
       XDG_CACHE_HOME=$E/cache; exec azahar $E/test.3dsx" 3> "$E/instance" > "$E/azahar.log" 2>&1 &
   window=
   for _ in $(seq 40); do
       sleep 0.5
       for id in $(xprop -root _NET_CLIENT_LIST | grep -o '0x[0-9a-f]*'); do
           name=$(xprop -id "$id" WM_NAME)
           [[ $name == *"| tman"* && $name != *Secondary* ]] && window=$id
       done
       [ -n "$window" ] && break
   done
   for i in $(seq -w "${1:-40}"); do
       sleep 0.3
       import -window "$window" "$E/shots/$i.png"
   done
   flatpak kill "$(cat "$E/instance")"
   ```

5. Run it, then look at the pictures and at the files on the SD card.

   ```bash
   rm -f build/emu/shots/*.png
   dbus-run-session kwin_wayland --virtual --xwayland --no-lockscreen --width 1000 --height 900 \
       --socket tman-test --exit-with-session "bash build/emu/run.sh"
   montage -label '%f' build/emu/shots/*.png -tile 8x -geometry 270x build/emu/sheet.png
   ```

Check that the scenario reached its end before you call it passed. Azahar has another font than the console, no hidden files and a made-up free space, so the checks marked C still need the console.

## Validation

E = try in the emulator first, C = console required.

| # | Check | Expected | Where |
|---|-------|----------|-------|
| 1 | Open the app | Titles tab, progress while loading, then the complete grid | E, C |
| 2 | Compare the grid and details with FBI | Same titles and values, without the system titles that FR-006 leaves out (SC-001) | C |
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
