/* B1: for every theme in $HW_THEMES and every accent, and for at least
** 100 pairs (pair_side dark and light), both files equal gcs's render
** once gcs's names are huewire's. core/spicetify/CONTRACT.md */
#include "pairs.h"

static char			g_buf[TT_BUF];
static t_schemes	g_s;

static int	one_side(const char *gcs_dir, const char *what, t_side side)
{
	char		gcs_ini[3 * PATH_MAX_LEN];
	char		gcs_css[3 * PATH_MAX_LEN];
	t_target_in	in;
	t_render	r;
	t_err		err;

	in = tt_in(&g_s, TT_CONFIG, NULL);
	in.pair_side = side;
	r = render_init(g_buf, sizeof(g_buf));
	err = spicetify_render(&in, &r);
	tt_not_built(err);
	if (err != ERR_OK || r.nfiles != 2)
	{
		fprintf(stderr, "%s: err %d, %u files, want ERR_OK and 2\n",
			what, err, r.nfiles);
		return (0);
	}
	if (strcmp(render_path(&r, 0),
			TT_CONFIG "/spicetify/Themes/huewire/color.ini") != 0)
	{
		fprintf(stderr, "%s: path 0 %s\n", what, render_path(&r, 0));
		return (0);
	}
	if (strcmp(render_path(&r, 1),
			TT_CONFIG "/spicetify/Themes/huewire/user.css") != 0)
	{
		fprintf(stderr, "%s: path 1 %s\n", what, render_path(&r, 1));
		return (0);
	}
	snprintf(gcs_ini, sizeof(gcs_ini),
		"%s/.config/spicetify/Themes/Ghostty/color.ini", gcs_dir);
	snprintf(gcs_css, sizeof(gcs_css),
		"%s/.config/spicetify/Themes/Ghostty/user.css", gcs_dir);
	if (!tt_same_file(&r, 0, gcs_ini, what))
		return (0);
	return (tt_same_file(&r, 1, gcs_css, what));
}

static int	one_theme(const char *refdir, const char *theme, t_accent a)
{
	char	gcs_dir[3 * PATH_MAX_LEN];
	char	what[2 * NAME_MAX_LEN + 32];

	memset(&g_s, 0, sizeof(g_s));
	g_s.count = 1;
	g_s.side[0] = SIDE_SINGLE;
	if (!tt_scheme(theme, a, &g_s.scheme[0]))
		return (0);
	snprintf(gcs_dir, sizeof(gcs_dir), "%s/%s", refdir, theme);
	snprintf(what, sizeof(what), "%s/%s", g_tt_accents[a], theme);
	if (!one_side(gcs_dir, what, SIDE_SINGLE))
		return (0);
	snprintf(what, sizeof(what), "%s/%s (pair_side light)",
		g_tt_accents[a], theme);
	return (one_side(gcs_dir, what, SIDE_LIGHT));
}

static int	test_themes(void)
{
	char			refdir[PATH_MAX_LEN];
	char			args[PATH_MAX_LEN];
	DIR				*d;
	struct dirent	*e;
	int				n;
	int				bad;

	n = 0;
	bad = 0;
	for (int a = 0; a < ACCENT_COUNT; a++)
	{
		snprintf(args, sizeof(args), "renders spicetify %s '%s'",
			g_tt_accents[a], TT_HOME);
		tt_gcs_ref(args, refdir, sizeof(refdir));
		d = opendir(tt_env("HW_THEMES", "/usr/share/ghostty/themes"));
		HW_CHECK(d != NULL, "opendir $HW_THEMES");
		if (d == NULL)
			return (0);
		while ((e = readdir(d)) != NULL)
		{
			if (e->d_name[0] == '.')
				continue ;
			n++;
			if (!one_theme(refdir, e->d_name, (t_accent)a) && ++bad <= 20)
				HW_CHECK(0, "differs from gcs (above)");
		}
		closedir(d);
	}
	if (bad > 20)
		fprintf(stderr, "... %d renders differ in all\n", bad);
	HW_CHECK(bad == 0, "every theme, every accent as gcs");
	HW_CHECK(n >= 6, "themes found");
	printf("%d single renders, %d differ\n", n, bad);
	return (bad == 0);
}

static int	pair_dark(const char *light, const char *dark, t_accent a,
	const char *gcs_dir)
{
	static const t_side	sides[2] = {SIDE_SINGLE, SIDE_DARK};
	char				gcs_ini[3 * PATH_MAX_LEN];
	char				gcs_css[3 * PATH_MAX_LEN];
	char				what[3 * NAME_MAX_LEN];
	t_render			r;
	int					ok;

	snprintf(gcs_ini, sizeof(gcs_ini),
		"%s/.config/spicetify/Themes/Ghostty/color.ini", gcs_dir);
	snprintf(gcs_css, sizeof(gcs_css),
		"%s/.config/spicetify/Themes/Ghostty/user.css", gcs_dir);
	ok = 1;
	for (int i = 0; i < 2; i++)
	{
		snprintf(what, sizeof(what), "%s/light:%s,dark:%s (pair_side %d)",
			g_tt_accents[a], light, dark, (int)sides[i]);
		if (!pr_render(light, dark, a, sides[i], &r, g_buf, sizeof(g_buf),
				what)
			|| !tt_same_file(&r, 0, gcs_ini, what)
			|| !tt_same_file(&r, 1, gcs_css, what))
			ok = 0;
	}
	return (ok);
}

static int	pair_light(const char *light, const char *dark, t_accent a,
	const char *gcs_dir)
{
	char		gcs_ini[3 * PATH_MAX_LEN];
	char		gcs_css[3 * PATH_MAX_LEN];
	char		what[3 * NAME_MAX_LEN];
	t_render	r;

	snprintf(gcs_ini, sizeof(gcs_ini),
		"%s/.config/spicetify/Themes/Ghostty/color.ini", gcs_dir);
	snprintf(gcs_css, sizeof(gcs_css),
		"%s/.config/spicetify/Themes/Ghostty/user.css", gcs_dir);
	snprintf(what, sizeof(what), "%s/light:%s,dark:%s (pair_side light)",
		g_tt_accents[a], light, dark);
	if (!pr_render(light, dark, a, SIDE_LIGHT, &r, g_buf, sizeof(g_buf), what))
		return (0);
	if (!tt_same_file(&r, 0, gcs_ini, what))
		return (0);
	return (tt_same_file(&r, 1, gcs_css, what));
}

static int	test_pairs(int n_themes)
{
	char		outdir[PATH_MAX_LEN];
	char		theme[3 * NAME_MAX_LEN];
	const char	*light;
	const char	*dark;
	int			bad;
	int			k;

	bad = 0;
	for (k = 0; k < NPAIRS; k++)
	{
		t_accent	a;

		a = (t_accent)(k % ACCENT_COUNT);
		pr_pick(k, n_themes, &light, &dark);
		/* dark side: pair rendered by gcs */
		snprintf(outdir, sizeof(outdir), "%s/pair%d", getenv("HOME"), k);
		snprintf(theme, sizeof(theme), "light:%s,dark:%s", light, dark);
		pr_gcs(a, outdir, theme);
		if (!pair_dark(light, dark, a, outdir) && ++bad <= 20)
			HW_CHECK(0, "pair dark side differs from gcs");
		/* light side: light theme alone rendered by gcs */
		snprintf(outdir, sizeof(outdir), "%s/light%d", getenv("HOME"), k);
		pr_gcs(a, outdir, light);
		if (!pair_light(light, dark, a, outdir) && ++bad <= 20)
			HW_CHECK(0, "pair light side differs from gcs");
	}
	HW_CHECK(bad == 0, "every pair matches gcs");
	printf("%d pairs checked, %d differ\n", k, bad);
	return (bad == 0);
}

int	main(void)
{
	int	n_themes;

	tt_need_gcs();
	hw_session_begin();
	n_themes = pr_load_names();
	HW_CHECK(n_themes >= 2, "at least two themes in $HW_THEMES");
	if (n_themes < 2)
		return (hw_done());
	test_themes();
	test_pairs(n_themes);
	return (hw_done());
}
