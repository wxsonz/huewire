# CONTRACT: core/claude/

## Job
Renders one Claude Code theme per account from the schemes and config.

## Owns
- `core/claude/`

## Publishes (`core/claude/claude.h`)
- `t_err claude_render(const t_target_in *in, t_render *out)`: adds the
  files of gcs's `claude.render` (`$HW_GCS/gcs/targets/claude.py`),
  then returns `out->err`. No action: Claude Code watches its themes
  folder.
- One file per account in `in->cfg` whose `exists` is true, in config
  order: `<account dir>/themes/huewire.json`, gcs's JSON (indent 2, its
  key order, a newline at the end), with `"name": "huewire (`huewire
  set` rewrites this file)"`. (Claude Code's setting becomes
  `"theme": "custom:huewire"` at install.)
- A pair renders `in->cfg->claude_side` (light, else dark), as gcs's
  `claude.pick`; `clawd_body` is `ansi:<name>`, `ansi:<name>Bright` or
  the hex, and `clawd_background` black or white, as gcs.

## Uses
- `core/types.h`; `core/render/`; `core/text/`; `core/colour/`

## Behaviours (QA tests each one)
- **B1** For every theme in `$HW_THEMES`, every accent, and accounts of
  every colour, each file equals gcs's render for the same accounts
  (folders made in the session, gcs's `claude_accounts` in its
  config.toml), with the file name and `name` read as ours. Same for at
  least 100 pairs, each `claude_side`. Through `gcs_ref.py render claude`.
- **B2** Accounts whose `exists` is false get no file; none existing
  gives no file and ERR_OK.
- **B3** When `out` is too small: ERR_NO_SPACE, and no file is left open.
- **B4** A NULL `schemes` or `cfg`, a count other than 1 or 2, or an
  account path too long for PATH_MAX_LEN: ERR_BAD_INPUT, `out` unchanged.

## Rules here
- core: no I/O, no malloc, no globals.

## Done when
- `ctest --test-dir build -R '^core/claude/'` passes; `make check` passes
- only core/claude/ changes (in a swarm: the task's OWN line)
