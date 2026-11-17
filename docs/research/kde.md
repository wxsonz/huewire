# Research: KDE target (g-09)

> worker-1's v1 research report, 2026-11-17, kept from the team's mail at the move to v2.

TASK      research-kde
RESULT    done
FILES     none (research only)
1. FILES READ & WRITTEN (paths, format, rendered vs kept)
   Reads: $XDG_CONFIG_HOME/ghostty_colour_sync/config.toml (TOML);
   /usr/share/plasma/desktoptheme/default/{widgets,opaque/widgets,translucent/widgets,solid/widgets}/panel-background.svgz
   (gzip XML, only when kde_panel_shadow=false and present); existing target
   files for equality check; $XDG_CACHE_HOME/ghostty_colour_sync/kde-previous-{scheme,style}
   (plain text, in reload() for undo hint); stats Ghostty{A,B}.colors mtime.
   Writes (atomic *.gcs-tmp -> replace; skipped if unchanged or dry=True):
   - $XDG_DATA_HOME/color-schemes/Ghostty{A,B}.colors (INI, plasma=False)
   - $XDG_DATA_HOME/plasma/desktoptheme/Ghostty{A,B}/metadata.json (JSON indent=1+\n)
   - .../colors (INI, plasma=True: Colors:Window & Colors:Tooltip use bg/surface0)
   - .../plasmarc (fixed "[AdaptiveTransparency]\nenabled=true\n")
   - .../{widgets,opaque/widgets,translucent/widgets,solid/widgets}/panel-background.svgz
     (when kde_panel_shadow=false; gzip mtime=0, shadow-* removed outside *}defs)
   - $XDG_CACHE_HOME/ghostty_colour_sync/kde-previous-{scheme,style} (active+"\n"
     when active not in SLOTS; scheme skips "", style writes "default" if "")
   Rendered vs kept: 0 bytes kept from old files; all files rendered fresh.
2. PROCESSES / D-BUS / NETWORK (in write() then reload() order)
   - write(), if kde_wallpaper & not dry (needs running plasmashell on D-Bus):
     qdbus6 org.kde.plasmashell /PlasmaShell org.kde.PlasmaShell.evaluateScript <WALLPAPER_JS with _rgb(bg)>
     per screen digit in stdout: busctl --user call org.kde.plasmashell /PlasmaShell org.kde.PlasmaShell setWallpaper sa{sv}u org.kde.color 1 Color s <bg> <screen>
   - write(): kreadconfig6 --group General --key ColorScheme; then
     kreadconfig6 --file plasmarc --group Theme --key name (reads kdeglobals/plasmarc)
   - reload(): kreadconfig6 (scheme); if != newest: plasma-apply-colorscheme <newest>;
     kreadconfig6 (style); if != newest & style dir exists: plasma-apply-desktoptheme <newest>
     (plasma-apply-* need Plasma/D-Bus session). No network calls.
3. CONFIG KEYS, ENV VARS, ERROR CASES
   Config: kde_side ("dark" default, or "light", ignored if "single" in schemes),
   kde_panel_shadow (True default), kde_wallpaper (falsy default).
   Env (evaluated at import): XDG_DATA_HOME (~/.local/share),
   XDG_CACHE_HOME (~/.cache), XDG_CONFIG_HOME (~/.config), HOME (Path.home()).
   Errors: bad kde_side -> SystemExit; missing kreadconfig6 -> ""; missing/failing
   qdbus6 -> 0 (missing busctl if screens returned -> FileNotFoundError); missing/failing
   plasma-apply-* -> reload() aborts with "kde: <err>"; no .colors -> "kde: no scheme written".
4. PURE vs I/O; core/kde vs sys/ SPLIT
   Pure (core/kde): pick(schemes, kde_side), groups(s) (OKLab/OKLCH/WCAG), text(s, slot, plasma),
   metadata.json & plasmarc strings, strip_shadow(svgz_bytes), choose_slot(active, active_matches).
   I/O (sys/): env/XDG paths, config.toml, Breeze svgz reads, reading old slot files to check
   equality, atomic writes (slot files + kde-previous-*), kreadconfig6, plasma-apply-*,
   qdbus6/busctl, and remembering the slot write() chose for reload().
5. GCS BUGS & ODD BEHAVIOUR
   Bug 1 (X->Y->X ends on Y; failed apply not retried): X writes GhosttyA (applied).
   Y writes GhosttyB (newer mtime, applied). X again picks inactive GhosttyA, which
   already holds X, so write_if_changed skips writing and GhosttyB keeps newest mtime.
   reload() picks max st_mtime = GhosttyB and says already active -> stays on Y.
   Similarly, if apply failed when target slot already held those bytes (no mtime bump),
   reload() picks the wrong slot and never retries. Fix: apply the slot write() chose.
   Other: (a) flipping kde_panel_shadow false->true leaves stale svgz files on disk;
   (b) wallpaper() runs in write() not reload(), mixing _rgb() and hex #rrggbb;
   (c) reload() checks .colors mtime only, ignoring desktoptheme-only changes.
6. PARITY TEST MATRIX & GCS SPEED
   Matrix: all 819 themes (per BRIEF.md) with default accent + active="" (GhosttyA),
   plus small sample over accents, kde_side (light/dark), active="GhosttyA" (renders B),
   and 1 case with kde_panel_shadow=false (strip_shadow is theme-independent).
   Speed (BRIEF.md): Python+import ~100 ms; kde.render() calling kreadconfig6 43 ms;
   full sync w/ apply 0.78 s. Pass active="" in 1 Python process w/ pre-import XDG_*
   to skip startup & kreadconfig6 (~2.4 ms/theme in-process scale).
