#!/bin/bash
# B13: install then uninstall: every file byte for byte as before (those
# install made are gone); uninstall again: exit 0, nothing changed.
# cli/install/CONTRACT.md
. "$HW_TESTLIB/session.sh"
hw_session
fail=0
mkdir -p "$XDG_CONFIG_HOME/huewire" "$XDG_CONFIG_HOME/tmux" "$XDG_CONFIG_HOME/ghostty" \
	"$XDG_CONFIG_HOME/mako" "$XDG_CONFIG_HOME/yazi" "$XDG_CONFIG_HOME/nvim"
printf 'targets = ["tmux", "ghostty", "mako", "fuzzel", "yazi", "nvim"]\n' >"$XDG_CONFIG_HOME/huewire/config.toml"
printf 'set -g mouse on' >"$XDG_CONFIG_HOME/tmux/tmux.conf"
printf 'font-size = 12\r\n' >"$XDG_CONFIG_HOME/ghostty/config"
printf 'font=mono\n' >"$XDG_CONFIG_HOME/mako/config"
# no fuzzel config: install makes it, uninstall removes it again
printf '[flavor]\ndark = "old"\n' >"$XDG_CONFIG_HOME/yazi/theme.toml"
printf 'vim.opt.number = true\n' >"$XDG_CONFIG_HOME/nvim/init.lua"

# every file of the session but the record of what install changed
snapshot() {
	(cd "$HW_SESSION" && find . -type f ! -path './state/*' ! -name out ! -name err ! -name '*.snap' \
		-exec sha256sum {} + | sort -k2)
}
snapshot >"$HW_SESSION/before.snap"

"$HUEWIRE" install >"$HW_SESSION/out" 2>"$HW_SESSION/err"
rc=$?
[ "$rc" -eq 0 ] || { echo "B13: install: exit $rc, want 0; stderr: $(head -c 300 "$HW_SESSION/err")"; fail=1; }
snapshot >"$HW_SESSION/installed.snap"
cmp -s "$HW_SESSION/before.snap" "$HW_SESSION/installed.snap" && { echo "B13: install changed no file"; fail=1; }
[ -e "$XDG_CONFIG_HOME/fuzzel/fuzzel.ini" ] || { echo "B13: install made no fuzzel.ini"; fail=1; }

"$HUEWIRE" uninstall >"$HW_SESSION/out" 2>"$HW_SESSION/err"
rc=$?
[ "$rc" -eq 0 ] || { echo "B13: uninstall: exit $rc, want 0; stderr: $(head -c 300 "$HW_SESSION/err")"; fail=1; }
[ ! -s "$HW_SESSION/err" ] || { echo "B13: uninstall: stderr: $(head -c 300 "$HW_SESSION/err")"; fail=1; }
snapshot >"$HW_SESSION/after.snap"
cmp -s "$HW_SESSION/before.snap" "$HW_SESSION/after.snap" ||
	{ echo "B13: a file differs after uninstall"; diff "$HW_SESSION/before.snap" "$HW_SESSION/after.snap" | head -8; fail=1; }
[ ! -e "$XDG_CONFIG_HOME/fuzzel/fuzzel.ini" ] || { echo "B13: fuzzel.ini (made by install) is still there"; fail=1; }

# again: nothing to do
"$HUEWIRE" uninstall >"$HW_SESSION/out" 2>"$HW_SESSION/err"
rc=$?
[ "$rc" -eq 0 ] || { echo "B13: second uninstall: exit $rc, want 0; stderr: $(head -c 300 "$HW_SESSION/err")"; fail=1; }
[ ! -s "$HW_SESSION/err" ] || { echo "B13: second uninstall: stderr: $(head -c 300 "$HW_SESSION/err")"; fail=1; }
snapshot >"$HW_SESSION/again.snap"
cmp -s "$HW_SESSION/after.snap" "$HW_SESSION/again.snap" || { echo "B13: second uninstall changed a file"; fail=1; }
exit $fail
