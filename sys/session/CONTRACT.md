# CONTRACT: sys/session/

## Job
One browse in the window (g-14): every theme in browse order, a preview
of one up to a tier on each step, then keep it (Enter) or go back to the
choice the browse started from (Esc). The window calls only this.

## Owns
- `sys/session/`

## Publishes (`sys/session/session.h`)
- `t_session`: `browse` (sys/browse's, built with `accent`), `accent`
  (the config's), `start` (the saved choice at open; count 0: none),
  `start_index` (where the list opens).
- `t_err session_open(t_session *out, t_apply_log *log)`: `config_load`
  (its error line into `log->err`), `browse_build(cfg.accent)`,
  `state_load`. `start_index`: the browse index of `start`'s theme (a
  pair: of the dark one, else the light one); not listed or none: 0.
- `void session_close(t_session *s)`: frees, zeroes; twice is fine.
- `t_err session_preview(s, i, upto, log)`: entry i's theme (by name:
  `library_load`, `scheme_build` with `accent`, SIDE_SINGLE), then
  `recolour_run(upto, ...)`. Nothing saved. i >= count: ERR_BAD_INPUT.
- `t_err session_commit(s, i, log)`: as preview with TIER_ALL, then
  `state_save` of that one theme: what `huewire set <name>` does.
- `t_err session_cancel(s, log)`: `start`'s schemes (a pair: light then
  dark) through `recolour_run(TIER_SETTLED, ...)`: what the previews
  touched; nothing saved. `start` count 0: ERR_OK, `log->out` gets
  `nothing saved to go back to`.

## Uses
- `core/types.h`, `core/scheme/`, `core/text/`; `sys/config/`,
  `sys/library/`, `sys/browse/`, `sys/recolour/`, `sys/state/`

## Behaviours (QA tests each one, in a session with HUEWIRE_RECORD)
- **B1** open with `$HW_THEMES` and a saved "Kanso Ink": `count` > 800,
  `start_index` is Kanso Ink's; a saved pair: its dark theme's; nothing
  saved or a name not listed: 0. A refused config: its error, zeroed.
- **B2** preview i at TIER_LIVE writes exactly what `huewire preview
  <name>` writes (same files, same bytes, same record lines); the state
  file is unchanged.
- **B3** commit i = `huewire set <name>`: the same files and record
  lines; then `huewire current` prints the name.
- **B4** after previews of other themes, cancel writes the start
  choice's live and settled files back byte for byte; a saved pair too.
- **B5** i out of range: ERR_BAD_INPUT, nothing written; close twice and
  close of a zeroed session are fine (ASan clean).
- **B6** preview at TIER_LIVE over the default targets: median under
  30 ms over 20 themes (skipped under ASan, as sys/recolour's B6).

## Rules here
- sys: the Code Book (14.10, 14.13). It decides nothing the command
  doesn't: choice to schemes as cli/choice.c does (one theme, the
  config's accent).

## Done when
- `ctest --test-dir build -R '^sys/session/'` and `make check` pass;
  only sys/session/ and tests/sys/session/ change
