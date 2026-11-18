/* B6 (fuzzel): config.toml has kde_side = "light", so apply_run gives
** fuzzel_render pair_side light: with a pair, the file is the light side's, not
** the dark one's. The contract is silent on this (B1 says pair_side =
** kde_side); this is what the code does. */
#include "apply_test.h"

static int	is_side(const t_schemes *s, const t_config *cfg, const char *path)
{
	t_render	r;
	char		*rbuf;
	char		*got;
	size_t		len;
	int			ok;

	rbuf = at_crender(fuzzel_render, "fuzzel_render", s, cfg, &r);
	if (rbuf == NULL)
		return (0);
	got = at_read(path, &len);
	ok = r.nfiles == 1 && got != NULL && len == r.file[0].len
		&& memcmp(got, render_data(&r, 0), len) == 0;
	free(got);
	free(rbuf);
	return (ok);
}

int	main(void)
{
	t_schemes	s;
	t_config	light;
	t_config	dark;
	t_tlog		t;
	char		path[PATH_MAX_LEN];

	hw_session_begin();
	at_write_config("kde_side = \"light\"\n");
	memset(&light, 0, sizeof(light));
	light.accent = ACCENT_BLUE;
	light.kde_side = SIDE_LIGHT;
	dark = light;
	dark.kde_side = SIDE_DARK;
	s = at_pair(1, 2);
	at_log_init(&t);
	HW_CHECK(apply_run(at_fuzzel(), &s, &t.log) == ERR_OK,
		"apply_run is not ERR_OK");
	HW_CHECK(t.log.err.len == 0, "err is not empty");
	at_fpath(path, sizeof(path));
	HW_CHECK(is_side(&s, &light, path),
		"the file is not fuzzel_render's light side");
	HW_CHECK(!is_side(&s, &dark, path), "the file is the dark side");
	return (hw_done());
}
