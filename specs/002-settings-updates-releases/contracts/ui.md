# Contract: UI

Changes to [the UI contract of 001](../../001-titles-remote-install/contracts/ui.md). The style stays.

## Bottom screen (320x240)

| Part | Position |
|------|----------|
| Toolbar | Top 28 px: the two tabs, then a gear of 32 px at the right end. A dot in the accent colour on the gear means that an update is available |
| Content | 192 px |
| Hint bar | Bottom 20 px, on every screen, also under dialogs |

## Hints

| Screen | Text |
|--------|------|
| Titles | A: Actions, X: Refresh, SELECT: Settings, START: Exit |
| Titles while loading | SELECT: Settings, START: Exit |
| Remote Install | A: Select, SELECT: Settings, START: Exit |
| SD files | A: Open or A: Install, B: Back |
| QR | X: Switch camera, B: Close |
| Installation | B: Cancel |
| Settings | A: Change or A: Open, B: Back |
| About | B: Back |
| Dialog | A: Select, B: Cancel; for a message only A: OK |

L and R are already shown in the toolbar.

## Settings

Rows in this order. The top screen shows the name of the selected row and one or two sentences about it.

| Row | Value | A or tap |
|-----|-------|----------|
| Remote Install port | Number | Number pad |
| FTP | On, Off | Changes it |
| FTP port | Number | Number pad |
| Start servers with the app | On, Off | Changes it |
| Show hidden titles | On, Off | Changes it |
| Sort titles by | Name, Size, Date | Choice dialog |
| Check for updates at start | On, Off | Changes it |
| Check for updates | State of the check, or the new version | Checks, or offers the update when one is available |
| About | - | Opens the page |

The bar with "Settings" at the top of the bottom screen works as B by touch, like the path in the SD browser.

## Remote Install tab

- The fourth button is "Start servers", "Stop servers", or "Restart servers" when changed settings wait.
- With FTP turned off, the FTP row on the top screen shows "Off" instead of the port.

## Dialogs

| Event | Text | Options |
|-------|------|---------|
| Server setting changed while the servers run | "Restart the servers with the button in the Remote Install tab to use the new settings." | OK |
| Restart during an FTP transfer | "An FTP transfer is running. Restarting the servers will stop it. Restart anyway?" | Yes, No |
| Not a port | "Enter a number from 1 to 65535." | OK |
| Same port twice | "Remote Install and FTP cannot use the same port." | OK |
| Settings not saved | The reason | OK |
| Update a CIA | "Update tman from <old> to <new>? The old version is removed first, so do not close tman if the update fails. Try again instead." | Yes, No |
| Update a 3DSX | "Update tman from <old> to <new>?" | Yes, No |
| Update succeeded | "tman <new> is installed. Close tman and open it again to use it." | OK |
| 3DSX not on the SD card | "This copy of tman was not started from the SD card, so it cannot be updated." | OK |
| Update during an FTP transfer | As for other installations in 001 | OK |

The message about the restart appears once for each visit to the settings, when the user leaves them.

## About

Version, build time, `github.com/NuclleaR/tman`, GPL-3.0, then FBI (Steveice10, MIT), ftpd (Michael Theall, GPL-3.0) and quirc (Daniel Beer, ISC). The texts must match `THIRD_PARTY.md`.
