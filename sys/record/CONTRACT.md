# CONTRACT: sys/record/

## Job
What `huewire install` changed, per app, so `uninstall` can put it back:
each file's original bytes (or that it didn't exist), a digest of what
install wrote, and old values of settings.

## Owns
- `sys/record/`; at run time `<XDG_STATE_HOME>/huewire/install/<app>/`
  (`<app>`: a target name, as the config gives it): `manifest` and `orig.<i>` copies

## Publishes (`sys/record/record.h`)
- `t_record_entry`: `path` (a file; "" for a setting with no file, as
  spicetify's launch flags), `existed`, `has_orig` (orig.<i> holds its
  bytes), `wrote` (sha256 hex of the bytes install left, "" none),
  `nvalue` and `value[RECORD_VALUES_MAX]` (`key`, `old`, `had`: whether
  there was an old value).
- `t_record`: `count`, `entry[RECORD_ENTRIES_MAX]`, `ndir`,
  `dir[RECORD_DIRS_MAX]` (folders install found missing).
- `t_err record_load(const char *app, t_record *out)`: no record: count 0,
  ERR_OK.
- `t_err record_save(const char *app, const t_record *r)`: the manifest
  (`files_write`: atomic, only when the bytes change).
- `t_err record_keep(const char *app, uint32_t i, const char *data, size_t
  len)`: writes `orig.<i>`. `t_err record_original(const char *app, uint32_t
  i, t_text *out)`: reads it back.
- `t_err record_drop(const char *app)`: removes the app's folder (and
  `install/` when it is then empty). None: ERR_OK.
- The manifest (FLOW-7, plain text): per entry `file <path>` (or `file`
  alone), `existed yes|no`, `orig yes|no`, `wrote <hex>` (when set), then
  `value <key> <old>` or `value <key>` (no old value) lines. The rest of
  a line after the key is the value as given (spaces kept). `dir <path>`
  lines come before the first `file` line.

## Uses
- `core/types.h`, `core/text/`; `sys/paths/` (XDG_STATE_HOME),
  `sys/files/`

## Behaviours (QA tests each one, in a session)
- **B1** save then load gives the record back: paths and values with
  spaces, UTF-8, `#`; an entry with no file; RECORD_ENTRIES_MAX entries.
- **B2** keep then original gives the bytes back exactly: empty, NUL
  bytes, CRLF, 1 MiB (the cap: more is ERR_NO_SPACE).
- **B3** drop removes the folder; load after drop: count 0; drop twice:
  ERR_OK. Two apps' records don't touch each other.
- **B4** An app name with `/`, empty or `..`; a manifest not in the
  format, a line too long, too many entries
  or values: ERR_BAD_INPUT, `out` count 0.
- **B5** dirs: save then load gives `ndir` and every `dir` back (none,
  one, RECORD_DIRS_MAX); more, or a `dir` after a `file`: ERR_BAD_INPUT.

## Rules here
- sys: the Code Book (14.10, 14.13).

## Done when
- `ctest --test-dir build -R '^sys/record/'` and `make check` pass; only
  sys/record/ and tests/sys/record/ change
