/* B4: a failed reload in one target: reload_failed, ERR_OK, its err line;
** the next target still runs. (A fake tmux that exits 1.) */
#include "recolour_test.h"

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	char		ran[600];

	hw_session_begin();
	at_write_config("targets = [\"tmux\", \"yazi\"]\n");
	at_fake_path("tmux", 1, ran, sizeof(ran));
	s = at_single(11);
	at_log_init(&t);
	HW_CHECK(recolour_run(TIER_ALL, &s, &t.log) == ERR_OK, "not ERR_OK");
	HW_CHECK(t.log.reload_failed, "reload_failed is not set");
	HW_CHECK(strncmp(t.err, "huewire: tmux: ", 15) == 0
		&& strstr(t.err, "failed (exit 1)") != NULL, "err is not tmux's");
	HW_CHECK(at_one_line(&t.log.err), "err is not one line");
	HW_CHECK(at_exists(ran), "the fake tmux was not run");
	HW_CHECK(rt_lines(t.out, "tmux: wrote ") == 1, "tmux did not write");
	HW_CHECK(rt_lines(t.out, "yazi: wrote ") >= 1, "yazi did not run");
	return (hw_done());
}
