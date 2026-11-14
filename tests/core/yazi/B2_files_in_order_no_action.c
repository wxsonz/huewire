/* B2: the files come in the contract's order (huewire.yazi, or light then
** dark; flavor.toml then tmtheme.xml), and there is no action.
** core/yazi/CONTRACT.md */
#include "yazi_test.h"

static char			g_buf[YT_BUF];
static t_scheme		g_light;
static t_scheme		g_dark;
static t_schemes	g_s;

static void	check_paths(const t_render *out, const char *const *want,
		uint32_t n, const char *what)
{
	uint32_t	i;
	char		path[PATH_MAX_LEN];
	char		msg[PATH_MAX_LEN + 128];
	const char	*got;

	snprintf(msg, sizeof(msg), "%s: %u files (got %u)", what, n, out->nfiles);
	HW_CHECK(out->nfiles == n, msg);
	for (i = 0; i < n; i++)
	{
		snprintf(path, sizeof(path), YT_FLAVORS "%s", want[i]);
		got = render_path(out, i);
		snprintf(msg, sizeof(msg), "%s: file %u is %s (got %s)", what, i,
			path, got ? got : "(none)");
		HW_CHECK(got != NULL && strcmp(got, path) == 0, msg);
	}
	HW_CHECK(render_path(out, n) == NULL, "no file after those");
	snprintf(msg, sizeof(msg), "%s: no action (got %u)", what, out->nactions);
	HW_CHECK(out->nactions == 0, msg);
	HW_CHECK(!out->open, "no file left open");
	HW_CHECK(out->err == ERR_OK, "out->err is ERR_OK");
}

int	main(void)
{
	static const char	*single[] = {
		"huewire.yazi/flavor.toml", "huewire.yazi/tmtheme.xml"};
	static const char	*pair[] = {
		"huewire-light.yazi/flavor.toml", "huewire-light.yazi/tmtheme.xml",
		"huewire-dark.yazi/flavor.toml", "huewire-dark.yazi/tmtheme.xml"};
	t_config			cfg;
	t_target_in			in;
	t_render			out;
	t_err				err;

	hw_session_begin();
	HW_CHECK(yt_scheme("Test Dark", g_yt_theme_dark,
			sizeof(g_yt_theme_dark) - 1, ACCENT_BLUE, &g_dark),
		"built the dark test scheme");
	HW_CHECK(yt_scheme("Test Light", g_yt_theme_light,
			sizeof(g_yt_theme_light) - 1, ACCENT_BLUE, &g_light),
		"built the light test scheme");
	memset(&cfg, 0, sizeof(cfg));
	cfg.accent = ACCENT_BLUE;

	yt_single(&g_s, &g_dark);
	in = yt_in(&g_s, &cfg);
	out = render_init(g_buf, sizeof(g_buf));
	err = yazi_render(&in, &out);
	HW_CHECK(err == ERR_OK, "single: yazi_render returns ERR_OK");
	if (err == ERR_NOT_BUILT)
		fprintf(stderr, "yazi_render: ERR_NOT_BUILT\n");
	check_paths(&out, single, 2, "single");

	yt_pair(&g_s, &g_light, &g_dark);
	in = yt_in(&g_s, &cfg);
	out = render_init(g_buf, sizeof(g_buf));
	err = yazi_render(&in, &out);
	HW_CHECK(err == ERR_OK, "pair: yazi_render returns ERR_OK");
	check_paths(&out, pair, 4, "pair");

	/* the order is the side's, not the scheme's darkness: pair_side and a
	** light scheme on the dark side change nothing in the names */
	yt_pair(&g_s, &g_dark, &g_light);
	in = yt_in(&g_s, &cfg);
	in.pair_side = SIDE_LIGHT;
	out = render_init(g_buf, sizeof(g_buf));
	err = yazi_render(&in, &out);
	HW_CHECK(err == ERR_OK, "pair swapped: yazi_render returns ERR_OK");
	check_paths(&out, pair, 4, "pair swapped");
	return (hw_done());
}
