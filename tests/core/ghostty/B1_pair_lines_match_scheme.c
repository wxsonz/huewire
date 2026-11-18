/* B1: a pair: huewire-light and huewire-dark hold the header and the 22
** lines of their built scheme, huewire.conf the header, the theme line and
** the toast line, for 120 pairs from $HW_THEMES; ghostty +validate-config
** passes on every file written (when ghostty is there). */
#include "ghostty_test.h"

#define PAIRS 120

static char	g_buf[HWG_BUF];

static void	check_pair(const t_hwg_themes *t, int li, int di, t_accent a,
	const char *config, int validate)
{
	t_scheme	light;
	t_scheme	dark;
	t_schemes	ss;
	t_target_in	in;
	t_render	r;
	char		want[HWG_EXP];
	char		path[PATH_MAX_LEN];
	char		label[PATH_MAX_LEN];
	size_t		len;
	t_err		e;

	if (!hwg_build(t, li, a, &light) || !hwg_build(t, di, a, &dark))
		return ;
	snprintf(label, sizeof(label), "B1 pair light:%s,dark:%s accent %d",
		t->name[li], t->name[di], (int)a);
	hwg_pair(&ss, &light, &dark);
	hwg_in(&in, &ss, config);
	r = render_init(g_buf, sizeof(g_buf));
	e = ghostty_render(&in, &r);
	if (e != ERR_OK)
	{
		fprintf(stderr, "%s: returned %d, want ERR_OK (%d)\n", label,
			(int)e, (int)ERR_OK);
		HW_CHECK(0, label);
		return ;
	}
	HW_CHECK(r.err == ERR_OK, "B1: out->err is ERR_OK");
	HW_CHECK(r.nfiles == 3, "B1: a pair writes exactly three files");
	len = hwg_theme_text(want, sizeof(want), &light);
	hwg_path(path, sizeof(path), config, "huewire-light");
	HW_CHECK(hwg_file_is(&r, 0, path, want, len, label), label);
	len = hwg_theme_text(want, sizeof(want), &dark);
	hwg_path(path, sizeof(path), config, "huewire-dark");
	HW_CHECK(hwg_file_is(&r, 1, path, want, len, label), label);
	len = hwg_pair_conf(want, sizeof(want), config);
	hwg_path(path, sizeof(path), config, "huewire.conf");
	HW_CHECK(hwg_file_is(&r, 2, path, want, len, label), label);
	if (validate)
		hwg_validate_all(&r, label);
}

int	main(void)
{
	t_hwg_themes	t;
	const char		*config;
	int				validate;
	int				k;
	int				li;
	int				di;

	hw_session_begin();
	config = getenv("XDG_CONFIG_HOME");
	t = hwg_themes();
	validate = hwg_have_ghostty();
	if (!validate)
		printf("ghostty not installed: +validate-config part skipped\n");
	for (k = 0; k < PAIRS && g_hw_failed < 20; k++)
	{
		li = (int)(((long)k * 7919) % t.n);
		di = (int)(((long)k * 104729 + 13) % t.n);
		if (di == li && t.n > 1)
			di = (di + 1) % t.n;
		check_pair(&t, li, di, (t_accent)(k % ACCENT_COUNT), config,
			validate);
	}
	/* a theme paired with itself is still a pair */
	if (g_hw_failed < 20)
		check_pair(&t, 0, 0, ACCENT_BLUE, config, validate);
	printf("B1 pair: %d pairs\n", PAIRS + 1);
	hwg_themes_free(&t);
	return (hw_done());
}
