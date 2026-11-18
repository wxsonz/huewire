# CONTRACT: sys/files/

## Job
Writes a generated file atomically, and only when its bytes change.

## Owns
- `sys/files/`

## Publishes (`sys/files/files.h`)
- `t_err files_write(const char *path, const char *data, size_t len,
  bool *changed)`: makes `path` hold exactly those bytes.
- `t_err files_same(const char *path, const char *data, size_t len,
  bool *same)`: whether `path` holds exactly those bytes (B6).

## Uses
- `core/types.h`; POSIX (`open`, `write`, `fsync`, `rename`, `mkdir`)

## Behaviours (QA tests each one)
- **B1** When `path` already holds exactly `data`: nothing is written (not
  even its mtime changes), `*changed` is false, ERR_OK.
- **B2** Otherwise the bytes go to a temporary file in the same folder
  (`.<name>.huewire-tmp`), which is synced and renamed over `path`;
  `*changed` is true. A reader never sees half a file.
- **B3** Missing parent folders are made (mode 0755); a file is made with
  mode 0644, and an existing file keeps its mode (both under the umask).
- **B4** When `path` is a link whose target differs, the link is replaced
  by a file of mode 0644 (gcs did the same: `Path.replace`); when the
  target already holds `data`, B1 holds.
- **B5** A path that is not absolute, a parent that can't be made, or a
  failed write or rename: ERR_BAD_INPUT (not absolute, PATH_MAX_LEN or
  longer, or a FIFO, which is never opened) or ERR_IO, no
  temporary file left behind, `path` as it was, `*changed` false.
- **B6** `files_same`: true only for a regular file (or a link to one)
  of exactly those bytes; a missing file, a folder or other bytes: false,
  ERR_OK; not absolute, too long or a FIFO: ERR_BAD_INPUT; unreadable: ERR_IO. Nothing changes.

## Rules here
- sys: the Code Book (14.10, 14.13); frees what it allocates on every path.

## Done when
- `ctest --test-dir build -R '^sys/files/'` and `make check` pass; only
  sys/files/ and tests/sys/files/ change
