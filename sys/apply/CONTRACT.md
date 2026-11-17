# CONTRACT: sys/apply/

## Job
Applies schemes to one target: render, write the changed files, reload.

## Owns
- `sys/apply/`

## Publishes (`sys/apply/apply.h`)
- `bool apply_target_named(const char *name, t_target *out)`: each
  t_target's lower-case name (`tmux` ... `hermes`, `spicetify`); else false.
- `t_err apply_run(t_target t, const t_schemes *s, t_apply_log *log)`:
  loads the config (`config_load`), resolves `dir[]` (sys/paths; HOME),
  renders the target (`<target>_render`, `cfg`, `pair_side` = kde_side),
  writes each file (`files_write`); if one changed, runs each action.
- `t_apply_log` (apply.h): `out` (stdout lines), `err` (one stderr
  line), `t_text`s over the caller's buffers; `reload_failed` (bool).

## Uses
- `core/types.h`, `text/`, `render/`, `<target>/`, `scheme/`; `sys/config/`,
  `paths/`, `files/`, `exec/`, `library/`, `devtools/`

## Behaviours (QA tests each one, in a session with HUEWIRE_RECORD)
- **B1** First run: every rendered file is written; `out` gets `wrote
  <path>` per file, in render order, then `ran <args>` per action (args
  as sys/exec records them); the record file holds the actions.
- **B2** A second run with the same schemes (or a target that renders no
  file): `out` is `up to date`, nothing written, run or recorded.
- **B3** Only some files changed (a pair, then the same dark side with a
  new light side): `wrote` lines for those only; the actions run.
- **B4** An action that fails (exit not 0): the next ones still run;
  `err` names it (`huewire: tmux: <args> failed (exit N)`),
  `reload_failed` is true, the result ERR_OK. A missing tool:
  `huewire: <tool> not found; <target> not reloaded`, `reload_failed`
  true. (Tested with HUEWIRE_RECORD unset and PATH holding only a fake
  `tmux` script, never the real one.)
- **B5** A render or a write that fails: that error returned, `err`
  names the target (and, for a write, the path), no action run.
- **B6** Every target works the same way: B1-B5 hold for each (a target
  with no action, such as yazi or hermes, prints no `ran` line).
- **B8** hermes: each cfg skin's file is read into `prev[i]` first (none:
  NULL; over 1 MiB: ERR_BAD_INPUT, unreadable: ERR_IO; `err` names it).
  One scheme and `hermes_<other side>_theme` set: that theme (sys/library), built with
  cfg's accent, is `companion`; not found: ERR_NOT_FOUND, `err`
  `hermes_<side>_theme '<name>' not found`. On any of these, nothing is written.
- **B9** spicetify: `<dir[BASE_CONFIG]>/spicetify/config-xpui.ini` is
  read into `prev[0]` first, as B8 reads a skin. After the actions, when
  a file changed and none failed: `spicetify_live_js`, then
  `devtools_evaluate(SPICETIFY_DEVTOOLS_PORT, "xpui", js, &n)`; n > 0
  adds `recoloured <n> Spotify page(s) live`; its error is not one.
- **B7** A config `config_load` refuses: its error returned, its line in
  `err`, nothing rendered, written or run.

## Rules here
- sys: the Code Book (14.10, 14.13). Mallocs its 4 MiB render buffer and
  frees it on every path.

## Done when
- `ctest --test-dir build -R '^sys/apply/'` and `make check` pass; only
  sys/apply/ and tests/sys/apply/ change (the task's OWN line)
