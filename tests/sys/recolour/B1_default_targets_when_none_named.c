/* B1: no `targets`: the default four (ghostty, tmux, yazi, nvim), in that
** order; TIER_LIVE leaves yazi out. */
#include "recolour_test.h"

static const char	*g_all[] = {"ghostty: wrote ", "tmux: wrote ",
	"yazi: wrote ", "nvim: wrote "};

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	size_t		i;
	const char	*prev;
	const char	*at;

	hw_session_begin();
	s = at_single(5);
	at_log_init(&t);
	HW_CHECK(recolour_run(TIER_ALL, &s, &t.log) == ERR_OK, "not ERR_OK");
	prev = t.out;
	for (i = 0; i < 4; i++)
	{
		at = rt_find(t.out, g_all[i]);
		HW_CHECK(at != NULL && at >= prev, g_all[i]);
		if (at != NULL)
			prev = at;
	}
	HW_CHECK(rt_lines(t.out, "mako") + rt_lines(t.out, "fuzzel")
		+ rt_lines(t.out, "claude") + rt_lines(t.out, "kde") == 0,
		"a target outside the default four ran");
	s = at_single(6);
	at_log_init(&t);
	HW_CHECK(recolour_run(TIER_LIVE, &s, &t.log) == ERR_OK, "LIVE not ERR_OK");
	HW_CHECK(rt_lines(t.out, "ghostty: wrote ") >= 1, "LIVE: no ghostty");
	HW_CHECK(rt_lines(t.out, "tmux: wrote ") >= 1, "LIVE: no tmux");
	HW_CHECK(rt_lines(t.out, "nvim: wrote ") >= 1, "LIVE: no nvim");
	HW_CHECK(rt_lines(t.out, "yazi") == 0, "LIVE ran yazi");
	return (hw_done());
}
