/* B1: every theme in $HW_THEMES, every accent: each file equals gcs's
** render (gcs_ref.py renders yazi), with gcs's names read as ours.
** core/yazi/CONTRACT.md */
#include "yazi_test.h"

static char		g_buf[YT_BUF];
static t_scheme	g_one;
static t_schemes	g_s;

/* 1 when the theme was rendered and checked; 0 stops the run */
static int	check_theme(const char *themes, const char *refdir,
		const char *name, t_accent accent)
{
	char		what[512];
	char		dir[PATH_MAX_LEN];
	t_config	cfg;
	t_target_in	in;
	t_render	out;
	t_err		err;

	snprintf(what, sizeof(what), "%s, %s", name, g_yt_accents[accent]);
	if (!yt_theme_scheme(themes, name, accent, &g_one))
	{
		HW_CHECK(0, "could not build the scheme (core/theme, core/scheme)");
		return (0);
	}
	yt_single(&g_s, &g_one);
	memset(&cfg, 0, sizeof(cfg));
	cfg.accent = accent;
	in = yt_in(&g_s, &cfg);
	out = render_init(g_buf, sizeof(g_buf));
	err = yazi_render(&in, &out);
	if (err != ERR_OK)
	{
		fprintf(stderr, "%s: yazi_render returned %d\n", what, (int)err);
		HW_CHECK(0, "yazi_render returns ERR_OK");
		return (0);
	}
	HW_CHECK(out.nfiles == 2, "a single theme: two files");
	snprintf(dir, sizeof(dir), "%s/%s", refdir, name);
	yt_check_file(&out, 0, "huewire", "ghostty", "flavor.toml", dir, what);
	yt_check_file(&out, 1, "huewire", "ghostty", "tmtheme.xml", dir, what);
	return (g_hw_failed < 20);
}

int	main(void)
{
	const char	*themes;
	char		**names;
	size_t		n;
	size_t		i;
	int			a;
	char		refdir[PATH_MAX_LEN];
	const char	*args[5];
	int			st;

	yt_need_gcs();
	themes = getenv("HW_THEMES") ? getenv("HW_THEMES")
		: "/usr/share/ghostty/themes";
	n = yt_themes(themes, &names);
	if (n == 0)
		hw_skip("no themes in HW_THEMES");
	hw_session_begin();
	for (a = 0; a < ACCENT_COUNT && g_hw_failed < 20; a++)
	{
		args[0] = "renders";
		args[1] = "yazi";
		args[2] = g_yt_accents[a];
		args[3] = YT_HOME;
		args[4] = NULL;
		st = yt_gcs_ref(args, refdir, sizeof(refdir));
		if (st != 0)
		{
			fprintf(stderr, "gcs_ref.py renders yazi %s exited %d\n",
				g_yt_accents[a], st);
			HW_CHECK(0, "gcs's reference for yazi");
			break ;
		}
		for (i = 0; i < n; i++)
			if (!check_theme(themes, refdir, names[i], (t_accent)a))
				break ;
	}
	for (i = 0; i < n; i++)
		free(names[i]);
	free(names);
	return (hw_done());
}
