/* B1: for at least 100 light/dark pairs, the one file equals gcs's
** fuzzel.render after the first line: with pair_side dark (0, gcs's
** default kde_side, or SIDE_DARK) gcs's render of "light:A,dark:B"; with
** SIDE_LIGHT gcs's render of A alone. core/fuzzel/CONTRACT.md */
#include "fuzzel_test.h"
#include <dirent.h>

#define NPAIRS 120
#define MAXTHEMES 4096

static char		g_buf[TT_BUF];
static t_schemes	g_s;
static char		g_names[MAXTHEMES][NAME_MAX_LEN];

static int	cmp(const void *a, const void *b)
{
	return (strcmp((const char *)a, (const char *)b));
}

static int	load_names(void)
{
	DIR				*d;
	struct dirent	*e;
	int				n;

	d = opendir(tt_env("HW_THEMES", "/usr/share/ghostty/themes"));
	if (d == NULL)
		return (0);
	n = 0;
	while ((e = readdir(d)) != NULL && n < MAXTHEMES)
	{
		/* gcs splits "light:A,dark:B" on ',' and ':' */
		if (e->d_name[0] == '.' || strpbrk(e->d_name, ",:"))
			continue ;
		snprintf(g_names[n++], NAME_MAX_LEN, "%s", e->d_name);
	}
	closedir(d);
	qsort(g_names, (size_t)n, sizeof(g_names[0]), cmp);
	return (n);
}

/* our render of the pair with pair_side `side`, against the gcs file */
static int	side(t_side pside, const char *gcs_file, const char *what)
{
	t_target_in	in;
	t_render	r;
	t_err		err;

	in = tt_in(&g_s, TT_CONFIG);
	in.pair_side = pside;
	r = render_init(g_buf, sizeof(g_buf));
	err = fuzzel_render(&in, &r);
	tt_not_built(err);
	if (err != ERR_OK || r.nfiles != 1)
	{
		fprintf(stderr, "%s: err %d, %u files, want ERR_OK and 1\n",
			what, err, r.nfiles);
		return (0);
	}
	if (strcmp(render_path(&r, 0), TT_CONFIG TT_FILE) != 0)
	{
		fprintf(stderr, "%s: path %s, want %s\n", what, render_path(&r, 0),
			TT_CONFIG TT_FILE);
		return (0);
	}
	return (tt_same_file(&r, 0, gcs_file, what));
}

static int	pair(const char *light, const char *dark, t_accent a,
	const char *outdir, const char *refdir)
{
	char	p[3 * PATH_MAX_LEN];
	char	what[3 * NAME_MAX_LEN + 32];
	int		ok;

	memset(&g_s, 0, sizeof(g_s));
	g_s.count = 2;
	g_s.side[0] = SIDE_LIGHT;
	g_s.side[1] = SIDE_DARK;
	if (!tt_scheme(light, a, &g_s.scheme[0])
		|| !tt_scheme(dark, a, &g_s.scheme[1]))
		return (0);
	snprintf(p, sizeof(p), "%s" TT_GCS_FILE, outdir);
	snprintf(what, sizeof(what), "%s/light:%s,dark:%s, pair_side 0",
		g_tt_accents[a], light, dark);
	ok = side((t_side)0, p, what);
	snprintf(what, sizeof(what), "%s/light:%s,dark:%s, SIDE_DARK",
		g_tt_accents[a], light, dark);
	ok &= side(SIDE_DARK, p, what);
	/* gcs's render of the light theme alone: the renders cache */
	snprintf(p, sizeof(p), "%s/%s" TT_GCS_FILE, refdir, light);
	snprintf(what, sizeof(what), "%s/light:%s,dark:%s, SIDE_LIGHT",
		g_tt_accents[a], light, dark);
	ok &= side(SIDE_LIGHT, p, what);
	return (ok);
}

int	main(void)
{
	static char	refdir[ACCENT_COUNT][PATH_MAX_LEN];
	char		outdir[PATH_MAX_LEN];
	char		args[4 * PATH_MAX_LEN];
	char		ql[2 * NAME_MAX_LEN];
	char		qd[2 * NAME_MAX_LEN];
	char		theme[3 * NAME_MAX_LEN];
	int			n;
	int			bad;
	int			k;

	tt_need_gcs();
	hw_session_begin();
	n = load_names();
	HW_CHECK(n >= 2, "two themes in $HW_THEMES");
	if (n < 2)
		return (hw_done());
	for (int a = 0; a < ACCENT_COUNT; a++)
	{
		snprintf(args, sizeof(args), "renders fuzzel %s '%s'",
			g_tt_accents[a], TT_HOME);
		tt_gcs_ref(args, refdir[a], sizeof(refdir[a]));
	}
	bad = 0;
	for (k = 0; k < NPAIRS; k++)
	{
		const char	*light = g_names[(size_t)k * (size_t)n / NPAIRS];
		const char	*dark = g_names[((size_t)k * (size_t)n / NPAIRS
				+ (size_t)n / 2 + (size_t)k) % (size_t)n];
		t_accent	a = (t_accent)(k % ACCENT_COUNT);

		if (k == 0)
			dark = light;
		snprintf(outdir, sizeof(outdir), "%s/pair%d", getenv("HOME"), k);
		snprintf(theme, sizeof(theme), "light:%s,dark:%s", light, dark);
		tt_quote(ql, sizeof(ql), theme);
		tt_quote(qd, sizeof(qd), outdir);
		snprintf(args, sizeof(args), "render fuzzel %s '%s' %s %s",
			g_tt_accents[a], TT_HOME, qd, ql);
		tt_gcs_ref(args, NULL, 0);
		if (!pair(light, dark, a, outdir, refdir[a]) && ++bad <= 20)
			HW_CHECK(0, "pair differs from gcs (above)");
	}
	HW_CHECK(bad == 0, "every pair as gcs, each side");
	printf("%d pairs, %d differ\n", k, bad);
	return (hw_done());
}
