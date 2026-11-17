# CONTRACT: sys/library/

## Job
Finds a theme by name in the theme folders and loads it.

## Owns
- `sys/library/`

## Publishes (`sys/library/library.h`)
- `t_err library_find(const char *name, t_text *path)`: appends the path
  of the theme file called `name`.
- `t_err library_load(const char *name, t_raw *out)`: finds, reads and
  parses it (`theme_parse`); sets `out->name` to `name` and
  `out->source` to the path found (gcs's `theme_name` and `source`).

## Uses
- `core/types.h`; `core/text/`; `core/theme/`: `theme_parse()`;
  `sys/paths/`: `paths_dir()`, `paths_data_dirs()`

## Behaviours (QA tests each one)
- **B1** The theme folders, searched in this order, first match wins:
  `<XDG_CONFIG_HOME>/ghostty/themes`, `<XDG_DATA_HOME>/huewire/themes`,
  then `<dir>/ghostty/themes` for each dir of XDG_DATA_DIRS. A match is a
  regular file (or a link to one). The path is the folder, `/`, `name`.
- **B2** An absolute `name` is used as the path if it is a regular file.
- **B3** An empty `name`, or one that is not absolute and contains `/`,
  or is `.` or `..`, or is NAME_MAX_LEN bytes or longer: ERR_BAD_INPUT.
- **B4** No match: ERR_NOT_FOUND. A file that can't be read: ERR_IO. A
  file over 1 MiB, or one `theme_parse` refuses: ERR_BAD_INPUT. In every
  error case `out` is unchanged.
- **B5** For each theme in `$HW_THEMES`, with XDG_DATA_DIRS=/usr/share
  and empty config and data homes, `library_load` gives the raw theme gcs
  gives for `extract(theme_override=name)["single"]`, `source` included.

## Rules here
- sys: the Code Book (14.10, 14.13). Reads files only; frees what it
  allocates on every path.

## Done when
- `ctest --test-dir build -R '^sys/library/'` passes; `make check` passes
- only sys/library/ changes (in a swarm: the task's OWN line)
