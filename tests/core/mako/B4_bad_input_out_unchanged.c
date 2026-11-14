/* B4: a t_target_in with a NULL schemes, a count other than 1 or 2, a
** NULL dir[BASE_CONFIG], or one too long for PATH_MAX_LEN: ERR_BAD_INPUT,
** and out unchanged (struct and buffer). core/mako/CONTRACT.md */
#include "mako_test.h"

static char		g_buf[4096];
static char		g_was_buf[4096];
static t_render	g_was;
static char		g_long[2 * PATH_MAX_LEN + 1];

static void	bad(const t_target_in *in, const char *what)
{
	t_render	r;
	t_err		err;

	memset(g_buf, 'x', sizeof(g_buf));
	r = render_init(g_buf, sizeof(g_buf));
	render_file_begin(&r, "/earlier");
	render_file_end(&r);
	memcpy(&g_was, &r, sizeof(r));
	memcpy(g_was_buf, g_buf, sizeof(g_buf));
	err = mako_render(in, &r);
	tt_not_built(err);
	HW_CHECK(err == ERR_BAD_INPUT, what);
	HW_CHECK(memcmp(&g_was, &r, sizeof(r)) == 0, "out unchanged");
	HW_CHECK(memcmp(g_was_buf, g_buf, sizeof(g_buf)) == 0,
		"out's buffer unchanged");
}

static void	good(const t_target_in *in, const char *what)
{
	static char	big[TT_BUF];
	t_render	r;

	r = render_init(big, sizeof(big));
	HW_CHECK(mako_render(in, &r) == ERR_OK, what);
}

/* dir[BASE_CONFIG] of n bytes: "/" then 'a's */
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

	tt_pair(&s);
	in = tt_in(NULL, TT_CONFIG);
	bad(&in, "NULL schemes: ERR_BAD_INPUT");
	for (size_t i = 0; i < sizeof(counts) / sizeof(counts[0]); i++)
	{
		s.count = counts[i];
		in = tt_in(&s, TT_CONFIG);
		bad(&in, "count not 1 or 2: ERR_BAD_INPUT");
	}
	s.count = 2;
	in = tt_in(&s, NULL);
	bad(&in, "NULL dir[BASE_CONFIG]: ERR_BAD_INPUT");
	in = tt_in(NULL, NULL);
	bad(&in, "NULL schemes and dir: ERR_BAD_INPUT");
	for (size_t i = 0; i < sizeof(longs) / sizeof(longs[0]); i++)
	{
		in = tt_in(&s, long_dir(longs[i]));
		bad(&in, "dir[BASE_CONFIG] too long for PATH_MAX_LEN: ERR_BAD_INPUT");
		in.pair_side = SIDE_LIGHT;
		bad(&in, "too long dir, pair_side light: ERR_BAD_INPUT");
	}
	s.count = 1;
	s.side[0] = SIDE_SINGLE;
	in = tt_in(&s, long_dir(PATH_MAX_LEN));
	bad(&in, "single, too long dir: ERR_BAD_INPUT");
	/* the other dirs are not needed: NULL there is fine */
	s.count = 2;
	s.side[0] = SIDE_LIGHT;
	in = tt_in(&s, TT_CONFIG);
	good(&in, "pair, only dir[BASE_CONFIG] set: ERR_OK");
	s.count = 1;
	s.side[0] = SIDE_SINGLE;
	good(&in, "single, only dir[BASE_CONFIG] set: ERR_OK");
	return (hw_done());
}
