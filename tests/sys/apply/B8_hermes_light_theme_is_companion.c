/* B8: one dark scheme and hermes_light_theme set to a theme in
** XDG_DATA_HOME/huewire/themes: that theme (built with cfg's accent) is
** the companion, so the skin is hermes_render's with it, and differs
** from the one with the derived light side. */
#include "hermes_test.h"

int	main(void)
{
	static const char *const	names[1] = {"alpha"};
	t_config					c;
	t_schemes					s;
	t_tlog						t;
	t_render					r;
	t_scheme					comp;
	char						*rbuf;
	char						*dbuf;
	t_render					d;
	char						path[PATH_MAX_LEN];

	hw_session_begin();
	ah_put_theme("Paper Test");
	ah_config(&c, 1, names, "hermes_light_theme = \"Paper Test\"\n");
	if (!ah_companion("Paper Test", &comp))
		return (hw_done());
	s = at_single(7);
	at_log_init(&t);
	HW_CHECK(apply_run(at_hermes(), &s, &t.log) == ERR_OK,
		"apply_run is not ERR_OK");
	HW_CHECK(t.log.err.len == 0, "err is not empty");
	rbuf = ah_render(&s, &c, NULL, &comp, &r);
	dbuf = ah_render(&s, &c, NULL, NULL, &d);
	if (rbuf == NULL || dbuf == NULL)
	{
		free(rbuf);
		free(dbuf);
		return (hw_done());
	}
	HW_CHECK(r.nfiles == 1 && d.nfiles == 1, "not one file each");
	HW_CHECK(r.file[0].len != d.file[0].len || memcmp(render_data(&r, 0),
			render_data(&d, 0), r.file[0].len) != 0,
		"test setup: the companion gives the derived render's bytes");
	HW_CHECK(at_on_disk(&r), "the skin is not hermes_render's with the "
		"hermes_light_theme companion");
	ah_skin_path(path, sizeof(path), 0, "alpha");
	HW_CHECK(strcmp(render_path(&r, 0), path) == 0, "wrong skin path");
	free(rbuf);
	free(dbuf);
	return (hw_done());
}
