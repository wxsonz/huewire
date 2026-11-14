/* B6 (B4 for mako): makoctl exits 3 (a fake one alone in PATH,
** HUEWIRE_RECORD unset): err "huewire: mako: makoctl reload failed
** (exit 3)", reload_failed, ERR_OK, the file still written. */
#include "apply_test.h"

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	char		ran[700];
	char		path[PATH_MAX_LEN];
	char		*log;
	size_t		len;

	hw_session_begin();
	at_fake_path("makoctl", 3, ran, sizeof(ran));
	s = at_single(7);
	at_log_init(&t);
	HW_CHECK(apply_run(at_mako(), &s, &t.log) == ERR_OK,
		"apply_run is not ERR_OK when the action fails");
	HW_CHECK(t.log.reload_failed, "reload_failed is not set");
	HW_CHECK(at_same(t.log.err.data, "huewire: mako: " AT_MACTION
		" failed (exit 3)\n", "err"),
		"err does not name the failed action and its exit code");
	at_mpath(path, sizeof(path));
	HW_CHECK(at_exists(path), "mako/huewire not written");
	log = at_read(ran, &len);
	HW_CHECK(log != NULL && at_same(log, "reload\n", "fake makoctl args"),
		"the fake makoctl did not run once with \"reload\"");
	free(log);
	return (hw_done());
}
