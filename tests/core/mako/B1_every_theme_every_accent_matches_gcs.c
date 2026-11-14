/* B1: for every theme in $HW_THEMES and every accent, the file equals
** gcs's mako.render (HOME=<H>, dir[BASE_CONFIG]=<H>/.config) but its first
** line; a single scheme ignores pair_side (SIDE_LIGHT too).
** core/mako/CONTRACT.md */
#include "mako_test.h"
#include <dirent.h>

static char		g_buf[TT_BUF];
static t_schemes	g_s;

static int	one_side(const char *gcs, const char *what, t_side side)
{
	t_target_in	in;
	t_render	r;
	t_err		err;

	in = tt_in(&g_s, TT_CONFIG);
	in.pair_side = side;
	r = render_init(g_buf, sizeof(g_buf));
	err = mako_render(&in, &r);
	tt_not_built(err);
	if (err != ERR_OK || r.nfiles != 1)
	{
		fprintf(stderr, "%s: err %d, %u files, want ERR_OK and 1\n",
			what, err, r.nfiles);
		return (0);
	}
	if (strcmp(render_path(&r, 0), TT_CONFIG "/mako/huewire") != 0)
	{
		fprintf(stderr, "%s: path %s\n", what, render_path(&r, 0));
		return (0);
	}
	return (tt_same_file(&r, 0, gcs, what));
}

static int	one(const char *refdir, const char *theme, t_accent a)
{
	char		gcs[3 * PATH_MAX_LEN];
	char		what[2 * NAME_MAX_LEN + 32];

	memset(&g_s, 0, sizeof(g_s));
	g_s.count = 1;
	g_s.side[0] = SIDE_SINGLE;
	if (!tt_scheme(theme, a, &g_s.scheme[0]))
		return (0);
	snprintf(gcs, sizeof(gcs), "%s/%s/.config/mako/ghostty-colours",
		refdir, theme);
	snprintf(what, sizeof(what), "%s/%s", g_tt_accents[a], theme);
	if (!one_side(gcs, what, SIDE_SINGLE))
		return (0);
	snprintf(what, sizeof(what), "%s/%s (pair_side light)",
		g_tt_accents[a], theme);
	return (one_side(gcs, what, SIDE_LIGHT));
}

int	main(void)
{
	char			refdir[PATH_MAX_LEN];
	char			args[PATH_MAX_LEN];
	DIR				*d;
	struct dirent	*e;
	int				n;
	int				bad;

	tt_need_gcs();
	hw_session_begin();
	n = 0;
	bad = 0;
	for (int a = 0; a < ACCENT_COUNT; a++)
	{
		snprintf(args, sizeof(args), "renders mako %s '%s'",
			g_tt_accents[a], TT_HOME);
		tt_gcs_ref(args, refdir, sizeof(refdir));
		d = opendir(tt_env("HW_THEMES", "/usr/share/ghostty/themes"));
		HW_CHECK(d != NULL, "opendir $HW_THEMES");
		if (d == NULL)
			return (hw_done());
		while ((e = readdir(d)) != NULL)
		{
			if (e->d_name[0] == '.')
				continue ;
			n++;
			if (!one(refdir, e->d_name, (t_accent)a) && ++bad <= 20)
				HW_CHECK(0, "differs from gcs (above)");
		}
		closedir(d);
	}
	if (bad > 20)
		fprintf(stderr, "... %d renders differ in all\n", bad);
	HW_CHECK(bad == 0, "every theme, every accent as gcs");
	HW_CHECK(n >= 6, "themes found");
	printf("%d renders, %d differ\n", n, bad);
	return (hw_done());
}
