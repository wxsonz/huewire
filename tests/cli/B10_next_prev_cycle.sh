#!/bin/bash
# B10: `next` thrice then `prev` thrice ends where it began; on the last theme
# `next` wraps to the first (and `prev` on the first to the last); nothing
# saved, or a theme not listed: the first; on a pair: exit 2. Config: targets
# tmux, yazi. cli/CONTRACT.md
. "$HW_TESTLIB/session.sh"
hw_session
# only the test's own themes, so the order is known
export XDG_DATA_DIRS=$HW_SESSION/share
THEMES=$HW_SESSION/share/ghostty/themes
mkdir -p "$THEMES" "$XDG_CONFIG_HOME/huewire"
printf 'background = #101010\nforeground = #e0e0e0\npalette = 4=#3070c0\n' >"$THEMES/hw-b10-a"
printf 'background = #281c1c\nforeground = #e8d8d8\npalette = 1=#c04040\n' >"$THEMES/hw-b10-b"
printf 'background = #1c2428\nforeground = #d8e0e8\npalette = 4=#4080c0\n' >"$THEMES/hw-b10-c"
printf 'background = #f4f4f0\nforeground = #202020\npalette = 4=#2050a0\n' >"$THEMES/hw-b10-light"
printf 'targets = ["tmux", "yazi"]\n' >"$XDG_CONFIG_HOME/huewire/config.toml"
fail=0

run() {
	"$HUEWIRE" "$@" >"$HW_SESSION/out" 2>"$HW_SESSION/err"
	rc=$?
}

# cur: the saved theme
cur() {
	"$HUEWIRE" current 2>/dev/null
}

# step <label> <command> <want>: exit 0, and the saved theme is <want>
step() {
	run "$2"
	[ "$rc" -eq 0 ] || { echo "B10: $1: exit $rc, want 0; stderr: $(head -c 200 "$HW_SESSION/err")"; fail=1; }
	[ "$(cur)" = "$3" ] || { echo "B10: $1: saved '$(cur)', want '$3'"; fail=1; }
}

"$HUEWIRE" list >"$HW_SESSION/list" || { echo "B10: list fails"; exit 1; }
mapfile -t L <"$HW_SESSION/list"
[ "${#L[@]}" -eq 4 ] || { echo "B10: list has ${#L[@]} themes, want 4"; exit 1; }
FIRST=${L[0]}
LAST=${L[3]}

# nothing saved: next and prev both go to the first, and write tmux and yazi
step "next with nothing saved" next "$FIRST"
grep -q '^tmux: wrote ' "$HW_SESSION/out" || { echo "B10: next did not write tmux as set does"; fail=1; }
rm -f "$XDG_STATE_HOME/huewire/state"
step "prev with nothing saved" prev "$FIRST"

# thrice forward, thrice back: each step is the list's next, then home again
"$HUEWIRE" set "$FIRST" >/dev/null 2>&1
step "next 1" next "${L[1]}"
step "next 2" next "${L[2]}"
step "next 3" next "${L[3]}"
step "prev 1" prev "${L[2]}"
step "prev 2" prev "${L[1]}"
step "prev 3" prev "$FIRST"

# the ends wrap
step "prev on the first wraps to the last" prev "$LAST"
step "next on the last wraps to the first" next "$FIRST"

# a saved theme that is not listed: the first, for next and for prev
printf 'theme hw-b10-gone\n' >"$XDG_STATE_HOME/huewire/state"
step "next from an unlisted theme" next "$FIRST"
printf 'theme hw-b10-gone\n' >"$XDG_STATE_HOME/huewire/state"
step "prev from an unlisted theme" prev "$FIRST"

# a pair: exit 2, one line, nothing on stdout, nothing changed
"$HUEWIRE" set --light hw-b10-light --dark hw-b10-a >/dev/null 2>&1
want=$(cur)
for cmd in next prev; do
	run $cmd
	[ "$rc" -eq 2 ] || { echo "B10: $cmd on a pair: exit $rc, want 2"; fail=1; }
	[ ! -s "$HW_SESSION/out" ] || { echo "B10: $cmd on a pair: stdout not empty"; fail=1; }
	[ "$(wc -l <"$HW_SESSION/err")" -eq 1 ] || { echo "B10: $cmd on a pair: stderr is not one line"; fail=1; }
	grep -q '^huewire: ' "$HW_SESSION/err" || { echo "B10: $cmd on a pair: no 'huewire: ' line"; fail=1; }
	[ "$(cur)" = "$want" ] || { echo "B10: $cmd on a pair changed the saved choice"; fail=1; }
done

# usage: arguments are refused
for args in "next x" "prev --json" "next --bogus"; do
	# shellcheck disable=SC2086
	run $args
	[ "$rc" -eq 2 ] || { echo "B10: huewire $args: exit $rc, want 2"; fail=1; }
done
exit $fail
