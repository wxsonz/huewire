# huewire

One terminal colour theme, wired to every app on the desktop.

Pick any of the ~900 terminal themes Ghostty ships (or a light/dark pair), scroll through them with a
live preview, and huewire recolours Ghostty, tmux, yazi, nvim, Claude Code, fuzzel, mako, KDE Plasma,
Hermes, Spotify (Spicetify) and Discord (Vesktop) to match. From a theme's 22 colours it derives
contrast-checked roles (`surface1`, `muted`, `accent`...) and writes each app's own config format,
or uses the app's official port of the theme when one exists.

<!-- screenshot: docs/screenshot.png -->

## Requirements
- Linux, CMake 3.25+, a C17 compiler, zlib
- For the picker window: Qt 6.5+ (Quick); LayerShellQt optional
- Themes in Ghostty's format: Ghostty's own (`/usr/share/ghostty/themes`), or files in
  `~/.config/ghostty/themes` or `~/.local/share/huewire/themes`

## Build and install
```sh
make build          # build/cli/huewire and build/gui/huewire-window
make build-nogui    # the command only, without Qt
make install        # both, plus a launcher entry, into ~/.local
```

## Use
```sh
huewire install                    # hook each app's config up to huewire (huewire uninstall undoes it)
huewire list                       # themes in browse order: dark, then light, by tint
huewire set "Catppuccin Mocha"     # recolour everything
huewire set --light "Catppuccin Latte" --dark "Catppuccin Mocha"
huewire next / huewire prev        # step through themes
huewire preview <theme>            # try one without keeping it; huewire revert goes back
huewire fav|hide <theme>           # favourites go on top, hidden ones leave the list
huewire-window                     # the picker: scroll and every app follows live
```
`huewire` with no arguments prints every command.

Every file huewire changes is recorded first (under `~/.local/state/huewire/`), so `huewire uninstall`
puts each app's config back as it was.

## Check
```sh
make check          # -Werror build, every test, ASan/UBSan, qmllint, style and size checks
ctest --test-dir build -R '^core/colour/'   # one folder's tests
```

## Layout
- `core/` pure C: colour maths, theme parsing, one renderer per app (no files, no OS)
- `sys/` the parts that touch the system: theme library, install records, applying, reloading apps
- `cli/` the `huewire` command; `gui/` the QML picker and its thin C++ bridge
- `tests/` one test per behaviour, by folder; `decisions/` why things are the way they are

Each folder's `CONTRACT.md` says what it owns, publishes and guarantees.

## Credits
The themes are [mbadolato/iTerm2-Color-Schemes](https://github.com/mbadolato/iTerm2-Color-Schemes) as
bundled with Ghostty (MIT; each theme has its own licence upstream). huewire reads them; it doesn't ship them.
