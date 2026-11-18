#!/bin/bash
# B6: `apply` exits 5 when apply_run returns an error (ERR_IO or ERR_BAD_INPUT):
# one `huewire: ` line on stderr, nothing recorded.
# cli/CONTRACT.md maps ERR_IO/ERR_BAD_INPUT to exit 4 for theme/state and is
# silent on apply_run errors beyond "anything else"; cli/apply.c returns exit 5
# (CODE_INTERNAL) for every non-OK error from apply_run.
. "$HW_TESTLIB/session.sh"
hw_session
export XDG_DATA_DIRS=$HW_SESSION/share
THEMES=$HW_SESSION/share/ghostty/themes
mkdir -p "$THEMES"
printf 'background = #101010\nforeground = #e0e0e0\npalette = 4=#3070c0\n' >"$THEMES/hw-b6-err"
fail=0

# 1. write failure (ERR_IO): $XDG_CONFIG_HOME/tmux is a regular file, not a dir
printf 'block\n' >"$XDG_CONFIG_HOME/tmux"
"$HUEWIRE" apply --target tmux hw-b6-err >"$HW_SESSION/out" 2>"$HW_SESSION/err"
rc=$?
[ "$rc" -eq 5 ] || { echo "B6: apply write error: exit $rc, want 5; stderr: $(head -c 200 "$HW_SESSION/err")"; fail=1; }
[ ! -s "$HW_SESSION/out" ] || { echo "B6: apply write error: stdout not empty: $(head -c 200 "$HW_SESSION/out")"; fail=1; }
[ "$(wc -l <"$HW_SESSION/err")" -eq 1 ] || { echo "B6: apply write error: stderr not one line: $(head -c 400 "$HW_SESSION/err")"; fail=1; }
grep -q '^huewire: tmux: ' "$HW_SESSION/err" || { echo "B6: apply write error: bad stderr: $(cat "$HW_SESSION/err")"; fail=1; }
[ ! -e "$HUEWIRE_RECORD" ] || { echo "B6: apply write error recorded an action"; fail=1; }
rm -f "$XDG_CONFIG_HOME/tmux"

# 2. partial write failure on a multi-file target (yazi): flavor.toml writes,
# tmtheme.xml is blocked by a directory -> still exits 5, nothing recorded
mkdir -p "$XDG_CONFIG_HOME/yazi/flavors/huewire.yazi/tmtheme.xml"
"$HUEWIRE" apply --target yazi hw-b6-err >"$HW_SESSION/out" 2>"$HW_SESSION/err"
rc=$?
[ "$rc" -eq 5 ] || { echo "B6: apply yazi partial write error: exit $rc, want 5; stderr: $(head -c 200 "$HW_SESSION/err")"; fail=1; }
[ "$(wc -l <"$HW_SESSION/err")" -eq 1 ] || { echo "B6: apply yazi partial write error: stderr not one line: $(head -c 400 "$HW_SESSION/err")"; fail=1; }
grep -q '^huewire: yazi: ' "$HW_SESSION/err" || { echo "B6: apply yazi partial write error: bad stderr: $(cat "$HW_SESSION/err")"; fail=1; }
[ ! -e "$HUEWIRE_RECORD" ] || { echo "B6: apply yazi write error recorded an action"; fail=1; }
rm -rf "$XDG_CONFIG_HOME/yazi"

# 3. config_load error inside apply_run (ERR_BAD_INPUT): bad config.toml
# Note: sys/apply forwards config_load's line verbatim (no `huewire: ` prefix).
mkdir -p "$XDG_CONFIG_HOME/huewire"
printf 'targets = [\n' >"$XDG_CONFIG_HOME/huewire/config.toml"
"$HUEWIRE" apply --target tmux hw-b6-err >"$HW_SESSION/out" 2>"$HW_SESSION/err"
rc=$?
[ "$rc" -eq 5 ] || { echo "B6: apply bad config: exit $rc, want 5; stderr: $(head -c 200 "$HW_SESSION/err")"; fail=1; }
[ ! -s "$HW_SESSION/out" ] || { echo "B6: apply bad config: stdout not empty: $(head -c 200 "$HW_SESSION/out")"; fail=1; }
[ "$(wc -l <"$HW_SESSION/err")" -eq 1 ] || { echo "B6: apply bad config: stderr not one line: $(head -c 400 "$HW_SESSION/err")"; fail=1; }
grep -q 'config\.toml:' "$HW_SESSION/err" || { echo "B6: apply bad config: bad stderr: $(cat "$HW_SESSION/err")"; fail=1; }
[ ! -e "$HUEWIRE_RECORD" ] || { echo "B6: apply bad config recorded an action"; fail=1; }

# 4. control: remove the bad config and apply succeeds with exit 0
rm -f "$XDG_CONFIG_HOME/huewire/config.toml"
"$HUEWIRE" apply --target tmux hw-b6-err >"$HW_SESSION/out" 2>"$HW_SESSION/err"
rc=$?
[ "$rc" -eq 0 ] || { echo "B6: control apply: exit $rc, want 0; stderr: $(head -c 200 "$HW_SESSION/err")"; fail=1; }
exit $fail
