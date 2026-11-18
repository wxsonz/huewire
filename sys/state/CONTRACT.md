# CONTRACT: sys/state/

## Job
Keeps what the user chose (a theme or a light/dark pair) between runs.

## Owns
- `sys/state/`; at run time `<XDG_STATE_HOME>/huewire/state`

## Publishes (`sys/state/state.h`)
- `t_err state_load(t_choice *out)`: reads the state file; no file:
  `count` 0, ERR_OK.
- `t_err state_save(const t_choice *c)`: writes it (`files_write`: only
  when the bytes change, atomically).
  Then its theme(s) go to the front of sys/marks' recent (`marks_seen`,
  a pair: light then dark; `marks_save`); a marks error is not returned.
- The file (FLOW-7, plain text a person can read and edit): one line
  `theme <name>` for one theme; or two lines `light <name>` then
  `dark <name>` for a pair. Each line ends in `\n`; the name is the rest
  of the line, as given (spaces kept).

## Uses
- `core/types.h`; `core/text/`; `sys/paths/` (XDG_STATE_HOME);
  `sys/files/`; `sys/marks/`

## Behaviours (QA tests each one, in a session)
- **B1** save then load gives the same choice back, for one theme, a
  pair, and names with spaces, `#`, and UTF-8; the file holds exactly
  the lines above.
- **B2** No file: count 0, ERR_OK. A second save of the same choice
  leaves the file's mtime alone.
- **B3** A file over 64 KiB, a line not in the format (an unknown word,
  an empty name, `dark` before `light`, `theme` and `light` both, a
  NUL, no final newline is fine): ERR_BAD_INPUT, `out` count 0.
- **B4** A name of NAME_MAX_LEN bytes or more: ERR_BAD_INPUT (load and
  save); save with count 0 or over 2: ERR_BAD_INPUT, nothing written.
- **B5** XDG_STATE_HOME unset and HOME unset: ERR_NOT_FOUND; a folder
  that can't be made: ERR_IO.
- **B6** save X, then Y: marks' recent is Y, X; a pair adds both.

## Rules here
- sys: the Code Book (14.10, 14.13).

## Done when
- `ctest --test-dir build -R '^sys/state/'` and `make check` pass; only
  sys/state/ and tests/sys/state/ change
