/* B3: a name twice is applied once. */
#include "recolour_test.h"

int	main(void)
{
	t_schemes	s;
	t_tlog		t;

	hw_session_begin();
	at_write_config("targets = [\"tmux\", \"yazi\", \"tmux\"]\n");
	s = at_single(9);
	at_log_init(&t);
	HW_CHECK(recolour_run(TIER_ALL, &s, &t.log) == ERR_OK, "not ERR_OK");
	HW_CHECK(rt_lines(t.out, "tmux: wrote ") == 1, "tmux: not one wrote");
	HW_CHECK(rt_lines(t.out, "tmux: ran ") == 1, "tmux: not one ran");
	HW_CHECK(rt_lines(t.out, "tmux: up to date") == 0, "tmux ran twice");
	HW_CHECK(rt_lines(t.out, "yazi: wrote ") >= 1, "yazi did not run");
	return (hw_done());
}
