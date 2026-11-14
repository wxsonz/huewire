# CONTRACT: sys/apply/

## Job
Applies schemes to one target: render, write the changed files, reload.

## Owns
- `sys/apply/`

## Publishes (`sys/apply/apply.h`)
- `bool apply_target_named(const char *name, t_target *out)`: `tmux`,
  `ghostty`, `mako`, `fuzzel`, `yazi`, `claude`, `nvim` (one name per t_target, lower case); anything else is false.
- `t_err apply_run(t_target t, const t_schemes *s, t_apply_log *log)`:
  loads the config (`config_load`), resolves `dir[]` (sys/paths;
  BASE_HOME from `$HOME`), renders the target (`<target>_render`, with
  `cfg` and `pair_side` = the config's kde_side), writes each file (`files_write`), and only
  if one changed runs each action (`exec_run`).
- `t_apply_log` (in apply.h): `out`, the lines for stdout, and `err`,
  one line for stderr, both `t_text` over the caller's buffers;
  `reload_failed` (bool).

## Uses
- `core/types.h`; `core/text/`; `core/render/`; `core/<target>/`; `sys/config/`;
  `sys/paths/`; `sys/files/`; `sys/exec/`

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

- **B6** Every target works the same way: B1-B5 hold for `ghostty`,
  `mako` and `fuzzel` too (their files under XDG_CONFIG_HOME/<app>; a
  target with no action, fuzzel, yazi, claude, prints `wrote` lines and
  no `ran`); yazi, claude and nvim too.
- **B7** A config `config_load` refuses: its error returned, its line in
  `err`, nothing rendered, written or run.

## Rules here
- sys: kinds/desktop/worker.md. Mallocs its render buffer (4 MiB) and
  frees it on every path.

## Done when
- `ctest --test-dir build -R '^sys/apply/'` passes; `make check` passes
- `team/bin/scope <worktree> <base> sys/apply/`
