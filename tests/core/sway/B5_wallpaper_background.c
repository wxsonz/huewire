/* B5: kde_wallpaper on: the file and the action end with "output * bg
** <bg> solid_color"; off, or no cfg: no such line. core/sway/CONTRACT.md */
#include "sway_test.h"

static char	g_buf[TT_BUF];

/* 1 when r is tt_is's file and action with the background added */
static int	with_bg(const t_render *r, const t_scheme *s)
{
	static char	fb[TT_BUF];
	static char	cb[TT_BUF];
	char		hex[8];
	char		line[64];
	t_text		file;
	t_text		cmds;

	file = text_init(fb, sizeof(fb));
	cmds = text_init(cb, sizeof(cb));
	tt_want(s, &file, &cmds);
	tt_hex(s->role[ROLE_BG], hex);
	snprintf(line, sizeof(line), "output * bg %s solid_color", hex);
	text_put(&file, line);
	text_put(&file, "\n");
	text_put(&cmds, "; ");
	text_put(&cmds, line);
	text_putn(&cmds, "", 1);
	return (r->nfiles == 1 && r->file[0].len == file.len
		&& memcmp(render_data(r, 0), file.data, file.len) == 0
		&& r->nactions == 1 && strcmp(render_arg(r, 0, 1), cmds.data) == 0);
}

int	main(void)
{
	static t_schemes	s;
	static t_config		cfg;
	t_target_in			in;
	t_render			r;

	tt_single(&s, TT_DARK);
	in = tt_in(&s, TT_CONFIG);
	memset(&cfg, 0, sizeof(cfg));
	cfg.kde_wallpaper = true;
	in.cfg = &cfg;
	r = render_init(g_buf, sizeof(g_buf));
	HW_CHECK(sway_render(&in, &r) == ERR_OK && with_bg(&r, &s.scheme[0]),
		"on: the background last, in the file and the action");
	cfg.kde_wallpaper = false;
	r = render_init(g_buf, sizeof(g_buf));
	HW_CHECK(sway_render(&in, &r) == ERR_OK && tt_is(&r, &s.scheme[0]),
		"off: no background");
	in.cfg = NULL;
	r = render_init(g_buf, sizeof(g_buf));
	HW_CHECK(sway_render(&in, &r) == ERR_OK && tt_is(&r, &s.scheme[0]),
		"no cfg: no background");
	tt_pair(&s);
	in = tt_in(&s, TT_CONFIG);
	cfg.kde_wallpaper = true;
	in.cfg = &cfg;
	r = render_init(g_buf, sizeof(g_buf));
	HW_CHECK(sway_render(&in, &r) == ERR_OK && with_bg(&r, &s.scheme[1]),
		"a pair: the dark side's background");
	return (hw_done());
}
