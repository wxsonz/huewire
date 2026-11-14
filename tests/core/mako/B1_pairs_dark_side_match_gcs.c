/* B1: for at least 100 light/dark pairs, with pair_side dark (0, which is
** SIDE_SINGLE, and SIDE_DARK), the file equals gcs's mako.render of
** "light:A,dark:B" (kde_side unset: dark) but its first line.
** core/mako/CONTRACT.md */
#include "pairs.h"

static char	g_buf[TT_BUF];

static int	pair(const char *light, const char *dark, t_accent a,
	const char *gcs)
{
	static const t_side	sides[2] = {SIDE_SINGLE, SIDE_DARK};
	t_render			r;
	char				what[3 * NAME_MAX_LEN];
	int					ok;

	ok = 1;
	for (int i = 0; i < 2; i++)
	{
		snprintf(what, sizeof(what), "%s/light:%s,dark:%s (pair_side %d)",
			g_tt_accents[a], light, dark, (int)sides[i]);
		if (!pr_render(light, dark, a, sides[i], &r, g_buf, sizeof(g_buf),
				what) || !tt_same_file(&r, 0, gcs, what))
			ok = 0;
	}
	return (ok);
}

int	main(void)
{
	char		outdir[PATH_MAX_LEN];
	char		gcs[2 * PATH_MAX_LEN];
	char		theme[3 * NAME_MAX_LEN];
	const char	*light;
	const char	*dark;
	int			n;
	int			bad;
	int			k;

	tt_need_gcs();
	hw_session_begin();
	n = pr_load_names();
	HW_CHECK(n >= 2, "two themes in $HW_THEMES");
	if (n < 2)
		return (hw_done());
	bad = 0;
	for (k = 0; k < NPAIRS; k++)
	{
		t_accent	a = (t_accent)(k % ACCENT_COUNT);

		pr_pick(k, n, &light, &dark);
		snprintf(outdir, sizeof(outdir), "%s/pair%d", getenv("HOME"), k);
		snprintf(theme, sizeof(theme), "light:%s,dark:%s", light, dark);
		pr_gcs(a, outdir, theme);
		snprintf(gcs, sizeof(gcs), "%s/.config/mako/ghostty-colours", outdir);
		if (!pair(light, dark, a, gcs) && ++bad <= 20)
			HW_CHECK(0, "pair differs from gcs (above)");
	}
	HW_CHECK(bad == 0, "every pair, dark side, as gcs");
	printf("%d pairs, %d differ\n", k, bad);
	return (hw_done());
}
