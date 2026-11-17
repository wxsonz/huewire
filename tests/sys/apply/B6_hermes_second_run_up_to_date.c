/* B6 (B2 for hermes): a second run with the same scheme: out "up to
** date", both skin files kept (mtime, inode), nothing recorded. The
** first run's files are read back as prev. */
#include "hermes_test.h"

int	main(void)
{
	static const char *const	names[2] = {"alpha", "beta"};
	t_config					c;
	t_schemes					s;
	t_tlog						t;
	t_render					r;
	char						*rbuf;
	ino_t						ino[RENDER_FILES_MAX];
	uint32_t					i;

	hw_session_begin();
	ah_config(&c, 2, names, "");
	s = at_single(3);
	at_log_init(&t);
	HW_CHECK(apply_run(at_hermes(), &s, &t.log) == ERR_OK,
		"first apply_run is not ERR_OK");
	rbuf = ah_render(&s, &c, NULL, NULL, &r);
	if (rbuf == NULL)
		return (hw_done());
	HW_CHECK(r.nfiles == 2, "the test's hermes_render did not give 2 files");
	at_age_all(&r, ino);
	at_log_init(&t);
	HW_CHECK(apply_run(at_hermes(), &s, &t.log) == ERR_OK,
		"second apply_run is not ERR_OK");
	HW_CHECK(at_same(t.log.out.data, "up to date\n", "out"),
		"out is not \"up to date\"");
	HW_CHECK(t.log.err.len == 0, "err is not empty");
	HW_CHECK(!t.log.reload_failed, "reload_failed is set");
	for (i = 0; i < r.nfiles; i++)
		HW_CHECK(at_untouched(render_path(&r, i), ino[i]),
			"a skin file was rewritten");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")), "an action was recorded");
	free(rbuf);
	return (hw_done());
}
