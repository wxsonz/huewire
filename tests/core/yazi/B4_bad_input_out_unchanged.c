/* B4: a NULL schemes, a count other than 1 or 2, a NULL dir[BASE_CONFIG],
** or one too long for PATH_MAX_LEN: ERR_BAD_INPUT, out unchanged.
** core/yazi/CONTRACT.md */
#include "yazi_test.h"

#define CAP 65536

static char			g_buf[CAP];
static char			g_before[CAP];
static char			g_long[PATH_MAX_LEN + 64];
static t_scheme		g_one;
static t_schemes	g_s;

static void	check_bad(const t_target_in *in, const char *what)
{
	t_render	out;
	t_render	was;
	t_err		err;
	char		msg[256];

	memset(g_buf, 0x5a, sizeof(g_buf));
	out = render_init(g_buf, sizeof(g_buf));
	/* out already holds a file: it must stay as it is */
	render_file_begin(&out, "/before");
	render_file_end(&out);
	was = out;
	memcpy(g_before, g_buf, sizeof(g_buf));
	err = yazi_render(in, &out);
	snprintf(msg, sizeof(msg), "%s: ERR_BAD_INPUT (got %d)", what, (int)err);
	HW_CHECK(err == ERR_BAD_INPUT, msg);
	snprintf(msg, sizeof(msg), "%s: out unchanged", what);
	HW_CHECK(memcmp(&was, &out, sizeof(out)) == 0
		&& memcmp(g_before, g_buf, sizeof(g_buf)) == 0, msg);
}

int	main(void)
{
	t_config	cfg;
	t_target_in	in;
	uint32_t	counts[] = {0, 3, 4, 255, UINT32_MAX};
	size_t		i;
	char		what[64];

	hw_session_begin();
	HW_CHECK(yt_scheme("Test Dark", g_yt_theme_dark,
			sizeof(g_yt_theme_dark) - 1, ACCENT_GREEN, &g_one),
		"built the test scheme");
	memset(&cfg, 0, sizeof(cfg));
	cfg.accent = ACCENT_GREEN;
	yt_single(&g_s, &g_one);

	in = yt_in(NULL, &cfg);
	check_bad(&in, "NULL schemes");

	for (i = 0; i < sizeof(counts) / sizeof(counts[0]); i++)
	{
		yt_single(&g_s, &g_one);
		g_s.count = counts[i];
		g_s.scheme[1] = g_one;
		g_s.side[1] = SIDE_DARK;
		in = yt_in(&g_s, &cfg);
		snprintf(what, sizeof(what), "count %u", counts[i]);
		check_bad(&in, what);
	}

	yt_single(&g_s, &g_one);
	in = yt_in(&g_s, &cfg);
	in.dir[BASE_CONFIG] = NULL;
	check_bad(&in, "NULL dir[BASE_CONFIG]");

	/* PATH_MAX_LEN characters, and more: no room for even the NUL */
	g_long[0] = '/';
	memset(g_long + 1, 'a', sizeof(g_long) - 2);
	g_long[sizeof(g_long) - 1] = '\0';
	in.dir[BASE_CONFIG] = g_long;
	check_bad(&in, "dir[BASE_CONFIG] of PATH_MAX_LEN + 63 characters");
	g_long[PATH_MAX_LEN] = '\0';
	check_bad(&in, "dir[BASE_CONFIG] of PATH_MAX_LEN characters");
	return (hw_done());
}
