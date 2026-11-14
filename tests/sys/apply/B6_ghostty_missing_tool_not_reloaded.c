/* B6 (B4 for ghostty): no gdbus in PATH (an empty folder, HUEWIRE_RECORD
** unset): err "huewire: gdbus not found; ghostty not reloaded",
** reload_failed set; the file is still written. */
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
	(void)apply_run(at_ghostty(), &s, &t.log);
	HW_CHECK(t.log.reload_failed, "reload_failed is not set");
	HW_CHECK(at_same(t.log.err.data, "huewire: gdbus not found; ghostty "
		"not reloaded\n", "err"), "err does not say gdbus was not found");
	at_gpath(path, sizeof(path), "huewire.conf");
	HW_CHECK(at_exists(path), "ghostty/huewire.conf not written");
	return (hw_done());
}
