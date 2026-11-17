#!/bin/bash
# B8: `set X` then `current` prints X; `set` a pair, `current --json` gives the
# pair; a second `set X` prints only `up to date` lines. Config: targets tmux,
# yazi. cli/CONTRACT.md
. "$HW_TESTLIB/session.sh"
hw_session
export XDG_DATA_DIRS=$HW_SESSION/share:/usr/share
THEMES=$HW_SESSION/share/ghostty/themes
mkdir -p "$THEMES" "$XDG_CONFIG_HOME/huewire"
printf 'background = #101010\nforeground = #e0e0e0\npalette = 4=#3070c0\n' >"$THEMES/hw-b8-dark"
printf 'background = #202428\nforeground = #d0d0d0\npalette = 1=#c04040\n' >"$THEMES/hw-b8-dark2"
# a name with a space, a quote and UTF-8: it must come back whole, JSON-escaped
printf 'background = #f4f4f0\nforeground = #202020\npalette = 4=#2050a0\n' >"$THEMES/hw b8 \"é\" light"
printf 'targets = ["tmux", "yazi"]\n' >"$XDG_CONFIG_HOME/huewire/config.toml"
STATE=$XDG_STATE_HOME/huewire/state
fail=0

# run <args...>: huewire's stdout in out, stderr in err, the exit code in rc
run() {
	"$HUEWIRE" "$@" >"$HW_SESSION/out" 2>"$HW_SESSION/err"
	rc=$?
}

# is <label> <want>: stdout is exactly <want> and a newline, stderr empty
is() {
	printf '%s\n' "$2" | cmp -s - "$HW_SESSION/out" ||
		{ echo "B8: $1: stdout is '$(head -c 400 "$HW_SESSION/out")', want '$2'"; fail=1; }
	[ ! -s "$HW_SESSION/err" ] || { echo "B8: $1: stderr: $(head -c 400 "$HW_SESSION/err")"; fail=1; }
}

# ok <label> <args...>: exit 0, the run wrote tmux and yazi
ok_wrote() {
	label=$1
	shift
	run "$@"
	[ "$rc" -eq 0 ] || { echo "B8: $label: exit $rc, want 0; stderr: $(head -c 200 "$HW_SESSION/err")"; fail=1; }
	grep -q '^tmux: wrote ' "$HW_SESSION/out" || { echo "B8: $label: no 'tmux: wrote' line"; fail=1; }
	grep -q '^yazi: wrote ' "$HW_SESSION/out" || { echo "B8: $label: no 'yazi: wrote' line"; fail=1; }
	[ ! -s "$HW_SESSION/err" ] || { echo "B8: $label: stderr: $(head -c 400 "$HW_SESSION/err")"; fail=1; }
}

# uptodate <label> <args...>: exit 0, stdout only `up to date` lines, none
# of them run, nothing recorded
uptodate() {
	label=$1
	shift
	[ ! -e "$HUEWIRE_RECORD" ] || cp "$HUEWIRE_RECORD" "$HW_SESSION/record.before"
	run "$@"
	[ "$rc" -eq 0 ] || { echo "B8: $label: exit $rc, want 0"; fail=1; }
	printf 'tmux: up to date\nyazi: up to date\n' | cmp -s - "$HW_SESSION/out" ||
		{ echo "B8: $label: stdout is '$(head -c 400 "$HW_SESSION/out")', want the two 'up to date' lines"; fail=1; }
	if [ -e "$HW_SESSION/record.before" ]; then
		cmp -s "$HW_SESSION/record.before" "$HUEWIRE_RECORD" || { echo "B8: $label: the record changed"; fail=1; }
	fi
}

# nothing saved yet
run current
[ "$rc" -eq 3 ] || { echo "B8: current with nothing saved: exit $rc, want 3"; fail=1; }

# one theme: set, current, JSON, then a second set is up to date
ok_wrote "set one theme" set hw-b8-dark
run current
[ "$rc" -eq 0 ] || { echo "B8: current: exit $rc"; fail=1; }
is "current after set X" hw-b8-dark
run current --json
is "current --json after set X" '{"theme":"hw-b8-dark"}'
printf 'theme hw-b8-dark\n' | cmp -s - "$STATE" || { echo "B8: the state file is not 'theme hw-b8-dark'"; fail=1; }
uptodate "second set" set hw-b8-dark
run current
is "current after the second set" hw-b8-dark

# a pair: set, current, current --json, a second set is up to date
LIGHT='hw b8 "é" light'
ok_wrote "set a pair" set --light "$LIGHT" --dark hw-b8-dark
run current
is "current after set a pair" "light:$LIGHT,dark:hw-b8-dark"
run current --json
is "current --json after set a pair" '{"light":"hw b8 \"\u00e9\" light","dark":"hw-b8-dark"}'
uptodate "second set of the pair" set --dark hw-b8-dark --light "$LIGHT"

# --accent is used; the config's accent when it is not given
ok_wrote "set with --accent" set hw-b8-dark --accent magenta
uptodate "set with --accent again" set hw-b8-dark --accent magenta
printf 'accent = "green"\ntargets = ["tmux", "yazi"]\n' >"$XDG_CONFIG_HOME/huewire/config.toml"
ok_wrote "set with the config's accent" set hw-b8-dark
uptodate "set with --accent green is the config's" set hw-b8-dark --accent green
printf 'targets = ["tmux", "yazi"]\n' >"$XDG_CONFIG_HOME/huewire/config.toml"

# a set that fails saves nothing: the saved choice is still the last one
run current
before=$(cat "$HW_SESSION/out")
run set hw-b8-nope
[ "$rc" -eq 3 ] || { echo "B8: set of no such theme: exit $rc, want 3"; fail=1; }
[ ! -s "$HW_SESSION/out" ] || { echo "B8: set of no such theme: stdout not empty"; fail=1; }
run set --light hw-b8-dark --dark hw-b8-nope
[ "$rc" -eq 3 ] || { echo "B8: set of a pair with no such theme: exit $rc, want 3"; fail=1; }
run current
[ "$(cat "$HW_SESSION/out")" = "$before" ] || { echo "B8: a failed set changed the saved choice to '$(cat "$HW_SESSION/out")'"; fail=1; }

# a state file that is refused: current and set report it, exit 4
printf 'nonsense\n' >"$STATE"
run current
[ "$rc" -eq 4 ] || { echo "B8: current with a bad state file: exit $rc, want 4"; fail=1; }
grep -q '^huewire: ' "$HW_SESSION/err" || { echo "B8: current with a bad state file: no 'huewire: ' line"; fail=1; }

# usage errors: exit 2, one line, nothing on stdout
for args in "set" "set --light hw-b8-dark" "set --dark hw-b8-dark" \
	"set hw-b8-dark --light hw-b8-dark" "set hw-b8-dark hw-b8-dark2" \
	"set hw-b8-dark --accent orange" "set hw-b8-dark --accent" \
	"set hw-b8-dark --target tmux" "set hw-b8-dark --tier live" \
	"set --bogus" "current --bogus" "current hw-b8-dark"; do
	# shellcheck disable=SC2086
	run $args
	[ "$rc" -eq 2 ] || { echo "B8: huewire $args: exit $rc, want 2"; fail=1; }
	[ ! -s "$HW_SESSION/out" ] || { echo "B8: huewire $args: stdout not empty"; fail=1; }
	[ "$(wc -l <"$HW_SESSION/err")" -eq 1 ] || { echo "B8: huewire $args: stderr is not one line"; fail=1; }
	grep -q '^huewire: ' "$HW_SESSION/err" || { echo "B8: huewire $args: no 'huewire: ' line"; fail=1; }
done
exit $fail
