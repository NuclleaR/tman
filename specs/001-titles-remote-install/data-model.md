# Data Model: tman v1

All data lives in memory. tman saves no settings or history.

## Title

| Field | Meaning | Source |
|-------|---------|--------|
| id | 64-bit title ID | AM, or DS header for cards |
| media | SD, NAND, game card | list being read |
| is_ds | DS title | title ID flag or card type |
| version, product_code, size | As in FBI | AM or DS header |
| name, description, publisher, region | Optional; missing for titles without metadata | SMDH or DS banner |
| icon | Optional texture, owned by the title | SMDH or DS banner |

- Without a name, the 16-digit title ID is shown.
- Without an icon, a placeholder is shown.
- Order: media (game card, SD, NAND), 3DS before DS, titles with a name first, then name without case.

## TitleList

States: `loading` → `ready` or `failed`.

- Refresh cancels a running load, clears the list and returns to `loading`.
- A finished install or deletion causes a refresh.
- Selection is kept by title ID and media. If that title is gone, the nearest position is selected.

## InstallRequest

| Field | Meaning |
|-------|---------|
| source | network, QR, typed, SD file |
| items | 1 to 128 links, or one CIA path |
| delete_file | SD file only: delete the CIA after a successful installation |

- Links are split by line. A link without `http://` or `https://` gets `http://`. One link has at most 1023 characters.
- A network payload of 128 × 1024 bytes or more is rejected.

States: `awaiting confirmation` → `accepted` or `declined`.

## Installation

| Field | Meaning |
|-------|---------|
| item index, item count | Current position |
| bytes done, bytes total | Progress of the current item |
| speed, remaining time | Updated each second |
| content | CIA, ticket, 3DSX/SMDH; found from the first bytes |
| state | See below |

States: `running` → `finished`, `failed` or `cancelled`. While `running`, it can wait for an answer: the New 3DS warning, or "Retry?" after an error.

- Only one installation runs at a time.
- An installation and an FTP file transfer never run at the same time.

## Server (one each for Remote Install and FTP)

| Field | Meaning |
|-------|---------|
| port | 5000 or 5021 |
| state | see below |
| error | Reason, when `failed` |

| From | Event | To |
|------|-------|----|
| off | Remote Install tab opened for the first time | waiting for Wi-Fi |
| waiting for Wi-Fi | Wi-Fi available, port opened | listening |
| waiting for Wi-Fi | Port cannot be opened | failed |
| listening | Wi-Fi lost | waiting for Wi-Fi |
| any | Stop pressed | stopped |
| stopped, failed | Start pressed | waiting for Wi-Fi |
| any | App exit | off |

The button acts on both servers. It shows Start when both are `stopped` or `failed`, otherwise Stop.

Top screen text:

| Condition | Text |
|-----------|------|
| Both listening | Ready to receive |
| Waiting for Wi-Fi | No Wi-Fi connection |
| Stopped | Servers stopped |
| One failed | Name and reason next to that server |
| Both failed | Servers failed, with the reason next to each server |

## SdEntry

| Field | Meaning |
|-------|---------|
| name, path | On the SD card |
| kind | folder or CIA |
| cia | Title ID, version, region, size and metadata; read when the entry is selected |

Other files are not listed.
