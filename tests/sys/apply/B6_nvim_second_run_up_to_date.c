/* B6 (B2 for nvim): a second run with the same pair: out "up to date",
** all three files kept (mtime, inode), nothing recorded. */
#include "nvim_test.h"

int	main(void)
{
	t_config	c;
	t_schemes	s;
	t_tlog		t;
	t_render	r;
	char		*rbuf;
	ino_t		ino[RENDER_FILES_MAX];
	uint32_t	i;

	hw_session_begin();
	c = at_nvim_cfg(true);
	s = at_pair(3, 4);
	at_log_init(&t);
	HW_CHECK(apply_run(at_nvim(), &s, &t.log) == ERR_OK,
		"first apply_run is not ERR_OK");
	rbuf = at_crender(nvim_render, "nvim_render", &s, &c, &r);
	if (rbuf == NULL)
		return (hw_done());
	HW_CHECK(r.nfiles == 3, "the test's nvim_render did not give 3 files");
	at_age_all(&r, ino);
	at_log_init(&t);
	HW_CHECK(apply_run(at_nvim(), &s, &t.log) == ERR_OK,
		"second apply_run is not ERR_OK");
	HW_CHECK(at_same(t.log.out.data, "up to date\n", "out"),
		"out is not \"up to date\"");
	HW_CHECK(t.log.err.len == 0, "err is not empty");
	HW_CHECK(!t.log.reload_failed, "reload_failed is set");
	for (i = 0; i < r.nfiles; i++)
		HW_CHECK(at_untouched(render_path(&r, i), ino[i]),
			"an nvim file was rewritten");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")), "an action was recorded");
	free(rbuf);
	return (hw_done());
}
