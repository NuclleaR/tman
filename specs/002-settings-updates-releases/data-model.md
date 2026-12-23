# Data model: Settings, updates and releases

## Settings

Saved in `/3ds/tman/settings.ini` ([contracts/settings-file.md](./contracts/settings-file.md)).

| Field | Values | Standard | Takes effect |
|-------|--------|----------|--------------|
| remote_port | 1-65535, not equal to ftp_port | 5000 | Next start of the servers |
| ftp_port | 1-65535, not equal to remote_port | 5021 | Next start of the servers |
| ftp_enabled | yes, no | yes | Next start of the servers |
| start_servers_with_app | yes, no | no | Next start of the app |
| check_updates_at_start | yes, no | yes | Next start of the app |
| show_hidden_titles | yes, no | no | On return to the Titles tab |
| title_order | name, size, date | name | On return to the Titles tab |

- A missing or bad value is replaced by its standard value. Other values stay.
- If both ports in the file are equal, both get their standard values.
- When saving fails, the old values stay in use and the app shows the reason.

## ServerConfig

The values that the running servers use: remote_port, ftp_port, ftp_enabled. Copied from Settings when the servers start.

- **Restart needed**: the servers run, and ServerConfig differs from Settings.
- With ftp_enabled off, the FTP server has the state `Disabled`. It does not count when the app decides whether the servers are stopped or failed.

## UpdateState

| State | Data |
|-------|------|
| not checked | - |
| checking | - |
| latest installed | - |
| available | version |
| failed | reason |

Transitions: `not checked` → `checking` → `latest installed`, `available` or `failed`. The check button starts `checking` again from every state except `checking`.

- The mark on the gear is visible only in `available`.
- A check at start without Wi-Fi stays `not checked`, and starts when Wi-Fi connects.
- "Nothing is published" counts as `latest installed`.

## Release

| Part | Value |
|------|-------|
| tag | `v<major>.<minor>.<patch>`, equal to the version in `CMakeLists.txt` |
| files | `tman.cia`, `tman.3dsx`, `tman-qr.png` |
| page | `https://github.com/NuclleaR/tman/releases/tag/<tag>` |

## Title (change to 001)

- New: `installed_at`, empty when it is not known. Read only when title_order is date, because it makes loading slower. Choosing date loads the list again.
- New: `hidden`, for the system titles that 001 leaves out. The list always reads them, and the grid shows them only when show_hidden_titles is on.

## Grid order

| title_order | Order |
|-------------|-------|
| name | As in 001: media, 3DS before DS, titles with a name first, then the name |
| size | Largest first, for all media together |
| date | Newest first, for all media together; titles without a date at the end |

Equal titles keep the order by name. The selection stays on the same title.
