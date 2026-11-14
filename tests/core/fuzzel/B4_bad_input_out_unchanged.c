/* B4: a NULL schemes, a count other than 1 or 2, a NULL dir[BASE_CONFIG],
** or one too long for PATH_MAX_LEN: ERR_BAD_INPUT, and out unchanged
** (struct and buffer). core/fuzzel/CONTRACT.md */
#include "fuzzel_test.h"

static char		g_buf[2 * PATH_MAX_LEN];
static char		g_was_buf[sizeof(g_buf)];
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
	err = fuzzel_render(in, &r);
	tt_not_built(err);
	if (err != ERR_BAD_INPUT)
		fprintf(stderr, "%s: returned %d, want ERR_BAD_INPUT (%d)\n", what,
			err, ERR_BAD_INPUT);
	HW_CHECK(err == ERR_BAD_INPUT, what);
	HW_CHECK(memcmp(&g_was, &r, sizeof(r)) == 0, "out unchanged");
	HW_CHECK(memcmp(g_was_buf, g_buf, sizeof(g_buf)) == 0,
		"out's buffer unchanged");
}

static void	good(const t_target_in *in, const char *what)
{
	static char	big[TT_BUF];
	t_render	r;
	t_err		err;

	r = render_init(big, sizeof(big));
	err = fuzzel_render(in, &r);
	tt_not_built(err);
	HW_CHECK(err == ERR_OK && r.nfiles == 1, what);
}

int	main(void)
{
	static t_schemes	s;
	static char			longdir[PATH_MAX_LEN + 1];
	static char			longer[2 * PATH_MAX_LEN];
	static char			fine[1025];
	t_target_in			in;
	uint32_t			counts[] = {0, 3, 4, 255, UINT32_MAX};

	tt_pair(&s);
	in = tt_in(NULL, TT_CONFIG);
	bad(&in, "NULL schemes: ERR_BAD_INPUT");
	in.pair_side = SIDE_LIGHT;
	bad(&in, "NULL schemes, SIDE_LIGHT: ERR_BAD_INPUT");
	for (size_t i = 0; i < sizeof(counts) / sizeof(counts[0]); i++)
	{
		s.count = counts[i];
		in = tt_in(&s, TT_CONFIG);
		bad(&in, "count not 1 or 2: ERR_BAD_INPUT");
		in.pair_side = SIDE_LIGHT;
		bad(&in, "count not 1 or 2, SIDE_LIGHT: ERR_BAD_INPUT");
	}
	s.count = 2;
	in = tt_in(&s, NULL);
	bad(&in, "pair, NULL dir[BASE_CONFIG]: ERR_BAD_INPUT");
	in = tt_in(NULL, NULL);
	bad(&in, "NULL schemes and dir: ERR_BAD_INPUT");
	/* a config dir too long for PATH_MAX_LEN */
	memset(longdir, 'a', PATH_MAX_LEN);
	longdir[0] = '/';
	longdir[PATH_MAX_LEN] = '\0';
	memset(longer, 'b', sizeof(longer) - 1);
	longer[0] = '/';
	longer[sizeof(longer) - 1] = '\0';
	in = tt_in(&s, longdir);
	bad(&in, "pair, config dir of PATH_MAX_LEN chars: ERR_BAD_INPUT");
	in = tt_in(&s, longer);
	bad(&in, "pair, config dir of 2 PATH_MAX_LEN chars: ERR_BAD_INPUT");
	/* controls: valid input is not refused; the other dirs may be NULL */
	in = tt_in(&s, TT_CONFIG);
	good(&in, "pair, only dir[BASE_CONFIG] set: ERR_OK");
	memset(fine, 'c', sizeof(fine) - 1);
	fine[0] = '/';
	in = tt_in(&s, fine);
	good(&in, "pair, a 1024-char config dir: ERR_OK");
	s.count = 1;
	s.side[0] = SIDE_SINGLE;
	in = tt_in(&s, NULL);
	bad(&in, "single, NULL dir[BASE_CONFIG]: ERR_BAD_INPUT");
	in = tt_in(&s, longdir);
	bad(&in, "single, config dir of PATH_MAX_LEN chars: ERR_BAD_INPUT");
	in = tt_in(&s, TT_CONFIG);
	good(&in, "single, only dir[BASE_CONFIG] set: ERR_OK");
	return (hw_done());
}
