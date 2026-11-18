# CONTRACT: sys/recolour/

## Job
Applies one choice's schemes to every target the config names, up to a
tier: the live ones on each scroll step, all of them on `set`.

## Owns
- `sys/recolour/`

## Publishes (`sys/recolour/recolour.h`)
- `t_tier`: TIER_LIVE (every preview step), TIER_SETTLED (after a pause:
  KDE, Hermes), TIER_ALL (on `set`: also yazi, fuzzel, Spotify's patch).
- `t_tier recolour_tier_of(t_target t)`: the table in recolour.c (done).
- `t_err recolour_run(t_tier upto, const t_schemes *s, t_apply_log *log)`:
  `config_load`; then for each name in `cfg.target`, in its order and
  each once: `apply_target_named`, and when its tier <= `upto`,
  `apply_run` with its own log, whose every `out` line is copied into
  `log->out` as `<target>: <line>`; its `err` line and `reload_failed`
  carried over (the first err line kept). Returns the first error.

## Uses
- `core/types.h`; `core/text/`; `core/scheme/` (scheme_json, scheme_cache_json); `core/sha256/`; `sys/config/`;
  `sys/apply/`; `sys/paths/`, `sys/files/`

## Behaviours (QA tests each one, in a session with HUEWIRE_RECORD)
- **B1** Config `targets = ["tmux", "yazi"]`: TIER_ALL applies both
  (`tmux: wrote ...`, `tmux: ran ...`, `yazi: wrote ...`); TIER_LIVE only
  tmux. No `targets`: the default four (ghostty, tmux, yazi, nvim).
- **B2** A second run: `tmux: up to date`, `yazi: up to date`.
- **B3** An unknown name (`targets = ["tmux", "kitty"]`): ERR_BAD_INPUT,
  `err` `huewire: config: unknown target 'kitty'`, nothing applied. A
  name twice is applied once.
- **B4** One target fails (a render error, or a write into a folder made
  read-only): the others still run; the first error is returned and its
  line is in `err`. A failed reload in one: `reload_failed`, ERR_OK.
- **B5** The config refused: its error and line, nothing applied.
- **B6** TIER_LIVE over the default targets, for one theme, takes under
  30 ms (measured over 20 themes, median; the g-11 goal).
- **B7** Every run, any tier, after the targets: `<cache>/huewire/
  scheme.json` = `scheme_cache_json(s, digest)`, digest = first 16 hex
  of `sha256_hex(scheme_json(s))`: gcs's cache file byte for byte (for
  apps that follow huewire: audio-hud reads `.schemes`), via `files_write`; written even when a target
  failed; a write error is the run's error only if no other came first.

- **B8** HUEWIRE_RECORD unset or empty: each target runs in its own
  child process, all at once; the parent waits for every one, then
  appends their logs in config order: the same out, err and error as one
  by one. Recording: one by one. (Tested with fake reload tools on PATH
  that sleep 0.3 s: two targets take under 0.5 s.)
- **B9** spicetify named and `upto` below TIER_ALL: `apply_live` (its
  DevTools recolour alone) at every tier; TIER_ALL: `apply_run`.

## Rules here
- sys: the Code Book (14.10, 14.13). No target-specific code here: that
  is sys/apply's.

## Done when
- `ctest --test-dir build -R '^sys/recolour/'` and `make check` pass;
  only sys/recolour/ and tests/sys/recolour/ change
