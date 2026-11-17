/* B6 (B1 for nvim): first run (one scheme): nvim_render's three files
** (nvim/lua/huewire_palette.lua, nvim/colors/huewire.lua,
** huewire/nvim-stamp), written with its bytes; out is one "wrote" line
** each in render order and no "ran" (nvim has no action); nothing recorded. */
#include "nvim_test.h"

int	main(void)
{
	t_config	c;
	t_schemes	s;
	t_tlog		t;
	t_render	r;
	char		*rbuf;
	char		want[3 * PATH_MAX_LEN + 64];
	char		path[PATH_MAX_LEN];

	hw_session_begin();
	c = at_nvim_cfg(true);
	s = at_single(5);
	at_log_init(&t);
	HW_CHECK(apply_run(at_nvim(), &s, &t.log) == ERR_OK,
		"apply_run is not ERR_OK");
	at_npath_cfg(path, sizeof(path), "nvim/lua/huewire_palette.lua");
	HW_CHECK(at_exists(path), "nvim/lua/huewire_palette.lua not written");
	at_npath_cfg(path, sizeof(path), "nvim/colors/huewire.lua");
	HW_CHECK(at_exists(path), "nvim/colors/huewire.lua not written");
	at_npath_cache(path, sizeof(path), "huewire/nvim-stamp");
	HW_CHECK(at_exists(path), "huewire/nvim-stamp not written");
	HW_CHECK(t.log.err.len == 0, "err is not empty");
	HW_CHECK(!t.log.reload_failed, "reload_failed is set");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")), "an action was recorded");
	rbuf = at_crender(nvim_render, "nvim_render", &s, &c, &r);
	if (rbuf == NULL)
		return (hw_done());
	HW_CHECK(r.nfiles == 3, "the test's nvim_render did not give 3 files");
	at_wrote_lines(&r, ~0u, want, sizeof(want));
	HW_CHECK(at_same(t.log.out.data, want, "out"),
		"out is not one wrote line per file, in render order, and no ran");
	HW_CHECK(at_on_disk(&r), "the files are not nvim_render's bytes");
	free(rbuf);
	return (hw_done());
}
