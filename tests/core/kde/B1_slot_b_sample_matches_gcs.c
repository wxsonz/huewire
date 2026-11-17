/* B1: for a sample of 50 themes (every accent in turn), slot B: our four
** files are gcs's kde.render files when gcs_ref.py `render` is told
** GhosttyA is active (HW_GCS_KDE_ACTIVE), with gcs's names read as
** huewire's. core/kde/CONTRACT.md */
#include "pairs.h"

#define NSAMPLE 50

static char	g_buf[TT_BUF];

static int	one(const char *theme, t_accent a, int k)
{
	char		outdir[PATH_MAX_LEN];
	char		what[2 * NAME_MAX_LEN + 32];
	t_schemes	s;
	t_kde_in	kin;
	t_config	cfg;
	t_target_in	in;
	t_render	r;

	memset(&s, 0, sizeof(s));
	s.count = 1;
	s.side[0] = SIDE_SINGLE;
	snprintf(what, sizeof(what), "slot B, %s/%s", g_tt_accents[a], theme);
	if (!tt_scheme(theme, a, &s.scheme[0]))
		return (0);
	snprintf(outdir, sizeof(outdir), "%s/slotb%d", getenv("HOME"), k);
	pr_gcs(a, outdir, theme);
	kin = tt_kde("HuewireA", "HuewireA", KDE_SLOT_B);
	cfg = tt_cfg(true);
	in = tt_in(&s, &kin, &cfg);
	r = render_init(g_buf, sizeof(g_buf));
	tt_not_built(kde_render(&in, &r));
	if (r.err != ERR_OK)
	{
		fprintf(stderr, "%s: err %d\n", what, r.err);
		return (0);
	}
	if (strstr(render_path(&r, 0), "HuewireB") == NULL)
	{
		fprintf(stderr, "%s: path %s is not slot B\n", what,
			render_path(&r, 0));
		return (0);
	}
	return (tt_same_files(&r, outdir, what));
}

int	main(void)
{
	int	n;
	int	bad;

	tt_need_gcs();
	hw_session_begin();
	setenv("HW_GCS_KDE_ACTIVE", "GhosttyA", 1);
	n = pr_load_names();
	HW_CHECK(n >= NSAMPLE, "50 themes in $HW_THEMES");
	if (n < NSAMPLE)
		return (hw_done());
	bad = 0;
	for (int k = 0; k < NSAMPLE; k++)
	{
		if (!one(g_names[(size_t)k * (size_t)n / NSAMPLE],
				(t_accent)(k % ACCENT_COUNT), k) && ++bad <= 20)
			HW_CHECK(0, "slot B differs from gcs (above)");
	}
	HW_CHECK(bad == 0, "sampled themes, slot B, as gcs");
	printf("%d themes, %d differ\n", NSAMPLE, bad);
	return (hw_done());
}
