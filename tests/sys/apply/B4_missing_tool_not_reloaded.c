/* B4: no tmux in PATH (an empty folder, HUEWIRE_RECORD unset): err
** "huewire: tmux not found; tmux not reloaded", reload_failed set; the files
** are still written. */
#include "apply_test.h"

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	char		bin[600];
	char		path[PATH_MAX_LEN];

	hw_session_begin();
	snprintf(bin, sizeof(bin), "%s/bin", g_hw_session);
	mkdir(bin, 0755);
	setenv("PATH", bin, 1);
	unsetenv("HUEWIRE_RECORD");
	s = at_single(8);
	at_log_init(&t);
	(void)apply_run(at_tmux(), &s, &t.log);
	HW_CHECK(t.log.reload_failed, "reload_failed is not set");
	HW_CHECK(at_same(t.log.err.data, "huewire: tmux not found; tmux not "
		"reloaded\n", "err"), "err does not say tmux was not found");
	at_path(path, sizeof(path), "huewire.conf");
	HW_CHECK(at_exists(path), "huewire.conf not written");
	return (hw_done());
}
