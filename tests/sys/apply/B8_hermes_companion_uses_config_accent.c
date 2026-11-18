/* B8: config.toml has accent = "red" (not the default blue) and
** hermes_light_theme: the companion is built with red, so the skin is
** hermes_render's with the red companion, not the one with the blue
** companion. (The accent reaches hermes only; every other non-claude target
** takes its colours from the schemes.) */
#include "hermes_test.h"

int	main(void)
{
	static const char *const	names[1] = {"alpha"};
	t_config					c;
	t_schemes					s;
	t_tlog						t;
	t_render					r;
	t_render					b;
	t_scheme					red;
	t_scheme					blue;
	char						*rbuf;
	char						*bbuf;

	hw_session_begin();
	ah_put_theme("Paper Test");
	ah_config(&c, 1, names,
		"accent = \"red\"\nhermes_light_theme = \"Paper Test\"\n");
	c.accent = ACCENT_RED;
	if (!ah_companion_accent("Paper Test", ACCENT_RED, &red)
		|| !ah_companion_accent("Paper Test", ACCENT_BLUE, &blue))
		return (hw_done());
	s = at_single(7);
	at_log_init(&t);
	HW_CHECK(apply_run(at_hermes(), &s, &t.log) == ERR_OK,
		"apply_run is not ERR_OK");
	HW_CHECK(t.log.err.len == 0, "err is not empty");
	rbuf = ah_render(&s, &c, NULL, &red, &r);
	bbuf = ah_render(&s, &c, NULL, &blue, &b);
	if (rbuf == NULL || bbuf == NULL)
	{
		free(rbuf);
		free(bbuf);
		return (hw_done());
	}
	HW_CHECK(r.file[0].len != b.file[0].len || memcmp(render_data(&r, 0),
			render_data(&b, 0), r.file[0].len) != 0,
		"test setup: the red and blue companions give the same render");
	HW_CHECK(at_on_disk(&r),
		"the skin is not hermes_render's with the accent = red companion");
	free(rbuf);
	free(bbuf);
	return (hw_done());
}
