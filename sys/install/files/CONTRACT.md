# CONTRACT: sys/install/files/

## Job
What every app of `sys/install` shares: paths, reading a file whole,
saying a line, unlinking, a record marker, running an outside tool, and
putting one recorded file back.

## Owns
- `sys/install/files/`

## Publishes (declared in `sys/install/install_internal.h`)
- `install_join`, `install_resolve`, `install_read`, `install_unlink`,
  `install_prune_huewire`: a path under a base folder, a symlink
  followed, a file read whole (at most RECORD_ORIG_MAX bytes), a file
  removed, empty `huewire*` folders removed.
- `install_say`, `install_fail`: one `<app>: <what>` line to `log->out`;
  the first failure as one line to `log->err`.
- `install_marker`, `install_ensure_record`, `install_record_dirs`: an
  app with nothing to record still gets a record, with any missing
  folders found before install, so uninstall puts them back.
- `install_find`: the record entry for a path.
- `install_exec`: runs a tool through `sys/exec`; a missing tool or a
  failing one is one `err` line (`<tool> not found`, `<tool> failed (exit
  N)`) and ERR_NOT_FOUND or ERR_IO.
- `install_undo_file`: one recorded file as install left it: its original
  bytes back (`existed no`: deleted); else the entry's `cut` takes
  huewire's values out and `<app>: <path> changed since install: took out
  huewire's lines only` is said.

## Uses
- `sys/record/`, `sys/files/`, `sys/exec/`, `sys/apply/`, `core/sha256/`,
  `core/text/`

## Behaviours
- Tested through `sys/install/` (tests/sys/install/): B1-B6 there.

## Done when
- `ctest --test-dir build -R '^sys/install/'` and `make check` pass
