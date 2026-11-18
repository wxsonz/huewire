# CONTRACT: cli/

## Job
The command: every user action, `--json` output (APP-4); the executable
`huewire`. Folders (each has its contract): choose/, list/, install/
(install, uninstall), marks/ (fav, unfav, hide, unhide, marks).

## Publishes: the command
`<choice>` is `<theme>` or `--light A --dark B`; `--accent NAME` (one of
the six) else the config's accent (`dump`, `apply`: blue).
- `--version`: `huewire 0.1.0`. `dump <theme> [--accent]`: `scheme_json`
  of `{"single": ...}`. `apply --target T <choice>`: `apply_run`.
- `set <choice>`: `recolour_run(TIER_ALL)`, then `state_save` when that
  returned ERR_OK (a failed reload too). `preview <choice> [--tier
  live|settled|all]` (default live): recolour only, never saved.
- `revert`: the saved choice, as `set` (after previews: back to it).
- `current [--json]`: the saved choice, `<theme>` or Ghostty's
  `light:A,dark:B`; JSON `{"theme":"X"}` or `{"light":"A","dark":"B"}`.
- `next`, `prev`: the saved theme's neighbour in `list` order (wrapping;
  nothing saved, or a theme not listed: the first), then as `set`.
- `list [--json]`: every theme (`library_list`, each `library_load`ed and
  built), in `catalog_sort` order; one name per line, or one JSON array
  of `{"name","dark","tint","bg","fg","palette","mark"}` in that order
  (palette: the 16 ansi, `#rrggbb`). A theme that doesn't load is
  skipped; then stderr `huewire: skipped N themes`, still exit 0.
- apply's and recolour's `out` to stdout, `err` to stderr. Errors: one
  line on stderr, `huewire: <what>`, nothing on stdout.

## Exit codes
| Code | Means |
|---|---|
| 0, 2 | done; usage (unknown command or option, missing argument) |
| 3 | not found: no such theme; `revert`, `current`: nothing saved |
| 4 | bad input: a theme or the state file unreadable, too big, refused |
| 5 | internal: ERR_NOT_BUILT, ERR_NO_SPACE, anything else |
| 6 | files written, but a reload failed or its tool is missing |

## Uses
- `core/scheme/`, `core/text/`; `sys/library/`, `sys/apply/`, `sys/recolour/`,
  `sys/state/`, `sys/config/`, `sys/browse/`, `sys/marks/`

## Behaviours (QA tests each one, scripts running `$HUEWIRE` in a session)
- **B1** `--version` exits 0. **B4** No command: usage on stderr, exit 2.
  **B2** `dump <theme> --accent A` = `gcs_ref.py scheme`, every theme and
  accent. **B3** a bad accent, missing argument, unknown command: 2; no
  such theme: 3; `cell-foreground` junk dumps; 2 MiB: 4.
- **B5** stdout unwritable: one `huewire:` line, exit 5, every command.
- **B6** `apply --target tmux` (a theme, a pair) prints apply's lines.
- **B7** apply: an unknown target, a theme and `--light`, half a pair: 2.
- **B8** `set X` then `current` prints X; `set` a pair, `current --json`
  gives the pair; a second `set X` prints only `up to date` lines.
- **B9** `preview Y` after `set X`: Y's live targets written, `current`
  X; `revert` writes X back. Nothing saved: `revert`, `current` exit 3.
- **B10** `next` thrice then `prev` thrice ends where it began; on the
  last theme `next` wraps to the first; on a pair: exit 2.
- **B11** `list --json` is JSON, one entry per `$HW_THEMES` theme, dark
  ones first; plain `list` gives the same names in the same order.

## Rules, done when
- It parses and prints (decisions: core, sys); `ctest -R '^cli/'`, `make check` pass.
