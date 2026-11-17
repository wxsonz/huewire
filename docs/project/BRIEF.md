# BRIEF.md: huewire, as planned before the team existed

> Written by the human and Claude on 2026-11-14, before `sclaude setup`.
> The architect and the manager start from it: the mission, the first
> goals and `PROJECT.md` come out of it. What it says the human decided
> is decided (LOOP-7); what it calls open goes back to the human.

## What huewire is

Pick any of ~900 terminal colour themes, scroll through them live across
the whole desktop, and every app gets a readable version of the theme,
using the app's official port of it when one exists.

It is the rewrite of `~/_dot/ghostty_colour_sync` (gcs below), a Python
tool that reads the active Ghostty theme and recolours tmux, yazi, nvim,
Hermes skins, Claude Code themes, KDE Plasma, fuzzel, mako and Spotify
from it. huewire turns that around: huewire holds the chosen theme, and
Ghostty becomes one more app it recolours.

## What the human decided

| Decision | Why |
|---|---|
| The name is huewire. | one hue, wired to every app; free on AUR, PyPI and crates.io (GitHub not checked) |
| huewire, not Ghostty, is the source of truth. | everything depended on Ghostty's config; a picker can't be built on that |
| The engine is C, the window is QML, with a thin C++ bridge. | the human writes C; Python starts in ~100 ms per command, too slow for a preview on every scroll step |
| It runs on any Linux desktop, not just KDE. | the human plans more apps like it; hence the `desktop` kind (R-016) |
| Live preview while scrolling through themes. | "so I can just scroll through them all easily" |
| Browse order (2026-11-17): dark/light, then tint **buckets** with hue order inside each; the neutral bucket split **warm / cool**. | neighbours look alike while scrolling, and the groups still have names |
| Browse **all** themes, favourites and recent on top (seeded from Ghostty's commented-out themes), with a hide action. | nothing to curate up front |

## Where the themes come from

Ghostty doesn't make its themes. It bundles
[mbadolato/iTerm2-Color-Schemes](https://github.com/mbadolato/iTerm2-Color-Schemes)
(MIT; each theme also has its own licence, listed in upstream
`licenses.yml`). A theme is 22 colours: palette 0-15, background,
foreground, cursor, cursor text, selection background and foreground, in
Ghostty's `key = value` format (`/usr/share/ghostty/themes/`, 819 files
in Ghostty 1.4.0; upstream has 912). gcs already parses that format
(`gcs/extract.py: parse_lines`).

The theme library is: Ghostty's bundled folder, `~/.config/ghostty/themes`,
and a folder of huewire's own. Other sources (base16/base24, Gogh, a
wallpaper) can come later: the engine shouldn't care where 22 colours
come from.

## What gcs already got right (port it)

- **Roles, not ANSI names.** From the 22 colours, gcs derives `surface0-2`,
  `overlay`, `muted`, `subtle`, `accent`, `on_accent`, the six accents plus
  `orange`, and tinted backgrounds, by mixing in OKLab, and pushes any
  text colour that falls short to WCAG 4.5:1 (fg) or 3:1 (accents,
  muted). Its tests check all 819 themes pass. (`gcs/scheme.py`,
  `gcs/colour.py`)
- **The nvim mapping is measured.** `research/` dumped 24 official nvim
  colour schemes and attributed each highlight group to a palette slot or
  a bg-fg mix (`gcs/data/mapping.json`, 17 hand overrides in
  `overrides.json`, findings in `research/findings.md`). The research
  stays Python (an offline tool); its tables become C data at build time.
- **Official ports first.** 19 themes have an installed nvim port with a
  matching palette (`gcs/data/tier1.json`); then that port is used, else
  the generated scheme.
- **Include files, never the user's configs.** gcs writes its own files
  and adds one include line on `install`.
- **Per-target reload tricks worth keeping:** KDE's two alternating slots
  (Plasma won't re-apply the active scheme), Spotify recoloured live over
  its DevTools port (9223), Hermes skins with `keep` keys per agent, one
  Claude Code theme per account with its own mascot colour.

Read gcs's `readme.md` and `spec.md` for the whole design; its targets are
in `gcs/targets/`, one module each.

## The shape of huewire

```
GUI (QML) / other UIs ──► huewire CLI (C) ◄── scripts, bars, widgets
          │ in process          │
          ▼                     ▼
   core: theme parsing, roles, rendering every target's files (pure C)
   sys:  XDG paths, atomic writes, the state file, reloads, desktop parts
```

- **State:** the chosen theme (or a light/dark pair) in
  `$XDG_STATE_HOME/huewire/`.
- **The command** (DESK-4): `huewire list --json` (name, dark or light,
  tint, family, bg/fg and the 16 swatches), `set <name>`,
  `set --light A --dark B`, `preview <name>`, `revert`, `current`,
  `next` / `prev`, `install` / `uninstall`.
- **Targets:** every gcs target, plus **Ghostty**: write the 22 colours to
  an include file (`config-file = ?<file>` in Ghostty's config, its
  `theme =` line removed), then reload Ghostty through its D-Bus action:
  `com.mitchellh.ghostty`, `/com/mitchellh/ghostty`,
  `org.gtk.Actions.Activate("reload-config")` (listed on this machine, not
  yet triggered). That replaces gcs's `pkill -USR2`.
- **Desktop parts** (DESK-6): KDE as today; later GNOME (gsettings
  `color-scheme`, `accent-color`), GTK (`gtk-3.0/gtk.css`,
  `gtk-4.0/gtk.css`), the portal's light/dark and accent.

## Live preview (measured 2026-11-14, in gcs)

| Step | Time |
|---|---|
| Python start + import gcs | ~100 ms (bare Python 19 ms) |
| `ghostty +show-config` (huewire won't need it) | 38 ms |
| parse a theme + build its roles | < 1 ms |
| render tmux, yazi, nvim, claude, fuzzel, mako, spicetify | ~4 ms together |
| render hermes / kde (kde reads Plasma's state) | 17 ms / 43 ms |
| all 819 themes in process (parse, roles, tmux, nvim) | 1.9 s, 2.4 ms each |
| reload tmux / mako | 7 ms / 5 ms |
| a whole sync with the KDE apply | 0.78 s |

The maths is cheap; reloads are not. So three tiers:
1. **every scroll step:** Ghostty, tmux, nvim, Claude Code, mako, and
   Spotify's live CSS when it runs with the port
2. **after ~0.4 s without scrolling:** KDE (every Qt app repaints) and its
   wallpaper, Hermes
3. **on Enter:** save the state, Spotify's file patch (slow), yazi

Esc goes back to the theme the browse started from. The window computes
all themes' roles at start (expected tens of ms in C, not measured).

## Browsing 819 themes (measured)

- **Dark / light** first: 635 dark, 184 light (OKLab L of bg < 0.5).
- **Tint** second, the background's hue, since it fills the screen. Dark:
  neutral 375, blue 91, purple 68, cyan 25, red 20, orange 18, green 17,
  pink 16, yellow 5. Light: neutral 141, cream/yellow 34, others 9. (The
  cursor colour and the most saturated accent were tried too and group
  worse: the second makes almost everything "red".)
- **Family** as an order inside a group, not a level: a name heuristic
  finds 93 families covering 257 themes, 562 singletons, and families
  cross dark/light and tint (Catppuccin: Latte light, Frappe and Macchiato
  blue, Mocha purple). A key jumps to a theme's sibling on the other side
  (Mocha ↔ Latte), which also makes the light/dark pair.
- **Favourites and recent** on top. Seed: the themes commented out in
  `~/.config/ghostty/config` (Terminal Basic, Rose Pine Dawn, Terminal
  Basic Dark, Rose Pine, Ayu Mirage, Ayu, Catppuccin Mocha, Duskfox,
  Embark, Dracula, Kanagawa Wave, Kanso Mist). A hide action for the rest.

Scripts for these numbers (scratch, may be gone):
`/tmp/claude-1000/-home-wxz--dot/08be75a9-28eb-4a67-9691-ebfce053c1e8/scratchpad/`
`groups.py`, `timing.py`, `inproc.py`, `kde_sim.py`.

## How it differs from what exists

| Tool | Colours from | Apps get them by |
|---|---|---|
| wallust | a wallpaper or a Gogh catalogue | templates; each author adjusts colours by hand |
| pywal16, matugen | a wallpaper | templates |
| tinty (base16/24) | ~250 schemes with meaning-labelled slots | template repos, hooks |
| Stylix | base16 | a NixOS rebuild |
| Omarchy | ~15 themes | hand-written files per app per theme; Hyprland only |
| kitty / Ghostty pickers | their catalogues | live preview of the terminal only |

huewire's difference: it translates instead of pasting (derived,
contrast-checked roles make the whole iTerm2 library usable for a
desktop); mappings measured from official themes; official ports when
they exist; the whole desktop as the live preview with revert; light/dark
pairs; only its own files; any desktop. Its weak spot is fewer apps than
the template ecosystems: a later goal is templates written in roles
(`{{surface1}}`, `{{muted}}`), so one template works for every theme.

## Porting safely

- **gcs is the reference.** A ported target is done when its output is
  byte-for-byte gcs's for all 819 themes. Run gcs's `render()` functions,
  never `write()` or `reload()`, in a Python process whose `HOME` and
  `XDG_*` point at a temporary folder **before** `gcs` is imported (its
  target paths are computed at import), with `kde.render(..., active=...)`
  given so it doesn't call `kreadconfig6`, and a temporary
  `config.toml`. `gcs/__main__.py` is not part of the reference.
- **gcs keeps running until huewire replaces it.** `gcs.path` (a systemd
  user unit) syncs on every Ghostty config change and writes the same
  files huewire will. Until the cutover goal, huewire writes only inside
  test sessions. The cutover (disable `gcs.path`, switch Ghostty to the
  include file) is the human's to approve: it changes the live desktop.
- **Real effects of a sync on this machine** (all go through the recorded
  exec function, DESK-8): `tmux source-file`; Ghostty's reload;
  `plasma-apply-colorscheme`, `plasma-apply-desktoptheme`; `qdbus6
  org.kde.plasmashell ... evaluateScript` and `busctl ... setWallpaper`
  (wallpaper); `makoctl reload`; `spicetify config/refresh/backup apply`
  and the DevTools WebSocket on 127.0.0.1:9223; file writes into
  `~/.claude*/themes/`, `~/.hermes/profiles/*/skins/`, `~/.config/{tmux,
  yazi,nvim,fuzzel,mako,spicetify}`, `~/.local/share/{color-schemes,
  plasma/desktoptheme}`.

## gcs bugs not to port

1. **KDE ignores a switch back to the previous theme.** Theme X (slot A),
   then Y (slot B), then X again: slot A already holds X, nothing is
   written, and `reload()` applies the slot with the newest mtime, B. The
   desktop stays on Y. A failed `plasma-apply-*` is likewise never
   retried. Fix: apply the slot `write` chose, not the newest by mtime.
   (Reproduced with Plasma mocked: `kde_sim.py`.)
2. **Running nvims don't reload when the mapping changes**, only when the
   scheme does: the digest covers the scheme alone.
3. **A misspelled `accent` silently becomes blue** (`scheme.py:66`).
4. **Ghostty `config-file` includes** are neither watched nor read on
   the light/dark path.
5. Docs: the spicetify target never restarts Spotify (the readme says it
   does); 819 themes, not 463.

Also: `hermes_dark_theme` only applies while Ghostty's theme is light; on a
dark theme the light side is derived.

## Milestones (the first goals; START-1 to START-6 decide the details)

| # | What | Done when |
|---|---|---|
| M1 | the top (DESK-3, START-2), then core: colour maths, theme parsing, roles, `huewire dump` | matches gcs's roles for all 819 themes |
| M2 | the targets, one goal each: tmux, yazi, nvim, claude, fuzzel, mako, kde, hermes, spicetify, plus ghostty | byte-for-byte gcs, KDE bug fixed |
| M3 | state, the command (`set`, `preview`, `revert`, `list --json`...), `install` | the human approves the cutover from gcs |
| M4 | the QML window: a drawer where layer-shell exists, a window elsewhere | the human scrolls through themes live |
| M5 | GNOME, GTK and portal parts; templates in roles; more theme sources | runs on a second desktop |

## Open: for the human

1-3. Decided 2026-11-17 (above): buckets with hue inside, warm/cool
   neutrals, all themes with favourites first.
4. Bundle a theme library of huewire's own (licences per theme, upstream
   `--redistributable`), or read Ghostty's installed folder only?
5. Where the window lives: a drawer from a screen edge, a centred popup,
   or a panel widget (a Plasma widget would be a KDE-only extra, DESK-6)?
