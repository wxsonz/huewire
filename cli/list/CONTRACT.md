# CONTRACT: cli/list/

## Job
`list [--json]`: every theme in browse order. Part of the `huewire`
executable.

## Owns
- `cli/list/`

## Publishes (`cli/cli.h`)
- `cli_list`. Its shapes, output and exit codes: `cli/CONTRACT.md` (B11).

## Uses
- `cli/cli.h` (report.c, choice.c); `sys/browse/`; `core/catalog/`
  (tint names); `core/text/`

## Rules here
- It parses and prints; the list and its order come from `sys/browse`.
- Tests: `tests/cli/` (scripts running `$HUEWIRE`).

## Done when
- `ctest --test-dir build -R '^cli/'` and `make check` pass.
