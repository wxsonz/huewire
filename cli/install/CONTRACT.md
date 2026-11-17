# CONTRACT: cli/install/

## Job
`huewire install` and `huewire uninstall`. Part of the `huewire`
executable; exit codes as `cli/CONTRACT.md`.

## Owns
- `cli/install/`

## Publishes (`cli/cli.h`): the commands
- `install`: `install_run`; its `out` lines to stdout, `err` to stderr.
  Then, when it did change something: `huewire: installed; run huewire
  set <theme> to recolour` on stdout. No arguments.
- `uninstall`: `uninstall_run`, its lines likewise. No arguments.
- Exit: 0 done (also: nothing to do); 2 an argument given; 4 a config,
  record or app file refused (ERR_BAD_INPUT); 5 internal; 6 done, but a
  tool was missing or failed (`reload_failed`).

## Uses
- `cli/cli.h` (report.c); `sys/install/`

## Behaviours (QA tests each one, scripts running `$HUEWIRE` in a session)
- **B12** install in a session with each default target's config there:
  each app's line printed; a second install: only `already installed`
  lines, exit 0; every file's bytes the same as after the first.
- **B13** install then uninstall: every file byte for byte as before
  (those install made are gone); uninstall again: exit 0, nothing changed.
- **B14** `install x`, `uninstall x`: exit 2. stdout unwritable: exit 5.

## Rules here
- It parses and prints; every decision is in sys/install.
- Tests: `tests/cli/` (scripts running `$HUEWIRE`).

## Done when
- `ctest --test-dir build -R '^cli/'` and `make check` pass.
