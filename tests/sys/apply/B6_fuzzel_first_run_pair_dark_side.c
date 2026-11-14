/* B6 (B1 for fuzzel): first run with a pair: the one file,
** fuzzel/huewire.ini, is fuzzel_render's with pair_side dark (apply's
** until g-06), not the light side's; no "ran", nothing recorded. */
#include "apply_test.h"

int	main(void)
{
	t_schemes	s;
	t_schemes	light;
	t_tlog		t;
	char		want[PATH_MAX_LEN + 64];
	char		path[PATH_MAX_LEN];

	hw_session_begin();
	s = at_pair(1, 2);
	at_log_init(&t);
	HW_CHECK(apply_run(at_fuzzel(), &s, &t.log) == ERR_OK,
		"apply_run is not ERR_OK");
	at_fpath(path, sizeof(path));
	snprintf(want, sizeof(want), "wrote %s\n", path);
	HW_CHECK(at_same(t.log.out.data, want, "out"),
		"out is not exactly one wrote line");
	HW_CHECK(t.log.err.len == 0, "err is not empty");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")), "an action was recorded");
	HW_CHECK(at_is_render(fuzzel_render, "fuzzel_render", &s, path),
		"fuzzel/huewire.ini is not fuzzel_render's dark side");
	light = at_single(1);
	light.scheme[0].is_dark = false;
	HW_CHECK(!at_is_render(fuzzel_render, "fuzzel_render", &light, path),
		"fuzzel/huewire.ini is the light side");
	return (hw_done());
}
