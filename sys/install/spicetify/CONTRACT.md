# CONTRACT: sys/install/spicetify/

## Job
install and uninstall for spicetify: Spotify's debugging flag in
spicetify's launch flags and in `spotify.desktop`.

## Owns
- `sys/install/spicetify/`

## Publishes (declared in `sys/install/install_internal.h`)
- Reads: `spicetify -n config <key>` (`exec_read`; NOT `-q`, which prints
  nothing; the value and a newline; HUEWIRE_RECORD: `""`). Writes: one
  `spicetify -q -n config -- <key> <value>...` (the `--` first, or a value
  starting with `--` is dropped with exit 0; empty: `""`), then read back:
  not stored: an `err` line `spicetify: <key> didn't take`.
  (docs/research/spicetify-flags.md)
- `install_spicetify`: the flags read, `--remote-debugging-port=9223`
  added (`|` list) and written back; the old flags,
  `current_theme` and `color_scheme` recorded first (a record entry with
  no file). `<data>/applications/spotify.desktop`: yours gets the flag;
  none: a copy of the first in XDG_DATA_DIRS with it (none there:
  `add <flag> to <path> yourself`).
- `install_undo_spicetify`: the flag out of the launch flags (what
  spicetify has now, else what it had), the old theme and scheme back in
  one write as above; the desktop file as `install_undo_file`.
- One tool failing doesn't stop the other part; the first error returns.

## Uses
- `sys/install/files/`, `sys/install/settings/` (`install_edit_*`),
  `core/settings/`, `sys/record/`, `sys/exec/` (through `install_exec`)

## Behaviours
- Tested through `sys/install/` (tests/sys/install/): B1-B6 there; B5's
  fake `spicetify` drops a `--value` not after `--` and prints nothing
  under `-q`, as the real one does.

## Done when
- `ctest --test-dir build -R '^sys/install/'` and `make check` pass
