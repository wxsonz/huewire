/* B1: for at least 100 light/dark pairs with pair_side SIDE_LIGHT, the
** file equals gcs's mako.render of the light theme alone but its first
** line. core/mako/CONTRACT.md */
#include "pairs.h"

static char	g_buf[TT_BUF];

int	main(void)
{
	char		outdir[PATH_MAX_LEN];
	char		gcs[2 * PATH_MAX_LEN];
	char		what[3 * NAME_MAX_LEN];
	const char	*light;
	const char	*dark;
	t_render	r;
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
		snprintf(outdir, sizeof(outdir), "%s/light%d", getenv("HOME"), k);
		pr_gcs(a, outdir, light);
		snprintf(gcs, sizeof(gcs), "%s/.config/mako/ghostty-colours", outdir);
		snprintf(what, sizeof(what), "%s/light:%s,dark:%s (pair_side light)",
			g_tt_accents[a], light, dark);
		if ((!pr_render(light, dark, a, SIDE_LIGHT, &r, g_buf, sizeof(g_buf),
					what) || !tt_same_file(&r, 0, gcs, what)) && ++bad <= 20)
			HW_CHECK(0, "pair's light side differs from gcs (above)");
	}
	HW_CHECK(bad == 0, "every pair, light side, as gcs's light theme alone");
	printf("%d pairs, %d differ\n", k, bad);
	return (hw_done());
}
