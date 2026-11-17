/* B6, B9 (B2 for spicetify): a second run with the same scheme: out is
** "up to date", color.ini and user.css are kept (mtime, inode), and nothing
** is run or recorded (neither spicetify nor devtools). */
#include "spicetify_test.h"

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	t_render	r;
	char		*rbuf;
	ino_t		ino[RENDER_FILES_MAX];
	uint32_t	i;

	hw_session_begin();
	s = at_single(3);
	at_log_init(&t);
	HW_CHECK(apply_run(at_spicetify(), &s, &t.log) == ERR_OK,
		"first apply_run is not ERR_OK");
	rbuf = as_render(&s, SIDE_DARK, NULL, &r);
	if (rbuf == NULL)
		return (hw_done());
	HW_CHECK(r.nfiles == 2, "spicetify_render did not give 2 files");
	at_age_all(&r, ino);
	unlink(getenv("HUEWIRE_RECORD"));
	at_log_init(&t);
	HW_CHECK(apply_run(at_spicetify(), &s, &t.log) == ERR_OK,
		"second apply_run is not ERR_OK");
	HW_CHECK(at_same(t.log.out.data, "up to date\n", "out"),
		"out is not \"up to date\"");
	HW_CHECK(t.log.err.len == 0, "err is not empty");
	HW_CHECK(!t.log.reload_failed, "reload_failed is set");
	for (i = 0; i < r.nfiles; i++)
		HW_CHECK(at_untouched(render_path(&r, i), ino[i]),
			"a spicetify file was rewritten on an up-to-date run");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")),
		"something was recorded on an up-to-date run");
	free(rbuf);
	return (hw_done());
}
