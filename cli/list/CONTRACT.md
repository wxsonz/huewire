# CONTRACT: cli/list/

## Job
`list [--json] [--all]`: every theme in browse order (marked ones
first, hidden ones left out; `--all`: `browse_build_all`, kept). Part of the `huewire`
executable.

## Owns
- `cli/list/`

## Publishes (`cli/cli.h`)
- `cli_list`. Its shapes, output and exit codes: `cli/CONTRACT.md` (B11);
  each JSON entry ends with `"mark"`: `fav`, `recent`, `hidden` or `""`.

## Uses
- `cli/cli.h` (report.c, choice.c); `sys/browse/`; `core/catalog/`
  (tint names); `core/text/`

## Rules here
- It parses and prints; the list and its order come from `sys/browse`.
- Tests: `tests/cli/` (scripts running `$HUEWIRE`).

## Done when
- `ctest --test-dir build -R '^cli/'` and `make check` pass.
