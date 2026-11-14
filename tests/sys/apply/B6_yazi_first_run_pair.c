/* B6 (B1 for yazi): first run with a pair: yazi renders both sides, four
** files (huewire-light.yazi/ then huewire-dark.yazi/), each with
** yazi_render's bytes; four "wrote" lines in render order, no "ran". */
#include "apply_test.h"

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	t_render	r;
	char		*rbuf;
	char		want[4 * PATH_MAX_LEN + 64];
	char		dir[PATH_MAX_LEN];

	hw_session_begin();
	s = at_pair(1, 2);
	at_log_init(&t);
	HW_CHECK(apply_run(at_yazi(), &s, &t.log) == ERR_OK,
		"apply_run is not ERR_OK");
	HW_CHECK(t.log.err.len == 0, "err is not empty");
	HW_CHECK(!t.log.reload_failed, "reload_failed is set");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")), "an action was recorded");
	snprintf(dir, sizeof(dir), "%s/yazi/flavors/huewire-light.yazi",
		getenv("XDG_CONFIG_HOME"));
	HW_CHECK(at_exists(dir), "huewire-light.yazi/ not written");
	snprintf(dir, sizeof(dir), "%s/yazi/flavors/huewire-dark.yazi",
		getenv("XDG_CONFIG_HOME"));
	HW_CHECK(at_exists(dir), "huewire-dark.yazi/ not written");
	rbuf = at_crender(yazi_render, "yazi_render", &s, NULL, &r);
	if (rbuf == NULL)
		return (hw_done());
	HW_CHECK(r.nfiles == 4, "the test's yazi_render did not give 4 files");
	at_wrote_lines(&r, ~0u, want, sizeof(want));
	HW_CHECK(at_same(t.log.out.data, want, "out"),
		"out is not one wrote line per file, in render order, and no ran");
	HW_CHECK(at_on_disk(&r), "the files are not yazi_render's bytes");
	free(rbuf);
	return (hw_done());
}
