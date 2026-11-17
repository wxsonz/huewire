# CONTRACT: cli/choose/

## Job
The commands about the chosen theme: `set`, `preview`, `revert`,
`current`, `next`, `prev`. Part of the `huewire` executable.

## Owns
- `cli/choose/`

## Publishes (`cli/cli.h`)
- `cli_set`, `cli_preview`, `cli_revert`, `cli_current`, `cli_next`,
  `cli_prev`; `cli_set_pick(const t_pick *)`: `set` for a choice already
  made (next and prev use it).
- Their shapes, output and exit codes: `cli/CONTRACT.md` (B8-B10).

## Uses
- `cli/cli.h` (report.c, choice.c); `sys/recolour/`, `sys/state/`,
  `sys/browse/`; `core/text/`

## Rules here
- It parses and prints; every decision is in core or sys.
- Tests: `tests/cli/` (scripts running `$HUEWIRE`).

## Done when
- `ctest --test-dir build -R '^cli/'` and `make check` pass.
