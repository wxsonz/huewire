/* B1: targets = ["tmux", "yazi"]: TIER_ALL applies both (tmux: wrote, tmux:
** ran, yazi: wrote), TIER_LIVE only tmux; every out line is prefixed. */
#include "recolour_test.h"

static void	check_tmux(const t_tlog *t)
{
	char	path[PATH_MAX_LEN];
	char	want[2 * PATH_MAX_LEN];
	char	act[PATH_MAX_LEN + 64];

	at_path(path, sizeof(path), "huewire.conf");
	snprintf(want, sizeof(want), "tmux: wrote %s\n", path);
	at_action(act, sizeof(act));
	HW_CHECK(strncmp(t->out, want, strlen(want)) == 0, "out does not start "
		"with \"tmux: wrote <conf>\"");
	snprintf(want, sizeof(want), "tmux: ran %s\n", act);
	HW_CHECK(strstr(t->out, want) != NULL, "out has no \"tmux: ran ...\"");
	HW_CHECK(at_exists(path), "tmux's file was not written");
}

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	char		path[PATH_MAX_LEN];

	hw_session_begin();
	at_write_config("targets = [\"tmux\", \"yazi\"]\n");
	s = at_single(3);
	at_log_init(&t);
	HW_CHECK(recolour_run(TIER_LIVE, &s, &t.log) == ERR_OK, "LIVE is not ERR_OK");
	check_tmux(&t);
	HW_CHECK(rt_lines(t.out, "yazi") == 0, "LIVE ran yazi");
	rt_cpath(path, sizeof(path), "yazi");
	HW_CHECK(!at_exists(path), "LIVE wrote yazi's folder");
	HW_CHECK(t.err[0] == '\0' && !t.log.reload_failed, "err or reload_failed");
	s = at_single(4);
	at_log_init(&t);
	HW_CHECK(recolour_run(TIER_ALL, &s, &t.log) == ERR_OK, "ALL is not ERR_OK");
	check_tmux(&t);
	HW_CHECK(rt_lines(t.out, "yazi: wrote ") >= 1, "ALL has no yazi: wrote");
	HW_CHECK(rt_lines(t.out, "tmux: ran ") == 1, "not one tmux: ran");
	HW_CHECK(at_exists(path), "ALL did not write yazi");
	HW_CHECK(rt_lines(t.out, "tmux: ") + rt_lines(t.out, "yazi: ")
		== rt_lines(t.out, ""), "an out line has no target prefix");
	HW_CHECK(t.err[0] == '\0' && !t.log.reload_failed, "err or reload_failed");
	return (hw_done());
}
