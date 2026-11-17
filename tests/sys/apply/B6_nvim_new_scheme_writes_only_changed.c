/* B6 (B3 for nvim): a new scheme: "wrote" lines for huewire_palette.lua
** and nvim-stamp only, in render order; huewire.lua (nvimdata_loader) is
** kept untouched; no "ran". */
#include "nvim_test.h"

int	main(void)
{
	t_config	c;
	t_schemes	a;
	t_schemes	b;
	t_tlog		t;
	t_render	r;
	char		*rbuf;
	char		want[2 * PATH_MAX_LEN + 64];
	ino_t		ino[RENDER_FILES_MAX];

	hw_session_begin();
	c = at_nvim_cfg(true);
	a = at_single(10);
	b = at_single(20);
	at_log_init(&t);
	HW_CHECK(apply_run(at_nvim(), &a, &t.log) == ERR_OK,
		"first apply_run is not ERR_OK");
	rbuf = at_crender(nvim_render, "nvim_render", &a, &c, &r);
	if (rbuf == NULL)
		return (hw_done());
	HW_CHECK(r.nfiles == 3, "the test's nvim_render did not give 3 files");
	at_age_all(&r, ino);
	free(rbuf);
	at_log_init(&t);
	HW_CHECK(apply_run(at_nvim(), &b, &t.log) == ERR_OK,
		"second apply_run (new scheme) is not ERR_OK");
	rbuf = at_crender(nvim_render, "nvim_render", &b, &c, &r);
	if (rbuf == NULL)
		return (hw_done());
	at_wrote_lines(&r, 0x5u, want, sizeof(want));
	HW_CHECK(at_same(t.log.out.data, want, "out after a new scheme"),
		"out is not huewire_palette.lua and nvim-stamp wrote lines only");
	HW_CHECK(t.log.err.len == 0, "err is not empty");
	HW_CHECK(!at_untouched(render_path(&r, 0), ino[0]),
		"huewire_palette.lua was not rewritten");
	HW_CHECK(at_untouched(render_path(&r, 1), ino[1]),
		"huewire.lua was rewritten");
	HW_CHECK(!at_untouched(render_path(&r, 2), ino[2]),
		"nvim-stamp was not rewritten");
	HW_CHECK(at_on_disk(&r), "the files are not the new scheme's render");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")), "an action was recorded");
	free(rbuf);
	return (hw_done());
}
