/* B6 (B1 for yazi): first run (one scheme): yazi_render's two files,
** yazi/flavors/huewire.yazi/flavor.toml then tmtheme.xml, written with its
** bytes; out is one "wrote" line each in render order and no "ran" (yazi
** has no action); nothing recorded. */
#include "apply_test.h"

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	t_render	r;
	char		*rbuf;
	char		want[2 * PATH_MAX_LEN + 64];
	char		path[PATH_MAX_LEN];

	hw_session_begin();
	s = at_single(5);
	at_log_init(&t);
	HW_CHECK(apply_run(at_yazi(), &s, &t.log) == ERR_OK,
		"apply_run is not ERR_OK");
	snprintf(path, sizeof(path), "%s/yazi/flavors/huewire.yazi/flavor.toml",
		getenv("XDG_CONFIG_HOME"));
	HW_CHECK(at_exists(path), "yazi/flavors/huewire.yazi/flavor.toml not "
		"written");
	snprintf(path, sizeof(path), "%s/yazi/flavors/huewire.yazi/tmtheme.xml",
		getenv("XDG_CONFIG_HOME"));
	HW_CHECK(at_exists(path), "yazi/flavors/huewire.yazi/tmtheme.xml not "
		"written");
	HW_CHECK(t.log.err.len == 0, "err is not empty");
	HW_CHECK(!t.log.reload_failed, "reload_failed is set");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")), "an action was recorded");
	rbuf = at_crender(yazi_render, "yazi_render", &s, NULL, &r);
	if (rbuf == NULL)
		return (hw_done());
	HW_CHECK(r.nfiles == 2, "the test's yazi_render did not give 2 files");
	at_wrote_lines(&r, ~0u, want, sizeof(want));
	HW_CHECK(at_same(t.log.out.data, want, "out"),
		"out is not one wrote line per file, in render order, and no ran");
	HW_CHECK(at_on_disk(&r), "the files are not yazi_render's bytes");
	free(rbuf);
	return (hw_done());
}
