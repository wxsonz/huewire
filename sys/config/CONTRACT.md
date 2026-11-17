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
  one counts). Then the hermes skins (gcs's `skin_path`): skin[0]'s
  empty home becomes a non-empty `$HERMES_HOME`, else `~/.hermes`; every
  skin's home gets the same `~` rule; skin[0]'s empty skin becomes the
  first match of gcs's multi-line `^\s*skin:\s*([A-Za-z0-9_-]+)` (`\s`
  spans newlines) in `<home>/config.yaml` (a file or a link to one, read
  up to 1 MiB); with none, skin[0] is dropped and the others move down.
  So is skin[0] when its home would be the default `~/.hermes` and HOME
  is unset (not an error: a `~` home the user wrote is, B5).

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
- **B6** The hermes skins as above: HERMES_HOME used only when
  hermes_home is unset; config.yaml's skin used only when hermes_skin is
  unset; no name anywhere drops skin[0]; extra skins keep their order.
- **B5** A `~` dir with HOME unset, or a resolved dir too long for
  PATH_MAX_LEN: ERR_BAD_INPUT, `err` names it.

## Rules here
- sys: the Code Book (14.10, 14.13). Reads only; frees on every path.

## Done when
- `ctest --test-dir build -R '^sys/config/'` passes; `make check` passes
- only sys/config/ changes (in a swarm: the task's OWN line)
