/* B6 (B3 for yazi): a pair, then the same dark side with a new light
** side: "wrote" lines for the two huewire-light.yazi/ files only, in render
** order; the dark files kept; no "ran". */
#include "apply_test.h"

int	main(void)
{
	t_schemes	a;
	t_schemes	b;
	t_tlog		t;
	t_render	r;
	char		*rbuf;
	char		want[2 * PATH_MAX_LEN + 64];
	ino_t		ino[RENDER_FILES_MAX];

	hw_session_begin();
	a = at_pair(10, 20);
	b = at_pair(30, 20);
	at_log_init(&t);
	HW_CHECK(apply_run(at_yazi(), &a, &t.log) == ERR_OK,
		"first apply_run is not ERR_OK");
	rbuf = at_crender(yazi_render, "yazi_render", &a, NULL, &r);
	if (rbuf == NULL)
		return (hw_done());
	HW_CHECK(r.nfiles == 4, "the test's yazi_render did not give 4 files");
	at_age_all(&r, ino);
	free(rbuf);
	at_log_init(&t);
	HW_CHECK(apply_run(at_yazi(), &b, &t.log) == ERR_OK,
		"second apply_run (new light side) is not ERR_OK");
	rbuf = at_crender(yazi_render, "yazi_render", &b, NULL, &r);
	if (rbuf == NULL)
		return (hw_done());
	at_wrote_lines(&r, 0x3u, want, sizeof(want));
	HW_CHECK(at_same(t.log.out.data, want, "out after a new light side"),
		"out is not the two light files' wrote lines only");
	HW_CHECK(t.log.err.len == 0, "err is not empty");
	HW_CHECK(!at_untouched(render_path(&r, 0), ino[0])
		&& !at_untouched(render_path(&r, 1), ino[1]),
		"a light file was not rewritten");
	HW_CHECK(at_untouched(render_path(&r, 2), ino[2])
		&& at_untouched(render_path(&r, 3), ino[3]),
		"a dark file was rewritten");
	HW_CHECK(at_on_disk(&r), "the files are not the new pair's render");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")), "an action was recorded");
	free(rbuf);
	return (hw_done());
}
