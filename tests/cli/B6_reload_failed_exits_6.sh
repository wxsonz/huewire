#!/bin/bash
# B6, B8, B9, B10: exit 6 when files are written and a reload fails (or its
# tool is missing). With HUEWIRE_RECORD set to a file, sys/exec records without
# running commands, so reload runs with HUEWIRE_RECORD unset and PATH restricted
# to a temp bin folder holding only a fake failing tmux (or empty for missing).
# cli/CONTRACT.md
. "$HW_TESTLIB/session.sh"
hw_session
export XDG_DATA_DIRS=$HW_SESSION/share
THEMES=$HW_SESSION/share/ghostty/themes
BIN=$HW_SESSION/bin
mkdir -p "$THEMES" "$XDG_CONFIG_HOME/huewire" "$BIN"
printf 'background = #101010\nforeground = #e0e0e0\npalette = 4=#3070c0\n' >"$THEMES/hw-r1"
printf 'background = #281c1c\nforeground = #e8d8d8\npalette = 1=#c04040\n' >"$THEMES/hw-r2"
printf 'targets = ["tmux", "yazi"]\n' >"$XDG_CONFIG_HOME/huewire/config.toml"
TMUX_CONF=$XDG_CONFIG_HOME/tmux/huewire.conf
YAZI_FLAVOR=$XDG_CONFIG_HOME/yazi/flavors/huewire.yazi/flavor.toml
fail=0

make_fake_tmux() {
	cat >"$BIN/tmux" <<EOF
#!/bin/sh
printf '%s\n' "\$*" >> '$HW_SESSION/tmux-ran'
exit $1
EOF
	chmod 755 "$BIN/tmux"
}

run_real() {
	env -u HUEWIRE_RECORD PATH="$BIN" "$HUEWIRE" "$@" >"$HW_SESSION/out" 2>"$HW_SESSION/err"
	rc=$?
}

check_exit6() {
	label=$1
	[ "$rc" -eq 6 ] || { echo "$label: exit $rc, want 6; stderr: $(head -c 200 "$HW_SESSION/err")"; fail=1; }
	[ "$(wc -l <"$HW_SESSION/err")" -eq 1 ] || { echo "$label: stderr not one line: $(head -c 400 "$HW_SESSION/err")"; fail=1; }
	grep -q '^huewire: tmux' "$HW_SESSION/err" || { echo "$label: bad stderr: $(cat "$HW_SESSION/err")"; fail=1; }
}

# 1. apply with a fake tmux that exits 3: file written, reload ran and failed, exit 6
make_fake_tmux 3
run_real apply --target tmux hw-r1
check_exit6 "apply failed reload"
[ -f "$TMUX_CONF" ] || { echo "apply failed reload: tmux config not written"; fail=1; }
[ -s "$HW_SESSION/tmux-ran" ] || { echo "apply failed reload: fake tmux did not run"; fail=1; }
grep -q '^wrote ' "$HW_SESSION/out" || { echo "apply failed reload: no 'wrote' line: $(cat "$HW_SESSION/out")"; fail=1; }
grep -q 'failed (exit 3)' "$HW_SESSION/err" || { echo "apply failed reload: stderr missing exit 3: $(cat "$HW_SESSION/err")"; fail=1; }

# up-to-date apply runs no reload, so it still exits 0
rm -f "$HW_SESSION/tmux-ran"
run_real apply --target tmux hw-r1
[ "$rc" -eq 0 ] || { echo "apply up to date: exit $rc, want 0"; fail=1; }
[ ! -e "$HW_SESSION/tmux-ran" ] || { echo "apply up to date ran tmux"; fail=1; }

# 2. missing tool (empty BIN): files written, stderr says not found, exit 6
rm -f "$BIN/tmux"
run_real apply --target tmux hw-r2
check_exit6 "apply missing tmux"
grep -q 'not found; tmux not reloaded' "$HW_SESSION/err" || { echo "apply missing tmux: bad stderr: $(cat "$HW_SESSION/err")"; fail=1; }

# 3. set, preview, revert, next, prev with fake failing tmux: exit 6;
# set/next/prev still save state per cli/CONTRACT.md; preview does not
make_fake_tmux 3
rm -f "$TMUX_CONF" "$YAZI_FLAVOR" "$HW_SESSION/tmux-ran"

run_real set hw-r1
check_exit6 "set failed reload"
[ -f "$TMUX_CONF" ] && [ -f "$YAZI_FLAVOR" ] || { echo "set failed reload: files not written"; fail=1; }
[ "$("$HUEWIRE" current 2>/dev/null)" = "hw-r1" ] || { echo "set failed reload: state not saved"; fail=1; }

run_real preview hw-r2
check_exit6 "preview failed reload"
[ "$("$HUEWIRE" current 2>/dev/null)" = "hw-r1" ] || { echo "preview failed reload: state changed"; fail=1; }

run_real revert
check_exit6 "revert failed reload"
[ "$("$HUEWIRE" current 2>/dev/null)" = "hw-r1" ] || { echo "revert failed reload: state changed"; fail=1; }

run_real next
check_exit6 "next failed reload"
[ "$("$HUEWIRE" current 2>/dev/null)" = "hw-r2" ] || { echo "next failed reload: state not updated"; fail=1; }

run_real prev
check_exit6 "prev failed reload"
[ "$("$HUEWIRE" current 2>/dev/null)" = "hw-r1" ] || { echo "prev failed reload: state not updated"; fail=1; }

# 4. stdout unwritable beats reload failure (cli/apply.c and cli/choose/set.c
# check stdout before reload_failed; contract is silent on the precedence)
if [ -w /dev/full ]; then
	env -u HUEWIRE_RECORD PATH="$BIN" "$HUEWIRE" apply --target tmux hw-r2 >/dev/full 2>"$HW_SESSION/err"
	rc=$?
	[ "$rc" -eq 5 ] || { echo "apply failed reload + /dev/full: exit $rc, want 5"; fail=1; }
	env -u HUEWIRE_RECORD PATH="$BIN" "$HUEWIRE" set hw-r2 >/dev/full 2>"$HW_SESSION/err"
	rc=$?
	[ "$rc" -eq 5 ] || { echo "set failed reload + /dev/full: exit $rc, want 5"; fail=1; }
fi

# 5. control: a succeeding fake tmux (exit 0) exits 0
make_fake_tmux 0
run_real apply --target tmux hw-r1
[ "$rc" -eq 0 ] || { echo "control apply: exit $rc, want 0; stderr: $(cat "$HW_SESSION/err")"; fail=1; }
exit $fail
