/* B4: one target fails (its config folder is read-only): the others still
** run, the first error is returned and its line is in err. */
#include "recolour_test.h"

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	char		dir[PATH_MAX_LEN];
	char		path[PATH_MAX_LEN];
	t_err		e;

	if (geteuid() == 0)
		hw_skip("root writes into read-only folders");
	hw_session_begin();
	at_write_config("targets = [\"tmux\", \"yazi\", \"mako\"]\n");
	rt_cpath(dir, sizeof(dir), "tmux");
	mkdir(dir, 0755);
	chmod(dir, 0555);
	s = at_single(10);
	at_log_init(&t);
	e = recolour_run(TIER_ALL, &s, &t.log);
	chmod(dir, 0755);
	HW_CHECK(e == ERR_IO, "not ERR_IO (files_write's error)");
	at_path(path, sizeof(path), "huewire.conf");
	HW_CHECK(strncmp(t.err, "huewire: tmux:", 14) == 0, "err is not tmux's");
	HW_CHECK(strstr(t.err, path) != NULL, "err does not name the path");
	HW_CHECK(at_one_line(&t.log.err), "err is not one line");
	HW_CHECK(rt_lines(t.out, "tmux: ran ") == 0, "tmux's action ran");
	HW_CHECK(rt_lines(t.out, "yazi: wrote ") >= 1, "yazi did not run");
	HW_CHECK(rt_lines(t.out, "mako: wrote ") == 1, "mako did not run");
	HW_CHECK(!t.log.reload_failed, "reload_failed is set");
	return (hw_done());
}
