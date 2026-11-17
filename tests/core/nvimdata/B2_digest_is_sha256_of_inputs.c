/* B2: nvimdata_digest() is the first 16 hex digits of sha256 over the
** committed mapping.json, overrides.json, tier1.json and huewire.lua (in
** that order, as bytes): the tables were made from these files.
** core/nvimdata/CONTRACT.md */
#include "nvimdata_test.h"

static const char	*g_script =
"import hashlib, pathlib, sys\n"
"root = pathlib.Path(sys.argv[1])\n"
"h = hashlib.sha256()\n"
"for rel in ('data/nvim/mapping.json', 'data/nvim/overrides.json',\n"
"            'data/nvim/tier1.json', 'core/nvimdata/huewire.lua'):\n"
"    p = root / rel\n"
"    if not p.is_file():\n"
"        print('missing ' + rel)\n"
"        sys.exit(0)\n"
"    h.update(p.read_bytes())\n"
"print(h.hexdigest()[:16])\n";

int	main(void)
{
	char		root[NT_PATH];
	char		args[NT_PATH + 4];
	char		msg[NT_LINE];
	char		*want;
	const char	*got;

	hw_session_begin();
	nt_root_path(root, sizeof(root), "");
	snprintf(args, sizeof(args), "'%s'", root);
	want = nt_python(g_script, args);
	want[strcspn(want, "\n")] = '\0';
	HW_CHECK(strncmp(want, "missing ", 8) != 0, want);
	got = nvimdata_digest();
	HW_CHECK(got != NULL, "nvimdata_digest() is NULL");
	if (got != NULL)
	{
		snprintf(msg, sizeof(msg), "nvimdata_digest() is '%s', want '%s'",
			got, want);
		HW_CHECK(strlen(got) == 16, msg);
		HW_CHECK(strcmp(got, want) == 0, msg);
	}
	free(want);
	return (hw_done());
}
