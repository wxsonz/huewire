/* B6 (B1 for fuzzel): first run (one scheme): fuzzel/huewire.ini written
** with fuzzel_render's bytes; out is the one "wrote" line and no "ran"
** (fuzzel has no action); nothing recorded. */
#include "apply_test.h"

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	char		want[PATH_MAX_LEN + 64];
	char		path[PATH_MAX_LEN];

	hw_session_begin();
	s = at_single(5);
	at_log_init(&t);
	HW_CHECK(apply_run(at_fuzzel(), &s, &t.log) == ERR_OK,
		"apply_run is not ERR_OK");
	at_fpath(path, sizeof(path));
	HW_CHECK(at_exists(path), "fuzzel/huewire.ini not written");
	snprintf(want, sizeof(want), "wrote %s\n", path);
	HW_CHECK(at_same(t.log.out.data, want, "out"),
		"out is not exactly one wrote line (and no ran line)");
	HW_CHECK(t.log.err.len == 0, "err is not empty");
	HW_CHECK(!t.log.reload_failed, "reload_failed is set");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")), "an action was recorded");
	HW_CHECK(at_is_render(fuzzel_render, "fuzzel_render", &s, path),
		"fuzzel/huewire.ini is not fuzzel_render's bytes");
	return (hw_done());
}
