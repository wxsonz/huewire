/* B4: a t_target_in with a NULL schemes, a count other than 1 or 2, or a
** NULL dir[BASE_CONFIG]: ERR_BAD_INPUT, and out unchanged (struct and
** buffer). core/tmux/CONTRACT.md */
#include "tmux_test.h"

static char		g_buf[4096];
static char		g_was_buf[4096];
static t_render	g_was;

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
	err = tmux_render(in, &r);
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
	HW_CHECK(tmux_render(in, &r) == ERR_OK, what);
}

/* Contract is silent on dir[BASE_CONFIG] length; tmux_render checks
** <dir>/tmux/huewire-light.conf against PATH_MAX_LEN (4096, NUL
** included), so 4071 bytes fits and >= 4072 is ERR_BAD_INPUT. */
static void	test_long_config_dir(void)
{
	static char	dir[PATH_MAX_LEN + 8];
	t_schemes	s;
	t_target_in	in;
	size_t		max_fit;

	max_fit = PATH_MAX_LEN - 1 - strlen("/tmux/huewire-light.conf");
	memset(dir, 'a', sizeof(dir));
	dir[0] = '/';
	tt_pair(&s);
	in = tt_in(&s, dir);
	dir[max_fit] = '\0';
	good(&in, "longest dir[BASE_CONFIG] that fits (pair): ERR_OK");
	s.count = 1;
	s.side[0] = SIDE_SINGLE;
	good(&in, "longest dir[BASE_CONFIG] that fits (single): ERR_OK");
	dir[max_fit] = 'a';
	dir[max_fit + 1] = '\0';
	s.count = 2;
	bad(&in, "dir[BASE_CONFIG] 1 byte past PATH_MAX_LEN (pair)");
	s.count = 1;
	bad(&in, "dir[BASE_CONFIG] 1 byte past PATH_MAX_LEN (single)");
	dir[max_fit + 1] = 'a';
	dir[PATH_MAX_LEN] = '\0';
	s.count = 2;
	bad(&in, "dir[BASE_CONFIG] of PATH_MAX_LEN bytes");
}

int	main(void)
{
	static t_schemes	s;
	t_target_in			in;
	uint32_t			counts[] = {0, 3, 4, 255, UINT32_MAX};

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
	/* the other dirs are not needed: NULL there is fine */
	in = tt_in(&s, TT_CONFIG);
	good(&in, "pair, only dir[BASE_CONFIG] set: ERR_OK");
	s.count = 1;
	s.side[0] = SIDE_SINGLE;
	good(&in, "single, only dir[BASE_CONFIG] set: ERR_OK");
	test_long_config_dir();
	return (hw_done());
}
