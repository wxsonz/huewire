# CONTRACT: sys/install/settings/

## Job
install and uninstall for the apps whose own config holds a setting
(yazi, claude, vesktop), whose file is kept (hermes), whose state Plasma
keeps (kde), or that only get a marker (nvim): the rows
`sys/install/CONTRACT.md` describes.

## Owns
- `sys/install/settings/`

## Publishes (declared in `sys/install/install_internal.h`)
- `install_yazi`, `install_undo_yazi`: `theme.toml` `[flavor]` `dark` and
  `light` set to the saved choice's flavor names; old values recorded;
  a first install of a missing file is deleted again by uninstall.
- `install_claude`, `install_undo_claude`: each existing account's
  `settings.json` `"theme"` set to `custom:huewire`; no file or no key:
  `add "theme": ... yourself`.
- `install_vesktop`, `install_undo_vesktop`: `<config>/vesktop/settings/
  settings.json` `"enabledThemes"` gets `huewire.theme.css`
  (`vesktop_enable`); no file or no list: `add ... yourself`; uninstall
  takes only that entry out of a file edited since.
- `install_hermes`, `install_undo_hermes`: each skin file recorded with
  its bytes, never changed; uninstall puts those bytes back.
- `install_nvim`: a marker only (`add colorscheme huewire ... yourself`).
- `install_kde`, `install_undo_kde`: a marker; uninstall runs
  `plasma-apply-colorscheme` and `plasma-apply-desktoptheme` with
  `<cache>/huewire/kde-previous-scheme` and `-style` (style empty:
  `default`), then deletes those two files.
- `install_edit_*` (`t_edit`): open a file, note old values, record its
  first bytes before the first change, write new bytes.

## Uses
- `sys/install/files/`, `core/settings/`, `core/vesktop/`, `sys/record/`, `sys/state/`,
  `sys/files/`, `core/sha256/`

## Behaviours
- Tested through `sys/install/` (tests/sys/install/): B1-B6 there.

## Done when
- `ctest --test-dir build -R '^sys/install/'` and `make check` pass
