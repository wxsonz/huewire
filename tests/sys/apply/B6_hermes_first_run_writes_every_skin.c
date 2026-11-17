/* B6 (B1 for hermes): first run, two skins from config.toml (hermes_home,
** hermes_skin, one [[hermes_skins]]): each skin file is written with
** hermes_render's bytes (no prev), one "wrote" line per file in cfg order,
** no "ran", nothing recorded. */
#include "hermes_test.h"

int	main(void)
{
	static const char *const	names[2] = {"alpha", "beta"};
	t_config					c;
	t_schemes					s;
	t_tlog						t;
	t_render					r;
	char						*rbuf;
	char						want[2 * PATH_MAX_LEN + 64];

	hw_session_begin();
	ah_config(&c, 2, names, "");
	s = at_pair(1, 2);
	at_log_init(&t);
	HW_CHECK(apply_run(at_hermes(), &s, &t.log) == ERR_OK,
		"apply_run is not ERR_OK");
	HW_CHECK(t.log.err.len == 0, "err is not empty");
	HW_CHECK(!t.log.reload_failed, "reload_failed is set");
	HW_CHECK(strstr(t.log.out.data, "ran ") == NULL, "out has a ran line");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")), "an action was recorded");
	rbuf = ah_render(&s, &c, NULL, NULL, &r);
	if (rbuf == NULL)
		return (hw_done());
	HW_CHECK(r.nfiles == 2, "the test's hermes_render did not give 2 files");
	at_wrote_lines(&r, ~0u, want, sizeof(want));
	HW_CHECK(at_same(t.log.out.data, want, "out"),
		"out is not one wrote line per skin, in cfg order, and no ran");
	HW_CHECK(at_on_disk(&r), "the skins are not hermes_render's bytes");
	free(rbuf);
	return (hw_done());
}
