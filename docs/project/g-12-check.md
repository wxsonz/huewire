# g-12 install and uninstall: its check

> Task 031-g12-check. Run on main, change no code, record pass/fail with the last lines.
> Every step ran on copies: HOME and every XDG folder under a `mktemp -d` folder T;
> the real `~/.config` was not touched.

DONE WHEN  1. make check
           2. a throwaway session (HOME and every XDG folder under T; XDG_DATA_DIRS as it is;
              HUEWIRE_RECORD set): a config.toml with every target on; app configs that look
              real; `sha256sum` of every file
           3. `huewire install` twice: the second prints only `already installed`; sha256 of
              every file after the first = after the second
           4. `huewire set "Kanso Ink"`, then `huewire uninstall`: every app file's sha256
              equals step 2's; files install made are gone; uninstall again changes nothing
           5. install, edit tmux's file by hand, uninstall: the edit stays, the huewire
              lines are gone

## Results (2026-11-18, branch swarm/031-g12-check at 34d9447 = main + 030-cli-install; no code changed)

Step 1: RESULT: pass
`make check` exit 0: the build with -Werror, `100% tests passed out of 366` (twice: the
normal build and the ASan/UBSan build), lint, columns, style, sizes. Two tests skipped
(`sys/library/B6_list_819_names_under_20_ms`, `sys/recolour/B6_live_default_targets_under_30_ms`:
the timing tests, as before).
```
lint: no GUI built, nothing to lint
columns: pass
style: pass
tests/lib/sizes
sizes: pass (46 contracts)
```

Step 2: RESULT: pass
T=`/tmp/g12check.XXXXXX`; HOME=T/home, XDG_CONFIG_HOME=T/config, XDG_DATA_HOME=T/data,
XDG_STATE_HOME=T/state, XDG_CACHE_HOME=T/cache, XDG_RUNTIME_DIR=T/runtime,
HUEWIRE_RECORD=T/record; XDG_DATA_DIRS left as it is
(`~/.local/share/flatpak/exports/share:/var/lib/flatpak/exports/share:/usr/local/share:/usr/share`).
`config/huewire/config.toml`: `targets = [tmux, ghostty, mako, fuzzel, yazi, claude, nvim,
hermes, spicetify, kde]`, `hermes_home`, `hermes_skin = "a"`. The app files:
- `~/.tmux.conf`: two lines, no final newline
- `fuzzel/fuzzel.ini`: `[main]`, an empty line, `font=...`, a `[colors]` section
- `mako/config`: global `font=`, then `[urgency=high]` with a `border-color`
- `yazi/theme.toml`: comments, `[manager]`, a `[flavor]` with `use`, `dark`, `light` and
  `# note`, then `[status]`
- `~/.claude/settings.json`: `"theme": "dark"` and `"model"`
- `ghostty/config`: CRLF lines
- `~/.hermes/skins/a.yaml` (a skin with `ui_accent`); `nvim/init.lua`
- `data/applications/spotify.desktop`: `Exec=spotify --uri=%u`
```
3757d542...  config/fuzzel/fuzzel.ini
eef7698b...  config/ghostty/config
663335b2...  config/huewire/config.toml
8bc9c924...  config/mako/config
80e5daff...  config/nvim/init.lua
5a9d3f59...  config/yazi/theme.toml
b21b67ae...  data/applications/spotify.desktop
f43568ec...  home/.claude/settings.json
0445e617...  home/.hermes/skins/a.yaml
b585ddce...  home/.tmux.conf
```

Step 3: RESULT: pass
First `huewire install`, exit 0: one line per app, then `huewire: installed; run huewire set
<theme> to recolour`. It changed 7 files (tmux, ghostty, mako, fuzzel, yazi, claude,
spotify.desktop); nvim and hermes are not edited (`add colorscheme huewire to init.lua
yourself`, `kept as it is`), kde has nothing at install.
Second install, exit 0, only:
```
tmux: already installed
ghostty: already installed
mako: already installed
fuzzel: already installed
yazi: already installed
claude: already installed
nvim: already installed
hermes: already installed
spicetify: already installed
kde: already installed
[exit 0]
```
`sha256sum` of every file under config, home and data after the first = after the second
(`cmp` of the two lists: equal).

Step 4: RESULT: pass
`huewire set "Kanso Ink"` exit 0 (wrote every target's files; the outside tools were only
recorded). Then `huewire uninstall`, exit 0: each app `restored` its file and `removed` the
files huewire wrote (the last lines):
```
kde: put back default
kde: removed .../data/color-schemes/HuewireA.colors
kde: removed .../data/plasma/desktoptheme/HuewireA/metadata.json
kde: removed .../data/plasma/desktoptheme/HuewireA/colors
kde: removed .../data/plasma/desktoptheme/HuewireA/plasmarc
[exit 0]
```
- the sha256 list of every file in config, home and data equals step 2's (`cmp`: equal):
  the no-final-newline tmux file, the CRLF ghostty file, the yazi file with its comments
  and other keys, the empty line after `[main]`, claude's `"theme": "dark"` and the
  original spotify.desktop are back; the 14 files `set` made (tmux, ghostty, mako,
  fuzzel, nvim x2, spicetify x2, yazi x2, kde x3 and claude's theme json) are gone
- the second `huewire uninstall`: exit 0, no output, the same sha256 list.

Step 5: RESULT: pass
`huewire install` (exit 0), then `printf '# my hand edit\n' >> ~/.tmux.conf`:
```
set -g mouse on
set -g base-index 1
# colours by huewire (huewire uninstall removes these lines)
source-file -q T/config/tmux/huewire.conf
# my hand edit
```
`huewire uninstall` exit 0, first line:
`tmux: T/home/.tmux.conf changed since install: took out huewire's lines only`; the other
apps `restored` their files. tmux's file after it (`cat -A`):
```
set -g mouse on$
set -g base-index 1$
# my hand edit$
```
The edit stays, the comment and the `source-file` line are gone.

## Not failures, but seen
- **Empty folders stay.** After step 4, no file differs, but folders install or set made are
  left empty: `nvim/colors`, `nvim/lua`, `tmux`, `yazi/flavors`, `spicetify/Themes`,
  `data/color-schemes`, `data/plasma/desktoptheme`, `~/.claude/themes`, `cache`. The contract
  (sys/install B6) removes only then-empty folders named `huewire*`, so this is as written;
  g-12's DONE WHEN is about bytes of files. `state/huewire/state` (the saved choice from
  `set`) also stays: `uninstall` doesn't touch it.
- **spicetify's old value is untested for a real value.** With HUEWIRE_RECORD set,
  `spicetify -q config spotify_launch_flags` reads nothing, so the recorded old flag, theme and
  scheme were empty, and uninstall wrote `spotify_launch_flags '' current_theme ''
  color_scheme ''` (recorded). The restore of a non-empty value is covered only by the
  `sys/install` tests.
- **kde**: the session had no active scheme, so only `kde-previous-style` was saved and uninstall
  ran `plasma-apply-desktoptheme default`; no `plasma-apply-colorscheme` call at uninstall.
- The throwaway folder `/tmp/g12check.*` is left in /tmp (the cleanup was not run).
