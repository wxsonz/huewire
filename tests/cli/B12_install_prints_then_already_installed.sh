#!/bin/bash
# B12: `install` with each default target's config there: each app's line is
# printed; a second install prints only `already installed` lines, exit 0, and
# every file's bytes are the same as after the first. cli/install/CONTRACT.md
. "$HW_TESTLIB/session.sh"
hw_session
fail=0
mkdir -p "$XDG_CONFIG_HOME/huewire" "$XDG_CONFIG_HOME/tmux" "$XDG_CONFIG_HOME/ghostty" \
	"$XDG_CONFIG_HOME/mako" "$XDG_CONFIG_HOME/fuzzel" "$XDG_CONFIG_HOME/yazi" \
	"$XDG_CONFIG_HOME/nvim"
printf 'targets = ["tmux", "ghostty", "mako", "fuzzel", "yazi", "nvim"]\n' >"$XDG_CONFIG_HOME/huewire/config.toml"
printf 'set -g mouse on\n' >"$XDG_CONFIG_HOME/tmux/tmux.conf"
printf 'font-size = 12\n' >"$XDG_CONFIG_HOME/ghostty/config"
printf 'font=mono\n' >"$XDG_CONFIG_HOME/mako/config"
printf '[main]\nterminal=foot\n' >"$XDG_CONFIG_HOME/fuzzel/fuzzel.ini"
printf '[flavor]\ndark = "old"\n' >"$XDG_CONFIG_HOME/yazi/theme.toml"
printf 'vim.opt.number = true\n' >"$XDG_CONFIG_HOME/nvim/init.lua"

# every file of the session, with its bytes' sum
snapshot() {
	(cd "$HW_SESSION" && find . -type f ! -name out ! -name err ! -name '*.snap' -exec sha256sum {} + | sort -k2)
}

"$HUEWIRE" install >"$HW_SESSION/out" 2>"$HW_SESSION/err"
rc=$?
[ "$rc" -eq 0 ] || { echo "B12: install: exit $rc, want 0; stderr: $(head -c 300 "$HW_SESSION/err")"; fail=1; }
[ ! -s "$HW_SESSION/err" ] || { echo "B12: install: stderr: $(head -c 300 "$HW_SESSION/err")"; fail=1; }
for app in tmux ghostty mako fuzzel yazi nvim; do
	grep -q "^$app: " "$HW_SESSION/out" || { echo "B12: install: no '$app: ' line: $(head -c 600 "$HW_SESSION/out")"; fail=1; }
done
grep -q '^tmux: added ' "$HW_SESSION/out" || { echo "B12: install: no 'tmux: added' line"; fail=1; }
grep -q '^yazi: set ' "$HW_SESSION/out" || { echo "B12: install: no 'yazi: set' line"; fail=1; }
grep -q 'huewire.conf' "$XDG_CONFIG_HOME/tmux/tmux.conf" || { echo "B12: install: tmux.conf does not read huewire.conf"; fail=1; }
[ "$(tail -n 1 "$HW_SESSION/out")" = 'huewire: installed; run huewire set <theme> to recolour' ] ||
	{ echo "B12: install: last line is '$(tail -n 1 "$HW_SESSION/out")'"; fail=1; }
snapshot >"$HW_SESSION/first.snap"

"$HUEWIRE" install >"$HW_SESSION/out" 2>"$HW_SESSION/err"
rc=$?
[ "$rc" -eq 0 ] || { echo "B12: second install: exit $rc, want 0"; fail=1; }
[ ! -s "$HW_SESSION/err" ] || { echo "B12: second install: stderr: $(head -c 300 "$HW_SESSION/err")"; fail=1; }
[ -s "$HW_SESSION/out" ] || { echo "B12: second install: no lines"; fail=1; }
if grep -qv ': already installed$' "$HW_SESSION/out"; then
	echo "B12: second install: a line that is not 'already installed': $(grep -v ': already installed$' "$HW_SESSION/out" | head -c 300)"
	fail=1
fi
[ "$(wc -l <"$HW_SESSION/out")" -eq 6 ] || { echo "B12: second install: not one line per app: $(head -c 400 "$HW_SESSION/out")"; fail=1; }
snapshot >"$HW_SESSION/second.snap"
cmp -s "$HW_SESSION/first.snap" "$HW_SESSION/second.snap" || { echo "B12: second install changed a file"; diff "$HW_SESSION/first.snap" "$HW_SESSION/second.snap" | head -5; fail=1; }
exit $fail
