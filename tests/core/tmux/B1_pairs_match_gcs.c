/* B1: for at least 100 light/dark pairs (gcs's "light:A,dark:B"), each
** file equals gcs's tmux.render but its first line, gcs's names read as
** ours, the hooks' paths included. core/tmux/CONTRACT.md */
#include "tmux_test.h"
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

static int	pair(const char *light, const char *dark, t_accent a,
	const char *outdir)
{
	static const char	*gcs_names[3] = {"ghostty-colours-light.conf",
		"ghostty-colours-dark.conf", "ghostty-colours.conf"};
	static const char	*our_names[3] = {"huewire-light.conf",
		"huewire-dark.conf", "huewire.conf"};
	t_target_in			in;
	t_render			r;
	t_err				err;
	char				p[3 * PATH_MAX_LEN];
	char				what[3 * NAME_MAX_LEN];
	int					ok;

	snprintf(what, sizeof(what), "%s/light:%s,dark:%s", g_tt_accents[a],
		light, dark);
	memset(&g_s, 0, sizeof(g_s));
	g_s.count = 2;
	g_s.side[0] = SIDE_LIGHT;
	g_s.side[1] = SIDE_DARK;
	if (!tt_scheme(light, a, &g_s.scheme[0])
		|| !tt_scheme(dark, a, &g_s.scheme[1]))
		return (0);
	in = tt_in(&g_s, TT_CONFIG);
	r = render_init(g_buf, sizeof(g_buf));
	err = tmux_render(&in, &r);
	tt_not_built(err);
	if (err != ERR_OK || r.nfiles != 3)
	{
		fprintf(stderr, "%s: err %d, %u files, want ERR_OK and 3\n",
			what, err, r.nfiles);
		return (0);
	}
	ok = 1;
	for (uint32_t i = 0; i < 3; i++)
	{
		snprintf(p, sizeof(p), TT_CONFIG "/tmux/%s", our_names[i]);
		if (strcmp(render_path(&r, i), p) != 0)
		{
			fprintf(stderr, "%s: file %u is %s, want %s\n", what, i,
				render_path(&r, i), p);
			ok = 0;
			continue ;
		}
		snprintf(p, sizeof(p), "%s/.config/tmux/%s", outdir, gcs_names[i]);
		ok &= tt_same_file(&r, i, p, what);
	}
	return (ok);
}

int	main(void)
{
	char	outdir[PATH_MAX_LEN];
	char	args[4 * PATH_MAX_LEN];
	char	ql[2 * NAME_MAX_LEN];
	char	qd[2 * NAME_MAX_LEN];
	char	theme[3 * NAME_MAX_LEN];
	int		n;
	int		bad;
	int		k;

	tt_need_gcs();
	hw_session_begin();
	n = load_names();
	HW_CHECK(n >= 2, "two themes in $HW_THEMES");
	if (n < 2)
		return (hw_done());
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
		snprintf(args, sizeof(args), "render tmux %s '%s' %s %s",
			g_tt_accents[a], TT_HOME, qd, ql);
		tt_gcs_ref(args, NULL, 0);
		if (!pair(light, dark, a, outdir) && ++bad <= 20)
			HW_CHECK(0, "pair differs from gcs (above)");
	}
	HW_CHECK(bad == 0, "every pair as gcs");
	printf("%d pairs, %d differ\n", k, bad);
	return (hw_done());
}
