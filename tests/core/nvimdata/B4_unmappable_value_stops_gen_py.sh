# B4: a value gen.py can't map (an unknown role, a malformed mix: or
# tint:) stops gen.py with a message naming the group; nothing is written.
# Each case is a bad copy of the data in a temporary folder.
# core/nvimdata/CONTRACT.md
set -u
. "$HW_TESTLIB/session.sh"
. "$(dirname "$0")/gen_tree.bash"
hw_session

fail=0
n=0

# bad <file> <group> <attr> <value>: sets <group>'s <attr> to <value> in
# data/nvim/<file> of a fresh copy, runs gen.py there and checks it
bad() {
	local file=$1 group=$2 attr=$3 value=$4 t
	n=$((n + 1))
	t=$HW_SESSION/tree$n
	nt_tree "$t"
	printf 'not written by gen.py\n' >"$t/core/nvimdata/tables.c"
	"${PYTHON3:-python3}" -I - "$t/data/nvim/$file" "$group" "$attr" \
		"$value" <<-'EOF'
		import json, sys
		path, group, attr, value = sys.argv[1:]
		with open(path) as f:
		    d = json.load(f)
		d.setdefault(group, {})[attr] = value
		with open(path, "w") as f:
		    json.dump(d, f, indent=1)
		EOF
	nt_snapshot "$t" >"$t.before"
	if nt_gen "$t"; then
		echo "FAIL: $file $group $attr='$value': gen.py exited 0"
		fail=1
	fi
	if ! grep -qF -- "$group" "$t.out"; then
		echo "FAIL: $file $group $attr='$value': the message does not name" \
			"'$group':"
		sed 's/^/  | /' "$t.out" | head -10
		fail=1
	fi
	nt_snapshot "$t" >"$t.after"
	if ! diff "$t.before" "$t.after" >/dev/null; then
		echo "FAIL: $file $group $attr='$value': gen.py wrote files:"
		diff "$t.before" "$t.after"
		fail=1
	fi
}

bad mapping.json HwUnknownRole fg nosuchrole
bad mapping.json HwNotARole fg theme_name
bad mapping.json HwMixNotANumber bg mix:abc
bad mapping.json HwMixEmpty fg mix:
bad mapping.json HwTintUnknownRole bg tint:nosuch:0.2
bad mapping.json HwTintNoAmount bg tint:blue
bad overrides.json HwOverrideUnknownRole sp purple
bad overrides.json HwOverrideBadMix fg mix:0.5x
exit $fail
