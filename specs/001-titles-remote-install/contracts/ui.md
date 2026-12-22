# Contract: UI

Feature 002 changes the toolbar, the height of the content, the Remote Install tab and SELECT: see [its UI contract](../../002-settings-updates-releases/contracts/ui.md).

## Style

Dark theme, chosen by the user. Values are the starting point; the user approves the final look on a console (SC-008).

| Role | Colour |
|------|--------|
| Background | `#16181D` |
| Surface (toolbar, buttons, cards) | `#22252C` |
| Pressed surface | `#2D313A` |
| Text | `#ECEEF2` |
| Secondary text | `#959CA8` |
| Accent (active tab, selection, progress) | `#5B9DFF` |
| Error | `#FF6B6B` |
| Success | `#5FD08A` |

- One accent colour. No gradients or textures.
- Rounded corners: 6 px on buttons and cards.
- Short transitions only for tab change, selection and dialogs. Input is never blocked by a transition.

## Bottom screen (320x240)

```text
┌──────────────────────────────────┐
│ L   Titles  │  Remote Install  R │  toolbar, 28 px
├──────────────────────────────────┤
│                                  │
│             content              │  212 px
└──────────────────────────────────┘
```

- **Titles**: 5 columns, 48x48 icons, 60 px cells, vertical scrolling, thin scroll indicator. While titles load: a progress bar and "120 of 300" instead of the grid, and only the header on the top screen.
- **SD files**: a bar with the path instead of the toolbar, then a list of folders and CIA files, 34 px rows.
- **Remote Install**: buttons "SD files", "Scan QR code", "Enter URL", and "Stop servers" / "Start servers".

## Top screen (400x240)

- Header on every screen: `tman`, version and build time (`0.1.0 · Dec 22 18:45`), Wi-Fi state, battery percentage and a battery icon filled by it.
- **Titles**: icon, name, description, publisher; then title ID, media type, version, product code, region, size.
- **Remote Install**: server state, IP, `Remote Install 5000`, `FTP 5021`.
- **SD files**: information about the selected CIA.
- **QR**: camera picture.
- **Installation**: name or link of the current item.

## Buttons

| Button | Titles | Remote Install | SD files | QR | Dialog | Installation |
|--------|--------|----------------|----------|----|--------|--------------|
| D-Pad, Circle Pad | Move | Move | Move | - | Move | - |
| A | Title actions | Press | Open folder / install CIA | - | Confirm | - |
| B | - | - | Parent folder, then close | Close | Cancel | Cancel installation |
| X | Refresh | - | - | Switch camera | - | - |
| L / R | Left / right tab | Left / right tab | - | - | - | - |
| START | Exit | Exit | - | - | - | - |

## Touch

- Tap a tab, button, list row or dialog option: the same as A on it.
- A tap outside a dialog is the same as B. A touch that began before the dialog appeared does nothing in it.
- Titles: the first tap selects, a tap on the selected title opens its actions, a drag scrolls.
- SD files: a tap on the path bar is the same as B.
- QR: on-screen buttons for "Switch camera" and "Close".

## Widgets

Toolbar, IconGrid, List, Button, Dialog, ProgressView, StatusHeader, InfoRows. Text entry uses the system keyboard, as in FBI.

## Dialogs

| Event | Options |
|-------|---------|
| Title actions | Launch, Delete, Delete with ticket, Cancel (only Launch and Cancel for a game card or a system title) |
| Confirm deletion, installation from links | Yes, No |
| Launch while an FTP transfer runs | Yes, No |
| Confirm installation from the SD card | Install, Install and delete, Cancel |
| New 3DS title on an older model | Yes, No |
| Installation item failed | Error text, then Retry: Yes, No |
| Success, error | OK |

A dialog caused by a network request appears over the current tab. It waits if another dialog, the QR screen, the SD browser or an installation is open.
