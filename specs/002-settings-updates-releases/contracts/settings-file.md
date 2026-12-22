# Contract: settings file

`/3ds/tman/settings.ini` on the SD card. UTF-8 text, one `key=value` per line.

```ini
remote_port=5000
ftp_port=5021
ftp_enabled=1
start_servers_with_app=0
check_updates_at_start=1
show_hidden_titles=0
title_order=name
```

- `0` is no, `1` is yes. `title_order` is `name`, `size` or `date`.
- Spaces around the key and the value are ignored. Lines without `=` are ignored.
- Unknown keys are ignored and are not kept when tman saves.
- The file does not exist until the user changes a setting.
- tman writes `/3ds/tman/settings.ini.new` and then renames it. If only this file exists, it is read.
