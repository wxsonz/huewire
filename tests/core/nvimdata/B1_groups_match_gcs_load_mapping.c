/* B1: every group of nvimdata_groups() equals gcs's nvim.load_mapping(), in
** its order: name, fg/bg/sp kind, role and t (bit for bit as Python
** float()), and styles. core/nvimdata/CONTRACT.md */
#include "nvimdata_test.h"

/* gcs's load_mapping(), one line a group (the format nt_group writes) */
static const char	*g_script =
"import struct, sys\n"
"sys.dont_write_bytecode = True\n"
"sys.path.insert(0, sys.argv[1])\n"
"from gcs.targets import nvim\n"
"def hx(t):\n"
"    return struct.pack('>d', float(t)).hex()\n"
"def col(spec, attr):\n"
"    if attr not in spec:\n"
"        return 'none'\n"
"    v = spec[attr]\n"
"    if v.startswith('mix:'):\n"
"        return 'mix:' + hx(v[4:])\n"
"    if v.startswith('tint:'):\n"
"        _, role, t = v.split(':')\n"
"        return 'tint:%s:%s' % (role, hx(t))\n"
"    return 'role:' + v\n"
"for name, spec in nvim.load_mapping().items():\n"
"    st = 0\n"
"    for i, s in enumerate(nvim.STYLES):\n"
"        if spec.get(s):\n"
"            st |= 1 << i\n"
"    assert '\\t' not in name and '\\n' not in name\n"
"    print('%s\\tfg=%s\\tbg=%s\\tsp=%s\\tstyles=%u' % (name, col(spec, 'fg'),\n"
"          col(spec, 'bg'), col(spec, 'sp'), st))\n";

static void	nt_group(char *out, size_t cap, const t_nv_group *g)
{
	char	fg[64];
	char	bg[64];
	char	sp[64];

	nt_colour(fg, sizeof(fg), g->fg);
	nt_colour(bg, sizeof(bg), g->bg);
	nt_colour(sp, sizeof(sp), g->sp);
	snprintf(out, cap, "%s\tfg=%s\tbg=%s\tsp=%s\tstyles=%u\n",
		g->name ? g->name : "(null)", fg, bg, sp, (unsigned)g->styles);
}

int	main(void)
{
	char				args[NT_PATH];
	char				line[NT_LINE];
	char				*want;
	char				*got;
	size_t				len;
	size_t				cap;
	uint32_t			n;
	uint32_t			i;
	uint32_t			nwant;
	const t_nv_group	*g;

	nt_need_gcs();
	hw_session_begin();
	snprintf(args, sizeof(args), "'%s'", nt_env("HW_GCS", ""));
	want = nt_python(g_script, args);
	nwant = 0;
	for (i = 0; want[i]; i++)
		nwant += (want[i] == '\n');
	n = 12345;
	g = nvimdata_groups(&n);
	snprintf(line, sizeof(line), "nvimdata_groups: count %u, want %u", n,
		nwant);
	HW_CHECK(n == nwant, line);
	HW_CHECK(n == 0 || g != NULL, "nvimdata_groups: NULL with a count");
	got = NULL;
	len = 0;
	cap = 0;
	nt_append(&got, &len, &cap, "");
	for (i = 0; g != NULL && i < n; i++)
	{
		nt_group(line, sizeof(line), &g[i]);
		nt_append(&got, &len, &cap, line);
	}
	HW_CHECK(nt_compare_lines("group", want, got) == 0,
		"groups differ from gcs's load_mapping()");
	free(want);
	free(got);
	return (hw_done());
}
