# CONTRACT: cli/

## Job
The command: every user action, with `--json` output (APP-4).

## Owns
- `cli/`, the executable `huewire`

## Publishes: the command
- `huewire --version`: prints `huewire 0.1.0` and a newline.
- `huewire dump <theme> [--accent NAME]`: prints the theme's scheme as
  JSON: `scheme_json` of it as `{"single": ...}`, then a newline. NAME is
  one of the six accents; the default is `blue` (gcs's default).
- `huewire apply --target T (<theme> | --light A --dark B)
  [--accent NAME]`: builds the scheme(s), then `apply_run`; prints its
  lines on stdout, its error line (if any) on stderr.
- Every other command comes with its goal (g-11: `set`, `preview`,
  `revert`, `current`, `next`, `prev`, `list --json`; g-12: `install`).
- Errors: one line on stderr, `huewire: <what>`, naming the theme, the
  accent or the missing file; nothing on stdout.

## Exit codes
| Code | Means |
|---|---|
| 0 | done |
| 2 | usage: unknown command or option, missing argument, bad accent |
| 3 | not found: no theme of that name |
| 4 | bad input: the theme file is unreadable, too big or refused |
| 5 | internal: ERR_NOT_BUILT, ERR_NO_SPACE, anything else |
| 6 | apply: files written, but a reload failed or its tool is missing |

## Uses
- `core/scheme/`, `core/text/`, `sys/library/`, `sys/apply/`

## Behaviours (QA tests each one, as scripts running `$HUEWIRE`)
- **B1** `huewire --version` prints `huewire 0.1.0` and exits 0.
- **B2** For every theme in `$HW_THEMES` and every accent, in a session
  with XDG_DATA_DIRS=/usr/share and empty config and data homes,
  `huewire dump <theme> --accent A` prints exactly gcs's
  `json.dumps({"single": build(extract(theme)["single"], A)},
  sort_keys=True)` and a newline (`tests/lib/gcs_ref.py`), exit 0.
- **B3** `--accent orange`, `--accent Blue`, a missing theme argument and
  an unknown command exit 2; no such theme exits 3; a theme file of
  `cell-foreground` junk still dumps (all defaults); a 2 MiB file exits 4.
- **B4** No command: the usage text on stderr, exit 2.
- **B6** `apply --target tmux <theme>` in a session with
  HUEWIRE_RECORD prints sys/apply's lines and exits 0; a pair works too.
- **B7** `apply` with an unknown target, both a theme and `--light`, or
  only one of `--light`/`--dark`: exit 2.
- **B5** When stdout can't be written (`>/dev/full`), one `huewire: `
  line on stderr and exit 5, for every command.

## Rules here
- `cli/` parses arguments and prints; every decision is in core or sys.
- Every test sets the session from `tests/lib/` (APP-8).

## Done when
- `ctest --test-dir build -R '^cli/'` passes; `make check` passes
- only cli/ changes (in a swarm: the task's OWN line)
