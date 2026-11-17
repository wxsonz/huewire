/* B5: a t_target_in with a NULL schemes, a count other than 1 or 2, a
** NULL dir[BASE_CONFIG], or one too long for PATH_MAX_LEN: ERR_BAD_INPUT,
** and out unchanged (both functions). core/spicetify/CONTRACT.md */
#include "spicetify_test.h"

static char			g_buf_r[4096];
static char			g_was_buf_r[4096];
static t_render		g_was_r;

static char			g_buf_t[4096];
static char			g_was_buf_t[4096];
static t_text		g_was_t;

static char			g_long[2 * PATH_MAX_LEN + 1];

static void	bad_render(const t_target_in *in, const char *what)
{
	t_render	r;
	t_err		err;

	memset(g_buf_r, 'x', sizeof(g_buf_r));
	r = render_init(g_buf_r, sizeof(g_buf_r));
	render_file_begin(&r, "/earlier");
	render_file_end(&r);
	memcpy(&g_was_r, &r, sizeof(r));
	memcpy(g_was_buf_r, g_buf_r, sizeof(g_buf_r));
	err = spicetify_render(in, &r);
	tt_not_built(err);
	HW_CHECK(err == ERR_BAD_INPUT, what);
	HW_CHECK(memcmp(&g_was_r, &r, sizeof(r)) == 0, "render: out unchanged");
	HW_CHECK(memcmp(g_was_buf_r, g_buf_r, sizeof(g_buf_r)) == 0,
		"render: buf unchanged");
}

static void	bad_live_js(const t_target_in *in, const char *what)
{
	t_text	t;
	t_err	err;

	memset(g_buf_t, 'y', sizeof(g_buf_t));
	t = text_init(g_buf_t, sizeof(g_buf_t));
	text_put(&t, "prev_js;");
	memcpy(&g_was_t, &t, sizeof(t));
	memcpy(g_was_buf_t, g_buf_t, sizeof(g_buf_t));
	err = spicetify_live_js(in, &t);
	tt_not_built(err);
	HW_CHECK(err == ERR_BAD_INPUT, what);
	HW_CHECK(memcmp(&g_was_t, &t, sizeof(t)) == 0, "live_js: out unchanged");
	HW_CHECK(memcmp(g_was_buf_t, g_buf_t, sizeof(g_buf_t)) == 0,
		"live_js: buf unchanged");
}

static const char	*long_dir(size_t n)
{
	memset(g_long, 'a', n);
	g_long[0] = '/';
	g_long[n] = '\0';
	return (g_long);
}

int	main(void)
{
	static t_schemes	s;
	t_target_in			in;
	uint32_t			counts[] = {0, 3, 4, 255, UINT32_MAX};
	size_t				longs[] = {PATH_MAX_LEN, PATH_MAX_LEN + 1,
		2 * PATH_MAX_LEN};
	t_render			r;
	t_text				t;

	tt_pair(&s);
	/* 1. NULL schemes */
	in = tt_in(NULL, TT_CONFIG, NULL);
	bad_render(&in, "render NULL schemes: ERR_BAD_INPUT");
	bad_live_js(&in, "live_js NULL schemes: ERR_BAD_INPUT");
	/* 2. count other than 1 or 2 */
	for (size_t i = 0; i < sizeof(counts) / sizeof(counts[0]); i++)
	{
		s.count = counts[i];
		in = tt_in(&s, TT_CONFIG, NULL);
		bad_render(&in, "render bad count: ERR_BAD_INPUT");
		bad_live_js(&in, "live_js bad count: ERR_BAD_INPUT");
	}
	s.count = 2;
	/* 3. NULL dir[BASE_CONFIG] */
	in = tt_in(&s, NULL, NULL);
	bad_render(&in, "render NULL dir: ERR_BAD_INPUT");
	bad_live_js(&in, "live_js NULL dir: ERR_BAD_INPUT");
	in = tt_in(NULL, NULL, NULL);
	bad_render(&in, "render NULL schemes and dir: ERR_BAD_INPUT");
	bad_live_js(&in, "live_js NULL schemes and dir: ERR_BAD_INPUT");
	/* 4. dir too long for PATH_MAX_LEN */
	for (size_t i = 0; i < sizeof(longs) / sizeof(longs[0]); i++)
	{
		in = tt_in(&s, long_dir(longs[i]), NULL);
		bad_render(&in, "render too long dir: ERR_BAD_INPUT");
		bad_live_js(&in, "live_js too long dir: ERR_BAD_INPUT");
	}
	/* 5. single theme too long dir */
	s.count = 1;
	s.side[0] = SIDE_SINGLE;
	in = tt_in(&s, long_dir(PATH_MAX_LEN), NULL);
	bad_render(&in, "render single too long dir: ERR_BAD_INPUT");
	bad_live_js(&in, "live_js single too long dir: ERR_BAD_INPUT");
	/* 6. good inputs succeed */
	s.count = 1;
	in = tt_in(&s, TT_CONFIG, NULL);
	r = render_init(g_buf_r, sizeof(g_buf_r));
	HW_CHECK(spicetify_render(&in, &r) == ERR_OK, "good single render: ERR_OK");
	t = text_init(g_buf_t, sizeof(g_buf_t));
	HW_CHECK(spicetify_live_js(&in, &t) == ERR_OK,
		"good single live_js: ERR_OK");
	s.count = 2;
	in = tt_in(&s, TT_CONFIG, NULL);
	r = render_init(g_buf_r, sizeof(g_buf_r));
	HW_CHECK(spicetify_render(&in, &r) == ERR_OK, "good pair render: ERR_OK");
	t = text_init(g_buf_t, sizeof(g_buf_t));
	HW_CHECK(spicetify_live_js(&in, &t) == ERR_OK, "good pair live_js: ERR_OK");
	return (hw_done());
}
