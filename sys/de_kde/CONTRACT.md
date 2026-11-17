# CONTRACT: sys/de_kde/

## Job
The Plasma side of the kde target: reads Plasma's active scheme and
style, Breeze's panel SVGs, and sets solid-colour wallpapers.

## Owns
- `sys/de_kde/`

## Publishes (`sys/de_kde/de_kde.h`)
- `t_err de_kde_read(const char *config_dir, t_kde_in *k)`: `k->scheme`
  from `<config_dir>/kdeglobals` `[General]` `ColorScheme`, `k->style`
  from `<config_dir>/plasmarc` `[Theme]` `name`: what gcs's `current()`
  and `current_style()` get from kreadconfig6 for the user's own files
  (read directly: no process). A missing file, group or key: "".
- `t_err de_kde_panels(t_text *buf, t_kde_in *k)`: for each
  `kde_panel_dir(i)`, Breeze's
  `plasma/desktoptheme/default/<dir>/panel-background.svgz` from the
  first `paths_data_dirs()` entry that has it (gcs: `/usr/share`),
  stripped by `panelsvg_strip`, appended to `buf`; `k->panel[i]` and
  `k->panel_len[i]` point at it (none found: NULL, 0).
- `t_err de_kde_wallpaper(const char *js, const char *hex, uint32_t *n)`:
  gcs's `kde.wallpaper`: `qdbus6 org.kde.plasmashell /PlasmaShell
  org.kde.PlasmaShell.evaluateScript <js>` (`exec_read`); when it exits
  0, each comma-separated all-digit screen in its stdout gets `busctl
  --user call org.kde.plasmashell /PlasmaShell org.kde.PlasmaShell
  setWallpaper sa{sv}u org.kde.color 1 Color s <hex> <screen>`
  (`exec_run`); `*n` counts those that exit 0.

## Uses
- `core/types.h`; `core/text/`; `core/kde/` (`kde_panel_dir`);
  `core/panelsvg/`; `sys/paths/`; `sys/exec/`

## Behaviours (QA tests each one, in a session; never the real Plasma)
- **B1** kdeglobals with `[General]\nColorScheme=HuewireB\n` gives
  `HuewireB`; the key in another group, a commented line, `[General]`
  twice (the last value wins), spaces around `=`, CRLF lines, no file:
  as kreadconfig6 would (no file: ""). Same for plasmarc `[Theme] name`.
- **B2** A name too long for NAME_MAX_LEN or a file over 1 MiB:
  ERR_BAD_INPUT.
- **B3** `de_kde_panels` with XDG_DATA_DIRS at a test folder holding two
  of the four (gzip of small SVGs): those two stripped exactly as
  `panelsvg_strip` gives them, the others NULL; a refused svgz: its error;
  `buf` full: ERR_NO_SPACE.
- **B4** `de_kde_wallpaper` with HUEWIRE_RECORD: the qdbus6 line recorded,
  `*n` 0. With fake `qdbus6` and `busctl` scripts in PATH (HUEWIRE_RECORD
  unset): stdout `0,1\n` runs busctl for 0 and 1 with exactly gcs's
  arguments; `0,x` only for 0; exit 1 or no qdbus6: none, `*n` 0, ERR_OK;
  one failing busctl is not counted.

## Rules here
- sys: the Code Book (14.10, 14.13); every process through sys/exec.

## Done when
- `ctest --test-dir build -R '^sys/de_kde/'` and `make check` pass; only
  sys/de_kde/ and tests/sys/de_kde/ change
