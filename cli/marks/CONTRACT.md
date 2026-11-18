# CONTRACT: cli/marks/

## Job
The commands about marks (g-14): `fav`, `unfav`, `hide`, `unhide`
`<theme>` and `marks [--json]`. Part of the `huewire` executable.

## Owns
- `cli/marks/`

## Publishes (`cli/cli.h`)
- `cli_fav`, `cli_unfav`, `cli_hide`, `cli_unhide` (`<theme>`: one
  argument; a name `library_load` can't find: exit 3, `huewire: no theme
  '<name>'`): `marks_load`, `marks_apply`, `marks_save`; prints
  `<op>: <name>` (`fav: Rose Pine`), or `<name>: already so` when
  nothing changed. A full list: exit 5, `huewire: marks: full`.
- `cli_marks`: one line per mark, `fav <name>` then `recent <name>`
  then `hidden <name>`, each in its order; `--json`: `{"fav":[...],
  "recent":[...],"hidden":[...]}`. No file: the seeded marks.
- Exit codes as cli/CONTRACT.md; usage errors (no theme, two, an
  unknown option): 2.

## Uses
- `cli/cli.h` (report.c); `sys/marks/`, `sys/library/`; `core/text/`

## Behaviours (QA tests each one: tests/cli/ scripts, in a session)
- **B15** `fav X` then `marks` prints `fav X`; `list` starts with X;
  `unfav X`: gone; `fav X` twice: the second says `already so`.
- **B16** `hide X`: `list` leaves X out, `list --all` has it with
  `"mark":"hidden"` in `--json`; `unhide X` brings it back.
- **B17** `set X` then `set Y`: `marks --json` recent starts Y, X.
- **B18** `fav` with no theme, two themes, `--x`: 2; `fav NoSuch`: 3.

## Rules here
- It parses and prints; every decision is in sys/marks.

## Done when
- `ctest --test-dir build -R '^cli/'` and `make check` pass.
