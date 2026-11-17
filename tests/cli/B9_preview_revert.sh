#!/bin/bash
# B9: `preview Y` after `set X`: Y's live targets written, `current` X; `revert`
# writes X back. Nothing saved: `revert`, `current` exit 3. Config: targets
# tmux, yazi (tmux is live, yazi only on `all`). cli/CONTRACT.md
. "$HW_TESTLIB/session.sh"
hw_session
export XDG_DATA_DIRS=$HW_SESSION/share:/usr/share
THEMES=$HW_SESSION/share/ghostty/themes
mkdir -p "$THEMES" "$XDG_CONFIG_HOME/huewire"
printf 'background = #101010\nforeground = #e0e0e0\npalette = 4=#3070c0\n' >"$THEMES/hw-b9-x"
printf 'background = #281c1c\nforeground = #e8d8d8\npalette = 1=#c04040\n' >"$THEMES/hw-b9-y"
printf 'background = #f4f4f0\nforeground = #202020\npalette = 4=#2050a0\n' >"$THEMES/hw-b9-light"
printf 'targets = ["tmux", "yazi"]\n' >"$XDG_CONFIG_HOME/huewire/config.toml"
STATE=$XDG_STATE_HOME/huewire/state
TMUX_CONF=$XDG_CONFIG_HOME/tmux/huewire.conf
YAZI_FLAVOR=$XDG_CONFIG_HOME/yazi/flavors/huewire.yazi/flavor.toml
fail=0

run() {
	"$HUEWIRE" "$@" >"$HW_SESSION/out" 2>"$HW_SESSION/err"
	rc=$?
}

# want <label> <rc>: the exit code, and stderr empty when it is 0
want() {
	[ "$rc" -eq "$2" ] || { echo "B9: $1: exit $rc, want $2; stderr: $(head -c 200 "$HW_SESSION/err")"; fail=1; }
	[ "$2" -ne 0 ] || [ ! -s "$HW_SESSION/err" ] ||
		{ echo "B9: $1: stderr: $(head -c 400 "$HW_SESSION/err")"; fail=1; }
}

# lines <label> <tmux|yazi> <wrote|up to date|none>: what stdout says of a target
lines() {
	n=$(grep -c "^$2: wrote " "$HW_SESSION/out")
	u=$(grep -c "^$2: up to date$" "$HW_SESSION/out")
	case $3 in
	wrote) [ "$n" -ge 1 ] || { echo "B9: $1: no '$2: wrote' line: $(head -c 300 "$HW_SESSION/out")"; fail=1; } ;;
	"up to date") [ "$u" -eq 1 ] && [ "$n" -eq 0 ] || { echo "B9: $1: '$2' is not up to date: $(head -c 300 "$HW_SESSION/out")"; fail=1; } ;;
	none) [ "$n" -eq 0 ] && [ "$u" -eq 0 ] || { echo "B9: $1: '$2' ran, it is out of the tier: $(head -c 300 "$HW_SESSION/out")"; fail=1; } ;;
	esac
}

# nothing saved: revert and current exit 3, one line, nothing on stdout
for cmd in revert current "current --json"; do
	# shellcheck disable=SC2086
	run $cmd
	want "$cmd with nothing saved" 3
	[ ! -s "$HW_SESSION/out" ] || { echo "B9: $cmd with nothing saved: stdout not empty"; fail=1; }
	[ "$(wc -l <"$HW_SESSION/err")" -eq 1 ] || { echo "B9: $cmd with nothing saved: stderr is not one line"; fail=1; }
done
# a preview does not save either
run preview hw-b9-x
want "preview with nothing saved" 0
[ ! -e "$STATE" ] || { echo "B9: preview made a state file"; fail=1; }
run revert
want "revert after only a preview" 3

# set X, and keep its files
run set hw-b9-x
want "set X" 0
cp "$TMUX_CONF" "$HW_SESSION/tmux.x"
cp "$YAZI_FLAVOR" "$HW_SESSION/yazi.x"
cp "$STATE" "$HW_SESSION/state.x"

# preview Y: tmux (live) written with Y's colours, yazi not; X still saved
run preview hw-b9-y
want "preview Y" 0
lines "preview Y" tmux wrote
lines "preview Y" yazi none
cmp -s "$TMUX_CONF" "$HW_SESSION/tmux.x" && { echo "B9: preview Y did not change tmux's file"; fail=1; }
cmp -s "$YAZI_FLAVOR" "$HW_SESSION/yazi.x" || { echo "B9: preview Y (live) changed yazi's file"; fail=1; }
cmp -s "$STATE" "$HW_SESSION/state.x" || { echo "B9: preview Y changed the state file"; fail=1; }
run current
printf 'hw-b9-x\n' | cmp -s - "$HW_SESSION/out" || { echo "B9: current after preview Y is '$(cat "$HW_SESSION/out")', want hw-b9-x"; fail=1; }

# the tiers: settled has neither extra target here; all reaches yazi
run preview hw-b9-y --tier live
want "preview --tier live" 0
lines "preview Y --tier live" tmux "up to date"
lines "preview Y --tier live" yazi none
run preview hw-b9-y --tier settled
want "preview --tier settled" 0
lines "preview Y --tier settled" yazi none
run preview --tier all hw-b9-y
want "preview --tier all" 0
lines "preview Y --tier all" tmux "up to date"
lines "preview Y --tier all" yazi wrote
cmp -s "$YAZI_FLAVOR" "$HW_SESSION/yazi.x" && { echo "B9: preview --tier all did not change yazi's file"; fail=1; }
cmp -s "$STATE" "$HW_SESSION/state.x" || { echo "B9: preview --tier all changed the state file"; fail=1; }

# revert: X written back to both, byte for byte; a second revert changes nothing
run revert
want "revert" 0
lines "revert" tmux wrote
lines "revert" yazi wrote
cmp -s "$TMUX_CONF" "$HW_SESSION/tmux.x" || { echo "B9: revert did not write tmux's X file back"; fail=1; }
cmp -s "$YAZI_FLAVOR" "$HW_SESSION/yazi.x" || { echo "B9: revert did not write yazi's X file back"; fail=1; }
cmp -s "$STATE" "$HW_SESSION/state.x" || { echo "B9: revert changed the state file"; fail=1; }
run revert
want "second revert" 0
lines "second revert" tmux "up to date"
lines "second revert" yazi "up to date"

# a pair: preview a theme over it, and revert restores the pair
run set --light hw-b9-light --dark hw-b9-x
want "set a pair" 0
cp "$TMUX_CONF" "$HW_SESSION/tmux.pair"
run preview hw-b9-y
want "preview over a pair" 0
cmp -s "$TMUX_CONF" "$HW_SESSION/tmux.pair" && { echo "B9: preview over a pair did not change tmux's file"; fail=1; }
run revert
want "revert a pair" 0
cmp -s "$TMUX_CONF" "$HW_SESSION/tmux.pair" || { echo "B9: revert did not restore the pair's tmux file"; fail=1; }
run current
printf 'light:hw-b9-light,dark:hw-b9-x\n' | cmp -s - "$HW_SESSION/out" || { echo "B9: current after revert is '$(cat "$HW_SESSION/out")'"; fail=1; }

# a saved theme that is gone: revert says so, exit 3, and the state stays
rm "$THEMES/hw-b9-light"
run revert
want "revert with the light theme gone" 3
grep -q '^huewire: ' "$HW_SESSION/err" || { echo "B9: no 'huewire: ' line for the gone theme"; fail=1; }

# usage: a bad tier, a missing value, revert with an argument
for args in "preview hw-b9-y --tier bogus" "preview hw-b9-y --tier" "preview" \
	"revert hw-b9-x" "revert --bogus" "preview hw-b9-y --target tmux"; do
	# shellcheck disable=SC2086
	run $args
	want "huewire $args" 2
	[ ! -s "$HW_SESSION/out" ] || { echo "B9: huewire $args: stdout not empty"; fail=1; }
	[ "$(wc -l <"$HW_SESSION/err")" -eq 1 ] || { echo "B9: huewire $args: stderr is not one line"; fail=1; }
done
exit $fail
