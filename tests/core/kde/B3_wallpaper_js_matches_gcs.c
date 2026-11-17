/* B3: kde_wallpaper_js's text plus a newline is gcs_ref.py
** kde-wallpaper-js's output, for single themes and for the side of a
** pair kde.pick takes (dark; light is gcs's light theme alone); and a
** small out gives ERR_NO_SPACE, bad input leaves out alone.
** core/kde/CONTRACT.md */
#include "pairs.h"

static char	g_buf[TT_BUF];

/* ours for the scheme(s) and side, then compared with gcs's output */
static int	same(const t_schemes *s, t_side side, const char *args,
	const char *what)
{
	t_target_in	in;
	t_text		t;
	char		*gcs;
	size_t		glen;
	int			ok;

	in = tt_in(s, NULL, NULL);
	in.pair_side = side;
	t = text_init(g_buf, sizeof(g_buf));
	tt_not_built(kde_wallpaper_js(&in, &t));
	gcs = tt_gcs_all(args, &glen);
	ok = (glen == t.len + 1 && memcmp(gcs, t.data, t.len) == 0
			&& gcs[t.len] == '\n');
	if (!ok)
		fprintf(stderr, "%s: differs from gcs (ours %zu bytes + newline, "
			"gcs %zu)\n", what, t.len, glen);
	free(gcs);
	return (ok);
}

static int	one(const char *light, const char *dark, t_accent a)
{
	static t_schemes	s;
	char				args[4 * NAME_MAX_LEN + 64];
	char				ql[2 * NAME_MAX_LEN + 16];
	char				qp[4 * NAME_MAX_LEN + 16];
	char				pair[3 * NAME_MAX_LEN];
	int					ok;

	memset(&s, 0, sizeof(s));
	s.count = 2;
	s.side[0] = SIDE_LIGHT;
	s.side[1] = SIDE_DARK;
	if (!tt_scheme(light, a, &s.scheme[0]) || !tt_scheme(dark, a, &s.scheme[1]))
		return (0);
	snprintf(pair, sizeof(pair), "light:%s,dark:%s", light, dark);
	tt_quote(qp, sizeof(qp), pair);
	tt_quote(ql, sizeof(ql), light);
	snprintf(args, sizeof(args), "kde-wallpaper-js %s %s", g_tt_accents[a], qp);
	ok = same(&s, SIDE_DARK, args, "pair, dark side");
	ok &= same(&s, SIDE_SINGLE, args, "pair, side 0 is dark");
	snprintf(args, sizeof(args), "kde-wallpaper-js %s %s", g_tt_accents[a], ql);
	ok &= same(&s, SIDE_LIGHT, args, "pair, light side");
	s.count = 1;
	s.side[0] = SIDE_SINGLE;
	ok &= same(&s, SIDE_DARK, args, "single theme (light), any side");
	return (ok);
}

static void	small_out(void)
{
	t_schemes	s;
	t_target_in	in;
	t_text		t;
	size_t		need;

	tt_pair(&s);
	in = tt_in(&s, NULL, NULL);
	t = text_init(g_buf, sizeof(g_buf));
	tt_not_built(kde_wallpaper_js(&in, &t));
	need = t.len;
	HW_CHECK(need > 0, "setup: the script has text");
	for (size_t cap = 1; cap <= need; cap++)
	{
		t = text_init(g_buf, cap);
		HW_CHECK(kde_wallpaper_js(&in, &t) == ERR_NO_SPACE,
			"every cap too small: ERR_NO_SPACE");
	}
	t = text_init(g_buf, need + 1);
	HW_CHECK(kde_wallpaper_js(&in, &t) == ERR_OK, "exact cap: ERR_OK");
}

static void	bad_input(void)
{
	t_schemes	s;
	t_target_in	in;
	t_text		t;
	char		buf[64];
	uint32_t	counts[4] = {0, 3, 255, UINT32_MAX};

	tt_pair(&s);
	memset(buf, 'x', sizeof(buf));
	t = text_init(buf, sizeof(buf));
	text_put(&t, "ab");
	in = tt_in(NULL, NULL, NULL);
	HW_CHECK(kde_wallpaper_js(&in, &t) == ERR_BAD_INPUT, "NULL schemes");
	for (uint32_t c = 0; c < 4; c++)
	{
		s.count = counts[c];
		in = tt_in(&s, NULL, NULL);
		HW_CHECK(kde_wallpaper_js(&in, &t) == ERR_BAD_INPUT, "bad count");
	}
	HW_CHECK(t.len == 2 && !t.full && strcmp(buf, "ab") == 0,
		"out unchanged");
}

int	main(void)
{
	const char	*light;
	const char	*dark;
	int			n;
	int			bad;

	tt_need_gcs();
	hw_session_begin();
	n = pr_load_names();
	HW_CHECK(n >= 2, "two themes in $HW_THEMES");
	if (n < 2)
		return (hw_done());
	bad = 0;
	for (int k = 0; k < 40; k++)
	{
		pr_pick(k, n, &light, &dark);
		if (!one(light, dark, (t_accent)(k % ACCENT_COUNT)) && ++bad <= 20)
			HW_CHECK(0, "wallpaper script differs from gcs (above)");
	}
	HW_CHECK(bad == 0, "wallpaper script as gcs");
	small_out();
	bad_input();
	return (hw_done());
}
