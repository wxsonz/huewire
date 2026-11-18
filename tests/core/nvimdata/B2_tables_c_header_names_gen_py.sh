# B2: the header of the committed tables.c names the real generator,
# core/nvimdata/gen/gen.py, and that file exists. (The contract is silent
# on the header; this tests what tables.c says now.)
# core/nvimdata/CONTRACT.md
set -u
. "$(dirname "$0")/gen_tree.bash"

gen=core/nvimdata/gen/gen.py
fail=0
if [ ! -f "$NT_ROOT/$gen" ]; then
	echo "FAIL: $gen does not exist"
	fail=1
fi
# the comment at the top of tables.c, up to its closing */
header=$(sed -n '1,/\*\//p' "$NT_ROOT/core/nvimdata/tables.c" | tr -d '\n')
case $header in
*"/* core/nvimdata/tables.c: generated"*) ;;
*)
	echo "FAIL: tables.c does not start with its header comment: $header"
	fail=1
	;;
esac
case $header in
*" by $gen "* | *" by $gen"[\ \(]*) ;;
*)
	echo "FAIL: the header of tables.c does not name $gen: $header"
	fail=1
	;;
esac
exit $fail
