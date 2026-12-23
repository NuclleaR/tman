# tman

A title manager for the Nintendo 3DS with custom firmware. It shows the installed titles, and installs CIA files from a PC, a link, a QR code or the SD card. It is a modern successor of [FBI](https://github.com/Steveice10/FBI), with code migrated from it.

## Functions

- **Titles**: a grid of all installed titles with their details. Launch or delete a title, a game also together with its update and DLC. System titles cannot be deleted.
- **Remote Install**: receives links from a PC, like FBI. FBI's `servefiles.py` and FBI Sender work with it.
- **QR code** and **Enter URL**: install from one or more links.
- **SD files**: find a CIA on the SD card and install it, with or without deleting the file.
- **FTP**: access to the SD card from a PC.
- **Settings**: ports, FTP, the grid, and updates of tman itself.

> [!WARNING]
> The FTP server has no user name and no password. While it runs, everyone in the same network can read, change and delete the files on the SD card. Use it only in a network that you trust, or turn FTP off in the settings.

## Installation

The [Releases page](https://github.com/NuclleaR/tman/releases) has the files of each version.

- **CIA**: for the first installation, scan the QR code of the release with the title manager that you have, for example FBI (Remote Install, then Scan QR Code). Or copy `tman.cia` to the SD card and install it from there.
- **3DSX**: copy `tman.3dsx` to the `3ds` folder of the SD card and start it with the Homebrew Launcher. This needs no other title manager.

Later versions install from tman itself: Settings, then Check for updates.

## Use

The bar at the bottom shows the buttons that work now. Everything also works by touch.

L and R change the tab. The servers start when you open the Remote Install tab for the first time. The top screen then shows the address of the console and the ports.

| Service | Standard port |
|---------|---------------|
| Remote Install | 5000 |
| FTP | 5021 |

An installation and an FTP transfer cannot run at the same time.

If wireless communication is off, tman turns it on at start and off again when it closes. This works on the New 3DS and New 2DS models. On the older ones, use the switch on the console.

### Settings

Press SELECT or tap the gear.

| Setting | Meaning |
|---------|---------|
| Remote Install port, FTP port | Used after the next start of the servers. Press "Restart servers" in the Remote Install tab to use them at once |
| FTP | Turns the FTP server on or off, also after the next start of the servers |
| Start servers with the app | Otherwise they start with the Remote Install tab |
| Show hidden titles | Also shows parts of the system without a name or an icon |
| Sort titles by | Name, size or date of installation. The date makes loading slower |
| Check for updates at start | A dot on the gear shows that there is a newer version |
| Check for updates | Checks now, and installs a newer version after you agree |

The settings are in `/3ds/tman/settings.ini` on the SD card.

### Updates

tman asks GitHub for the newest release. It sends nothing about you or your console. It installs an update only after you agree. Then close tman and open it again.

If an update of the CIA fails, do not close tman. Try again instead.

## Build

You need [devkitPro](https://devkitpro.org/wiki/Getting_Started) with `3ds-dev`, `3ds-curl`, `3ds-mbedtls` and `3ds-zlib`, and also CMake, Ninja, [makerom](https://github.com/3DSGuy/Project_CTR) and bannertool. `tools/build-cia-tools.sh <folder>` builds the last two.

```bash
mise install   # once, installs just
just build
```

Without mise and just:

```bash
cmake --preset 3ds
cmake --build build
```

The results are `build/tman.cia` and `build/tman.3dsx`.

## Publish a version

1. Change `VERSION` in `CMakeLists.txt` and push it to `main`.
2. Push the tag `v<version>` on that commit, for example `v0.2.0`.

GitHub Actions then builds both packages and publishes them as a release with a QR code. It stops when the tag is not on `main` or is not equal to the version.

## Credits and licence

tman contains code from [FBI](https://github.com/Steveice10/FBI) by Steveice10, [ftpd](https://github.com/mtheall/ftpd) by Michael Theall and [quirc](https://github.com/dlbeer/quirc) by Daniel Beer. All projects and their licences are in [THIRD_PARTY.md](THIRD_PARTY.md).

tman is free software under the [GNU General Public License, version 3](LICENSE).
