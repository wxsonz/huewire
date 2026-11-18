/* B1: one scheme: huewire.conf is the header, the 22 lines of the built
** scheme and the no-reload-toast line, for every theme in $HW_THEMES and
** every accent; ghostty +validate-config passes on what is written (when
** ghostty is there). */
#include "ghostty_test.h"

static char	g_buf[HWG_BUF];
static char	g_buf2[HWG_BUF];

static void	check_one(const t_hwg_themes *t, int i, t_accent a,
	const char *config, int validate)
{
	t_scheme	s;
	t_schemes	ss;
	t_target_in	in;
	t_render	r;
	t_render	r2;
	char		want[HWG_EXP];
	char		path[PATH_MAX_LEN];
	char		label[PATH_MAX_LEN];
	size_t		len;
	t_err		e;

	if (!hwg_build(t, i, a, &s))
		return ;
	snprintf(label, sizeof(label), "B1 single %s accent %d", t->name[i],
		(int)a);
	hwg_single(&ss, &s);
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
	HW_CHECK(r.nfiles == 1, "B1: one scheme writes exactly one file");
	len = hwg_single_conf(want, sizeof(want), &s);
	hwg_path(path, sizeof(path), config, "huewire.conf");
	HW_CHECK(hwg_file_is(&r, 0, path, want, len, label), label);
	r2 = render_init(g_buf2, sizeof(g_buf2));
	HW_CHECK(ghostty_render(&in, &r2) == ERR_OK
		&& r2.nfiles == r.nfiles && r2.text.len == r.text.len
		&& memcmp(r2.text.data, r.text.data, r.text.len) == 0,
		"B1: a second render gives the same bytes");
	if (validate)
		hwg_validate_all(&r, label);
}

int	main(void)
{
	t_hwg_themes	t;
	const char		*config;
	int				validate;
	int				i;
	int				a;

	hw_session_begin();
	config = getenv("XDG_CONFIG_HOME");
	t = hwg_themes();
	validate = hwg_have_ghostty();
	if (!validate)
		printf("ghostty not installed: +validate-config part skipped\n");
	for (i = 0; i < t.n && g_hw_failed < 20; i++)
		for (a = 0; a < ACCENT_COUNT && g_hw_failed < 20; a++)
			check_one(&t, i, (t_accent)a, config,
				validate && a == i % ACCENT_COUNT);
	printf("B1 single: %d themes x %d accents\n", t.n, ACCENT_COUNT);
	hwg_themes_free(&t);
	return (hw_done());
}
