# CONTRACT: sys/apply/
## Job
Applies schemes to one target: render, write the changed files, reload.
Owns `sys/apply/`.

## Publishes (`sys/apply/apply.h`)
- `bool apply_target_named(const char *name, t_target *out)`: each
  t_target's lower-case name (`tmux` ... `kde`, `vesktop`, `sway`); else false.
  `const char *apply_target_name(t_target t)`: the other way (done).
- `t_err apply_paths(t_target t, const t_schemes *s, t_text *paths)`:
  every file `apply_run` writes for `s`, absolute, a NUL after each,
  nothing read, written or run (kde: both slots). B11.
- `t_err apply_run(t_target t, const t_schemes *s, t_apply_log *log)`:
  loads the config (`config_load`), resolves `dir[]` (sys/paths; HOME),
  renders the target (`<target>_render`, `cfg`, `pair_side` = kde_side),
  writes each file (`files_write`); if one changed (or `must_act`), runs
  each action. `t_err apply_live(t, s, log)`: spicetify's B9 DevTools
  step alone (B12).
- `t_apply_log`: `out` (stdout lines), `err` (one line), `reload_failed`.
## Uses
- `core/types.h`, `text/`, `render/`, `<target>/`, `scheme/`; `sys/config/`,
  `paths/`, `files/`, `exec/`, `library/`, `devtools/`, `de_kde/`

## Behaviours (QA tests each one, in a session with HUEWIRE_RECORD)
- **B1** First run: every file written; `out` gets `wrote <path>` per
  file, in order, then `ran <args>` per action (as sys/exec records it).
  B1-B5 (**B6**) hold for every target; one with no action prints no `ran`.
- **B2** A second run with the same schemes (or no file rendered): `out`
  is `up to date`, nothing done. **B3** Some changed: `wrote` those only.
- **B4** An action that fails (exit not 0): the next ones still run;
  one `err` line, the first failure's (`huewire: tmux: <args> failed (exit
  N)`; or `timed out`, `could not be recorded`, `could not be started`),
  `reload_failed` true, ERR_OK. A missing tool: `huewire: <tool> not
  found; <target> not reloaded`, `reload_failed` true. (Tested with
  HUEWIRE_RECORD unset, PATH holding only a fake `tmux`.)
- **B5** A render or a write that fails: that error returned, `err`
  names the target (and, for a write, the path), no action run.
- **B8** hermes: each cfg skin's file is read into `prev[i]` first (none:
  NULL; over 1 MiB: ERR_BAD_INPUT, unreadable: ERR_IO; `err` names it).
  One scheme and `hermes_<other side>_theme` set: that theme, built with
  cfg's accent, is `companion`; not found: ERR_NOT_FOUND, `err`
  `hermes_<side>_theme '<name>' not found`. Any of these: nothing written.
- **B9** spicetify: `<config>/spicetify/config-xpui.ini` is read into
  `prev[0]` as B8 reads a skin. After the actions, when a file changed
  and none failed: `devtools_evaluate(SPICETIFY_DEVTOOLS_PORT, "xpui",
  spicetify_live_js, &n)`; n > 0 adds `recoloured <n> Spotify page(s)
  live`; its error is not one.
- **B10** kde: `de_kde_read(<config>)`, and `de_kde_panels` when
  `!kde_panel_shadow` (an error: nothing written). Slot: the active one
  if it is a slot whose every file under `<data>` is `files_same`, else
  the other; A when no slot is active. When `kde_wallpaper`, after the
  actions: `de_kde_wallpaper`; n > 0 adds `wallpaper <hex> on <n> desktop(s)`.
- **B7** A config `config_load` refuses: its error, its line; nothing
  done. **B11** apply_paths: exactly the paths B1 writes (hermes: none).
- **B12** apply_live(spicetify): B9's devtools line, the expr apply_run
  sends; nothing written or run. Another target: ERR_BAD_INPUT, nothing.

## Rules here / Done when
- sys: the Code Book (14.10, 14.13). Mallocs its buffers; frees them always.
- `ctest --test-dir build -R '^sys/apply/'` and `make check` pass.
