#!/bin/bash
# B14: `install x` and `uninstall x` exit 2 (one `huewire: ` line, nothing on
# stdout, nothing changed); with stdout unwritable they exit 5.
# cli/install/CONTRACT.md
. "$HW_TESTLIB/session.sh"
hw_session
fail=0
mkdir -p "$XDG_CONFIG_HOME/huewire" "$XDG_CONFIG_HOME/tmux"
printf 'targets = ["tmux"]\n' >"$XDG_CONFIG_HOME/huewire/config.toml"
printf 'set -g mouse on\n' >"$XDG_CONFIG_HOME/tmux/tmux.conf"
snapshot() {
	(cd "$HW_SESSION" && find . -type f ! -name out ! -name err ! -name '*.snap' -exec sha256sum {} + | sort -k2)
}
snapshot >"$HW_SESSION/before.snap"

for args in "install x" "uninstall x" "install --bogus" "install x y" "uninstall -h"; do
	# shellcheck disable=SC2086
	"$HUEWIRE" $args >"$HW_SESSION/out" 2>"$HW_SESSION/err"
	rc=$?
	[ "$rc" -eq 2 ] || { echo "B14: huewire $args: exit $rc, want 2"; fail=1; }
	[ ! -s "$HW_SESSION/out" ] || { echo "B14: huewire $args: stdout not empty"; fail=1; }
	[ "$(wc -l <"$HW_SESSION/err")" -eq 1 ] || { echo "B14: huewire $args: stderr is not one line"; fail=1; }
	grep -q '^huewire: ' "$HW_SESSION/err" || { echo "B14: huewire $args: no 'huewire: ' line"; fail=1; }
done
snapshot >"$HW_SESSION/after.snap"
cmp -s "$HW_SESSION/before.snap" "$HW_SESSION/after.snap" || { echo "B14: a usage error changed a file"; fail=1; }

# stdout unwritable: exit 5, one `huewire: ` line (install says something here)
if [ -w /dev/full ]; then
	"$HUEWIRE" install >/dev/full 2>"$HW_SESSION/err"
	rc=$?
	[ "$rc" -eq 5 ] || { echo "B14: install to /dev/full: exit $rc, want 5; stderr: $(head -c 200 "$HW_SESSION/err")"; fail=1; }
	grep -q '^huewire: ' "$HW_SESSION/err" || { echo "B14: install to /dev/full: no 'huewire: ' line"; fail=1; }
	"$HUEWIRE" uninstall >/dev/full 2>"$HW_SESSION/err"
	rc=$?
	[ "$rc" -eq 5 ] || { echo "B14: uninstall to /dev/full: exit $rc, want 5; stderr: $(head -c 200 "$HW_SESSION/err")"; fail=1; }
	grep -q '^huewire: ' "$HW_SESSION/err" || { echo "B14: uninstall to /dev/full: no 'huewire: ' line"; fail=1; }
fi
# closed stdout (uninstall of nothing prints nothing, so install)
"$HUEWIRE" install >&- 2>"$HW_SESSION/err"
rc=$?
[ "$rc" -eq 5 ] || { echo "B14: install with stdout closed: exit $rc, want 5"; fail=1; }
exit $fail
