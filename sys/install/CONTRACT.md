# CONTRACT: sys/install/

## Job
`huewire install`: each configured app's config made to read huewire's
files, once, recorded; `uninstall`: every recorded app put back.

## Owns
- `sys/install/`; its folders `files/`, `settings/` and `spicetify/` have
  contracts of their own (the shared helpers; yazi, claude, hermes, kde;
  spicetify)

## Publishes (`sys/install/install.h`)
- `t_err install_run(t_apply_log *log)`: `config_load`; then each name in
  `cfg.target`, in order, as the table below. One app failing doesn't stop
  the rest (gcs bug 6); returns the first error. Lines go to `log->out` as
  `<app>: <what>`: `added <line> to <path>`, `set <key> in <path>`,
  `already installed`, `add <what> to <path> yourself`.
- `t_err uninstall_run(t_apply_log *log)`: every app with a record (on in
  the config or not, gcs bug 8), each entry: the file still has the
  digest install left: its original bytes back (`existed no`: deleted);
  else only huewire's lines or values taken out, and `<app>: <path>
  changed since install: took out huewire's lines only`. Then the app's
  generated files (B6), then `record_drop`.

## The apps (a table in install.c: FLOW-4)
| app | install |
|---|---|
| tmux | includes: `<config>/tmux/tmux.conf` if it exists, else `~/.tmux.conf` if it exists, else the first (made); path `<config>/tmux/huewire.conf` |
| ghostty | includes: `<config>/ghostty/config` (`config.ghostty` when only it exists); `<config>/ghostty/huewire.conf` |
| mako, fuzzel | includes: `<config>/mako/config`, `<config>/fuzzel/fuzzel.ini`; `mako/huewire`, `fuzzel/huewire.ini` |
| yazi | settings: `<config>/yazi/theme.toml` `[flavor]` `dark`, `light` = the saved choice's flavor names (a pair: `huewire-dark`, `huewire-light`; else `huewire`); old values recorded |
| claude | settings: each existing account's `settings.json` `"theme"` = `custom:huewire`, old value recorded; no file or key: `add "theme": "custom:huewire" ... yourself` |
| nvim | nothing changed: `add colorscheme huewire to init.lua yourself` |
| hermes | each skin file kept as it is (`record_keep`); sync then rewrites it |
| spicetify | `spicetify -q config spotify_launch_flags` read, the flag `--remote-debugging-port=9223` added (settings_flag_list), written back; old value, `current_theme`, `color_scheme` recorded. `<data>/applications/spotify.desktop`: yours gets the flag; none: a copy of the first in XDG_DATA_DIRS with it |
| kde | nothing at install (apply saves `kde-previous-*`); uninstall first `plasma-apply-colorscheme` and `plasma-apply-desktoptheme` with them |

## Uses
- `core/includes/`, `core/settings/`, `core/sha256/`, `core/text/`;
  `sys/record/`, `sys/files/`, `sys/paths/`, `sys/exec/`, `sys/config/`,
  `sys/state/`, `sys/apply/` (t_apply_log, target names)

## Behaviours (QA tests each one, in a session with HUEWIRE_RECORD)
- **B1** Before an app's first change, its files are recorded (bytes,
  existed); a second install keeps that first record (never overwrites).
- **B2** install twice = once: the second prints `already installed` per
  app, every file's bytes unchanged.
- **B3** install then uninstall = before, byte for byte, every app: files
  that didn't exist are gone again; no final newline, CRLF kept.
- **B4** edit a file after install, then uninstall: the edit stays, only
  huewire's line/value goes. uninstall twice = once, no record: ERR_OK.
- **B5** Outside tools only through sys/exec (spicetify, plasma-apply-*);
  a missing tool: an `err` line, the other apps still done.
- **B6** uninstall deletes what sys/apply writes for the app (single and
  pair names; kde both slots) and then-empty folders named `huewire*`.

## Done when
- `ctest --test-dir build -R '^sys/install/'` and `make check` pass
