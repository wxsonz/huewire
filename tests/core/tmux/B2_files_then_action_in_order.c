/* B2: the files and the action come in the contract's order (one scheme:
** huewire.conf; a pair: -light, -dark, then huewire.conf), each starting
** with huewire's header line; the action is exactly "tmux" "source-file"
** "<dir[BASE_CONFIG]>/tmux/huewire.conf". core/tmux/CONTRACT.md */
#include "tmux_test.h"

static char		g_buf[TT_BUF];

static void	check_header(const t_render *r, uint32_t i)
{
	const char	*d = render_data(r, i);
	size_t		h = strlen(TT_HEADER "\n");

	HW_CHECK(d != NULL && r->file[i].len > h
		&& memcmp(d, TT_HEADER "\n", h) == 0,
		"file starts with huewire's header line");
}

static void	check_action(const t_render *r, uint32_t a, const char *config)
{
	char	want[PATH_MAX_LEN];

	snprintf(want, sizeof(want), "%s/tmux/huewire.conf", config);
	HW_CHECK(r->action[a].argc == 3, "action has exactly 3 arguments");
	HW_CHECK(render_arg(r, a, 0) && strcmp(render_arg(r, a, 0), "tmux") == 0,
		"argument 0 is tmux");
	HW_CHECK(render_arg(r, a, 1)
		&& strcmp(render_arg(r, a, 1), "source-file") == 0,
		"argument 1 is source-file");
	HW_CHECK(render_arg(r, a, 2) && strcmp(render_arg(r, a, 2), want) == 0,
		"argument 2 is <dir[BASE_CONFIG]>/tmux/huewire.conf");
	HW_CHECK(render_arg(r, a, 3) == NULL, "no fourth argument");
}

static void	single(const char *config)
{
	t_schemes	s;
	t_target_in	in;
	t_render	r;
	t_err		err;
	char		want[PATH_MAX_LEN];

	tt_single(&s, TT_DARK);
	in = tt_in(&s, config);
	r = render_init(g_buf, sizeof(g_buf));
	err = tmux_render(&in, &r);
	tt_not_built(err);
	HW_CHECK(err == ERR_OK && r.err == ERR_OK, "single: ERR_OK");
	HW_CHECK(r.nfiles == 1, "single: one file");
	HW_CHECK(r.nactions == 1, "single: one action");
	if (r.nfiles != 1 || r.nactions != 1)
		return ;
	snprintf(want, sizeof(want), "%s/tmux/huewire.conf", config);
	HW_CHECK(strcmp(render_path(&r, 0), want) == 0,
		"single: <dir[BASE_CONFIG]>/tmux/huewire.conf");
	check_header(&r, 0);
	check_action(&r, 0, config);
	HW_CHECK(!r.open, "single: no file left open");
}

static void	pair(const char *config)
{
	static const char	*names[3] = {"huewire-light.conf",
		"huewire-dark.conf", "huewire.conf"};
	t_schemes			s;
	t_target_in			in;
	t_render			r;
	t_err				err;
	char				want[PATH_MAX_LEN];

	tt_pair(&s);
	in = tt_in(&s, config);
	r = render_init(g_buf, sizeof(g_buf));
	err = tmux_render(&in, &r);
	tt_not_built(err);
	HW_CHECK(err == ERR_OK && r.err == ERR_OK, "pair: ERR_OK");
	HW_CHECK(r.nfiles == 3, "pair: three files");
	HW_CHECK(r.nactions == 1, "pair: one action");
	if (r.nfiles != 3 || r.nactions != 1)
		return ;
	for (uint32_t i = 0; i < 3; i++)
	{
		snprintf(want, sizeof(want), "%s/tmux/%s", config, names[i]);
		HW_CHECK(strcmp(render_path(&r, i), want) == 0,
			"pair: -light, -dark, then huewire.conf");
		check_header(&r, i);
	}
	check_action(&r, 0, config);
	HW_CHECK(!r.open, "pair: no file left open");
}

/* what was in out before stays first: tmux only adds after it */
static void	appends(void)
{
	t_schemes			s;
	t_target_in			in;
	t_render			r;
	const char *const	argv[1] = {"true"};

	tt_single(&s, TT_LIGHT);
	in = tt_in(&s, "/c");
	r = render_init(g_buf, sizeof(g_buf));
	render_file_begin(&r, "/before");
	render_file_end(&r);
	render_action(&r, 1, argv);
	tt_not_built(tmux_render(&in, &r));
	HW_CHECK(r.err == ERR_OK, "appends: ERR_OK");
	HW_CHECK(r.nfiles == 2 && r.nactions == 2, "appends: one more of each");
	if (r.nfiles != 2 || r.nactions != 2)
		return ;
	HW_CHECK(strcmp(render_path(&r, 0), "/before") == 0
		&& strcmp(render_path(&r, 1), "/c/tmux/huewire.conf") == 0,
		"appends: the earlier file stays first");
	HW_CHECK(strcmp(render_arg(&r, 0, 0), "true") == 0,
		"appends: the earlier action stays first");
	check_action(&r, 1, "/c");
}

int	main(void)
{
	single(TT_CONFIG);
	single("/x/y z");
	pair(TT_CONFIG);
	pair("/other/cfg");
	appends();
	return (hw_done());
}
