#!/bin/bash
# B4: `huewire-window --check` (offscreen): exit 0, `window: plain`,
# `themes: <n>`; a config that is refused: exit 4, its line. Run in a
# temporary HOME with HUEWIRE_RECORD, so nothing real is recoloured.
# gui/bridge/CONTRACT.md
. "$HW_TESTLIB/session.sh"
[ -x "${HUEWIRE_WINDOW:-}" ] || hw_skip "no HUEWIRE_WINDOW"
hw_session
export QT_QPA_PLATFORM=offscreen
export XDG_DATA_DIRS=$HW_SESSION/share
THEMES=$HW_SESSION/share/ghostty/themes
mkdir -p "$THEMES" "$XDG_CONFIG_HOME/huewire"
printf 'background = #101010\nforeground = #e0e0e0\npalette = 4=#3070c0\n' >"$THEMES/hw-b4-a"
printf 'background = #281c1c\nforeground = #e8d8d8\npalette = 1=#c04040\n' >"$THEMES/hw-b4-b"
printf 'background = #f4f4f0\nforeground = #202020\npalette = 4=#2050a0\n' >"$THEMES/hw-b4-c"
printf 'targets = ["tmux"]\n' >"$XDG_CONFIG_HOME/huewire/config.toml"
fail=0

run() {
	"$HUEWIRE_WINDOW" "$@" >"$HW_SESSION/out" 2>"$HW_SESSION/err"
	rc=$?
}

# --check and --window --check: a plain window and the count of themes
for args in "--check" "--window --check"; do
	run $args
	[ "$rc" -eq 0 ] || { echo "B4: $args: exit $rc, want 0; stderr: $(head -c 300 "$HW_SESSION/err")"; fail=1; }
	[ "$(sed -n 1p "$HW_SESSION/out")" = "window: plain" ] || { echo "B4: $args: first line '$(sed -n 1p "$HW_SESSION/out")', want 'window: plain'"; fail=1; }
	[ "$(sed -n 2p "$HW_SESSION/out")" = "themes: 3" ] || { echo "B4: $args: second line '$(sed -n 2p "$HW_SESSION/out")', want 'themes: 3'"; fail=1; }
	[ "$(wc -l <"$HW_SESSION/out")" -eq 2 ] || { echo "B4: $args: stdout is not two lines"; fail=1; }
	[ ! -s "$HW_SESSION/err" ] || { echo "B4: $args: stderr not empty: $(head -c 300 "$HW_SESSION/err")"; fail=1; }
done
# --check recolours nothing
[ ! -e "$HUEWIRE_RECORD" ] || { echo "B4: --check ran something: $(head -c 300 "$HUEWIRE_RECORD")"; fail=1; }

# a refused config: exit 4 and its line on stderr, nothing on stdout
printf 'accent = "pink"\n' >"$XDG_CONFIG_HOME/huewire/config.toml"
run --check
[ "$rc" -eq 4 ] || { echo "B4: refused config: exit $rc, want 4"; fail=1; }
grep -q '"accent" needs an accent name' "$HW_SESSION/err" || { echo "B4: refused config: its line is not on stderr: $(head -c 300 "$HW_SESSION/err")"; fail=1; }
[ ! -s "$HW_SESSION/out" ] || { echo "B4: refused config: stdout not empty"; fail=1; }

# an unknown option: usage, exit 2
run --nope
[ "$rc" -eq 2 ] || { echo "B4: unknown option: exit $rc, want 2"; fail=1; }
exit $fail
