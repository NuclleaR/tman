# Quickstart: validate the SD file manager

Build and install as in [the quickstart of 001](../001-titles-remote-install/quickstart.md). E is the emulator, C the console. [Test in a separate emulator](../001-titles-remote-install/quickstart.md#test-in-a-separate-emulator) describes the checks with screenshots.

**Protect real data**: On the console, use only a folder `test` that was made for this. For protected folders, read the warning and answer Cancel.

In the emulator the SD card is a folder on the PC. For each check that changes files, compare the names and checksums of the whole folder before and after. Only the expected changes may appear.

## Checks

| # | Check | Expected | Where |
|---|-------|----------|-------|
| 1 | Change tabs with L, R and touch | Titles, Files, Remote Install, in this order; no "SD files" button | E, C |
| 2 | Open nested folders, go back, change tabs and return | All files are listed; folder and selection stay (SC-001) | E, C |
| 3 | Install a CIA, with and without deleting it | As before in "SD files" (SC-007) | E, C |
| 4 | New folder, Rename; names that are empty, exist, differ only in case, or have `?` | Done, or refused with a reason | E, C |
| 5 | Copy a folder with subfolders, an empty folder and an empty file | Same names and checksums (SC-002) | E, C |
| 6 | Move a file and a folder | At the new place, not at the old one | E, C |
| 7 | Paste where equal files and folders exist; try every answer | As answered; nothing else changes | E |
| 8 | Copy into the same folder; move into the same folder; paste a folder into itself | Duplicate and Skip are offered; refused; refused | E, C |
| 9 | Have files `x`, `x.old` and `x.tman-old`, override `x` | The other two stay | E |
| 10 | Cancel a copy, a replacement and a deletion | No incomplete file, no lost file (SC-003) | E, C |
| 11 | Copy more than the free space | Refused before copying | E, C |
| 12 | Delete a file and a folder; answer Cancel first | Nothing is deleted before the answer (SC-004) | E, C |
| 13 | Delete, Move, Rename for each protected name, a file inside, and other upper and lower case | The right warning (SC-004) | E, C |
| 14 | Mark several items, copy, move and delete them | Applies to all of them | E, C |
| 15 | Install a game, an update and DLC together | One confirmation (SC-005) | E, C |
| 16 | The same with a damaged CIA in the middle and "Install and delete" | Continue, Retry, Cancel; the damaged file stays | E |
| 17 | Hidden files with the setting off and on | Hidden, shown | C |
| 18 | Start an operation during an FTP transfer, and the reverse | The second one is refused | E, C |
| 19 | HOME and the lid during a long copy | It continues, the copy is correct | C |
| 20 | A folder with 1000 files: scroll, mark all, copy, delete | The buttons respond (SC-006) | E, C |
| 21 | Use everything with buttons only in both layouts, and with the stylus only with the files at the bottom | Possible, except text entry | E, C |
| 22 | Repeat checks 2, 5, 6, 12 and 14 in all four combinations of layout and view | The same results (SC-008) | E, C |
| 23 | Press ZL and ZR with marks and waiting items, then restart the app | Everything stays; the view is saved | E, C |
| 24 | Grid with CIA files | Their icons appear; the buttons respond meanwhile | E, C |

Dialogs and buttons: [contracts/ui.md](./contracts/ui.md).
