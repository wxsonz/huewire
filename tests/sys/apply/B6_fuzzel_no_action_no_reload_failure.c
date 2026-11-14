/* B6 (B4 for fuzzel): fuzzel has no action, so nothing can fail or be
** missing: with PATH an empty folder and HUEWIRE_RECORD unset, the file
** is written, err is empty, reload_failed is false, ERR_OK. */
#include "apply_test.h"

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	char		path[PATH_MAX_LEN];
	char		want[PATH_MAX_LEN + 64];

	hw_session_begin();
	at_fake_path(NULL, 0, NULL, 0);
	s = at_single(8);
	at_log_init(&t);
	HW_CHECK(apply_run(at_fuzzel(), &s, &t.log) == ERR_OK,
		"apply_run is not ERR_OK");
	HW_CHECK(!t.log.reload_failed, "reload_failed is set with no action");
	HW_CHECK(at_same(t.log.err.data, "", "err"), "err is not empty");
	at_fpath(path, sizeof(path));
	snprintf(want, sizeof(want), "wrote %s\n", path);
	HW_CHECK(at_same(t.log.out.data, want, "out"),
		"out is not exactly one wrote line");
	return (hw_done());
}
