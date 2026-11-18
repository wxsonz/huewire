# g-14 the window: its check, offscreen

> Task 036-g14-check. Run on main, change no code, record pass/fail with the last lines.
> Every step ran in throwaway sessions: HOME and every XDG folder under a `mktemp -d`
> folder T, `HUEWIRE_RECORD` set, `QT_QPA_PLATFORM=offscreen`; the real `~/.config` and the
> real desktop were not touched, and every outside tool was only recorded.
> Steps 3 and 4 need keys sent to the real `Main.qml` over a real session on the real 819
> themes. The gui/qml tests use four made-up themes and compare against `sys/session` calls,
> not against `huewire set`. So a scratch driver (`/tmp/g14drv/drive.cpp`, not in the repo)
> reuses `tests/gui/qml/qml_test.h`'s `QtWindow` (the same engine, `qrc:/huewire/Main.qml`,
> `Session`, `ThemeModel`, `QTest::keyClick`), linked like the gui/qml tests.

DONE WHEN  1. make check (GUI on)
           2. `huewire-window --check` in a throwaway session with a saved "Kanso Ink"
              prints `window: plain` and the theme count
           3. `--window` driven offscreen: Down x3 then Esc leaves every file as before;
              Down then Enter equals `huewire set <that theme>` in a second session
           4. the time from a key to the live files written, median of 20
           5. what only the human can check
           6. g-12-check's step 4 again: 032's empty folders are gone

## Results (2026-11-18, branch swarm/036-g14-check at 7467b43 = main + 035-gui-qml; no code changed)

Step 1: RESULT: pass
`make check` exit 0 (GUI=ON, LayerShellQt found: the build defines `HW_LAYER_SHELL`). The
normal build: `100% tests passed out of 382`, including `gui/bridge/B1`..`B4` and
`gui/qml/B1`..`B4` and `sys/session/B6_live_under_30_ms`. The ASan/UBSan build (it is
`WITH_GUI=OFF`, so the window tests run once): `100% tests passed out of 374`; it skips the
three timing tests (`sys/library/B6`, `sys/recolour/B6`, `sys/session/B6`), as in g-12.
`make lint` (qmllint of `gui/qml/*.qml`) prints nothing and exits 0. The last lines:
```
columns: pass
style: pass
tests/lib/sizes
sizes: pass (49 contracts)
exit 0
```

Step 2: RESULT: pass
T=`/tmp/g14check.XXXXXX`; HOME, XDG_CONFIG_HOME, XDG_DATA_HOME, XDG_STATE_HOME,
XDG_CACHE_HOME, XDG_RUNTIME_DIR and HUEWIRE_RECORD under T; XDG_DATA_DIRS as it is (the
real ghostty themes in `/usr/share/ghostty/themes`: 819 themes). `config.toml` with all ten
targets; `state/huewire/state` = `theme Kanso Ink`.
```
$ build/gui/huewire-window --check
window: plain
themes: 819
[exit 0]
$ build/gui/huewire-window --window --check
window: plain
themes: 819
[exit 0]
```
Nothing on stderr, no `record` file made (`--check` ran no outside tool), the state is
still `theme Kanso Ink`. The session opened at "Kanso Ink" = row 294 of 819.

Step 3: RESULT: pass
Each session: `huewire set "Kanso Ink"` first (all ten targets on, hermes with a skin file),
so the files are those of the start theme; 17 files (config, cache, data, state, home). The
list: the sha256 of every file's bytes with T replaced by `<ROOT>`, the record and QML's
cache left out. The driver's windows: the real `Main.qml`, 819 rows, opened at row 294.
- **Down x3, then Esc, at once** (no wait between the Downs and Esc: previews still queued):
  the window quits (`quit seen`, exit 0, no QML warning). The sha256 list before the
  window = after: equal (`cmp`), 17 files; the state is still `theme Kanso Ink`.
- **Down x3, wait 1000 ms (the settled tier written), then Esc**: quits; the list before =
  after (equal, 17 files); state unchanged. The record is longer (24 lines against 16), so
  the previews did run and the cancel put the start theme back.
- **Down, Enter** in session A: quits; state `theme GitHub Dark High Contrast` (the row
  after "Kanso Ink"). In session B (same start): `huewire set "GitHub Dark High Contrast"`,
  exit 0. The two sha256 lists (17 files each) are equal (`cmp`), the state files are
  equal, and the record's last 12 lines (every recorded outside call) are equal.

Step 4: RESULT: pass
How: a second session writes the expected files of each Down (the `sys/session` calls,
live tier then settled tier, theme by theme from row 295). The window session gets 20 Downs
from row 294, each one only after the files of the one before settled. The clock starts
before `QTest::keyClick(Down)` and stops when a poll of the whole root (17 files, event
loop between polls) equals the expected live snapshot: the whole path (key, QML, the
bridge's worker thread, `sys/session`, the writes). The reload calls are recorded not run,
as everywhere here. Three runs of 20 (all ten targets on; the settled files of every row
were also checked equal to the expected ones, and the current row after each Down):
```
key -> files written, ms, median (min .. max):  1.9 (1.5 .. 5.7)   2.1 (1.5 .. 4.8)   2.3 (1.2 .. 4.9)
key -> files and recorded reloads, median:      2.1               2.1                  2.4
```
So about 2 ms from a key to the live files written, in one run of 20 trials 1.9 ms
(4.2 5.7 1.5 1.9 1.9 1.9 2.6 1.5 5.7 2.2 3.1 1.5 1.5 1.7 1.5 3.2 2.4 1.8 3.4 1.7). The C part
alone (`sys/session/B6_live_under_30_ms`, run directly in the plain build): `median of 20
themes: 0.68 ms (limit 30)`. The difference is the event loop, the bridge and the polling
(each poll reads the whole root; its cost was not measured, so the numbers are an upper
bound). The 400 ms the settled tier waits is not in these numbers. Real outside tools
(`makoctl reload`, `gdbus` to ghostty, `plasma-apply-*`, `spicetify apply`) were recorded,
not run, so on the real desktop the time to the repaint is longer than this.

Step 5: for the human (not run here)
Only on the real desktop, with `make install` (`huewire-window` and its launcher entry):
- [ ] **Scrolling live.** Open the window from the launcher (fuzzel). Hold Down, PageDown,
      the wheel: tmux, ghostty, mako, fuzzel, KDE repaint as the row moves, without the
      window stuttering; stop on a row and see the settled tier (nvim, spicetify, yazi)
      arrive about 400 ms later. Home and End go to the first and last theme.
- [ ] **Enter keeps.** The desktop stays on that theme; `huewire current` names it; a new
      terminal and tmux have its colours. **Esc goes back:** the desktop is as before
      opening (look at ghostty, tmux, KDE, spicetify), `huewire current` is unchanged. Closing
      the window with the mouse (plain window) or by another way counts as Esc.
- [ ] **The layer-shell drawer on KDE.** On Plasma/Wayland, `huewire-window` shows a drawer on
      the right edge, over the other windows, full height; it takes the keyboard at once
      (Down works with no click); Esc closes it; the panel and the other windows don't
      move. `huewire-window --check` prints `window: layer-shell` there (offscreen it
      prints `window: plain`).
- [ ] **The plain window.** `huewire-window --window` (and a session that isn't Wayland) opens
      an ordinary 420 x 720 window; the same keys; closing it with the title bar button
      goes back. Look at it: the rows' colours, the section headers (`dark`/`light` and the
      tint), the swatches, the current row centred, the status line at the bottom.
- [ ] **Open question 5** (GOALS.md, g-14 BRING BACK): is the drawer's width, side and look
      what the human wants?

Step 6: RESULT: pass
g-12-check's step 4 again, on this branch (after 032): T with HOME and the XDG folders,
the same kind of app files as g-12's step 2 (tmux with no final newline, fuzzel with the
empty line after `[main]`, mako, yazi with comments and `[flavor]`, claude's settings, ghostty
with CRLF, hermes skin, `nvim/init.lua`, `spotify.desktop`), `huewire install`, `huewire set
"Kanso Ink"`, then `huewire uninstall` (all three exit 0; the last lines are the `kde: removed
.../HuewireA/...` ones).
- `sha256sum` of every file (the record and the cache folder left out): equal to the list
  taken before the install, except one more file, `state/huewire/state` (the saved choice
  from `set`; uninstall doesn't touch it, as g-12 noted).
- **Folders: none left.** Every folder that exists after the uninstall existed before the
  install (`comm` of the two `find -type d` lists is empty). g-12 had left `nvim/colors`,
  `nvim/lua`, `tmux`, `yazi/flavors`, `spicetify/Themes`, `data/color-schemes`,
  `data/plasma/desktoptheme`, `~/.claude/themes` and `cache`; they are gone.
- The second `huewire uninstall`: exit 0, the same list.

## Not failures, but seen
- **Esc goes back by writing the start theme again**, not by restoring bytes: so the "as
  before" of step 3 holds when the session's files are those of the start theme (here:
  after `huewire set`). A file that is not the start theme's (a hand-edited
  `huewire.conf`) would be rewritten by the cancel. This is `sys/session`'s contract, not
  checked further here.
- **Timing is measured with polling**, so part of it is the poll; the real number is a
  bit smaller. The real tools' own time (`spicetify apply` and `plasma-apply-*` run on the
  settled tier) is not in it.
- **The driver is not in the repo** (OWN is this file only): it can be made again from
  `tests/gui/qml/qml_test.h` (`QtWindow`, `qt_snapshot`) in about 100 lines. The gui/qml
  tests B2..B4 cover the same keys on four made-up themes against `sys/session`'s own files.
- The hand check of step 3's first run, once, found a `hermes` skin that differed after Esc:
  that was the check's own script re-writing its test skin file between `set` and the first
  hash, not the window (a rerun with the script fixed: equal; `huewire set` twice and
  `preview` then `revert` on the CLI are also equal).
- The throwaway folders `/tmp/g14check.*` were removed; `/tmp/g14drv` (the driver) is left.
