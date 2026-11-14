/* B6 (B4 for mako): no makoctl in PATH (an empty folder, HUEWIRE_RECORD
** unset): err "huewire: makoctl not found; mako not reloaded",
** reload_failed set; the file is still written. */
#include "apply_test.h"

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	char		path[PATH_MAX_LEN];

	hw_session_begin();
	at_fake_path(NULL, 0, NULL, 0);
	s = at_single(8);
	at_log_init(&t);
	(void)apply_run(at_mako(), &s, &t.log);
	HW_CHECK(t.log.reload_failed, "reload_failed is not set");
	HW_CHECK(at_same(t.log.err.data, "huewire: makoctl not found; mako "
		"not reloaded\n", "err"), "err does not say makoctl was not found");
	at_mpath(path, sizeof(path));
	HW_CHECK(at_exists(path), "mako/huewire not written");
	return (hw_done());
}
