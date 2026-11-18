# Research: why spicetify's `spotify_launch_flags` stays empty, and the fix

> Run with the real `spicetify` 2.46.7 (`/usr/bin/spicetify`, Arch `spicetify-cli`), 2026-11-18,
> only in `mktemp -d` folders used as HOME and XDG_CONFIG_HOME (each a fresh config). Never the real
> `~/.config`, never `apply`, `backup` or `refresh`, nothing under `/opt/spotify`. The Go source is
> not on this machine (`/usr/src/debug/spicetify-cli/...` is an empty folder), so what follows is
> `spicetify config --help` plus what I ran; (run) marks the latter.

RESULT    cause found, fix known; code unchanged (the fix is in `sys/install/spicetify`, a later task)
KEY FACTS
- CAUSE: a value that starts with `--` is NOT taken as the value. `spicetify -q config
  spotify_launch_flags --remote-debugging-port=9223` exits 0, prints nothing and changes nothing
  (run). The word is read as one of spicetify's own flags and dropped. That is why gcs's and
  huewire's calls left `spotify_launch_flags =` empty, and why huewire still printed `set
  spotify_launch_flags` (it trusts the exit code, which is 0).
- THE FORM: put `--` before the value. `spicetify config --help` says so: `To set flags from the CLI,
  place "--" before the value. Example: spicetify config spotify_launch_flags -- "--flag-1|--flag-2"`.
  (run) `config spotify_launch_flags -- --remote-debugging-port=9223` stores
  `spotify_launch_flags   = --remote-debugging-port=9223`.
- `--` can sit anywhere before the `--value`, and one `--` serves every pair after it (run, all stored
  right): `config -- spotify_launch_flags --remote-debugging-port=9223 current_theme huewire
  color_scheme huewire`; also `config current_theme a -- spotify_launch_flags --x`; also `config
  spotify_launch_flags -- --x current_theme b`. A later `key --value` pair with no `--` before it
  is dropped silently (run, rc 0).
- LIST: several flags are ONE value separated by `|` (help: `Separate each flag with "|"`). (run)
  `-- "--a|--remote-debugging-port=9223"` is stored byte for byte. Quote it: `|` is the shell's.
  huewire's `settings_flag_list` already uses `|` (`core/settings/settings_flags.c`), so it is right.
- `=` does not work: `config spotify_launch_flags="--x"` exits 1 and changes nothing (run).
- No quoting in the file: a value with a space is stored as typed (`--a --b`, run); don't add
  quotes. An empty value is stored by `-- ""` (run: `spotify_launch_flags   = `), which is how an
  uninstall puts back "was empty" (`config spotify_launch_flags -- ""`, rc 0).
- READ-BACK: `spicetify config <key>` with no value prints the value alone and a newline on stdout
  (run: `--a|--remote-debugging-port=9223\n`, `huewire\n`; empty: just `\n`). It exits 0, has
  no colour, writes nothing. With `-q` it prints NOTHING, set or not (run: 0 bytes for a set
  `spotify_launch_flags` and a set `current_theme`). `-n` does not silence it, so
  `spicetify -n config <key>` also works. This is a second bug: huewire's `cfg_read` calls
  `spicetify -q config <key>`, so every old value it records is "" (g-12-check.md: "reads nothing"
  was put down to HUEWIRE_RECORD but it is `-q`), and a non-empty old flag, theme or scheme is
  never saved or put back by uninstall.
- A WRITE prints (stdout, colour codes, even through a pipe) `success Config changed: <key> =
  <value>` and `info Run "spicetify apply" to apply new config`; a bad key `warning Config "nokey"
  unchanged: Not a valid field.` with exit 1 (run). `-q` silences the write messages only. A dropped
  `--value` still gives rc 0, so the exit code alone says nothing about it.
- FIRST RUN on a machine with no `config-xpui.ini`: any call, even a read, generates it and prints
  on stdout `error Could not detect "prefs" file location` and `success Default config-xpui.ini
  generated`, then (run) the next read is clean. A read that runs first on a fresh config returns
  those lines, not a value. Not the human's case (their file exists), but huewire's read must not
  record them as an old value.
- Not run (forbidden): what `apply` does with the flags. By the help text they are the command-line
  flags used when launching or restarting Spotify. The `Exec=spotify --remote-debugging-port=9223`
  in the user's `spotify.desktop` covers a launch from the menu; this value covers `spicetify apply`'s
  restart, which is the case the human hit.

THE COMMAND (what the install must run; `-q` kept on writes, dropped on reads)
```
read   spicetify config spotify_launch_flags            # stdout: the value, "\n"; "" when empty
write  spicetify -q config -- spotify_launch_flags "--remote-debugging-port=9223"
       # more flags: one value "--a|--remote-debugging-port=9223"
undo   spicetify -q config -- spotify_launch_flags "<old value, or empty>"
       # the same call puts back theme and scheme: add `current_theme <old> color_scheme <old>`
all    spicetify -q config -- spotify_launch_flags "<new>" current_theme "<old>" color_scheme "<old>"
```
The first `--` ends spicetify's own option parsing, so every following word is a key or a value
(run, 3 pairs). Always writing `--` after `config` costs nothing for values that don't start with
`--` (run: `current_theme y`, `color_scheme ""`).

DETECTING THAT IT TOOK
1. After the write, read the key back (no `-q`) and compare its first line, byte for byte, with the
   value written. Equal: say `set spotify_launch_flags`. Different or empty: fail with
   `spicetify: spotify_launch_flags did not take (wanted <v>, found <w>)` and a non-zero code; do
   not trust the exit code of the write (rc 0 when the value was dropped).
2. A read whose first line starts with ESC (`\033`) or holds ` error ` is spicetify's first-run
   message, not a value: run the read once more (the config exists now), and if it is still not a
   value, fail rather than record it.
3. Do not read `config-xpui.ini` by hand for this: the `.ini` key is padded (`spotify_launch_flags
   = v`) and sections move; the CLI read is the supported way (and real-desktop-reads: the CLI
   READ with no value is safe, a CLI call with extra words is a WRITE: `config current_theme
   color_scheme spotify_launch_flags` set `current_theme = color_scheme`, the 2026-11-18 slip).

WHAT TO CHANGE (for the task that does it; none of it is in this file's OWN)
- `sys/install/spicetify/install_spicetify.c`: `cfg_read` drops `-q` (`spicetify config <key>`);
  `cfg_write` puts `--` at `argv[3]` (key/value pairs move up one); after `cfg_write` of the flags
  read them back and compare (point 1). `flags_undo` writes with the same `--` form.
- `sys/install/spicetify/CONTRACT.md` and `sys/install/CONTRACT.md` row spicetify: the read is
  `spicetify config <key>` and the write `spicetify -q config -- <key> <value> ...`; the verify step.
- `tests/sys/install/B1_settings_record_before_change.c` lines 86-90 assert the recorded command
  lines `spicetify -q config spotify_launch_flags\n` and `... --remote-debugging-port=9223\n`: they
  become `spicetify config spotify_launch_flags\n` and `spicetify -q config -- spotify_launch_flags
  --remote-debugging-port=9223\n`. A test with a stub `spicetify` that ignores a `--value` with no
  `--` (rc 0, no change) would have caught this: the stub should drop it, as the real one does.
- The human's desktop: `config-xpui.ini` still has `spotify_launch_flags =`. After the fix, `huewire
  install` sets it (old value empty, so uninstall puts back empty). By hand, once: `spicetify -q
  config -- spotify_launch_flags "--remote-debugging-port=9223"`, then `spicetify config
  spotify_launch_flags` should print the flag. `spicetify apply` is still the human's step.

UNSURE
- No Go source here: the reason `--x` is dropped (spicetify's arg loop treating `--`-words as its
  own flags) is inferred from the behaviour and the help text, not read.
- `apply` restart with the flags: not run (forbidden); taken from the help text.
- Only 2.46.7 was run; the `--` rule is in its help text, so it is documented behaviour, not an accident.
