/* B3: when out is too small (its buffer, or its file table): ERR_NO_SPACE,
** and no file is left open. core/yazi/CONTRACT.md */
#include "yazi_test.h"

static char			g_buf[YT_BUF];
static t_scheme		g_light;
static t_scheme		g_dark;
static t_schemes	g_s;

/* every buffer size up to what the render needs fails; that size works */
static void	check_sizes(const t_target_in *in, const char *what)
{
	t_render	out;
	size_t		need;
	size_t		cap;
	t_err		err;
	char		msg[256];
	int			bad;

	out = render_init(g_buf, sizeof(g_buf));
	err = yazi_render(in, &out);
	snprintf(msg, sizeof(msg), "%s: a large buffer works (got %d)", what,
		(int)err);
	HW_CHECK(err == ERR_OK, msg);
	if (err != ERR_OK)
		return ;
	need = out.text.len + 1;
	bad = 0;
	for (cap = 0; cap < need && bad < 5; cap++)
	{
		out = render_init(g_buf, cap);
		err = yazi_render(in, &out);
		snprintf(msg, sizeof(msg), "%s: cap %zu of %zu: ERR_NO_SPACE, "
			"returned and in out->err, nothing open (got %d, %d, open %d)",
			what, cap, need, (int)err, (int)out.err, (int)out.open);
		if (err != ERR_NO_SPACE || out.err != ERR_NO_SPACE || out.open)
		{
			HW_CHECK(0, msg);
			bad++;
		}
	}
	out = render_init(g_buf, need);
	err = yazi_render(in, &out);
	snprintf(msg, sizeof(msg), "%s: cap %zu (just enough) works", what, need);
	HW_CHECK(err == ERR_OK && !out.open, msg);
}

/* out already holds `used` files: the render's own don't fit */
static void	check_files_full(const t_target_in *in, uint32_t used,
		const char *what)
{
	t_render	out;
	uint32_t	i;
	t_err		err;
	char		msg[256];

	out = render_init(g_buf, sizeof(g_buf));
	for (i = 0; i < used; i++)
	{
		render_file_begin(&out, "/x");
		render_file_end(&out);
	}
	err = yazi_render(in, &out);
	snprintf(msg, sizeof(msg), "%s, %u files already: ERR_NO_SPACE, "
		"nothing open (got %d, %d, open %d)", what, used, (int)err,
		(int)out.err, (int)out.open);
	HW_CHECK(err == ERR_NO_SPACE && out.err == ERR_NO_SPACE && !out.open,
		msg);
}

int	main(void)
{
	t_config	cfg;
	t_target_in	in;

	hw_session_begin();
	HW_CHECK(yt_scheme("Test Dark", g_yt_theme_dark,
			sizeof(g_yt_theme_dark) - 1, ACCENT_RED, &g_dark),
		"built the dark test scheme");
	HW_CHECK(yt_scheme("Test Light", g_yt_theme_light,
			sizeof(g_yt_theme_light) - 1, ACCENT_RED, &g_light),
		"built the light test scheme");
	memset(&cfg, 0, sizeof(cfg));
	cfg.accent = ACCENT_RED;

	yt_single(&g_s, &g_dark);
	in = yt_in(&g_s, &cfg);
	check_sizes(&in, "single");
	check_files_full(&in, RENDER_FILES_MAX - 1, "single");
	check_files_full(&in, RENDER_FILES_MAX, "single");

	yt_pair(&g_s, &g_light, &g_dark);
	in = yt_in(&g_s, &cfg);
	check_sizes(&in, "pair");
	check_files_full(&in, RENDER_FILES_MAX - 3, "pair");
	check_files_full(&in, RENDER_FILES_MAX - 1, "pair");
	return (hw_done());
}
