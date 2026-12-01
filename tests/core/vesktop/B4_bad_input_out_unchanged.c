/* B4: NULL schemes or dir[BASE_CONFIG], a count other than 1 or 2, a path
** too long: ERR_BAD_INPUT, out unchanged. core/vesktop/CONTRACT.md */
#include "vesktop_test.h"

static char		g_buf[4096];
static char		g_was_buf[4096];
static char		g_long[PATH_MAX_LEN + 1];

static void	bad(const t_target_in *in, const char *what)
{
	t_render	r;
	t_render	was;

	memset(g_buf, 'x', sizeof(g_buf));
	r = render_init(g_buf, sizeof(g_buf));
	render_file_begin(&r, "/earlier");
	render_file_end(&r);
	was = r;
	memcpy(g_was_buf, g_buf, sizeof(g_buf));
	HW_CHECK(vesktop_render(in, &r) == ERR_BAD_INPUT, what);
	HW_CHECK(memcmp(&was, &r, sizeof(r)) == 0, "out unchanged");
	HW_CHECK(memcmp(g_was_buf, g_buf, sizeof(g_buf)) == 0,
		"out's buffer unchanged");
}

int	main(void)
{
	static t_schemes	s;
	t_target_in			in;
	uint32_t			counts[] = {0, 3, UINT32_MAX};

	tt_pair(&s);
	in = tt_in(NULL, TT_CONFIG);
	bad(&in, "NULL schemes");
	in = tt_in(&s, NULL);
	bad(&in, "NULL dir[BASE_CONFIG]");
	for (size_t i = 0; i < sizeof(counts) / sizeof(counts[0]); i++)
	{
		s.count = counts[i];
		in = tt_in(&s, TT_CONFIG);
		bad(&in, "count not 1 or 2");
	}
	s.count = 2;
	memset(g_long, 'a', PATH_MAX_LEN - 10);
	g_long[0] = '/';
	g_long[PATH_MAX_LEN - 10] = '\0';
	in = tt_in(&s, g_long);
	bad(&in, "path too long for PATH_MAX_LEN");
	return (hw_done());
}
