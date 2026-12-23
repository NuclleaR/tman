# Quickstart: validate settings, updates and releases

Build and install as in [the quickstart of 001](../001-titles-remote-install/quickstart.md). E is the emulator, C the console, G is GitHub.

## Before the implementation

| # | Check | Expected | Where |
|---|-------|----------|-------|
| 0 | Connect to tman by FTP and look at the dates of the `.tmd` files in `Nintendo 3DS/<id0>/<id1>/title/00040000/<title>/content/` for a title installed recently and an old one | Real, different dates (research R9). Passed on 2026-12-22 | C |

## Checks

| # | Check | Expected | Where |
|---|-------|----------|-------|
| 1 | SELECT, then the gear, on both tabs; close with B and by touch | Settings open and the same tab returns | E, C |
| 2 | Change every setting, close and open the app | All values are kept (SC-002) | E, C |
| 3 | Enter 0, 70000, and the port of the other server | Refused with a reason | E |
| 4 | Damage a line of the settings file, then delete the file | Standard values, no crash | E |
| 5 | Change both ports while the servers run, leave the settings | Message; old ports still work; "Restart servers" is shown | E, C |
| 6 | Press "Restart servers", connect to the new ports | FTP and Remote Install work on them | E, C |
| 7 | Restart during an FTP transfer | Warning; No keeps the transfer, Yes restarts | E, C |
| 8 | Turn FTP off, restart the servers | Remote Install works, the FTP port is closed, the top screen says Off | E, C |
| 9 | Turn on the start with the app, open the app, stay on Titles | A PC tool can send a link | E, C |
| 10 | Compare the hint bar with the buttons on every screen and dialog | Each listed button does what it says (SC-007) | E, C |
| 11 | Scroll the grid, the SD browser and the settings to the end | The bar covers nothing | E, C |
| 12 | Show hidden titles; open the menu of one | Modules appear; a message says that a module cannot be launched or deleted | E, C |
| 13 | Order by size and by date | Order as in data-model.md; the selection stays | E, C |
| 14 | Push a tag on another branch, and a tag with a wrong version | The run fails with the reason, no release (SC-004) | G |
| 15 | Push the right tag | Release with the CIA, 3DSX, QR code and notes | G |
| 16 | Scan the QR code of the release | That version installs | C |
| 17 | Open an older version with a newer release published | The gear gets a mark, no dialog | C |
| 18 | Check for updates with the newest version, and without Wi-Fi | "Latest" and a reason | E, C |
| 19 | Update the CIA, open tman again | The header shows the new version, settings are kept (SC-005) | C |
| 20 | Update the 3DSX; repeat and cut the connection during the download | New version; the old file still starts (SC-006) | E, C |
| 21 | Turn off the check at start | No request to GitHub at start | E |
| 22 | Open "About" | Same authors and licences as `THIRD_PARTY.md` | E |

Check 14 needs test tags, and checks 15 to 19 need a published release. Each push needs the user's approval.
