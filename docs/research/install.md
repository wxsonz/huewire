# Research: install and uninstall per app (g-12)

> Read from gcs (`gcs/__main__.py` `cmd_install`, `targets/*.py`, `systemd/`, `pacman/`), 2026-11-17.
> Ran `gcs install` twice on copies (HOME and XDG under `mktemp -d`, a stub `spicetify` on PATH);
> never the real `~/.config`. (run) marks what I saw there; the rest is from the code.

RESULT    done; code unchanged
KEY FACTS
- gcs has NO `uninstall`. `gcs install` touches only tmux, yazi, fuzzel, mako, spicetify and two
  systemd user units, each when its target is in config `targets`. It records nothing (no backup).
- ghostty, claude, nvim, hermes, kde have no install step in gcs; the human does it (readme:
  `colorscheme ghostty`; Claude `"theme": "custom:ghostty"`; Hermes `skin:`). Ghostty was gcs's
  input, so huewire's Ghostty line is new (BRIEF: `config-file = ?<file>`).
- "Already installed" is a substring test, `LINE in text`: a commented-out copy counts.

## 1. Per app (gcs; then huewire)
tmux  `~/.tmux.conf`, created if missing (not XDG; tmux 3.8 loads it AND `~/.config/tmux/tmux.conf`,
  run, so an XDG user gets a second file). Appends `rstrip("\n") + "\n\n# colours follow Ghostty
  (ghostty_colour_sync)\n" + "source-file -q ~/.config/tmux/ghostty-colours.conf\n"`, last so it
  wins. A new file starts `\n\n# colours...`. Idempotent (run). `rstrip` loses trailing blank lines
  and a missing final newline. huewire: `huewire.conf` (pair: `-light`, `-dark`), same line, new name.
ghostty  no gcs install; its systemd path unit runs `pkill -USR2 -f "^([^ ]*/)?ghostty( -|$$)"`.
  huewire writes `ghostty/huewire.conf` (pair: `huewire-light`, `huewire-dark`) and reloads with
  `gdbus call --session --dest com.mitchellh.ghostty --object-path /com/mitchellh/ghostty --method
  org.gtk.Actions.Activate reload-config [] {}`. Install = one `config-file = ?<abs>/huewire.conf`
  line in `~/.config/ghostty/config` (or `config.ghostty`). `ghostty +show-config` (run): explicit
  colours beat `theme =` in either order; an included `theme = light:..,dark:..` beats the main
  file's `theme =` (last wins). So BRIEF's "remove the `theme =` line" is not needed: keep the
  user's line, and uninstall is exact. A `?` path that is missing is ignored.
mako  `~/.config/mako/config`. Prepends `# colours follow Ghostty (ghostty_colour_sync)\n
  include=~/.config/mako/ghostty-colours\n\n` to ALL text (global scope; later criteria still win).
  Idempotent (run). The 3-line prefix is exact to cut. Warns if global colour keys exist.
  Reload `makoctl reload` ("makoctl not found" is a message). huewire: `mako/huewire`.
fuzzel  `~/.config/fuzzel/fuzzel.ini`. Puts `include=~/.config/fuzzel/ghostty-colours.ini` right
  after `[main]` (regex `^\[main\]\s*$`, count 1), else on top (keys before a header are `[main]`).
  Warns if its own `[colors]` exists. No reload. huewire: `fuzzel/huewire.ini`.
yazi  `~/.config/yazi/theme.toml`. Replaces the whole `[flavor]` section (up to the next `^[`) with
  `[flavor]\ndark = "ghostty-dark"\nlight = "ghostty-light"\n` (single: both `"ghostty"`) + a blank
  line, else prepends it. Idempotent (run), but the old section's other keys and comments are
  dropped (run: `use`, `# note`, `dark = "a"` gone). No reload. huewire: flavors `huewire.yazi`, or
  `huewire-light.yazi` + `huewire-dark.yazi`.
claude  no gcs install. Writes `<account>/themes/ghostty.json` per existing account dir
  (`claude_accounts`, default `~/.claude`). huewire: `themes/huewire.json`, setting
  `custom:huewire`. UNSURE where Claude Code keeps `theme` (`.claude.json` or `settings.json`) and
  whether it rewrites that file itself: confirm before g-12 edits it. Uninstall = the old value.
nvim  no gcs install. Writes `nvim/lua/ghostty_palette.lua`, `colors/ghostty.lua`; the user adds
  `colorscheme ghostty` to init.lua. huewire: `lua/huewire_palette.lua`, `colors/huewire.lua`,
  `<cache>/huewire/nvim-stamp`. init.lua is a program: print the line, never edit it.
hermes  no gcs install. Rewrites `colors`, `dark_colors`, `light_colors` inside the user's own
  `<hermes-home>/skins/<skin>.yaml` (skin from config or `config.yaml` `skin:`), keeping the rest.
  No line to add. The first sync loses the original bytes: needs a copy. Tag line changes name.
spicetify  (a) EVERY install: `spicetify -q config spotify_launch_flags --remote-debugging-port=9223`
  (run: logged twice); the return code is ignored, and a missing `spicetify` raises
  `FileNotFoundError` (code: no try), aborting install after tmux/yazi/fuzzel/mako. It rewrites
  `config-xpui.ini`; the old value is never read. (b) copies `/usr/share/applications/spotify.desktop`
  to `~/.local/share/applications/spotify.desktop`, first `Exec=spotify ` -> `Exec=spotify
  --remote-debugging-port=9223 ` (run: `Exec=spotify --uri=%u` -> `Exec=spotify
  --remote-debugging-port=9223 --uri=%u`), unless the copy has the flag. A user's own copy without
  the flag is overwritten; with no `Exec=spotify ` it says "wrote" and rewrites each time.
  (c) `pacman/spicetify.hook` is NOT done by install: the human runs `sed "s/@USER@/$USER/" ... |
  sudo tee /etc/pacman.d/hooks/spicetify.hook`; its Exec `chmod -R a+wr /opt/spotify && runuser -u
  USER -- sh -c "spicetify -q clear; spicetify -q -n backup apply"` has no gcs name in it.
  Reload: `spicetify -q -n config current_theme huewire color_scheme huewire`, then `spicetify -q -n
  refresh` or `backup apply`. huewire: `Themes/huewire`, scheme `huewire`.
kde  no gcs install. First `write` saves the scheme/style in use to `<cache>/ghostty_colour_sync/
  kde-previous-{scheme,style}` (only when not a slot; style "" saved as `default`); `reload` only
  prints an undo hint. Applies with `plasma-apply-colorscheme <slot>` and `plasma-apply-desktoptheme
  <slot>` (they rewrite KDE's `kdeglobals`/`plasmarc`). `kde_wallpaper` sets a colour via qdbus6/
  busctl and keeps no record of the old wallpaper. huewire: `HuewireA`/`HuewireB`, cache `huewire/`.
systemd (gcs only)  writes `~/.config/systemd/user/gcs.path`, `gcs.service` (`@REPO@` filled in) with
  write_if_changed; the human enables them. No uninstall. Not an app; huewire needs its own call.

## 2. Bugs and odd behaviour of gcs install
1. fuzzel: `\s*$` eats the newline after `[main]`: `[main]\n\nterminal=foot` becomes `[main]\n
   include=...\nterminal=foot` (run): the blank line is lost. Use `^\[main\][ \t]*$`, insert after `\n`.
2. yazi: the section swap drops the user's other `[flavor]` keys and comments.
3. Substring idempotence: `# include=...` or the line in another section passes. Test whole
   lines outside comments (mako: global scope only).
4. spicetify: uncaught `FileNotFoundError`; config call every run; user's desktop copy overwritten.
5. tmux: creates `~/.tmux.conf` although the user's file may be `~/.config/tmux/tmux.conf`.
6. A failing target stops install midway: no rollback, no report of what was done.
7. `build_schemes` (live `ghostty +show-config`) only to name yazi's flavors; huewire has `sys/state`.
8. Targets that are off are skipped silently; uninstall must undo every recorded app, not only
   the ones now on.

## 3. What a byte-exact reversible install needs (g-12 DONE WHEN)
- Per app a pure `plan(old bytes | absent) -> new bytes` in core, tested on copies; `sys` reads,
  writes atomically (`sys/files`, only when bytes change) and keeps the record.
- Install twice = once: plan(plan(x)) == plan(x), on whole lines. Install then uninstall = the
  original bytes, including an absent file, no final newline and CRLF.
- Before the first change copy each file's bytes (and whether it existed; empty differs from
  absent) to `$XDG_STATE_HOME/huewire/install/<app>/` with a manifest. Uninstall restores them if
  the file still equals what install wrote; else it removes only our line(s) and says so. Needed
  for tmux, yazi, spicetify (old flag, user's desktop file), Claude and Hermes; mako and the
  `config-file` line can be cut exactly.
- Uninstall also deletes huewire's generated files (`huewire.conf`, `huewire.ini`, `mako/huewire`,
  flavors, `themes/huewire.json`, nvim's 3, `HuewireA/B`, kde svgz) and empty folders it made; KDE:
  re-apply `kde-previous-*` first, or Plasma loses its active scheme.
- Outside processes only via `sys/exec`: `spicetify -q config spotify_launch_flags <flag>` (read
  the old value first with the same command, no flag), `makoctl reload`, `plasma-apply-*`,
  gdbus. A missing tool is a message. No sudo: print the pacman hook, never write it.
- Uninstall twice = once: no line or no record is not an error.

## 4. Table
| app | file | line | idempotence check | reversible |
|---|---|---|---|---|
| tmux | `~/.tmux.conf` | `source-file -q ~/.config/tmux/huewire.conf` (+comment, last) | substring | n (rstrip; record) |
| ghostty | `~/.config/ghostty/config` | `config-file = ?<dir>/ghostty/huewire.conf` | whole line (new) | y (line only) |
| mako | `~/.config/mako/config` | `include=~/.config/mako/huewire` (top, +comment) | substring | y (exact prefix) |
| fuzzel | `~/.config/fuzzel/fuzzel.ini` | `include=~/.config/fuzzel/huewire.ini` (after `[main]`) | substring | n (blank line lost; fix 1) |
| yazi | `~/.config/yazi/theme.toml` | `[flavor]` dark/light = `huewire[-dark/-light]` | new text == old | n (section replaced; record) |
| claude | Claude Code config (UNSURE) | `"theme": "custom:huewire"` | none in gcs | n (old value; record) |
| nvim | none (init.lua is the user's) | `colorscheme huewire` (printed only) | n/a | y (delete 3 files) |
| hermes | `<home>/skins/<skin>.yaml` | colour blocks, no line | blocks equal | n (copy at first sync) |
| spicetify | `config-xpui.ini`, `~/.local/share/applications/spotify.desktop` | `--remote-debugging-port=9223` | desktop: flag in copy; config: none | n (old flag, user's copy) |
| kde | `kdeglobals`, `plasmarc` via `plasma-apply-*` | none | `kreadconfig6` value | y (re-apply `kde-previous-*`); wallpaper n |
