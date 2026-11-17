/* B1 (PROOF-8): gcs's _rgb is round(x * 255) with x = byte / 255.0 (what
** hex_to_rgb gives); for all 256 bytes that is the byte, so kde writes
** the byte. Then a scheme whose colours are known is written as those
** bytes. core/kde/CONTRACT.md */
#include "kde_test.h"
#include <math.h>

static char	g_buf[TT_BUF];

static void	round_trip(void)
{
	int		bad;
	double	x;

	bad = 0;
	for (int v = 0; v < 256; v++)
	{
		x = (double)v / 255.0;
		/* Python's round() on a float: half to even, as rint */
		if ((int)rint(x * 255.0) != v)
			bad++;
	}
	HW_CHECK(bad == 0, "round((byte / 255) * 255) is the byte, all 256");
}

static void	known_colours(void)
{
	t_schemes	s;
	t_kde_in	k;
	t_config	cfg;
	t_target_in	in;
	t_render	r;
	const char	*d;

	tt_single(&s, TT_DARK);
	k = tt_kde("", "", KDE_SLOT_A);
	cfg = tt_cfg(true);
	in = tt_in(&s, &k, &cfg);
	r = render_init(g_buf, sizeof(g_buf));
	tt_not_built(kde_render(&in, &r));
	HW_CHECK(r.err == ERR_OK && r.nfiles == 5, "setup: four files and the style");
	if (r.nfiles != 5)
		return ;
	d = render_data(&r, 0);
	HW_CHECK(strstr(d, "[Colors:View]\n") != NULL
		&& strstr(d, "BackgroundNormal=30,30,46\n") != NULL,
		"#1e1e2e is 30,30,46");
	HW_CHECK(strstr(d, "[ColorEffects:Disabled]\nColor=30,30,46\n") != NULL,
		"the effects' colour is the background's bytes");
	HW_CHECK(strstr(d, "ForegroundNormal=205,214,244\n") != NULL,
		"#cdd6f4 is 205,214,244");
}

int	main(void)
{
	round_trip();
	known_colours();
	return (hw_done());
}
