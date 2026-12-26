# tman

A title manager for the Nintendo 3DS with custom firmware. It shows the installed titles, and installs CIA files from a PC, a link, a QR code or the SD card. It is a modern successor of [FBI](https://github.com/Steveice10/FBI), with code migrated from it.

## Functions

- **Titles**: a grid of all installed titles with their details. Launch or delete a title, a game also together with its update and DLC. System titles cannot be deleted.
- **Remote Install**: receives links from a PC, like FBI. FBI's `servefiles.py` and FBI Sender work with it.
- **QR code** and **Enter URL**: install from one or more links.
- **Files**: a file manager for the SD card. Copy, move, rename and delete files and folders, also several at once, and create folders. Install one or more CIA files, with or without deleting them.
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

The bar at the bottom shows the buttons that work now. Everything also works by touch, except choosing a file while the files are on the top screen.

L and R change the tab. The servers start when you open the Remote Install tab for the first time. The top screen then shows the address of the console and the ports.

| Service | Standard port |
|---------|---------------|
| Remote Install | 5000 |
| FTP | 5021 |

An installation or a change of files on the console cannot run at the same time as an FTP transfer.

If wireless communication is off, tman turns it on at start and off again when it closes. This works on the New 3DS and New 2DS models. On the older ones, use the switch on the console.

### Files

| Button | Action |
|--------|--------|
| A | Open the folder, or go to the actions of the file |
| X | Go to the actions |
| Y | Mark or unmark. The actions then apply to all marked items |
| B | Clear the marks, or go to the parent folder |
| ZL, ZR | List, grid with icons |

To copy or move, choose Copy or Move, open the other folder and choose Paste. If something with the same name exists there, tman asks: Duplicate keeps both, and the new one is named `photo_(copy).jpg`; Override replaces a file, or Merge joins two folders; Skip leaves the item out. Copy and Paste in the same folder also makes a duplicate.

The files can be on the top or on the bottom screen (Settings, Files layout). On the bottom screen the stylus works too: tap the icon of a row, or hold a cell of the grid, to mark it.

> [!WARNING]
> The console, the custom firmware and homebrew apps need some files. tman shows what you can lose before it deletes, moves or renames `Nintendo 3DS`, `luma`, `boot.firm`, `3ds`, `boot.3dsx`, `gm9` or something in them. Deleted files cannot be restored.

### Settings

Press SELECT or tap the gear.

| Setting | Meaning |
|---------|---------|
| Remote Install port, FTP port | Used after the next start of the servers. Press "Restart servers" in the Remote Install tab to use them at once |
| FTP | Turns the FTP server on or off, also after the next start of the servers |
| Start servers with the app | Otherwise they start with the Remote Install tab |
| Show hidden titles | Also shows parts of the system without a name or an icon |
| Sort titles by | Name, size or date of installation. The date makes loading slower |
| Show hidden files | Also shows files and folders that are hidden on the SD card |
| Files layout | The files on the top or on the bottom screen |
| Files view | List or grid with icons |
| Check for updates at start | A dot on the gear shows that there is a newer version |
| Check for updates | Checks now, and installs a newer version after you agree |

The settings are in `/3ds/tman/settings.ini` on the SD card.

### Updates

tman asks GitHub for the newest release. It sends nothing about you or your console. It installs an update only after you agree. Then close tman and open it again.

If an update of the CIA fails, do not close tman. Try again instead.

## Build

You need [devkitPro](https://devkitpro.org/wiki/Getting_Started) with `3ds-dev`, `3ds-curl`, `3ds-mbedtls` and `3ds-zlib`, and also CMake, Ninja, [makerom](https://github.com/3DSGuy/Project_CTR) and bannertool. `tools/build-cia-tools.sh <folder>` builds the last two. Use its makerom: an unchanged makerom 0.19.0 writes a wrong title version, and the console can then refuse the CIA as an update.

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

Check each visible change with screenshots in a [separate emulator](specs/001-titles-remote-install/quickstart.md#test-in-a-separate-emulator) before you publish it.

## Publish a version

1. Change `VERSION` in `CMakeLists.txt` and push it to `main`.
2. Push the tag `v<version>` on that commit, for example `v0.2.0`.

GitHub Actions then builds both packages and publishes them as a release with a QR code. It stops when the tag is not on `main` or is not equal to the version.

## Credits and licence

tman contains code from [FBI](https://github.com/Steveice10/FBI) by Steveice10, [ftpd](https://github.com/mtheall/ftpd) by Michael Theall and [quirc](https://github.com/dlbeer/quirc) by Daniel Beer. All projects and their licences are in [THIRD_PARTY.md](THIRD_PARTY.md).

tman is free software under the [GNU General Public License, version 3](LICENSE).
