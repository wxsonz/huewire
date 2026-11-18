# B4: a group or override entry that is not an object (a string, a number,
# a list, null) stops gen.py with a message naming the group; nothing is
# written. Each case is a bad copy of the data in a temporary folder.
# core/nvimdata/CONTRACT.md
set -u
. "$HW_TESTLIB/session.sh"
. "$(dirname "$0")/gen_tree.bash"
hw_session

fail=0
n=0

# bad <file> <group> <json>: sets <group> to the JSON text <json> in
# data/nvim/<file> of a fresh copy, runs gen.py there and checks it
bad() {
	local file=$1 group=$2 json=$3 t
	n=$((n + 1))
	t=$HW_SESSION/tree$n
	nt_tree "$t"
	printf 'not written by gen.py\n' >"$t/core/nvimdata/tables.c"
	"${PYTHON3:-python3}" -I - "$t/data/nvim/$file" "$group" "$json" \
		<<-'EOF2'
		import json, sys
		path, group, text = sys.argv[1:]
		with open(path) as f:
		    d = json.load(f)
		d[group] = json.loads(text)
		with open(path, "w") as f:
		    json.dump(d, f, indent=1)
		EOF2
	nt_snapshot "$t" >"$t.before"
	if nt_gen "$t"; then
		echo "FAIL: $file $group=$json: gen.py exited 0"
		fail=1
	fi
	if ! grep -qF -- "$group" "$t.out"; then
		echo "FAIL: $file $group=$json: the message does not name '$group':"
		sed 's/^/  | /' "$t.out" | head -10
		fail=1
	fi
	if grep -q Traceback "$t.out"; then
		echo "FAIL: $file $group=$json: a traceback, not a message:"
		sed 's/^/  | /' "$t.out" | head -10
		fail=1
	fi
	nt_snapshot "$t" >"$t.after"
	if ! diff "$t.before" "$t.after" >/dev/null; then
		echo "FAIL: $file $group=$json: gen.py wrote files:"
		diff "$t.before" "$t.after"
		fail=1
	fi
}

bad mapping.json HwGroupString '"red"'
bad mapping.json HwGroupNumber '7'
bad mapping.json HwGroupList '["fg", "red"]'
bad mapping.json HwGroupNull 'null'
bad overrides.json HwOverrideString '"red"'
bad overrides.json HwOverrideNumber '7'
bad overrides.json HwOverrideList '["fg", "red"]'
bad overrides.json HwOverrideNull 'null'
exit $fail
