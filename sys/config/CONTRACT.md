# CONTRACT: sys/config/

## Job
Loads the user's config file and resolves its folders.

## Owns
- `sys/config/`

## Publishes (`sys/config/sysconfig.h`)
- `t_err config_load(t_config *out, t_text *err)`: reads
  `<XDG_CONFIG_HOME>/huewire/config.toml`, parses it (`config_parse`),
  then for each account turns a leading `~/` (or a lone `~`) into
  `$HOME`, and sets `exists` when the folder is a directory (a link to
  one counts).

## Uses
- `core/types.h`; `core/text/`; `core/config/`; `sys/paths/`

## Behaviours (QA tests each one, in a session)
- **B1** No config file: the defaults, `~/.claude` resolved under
  `$HOME`, ERR_OK.
- **B2** A file: what `config_parse` gives, folders resolved; `exists`
  true only for folders that are there.
- **B3** A file `config_parse` refuses: its error and `err` line;
  `out` holds the defaults.
- **B4** A file that can't be read, or over 1 MiB: ERR_IO or
  ERR_BAD_INPUT, `err` names the path.
- **B5** A `~` dir with HOME unset, or a resolved dir too long for
  PATH_MAX_LEN: ERR_BAD_INPUT, `err` names it.

## Rules here
- sys: kinds/desktop/worker.md. Reads only; frees on every path.

## Done when
- `ctest --test-dir build -R '^sys/config/'` passes; `make check` passes
- `team/bin/scope <worktree> <base> sys/config/`
