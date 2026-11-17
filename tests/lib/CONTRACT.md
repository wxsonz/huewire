# CONTRACT: tests/lib/

## Job
Test helpers: the temporary session, and gcs as the reference (APP-8).

## Owns
- `tests/lib/`; at run time `$HW_REF/` (.git/hw-ref/<key>: shared, not git)

## Publishes
- `hwtest.h` (C, header only): `HW_CHECK(cond, msg)` (prints file:line
  and msg on failure, counts it); `hw_session_begin()` /
  `hw_session_end()` (below); `hw_golden(path, data, len)` (compares
  bytes with a file, prints the first differing line); `hw_skip(msg)`
  (prints it, exits 77); `hw_done()` (0 when nothing failed, else 1).
- `session.sh` (sourced): `hw_session`, `hw_skip`, `hw_need_gcs`. `cpus`:
  the cores we may use (nproc, or a cgroup's cpu.max); make sizes -j by it.
- `gcs_ref.py` (run with `python3 -I`): gcs's answers, printed on stdout:
  - `colour`: reads lines `<fn> <args...>` on stdin and prints one answer
    line each, for every function of gcs `colour.py` and `extract._norm`
    (`norm`). Colours as `#rrggbb`; a float as its 16 IEEE-754 hex digits
    (`struct.pack(">d", x).hex()`); tuples space-separated; `None`: `none`.
  - `parse <file>`, `raw <theme>`: `parse_lines` of the file, or
    `extract(theme_override=theme)["single"]`, as sorted JSON.
  - `render <target> <accent> <home> <outdir> <theme>`: gcs's
    `<target>.render(schemes)` with HOME=`<home>` (never made by gcs_ref),
    each file at `<outdir>/<path relative to home>` (one in a session XDG
    folder as under `<home>/.config`, `.local/share` or `.cache`);
    `<theme>` may be `light:A,dark:B`. `HW_GCS_CONFIG=<file>`: gcs's
    config.toml. nvim: `HW_GCS_TIER1` (0/1, default 1). `HERMES_HOME`
    unset unless `HW_GCS_HERMES_HOME` sets it. kde: active scheme
    `HW_GCS_KDE_ACTIVE` (default "": slot A).
  - `spicetify-js`, `kde-wallpaper-js <accent> <theme>`: gcs's scripts;
    `spicetify-js-all <accent>`: all themes, cached; `strip-shadow <file>`.
  - `renders <target> <accent> <home>`: every theme, cached in
    `$HW_REF/render/<target>/<accent>/<theme>/` (another home: exit 1);
    prints it. claude, hermes: `HW_GCS_CONFIG` allowed, `<accent>` under
    `<sha256 of the config, 16 hex>/` (no config: that of no bytes).

## Behaviours
- **B1** A session: a new folder under `$TMPDIR` (or `/tmp`); `HOME`,
  `XDG_CONFIG_HOME`, `XDG_DATA_HOME`, `XDG_STATE_HOME`, `XDG_CACHE_HOME`,
  `XDG_RUNTIME_DIR` (mode 0700) inside it; `XDG_DATA_DIRS=/usr/share`;
  `HUEWIRE_RECORD=<folder>/record`; `DBUS_SESSION_BUS_ADDRESS` unset.
  Removed when the test ends, pass or fail (`trap` in sh, `atexit` in C).
- **B2** `gcs_ref.py` sets that same kind of session in its own process
  **before** importing gcs (gcs computes paths at import), puts a
  `config.toml` there, imports gcs from `$HW_GCS`, and only ever calls
  gcs's pure functions: never `write`, `reload`, `install`, `extract`
  without a theme, or anything that starts a process.
- **B3** When `$HW_GCS/gcs/` is missing, every mode exits 77, saying so.
- **B4** `schemes` reuses files in `$HW_REF` and writes each new one
  atomically, so tests can run at once; 819 themes take under 30 s.
- **B5** Nothing outside its temporary session and `$HW_REF` changes.

## Rules here
- Python 3.11+ (standard library only), bash, C17 (`hwtest.h`).

## Done when
- `gcs_ref.py scheme "Catppuccin Mocha" blue` prints gcs's JSON;
  `make check` passes; only tests/lib/ changes
