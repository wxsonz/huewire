# CONTRACT: sys/paths/

## Job
The XDG base directories, with the spec's defaults.

## Owns
- `sys/paths/`

## Publishes (`sys/paths/paths.h`)
- `t_err paths_dir(t_xdg kind, t_text *out)`: appends the directory for
  `kind`: XDG_CONFIG_HOME, XDG_DATA_HOME, XDG_STATE_HOME,
  XDG_CACHE_HOME, XDG_RUNTIME_DIR.
- `t_err paths_data_dirs(t_text *out)`: appends XDG_DATA_DIRS, as a
  `:`-separated list.

## Uses
- `core/types.h`; `core/text/`; the environment (`getenv`)

## Behaviours (QA tests each one)
- **B1** When the variable is set to an absolute path, that path, with
  any trailing `/` removed (but `/` stays `/`).
- **B2** When it is unset, empty or relative (the spec: ignore it), the
  default under `$HOME`: `.config`, `.local/share`, `.local/state`,
  `.cache`. XDG_RUNTIME_DIR has no default: ERR_NOT_FOUND.
- **B3** When a default is needed and `HOME` is unset, empty or
  relative: ERR_NOT_FOUND, and `out` unchanged.
- **B4** `paths_data_dirs`: the set entries that are absolute, in order,
  each without a trailing `/`, empty and relative entries dropped; when
  none is left, `/usr/local/share:/usr/share`.
- **B5** When `out` fills up: ERR_NO_SPACE.

## Rules here
- sys: the Code Book (14.10, 14.13). Reads the environment only; never
  creates a directory (sys/files will).

## Done when
- `ctest --test-dir build -R '^sys/paths/'` passes; `make check` passes
- only sys/paths/ changes (in a swarm: the task's OWN line)
