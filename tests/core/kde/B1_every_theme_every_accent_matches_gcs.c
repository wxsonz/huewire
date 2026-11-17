/* B1: for every theme in $HW_THEMES and every accent, slot A (nothing
** shown yet), shadows kept: our four files are gcs's kde.render files
** (HOME=<H>, dir[BASE_DATA]=<H>/.local/share, dir[BASE_CACHE]=<H>/.cache),
** byte for byte, with gcs's names read as huewire's.
** core/kde/CONTRACT.md */
#include "kde_test.h"
#include <dirent.h>

static char		g_buf[TT_BUF];
static t_schemes	g_s;

static int	one(const char *refdir, const char *theme, t_accent a)
{
	char		root[3 * PATH_MAX_LEN];
	char		what[2 * NAME_MAX_LEN + 32];
	t_kde_in	k;
	t_config	cfg;
	t_target_in	in;
	t_render	r;

	memset(&g_s, 0, sizeof(g_s));
	g_s.count = 1;
	g_s.side[0] = SIDE_SINGLE;
	if (!tt_scheme(theme, a, &g_s.scheme[0]))
		return (0);
	k = tt_kde("", "", KDE_SLOT_A);
	cfg = tt_cfg(true);
	in = tt_in(&g_s, &k, &cfg);
	r = render_init(g_buf, sizeof(g_buf));
	snprintf(what, sizeof(what), "%s/%s", g_tt_accents[a], theme);
	tt_not_built(kde_render(&in, &r));
	if (r.err != ERR_OK)
	{
		fprintf(stderr, "%s: err %d\n", what, r.err);
		return (0);
	}
	snprintf(root, sizeof(root), "%s/%s", refdir, theme);
	return (tt_same_files(&r, root, what));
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
		snprintf(args, sizeof(args), "renders kde %s '%s'",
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
	HW_CHECK(bad == 0, "every theme, every accent, slot A, as gcs");
	HW_CHECK(n >= 6, "themes found");
	printf("%d renders, %d differ\n", n, bad);
	return (hw_done());
}
