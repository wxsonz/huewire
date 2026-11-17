# B2: running gen.py into a temporary folder gives the committed tables.c
# byte for byte, twice, and changes none of its inputs.
# core/nvimdata/CONTRACT.md
set -u
. "$HW_TESTLIB/session.sh"
. "$(dirname "$0")/gen_tree.bash"
hw_session

t=$HW_SESSION/tree
nt_tree "$t"
nt_snapshot "$t" >"$HW_SESSION/before"
fail=0
for run in 1 2; do
	if ! nt_gen "$t"; then
		echo "FAIL: run $run: gen.py failed on the committed data:"
		cat "$t.out"
		exit 1
	fi
	if [ ! -f "$t/core/nvimdata/tables.c" ]; then
		echo "FAIL: run $run: gen.py wrote no core/nvimdata/tables.c"
		cat "$t.out"
		exit 1
	fi
	if ! cmp "$NT_ROOT/core/nvimdata/tables.c" "$t/core/nvimdata/tables.c"; then
		echo "FAIL: run $run: the committed tables.c is not what gen.py writes:"
		diff "$NT_ROOT/core/nvimdata/tables.c" "$t/core/nvimdata/tables.c" |
			head -20
		fail=1
	fi
done
nt_snapshot "$t" | grep -v ' \./core/nvimdata/tables\.c$' >"$HW_SESSION/after"
if ! diff "$HW_SESSION/before" "$HW_SESSION/after"; then
	echo "FAIL: gen.py changed or added files besides tables.c (above)"
	fail=1
fi
exit $fail
