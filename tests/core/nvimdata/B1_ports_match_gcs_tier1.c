/* B1: every port of nvimdata_ports() equals gcs's tier1.json, in its order:
** theme, nvim name, activate code, bg, fg and the 16 terminal colours.
** core/nvimdata/CONTRACT.md */
#include "nvimdata_test.h"

/* gcs's tier1.json (the file its nvim.tier1_for reads), one line a port */
static const char	*g_script =
"import json, sys\n"
"sys.dont_write_bytecode = True\n"
"sys.path.insert(0, sys.argv[1])\n"
"from gcs.targets import nvim\n"
"def rgb(s):\n"
"    assert len(s) == 7 and s[0] == '#', s\n"
"    return '#%06x' % int(s[1:], 16)\n"
"table = json.loads((nvim.DATA / 'tier1.json').read_text())\n"
"for theme, t in table.items():\n"
"    assert len(t['terminal']) == 16\n"
"    f = [theme, t['nvim'], t['activate'], rgb(t['bg']), rgb(t['fg'])]\n"
"    f += [rgb(x) for x in t['terminal']]\n"
"    for x in f:\n"
"        assert '\\t' not in x and '\\n' not in x\n"
"    print('\\t'.join(f))\n";

static void	nt_port(char *out, size_t cap, const t_nv_port *p)
{
	char	c[8];
	size_t	n;
	int		i;

	nt_rgb(c, p->bg);
	n = (size_t)snprintf(out, cap, "%s\t%s\t%s\t%s",
		p->theme ? p->theme : "(null)", p->nvim ? p->nvim : "(null)",
		p->activate ? p->activate : "(null)", c);
	nt_rgb(c, p->fg);
	n += (size_t)snprintf(out + n, cap - n, "\t%s", c);
	for (i = 0; i < ANSI_COUNT && n < cap; i++)
	{
		nt_rgb(c, p->terminal[i]);
		n += (size_t)snprintf(out + n, cap - n, "\t%s", c);
	}
	if (n < cap)
		snprintf(out + n, cap - n, "\n");
}

int	main(void)
{
	char			args[NT_PATH];
	char			line[NT_LINE];
	char			*want;
	char			*got;
	size_t			len;
	size_t			cap;
	uint32_t		n;
	uint32_t		i;
	uint32_t		nwant;
	const t_nv_port	*p;

	nt_need_gcs();
	hw_session_begin();
	snprintf(args, sizeof(args), "'%s'", nt_env("HW_GCS", ""));
	want = nt_python(g_script, args);
	nwant = 0;
	for (i = 0; want[i]; i++)
		nwant += (want[i] == '\n');
	n = 12345;
	p = nvimdata_ports(&n);
	snprintf(line, sizeof(line), "nvimdata_ports: count %u, want %u", n,
		nwant);
	HW_CHECK(n == nwant, line);
	HW_CHECK(n == 0 || p != NULL, "nvimdata_ports: NULL with a count");
	got = NULL;
	len = 0;
	cap = 0;
	nt_append(&got, &len, &cap, "");
	for (i = 0; p != NULL && i < n; i++)
	{
		nt_port(line, sizeof(line), &p[i]);
		nt_append(&got, &len, &cap, line);
	}
	HW_CHECK(nt_compare_lines("port", want, got) == 0,
		"ports differ from gcs's tier1.json");
	free(want);
	free(got);
	return (hw_done());
}
