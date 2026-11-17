# g-13 the cutover from gcs: steps for the human

> Written 2026-11-18 from what gcs set up on this desktop. I only read it, with one
> slip: I ran a spicetify command that changed `current_theme`, and put it back to
> `Ghostty` (see the end). Every step below changes the real desktop, so you run it,
> and each has a way back. Do them in order; stop at any step that looks wrong.

## What gcs does now (read 2026-11-18)
- `gcs.path` (enabled, active) watches `~/.config/ghostty/config`; `gcs.service` sends
  Ghostty SIGUSR2, then runs `python3 -m gcs sync`. Ghostty's `theme = Kanagawa Wave`
  is the source of truth.
- Config `~/.config/ghostty_colour_sync/config.toml`: accent green; targets tmux, yazi,
  nvim, hermes, claude, kde, fuzzel, mako, spicetify, **css**; hermes fumika + fuka
  (keep list), `hermes_dark_theme = "Rose Pine"`, three claude accounts.
- Lines gcs added: `~/.tmux.conf` 34-35, `~/.config/mako/config` 1-2,
  `~/.config/fuzzel/fuzzel.ini` 1 and 3; yazi `[flavor]` = `ghostty`; claude x3
  `"theme": "custom:ghostty"`; nvim `init.lua` 29 (`ghostty_palette`) and 74
  (`colorscheme ghostty`); spicetify `current_theme Ghostty`, `color_scheme ghostty`;
  KDE slots `GhosttyA`/`GhosttyB` (gcs's previous: `BreezeDark`, style `default`).

## Steps
0. **Build and back up.** `make build`, then one tarball of every file the cutover can touch:
   ```
   tar czf ~/gcs-cutover-$(date +%F).tgz -C ~ .tmux.conf .config/ghostty .config/mako \
     .config/fuzzel .config/yazi .config/nvim .claude/settings.json .claude-b/settings.json \
     .claude-c/settings.json .hermes/profiles/fumika/skins .hermes/profiles/fuka/skins \
     .config/spicetify/config-xpui.ini .local/share/applications/spotify.desktop \
     .config/kdeglobals .config/plasmarc .config/ghostty_colour_sync
   ```
   Back: `tar xzf` it over `~`.
1. **Stop gcs.** `systemctl --user disable --now gcs.path`. From here a Ghostty theme
   change no longer recolours anything. Back: `systemctl --user enable --now gcs.path`.
2. **Your config, for huewire.** `mkdir -p ~/.config/huewire && cp
   ~/.config/ghostty_colour_sync/config.toml ~/.config/huewire/config.toml`, then take
   `"css"` out of `targets` (huewire has no css target, and refuses a config naming one).
   **Question:** what reads `~/.config/ghostty_colour_sync/palette.css`? If something
   does, say so: it becomes a new target or stays on gcs.
3. **KDE back on Breeze.** `plasma-apply-colorscheme BreezeDark && plasma-apply-desktoptheme
   default`. Then huewire records Breeze, not gcs's slot, as what to go back to.
4. **Take out gcs's lines** (gcs has no uninstall; do this before step 5 so huewire's
   record of your files has no gcs lines in it): `~/.tmux.conf` lines 34-35 (the comment
   and `source-file -q ~/.config/tmux/ghostty-colours.conf`), `~/.config/mako/config`
   lines 1-2 and the empty line after, `~/.config/fuzzel/fuzzel.ini` lines 1 and 3.
   Leave yazi, claude and spicetify: install sets those and records gcs's values.
5. **`build/cli/huewire install`.** Read every line it prints: one per app (`added ...`,
   `set ...`, `add colorscheme huewire to init.lua yourself`). Back: `huewire uninstall`
   (restores the bytes of step 4).
6. **nvim by hand.** In `init.lua`: line 29 `require, "ghostty_palette"` ->
   `"huewire_palette"`; line 74 `colorscheme, "ghostty"` -> `"huewire"`.
7. **`build/cli/huewire set "Kanagawa Wave"`.** Every app should look as it does now
   (same theme, same maths). Look at Ghostty, tmux, nvim, yazi, fuzzel, mako, a Claude
   Code session, Hermes, Spotify (`spicetify apply` once) and KDE.
8. **Try it.** `huewire next`, `prev`, `preview "Rose Pine" --tier live`, `revert`,
   `current`. Then the window when g-14 is in: `make install` (into `~/.local`), then
   type `huewire` in fuzzel; it opens as the drawer. Rerun `make install` after updates.
9. **Approve, or go back.** Back: `huewire uninstall`; undo step 6; restore step 0's
   tarball; `systemctl --user enable --now gcs.path`; `python3 -m gcs sync` in
   `~/_dot/ghostty_colour_sync`.
10. **After a week of approval:** delete gcs's files (`tmux/ghostty-colours.conf`,
    `mako/ghostty-colours`, `fuzzel/ghostty-colours.ini`, `yazi/flavors/ghostty.yazi`,
    nvim `lua/ghostty_palette.lua` and `colors/ghostty.lua`, each account's
    `themes/ghostty.json`, `spicetify/Themes/Ghostty`, KDE `GhosttyA`/`GhosttyB`,
    `~/.cache/ghostty_colour_sync`) and the two gcs units. I can list exact paths then.

## Not covered yet
- Ghostty no longer drives the theme: `huewire set` (or the window) does. A shortcut
  for the window is yours to bind in KDE's settings (APP-6: no key grabs).
- The pacman hook for spicetify was never installed here (`/etc/pacman.d/hooks` is
  missing); nothing to move.

## The slip (2026-11-18 05:59)
`spicetify config current_theme color_scheme spotify_launch_flags` (meant as a read)
set `current_theme = color_scheme` in `config-xpui.ini`. Put back at once with
`spicetify -q config current_theme Ghostty` (gcs's value); `color_scheme ghostty` and
the empty `spotify_launch_flags` were untouched. Spotify itself never saw it (no apply).
