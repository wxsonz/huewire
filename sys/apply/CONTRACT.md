# CONTRACT: sys/apply/

## Job
Applies schemes to one target: render, write the changed files, reload.

## Owns
- `sys/apply/`

## Publishes (`sys/apply/apply.h`)
- `bool apply_target_named(const char *name, t_target *out)`: each
  t_target's lower-case name (`tmux` ... `nvim`, `hermes`); else false.
- `t_err apply_run(t_target t, const t_schemes *s, t_apply_log *log)`:
  loads the config (`config_load`), resolves `dir[]` (sys/paths; HOME),
  renders the target (`<target>_render`, `cfg`, `pair_side` = kde_side),
  writes each file (`files_write`); if one changed, runs each action.
- `t_apply_log` (in apply.h): `out`, the lines for stdout, and `err`,
  one line for stderr, both `t_text` over the caller's buffers;
  `reload_failed` (bool).

## Uses
- `core/types.h`; `core/text/`; `core/render/`; `core/<target>/`; `core/scheme/`;
  `sys/config/`; `sys/paths/`; `sys/files/`; `sys/exec/`; `sys/library/`

## Behaviours (QA tests each one, in a session with HUEWIRE_RECORD)
- **B1** First run: every rendered file is written; `out` gets `wrote
  <path>` per file, in render order, then `ran <args>` per action (args
  as sys/exec records them); the record file holds the actions.
- **B2** A second run with the same schemes (or a target that renders
  no file, such as claude with no account folder): `out` is `up to date`,
  nothing written (mtimes kept), nothing run or recorded.
- **B3** Only some files changed (a pair, then the same dark side with a
  new light side): `wrote` lines for those only; the actions run.
- **B4** An action that fails (exit not 0): the next ones still run;
  `err` names it (`huewire: tmux: <args> failed (exit N)`),
  `reload_failed` is true, the result ERR_OK. A missing tool:
  `huewire: <tool> not found; <target> not reloaded` (tmux: `huewire:
  tmux not found; tmux not reloaded`), `reload_failed` true.
  (Tested with HUEWIRE_RECORD unset and PATH set to a folder holding a
  fake `tmux` script, never the real one.)
- **B5** A render or a write that fails: that error returned, `err`
  names the target (and, for a write, the path), no action run.
- **B6** Every target works the same way: B1-B5 hold for each (files
  under XDG_CONFIG_HOME/<app>; a target with no action, such as fuzzel,
  yazi, claude, nvim, hermes, prints `wrote` lines and no `ran`).
- **B8** hermes: each cfg skin's file is read into `prev[i]` first (none:
  NULL; over 1 MiB: ERR_BAD_INPUT, unreadable: ERR_IO, `err` names it). One scheme
  and `hermes_<other side>_theme` set: that theme (sys/library), built with
  cfg's accent, is `companion`; not found: ERR_NOT_FOUND, `err`
  `hermes_<side>_theme '<name>' not found`. On any of these, nothing is written.
- **B7** A config `config_load` refuses: its error returned, its line in
  `err`, nothing rendered, written or run.

## Rules here
- sys: the Code Book (14.10, 14.13). Mallocs its render buffer (4 MiB) and
  frees it on every path.

## Done when
- `ctest --test-dir build -R '^sys/apply/'` passes; `make check` passes
- only sys/apply/ changes (in a swarm: the task's OWN line)
