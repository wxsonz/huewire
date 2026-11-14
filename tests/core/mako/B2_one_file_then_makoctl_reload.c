/* B2: exactly one file, <dir[BASE_CONFIG]>/mako/huewire, starting with
** huewire's header line, then exactly one action: "makoctl" "reload".
** core/mako/CONTRACT.md */
#include "mako_test.h"

static char		g_buf[TT_BUF];

static void	check_header(const t_render *r, uint32_t i, const char *what)
{
	const char	*d = render_data(r, i);
	size_t		h = strlen(TT_HEADER "\n");

	HW_CHECK(d != NULL && r->file[i].len > h
		&& memcmp(d, TT_HEADER "\n", h) == 0, what);
}

static void	check_action(const t_render *r, uint32_t a)
{
	HW_CHECK(r->action[a].argc == 2, "action has exactly 2 arguments");
	HW_CHECK(render_arg(r, a, 0) && strcmp(render_arg(r, a, 0), "makoctl") == 0,
		"argument 0 is makoctl");
	HW_CHECK(render_arg(r, a, 1) && strcmp(render_arg(r, a, 1), "reload") == 0,
		"argument 1 is reload");
	HW_CHECK(render_arg(r, a, 2) == NULL, "no third argument");
}

static void	one(const t_schemes *s, const char *config, t_side side,
	const char *what)
{
	t_target_in	in;
	t_render	r;
	t_err		err;
	char		want[PATH_MAX_LEN];

	in = tt_in(s, config);
	in.pair_side = side;
	r = render_init(g_buf, sizeof(g_buf));
	err = mako_render(&in, &r);
	tt_not_built(err);
	fprintf(stderr, "-- %s (%s)\n", what, config);
	HW_CHECK(err == ERR_OK && r.err == ERR_OK, "ERR_OK");
	HW_CHECK(r.nfiles == 1, "exactly one file");
	HW_CHECK(r.nactions == 1, "exactly one action");
	if (r.nfiles != 1 || r.nactions != 1)
		return ;
	snprintf(want, sizeof(want), "%s/mako/huewire", config);
	HW_CHECK(strcmp(render_path(&r, 0), want) == 0,
		"the file is <dir[BASE_CONFIG]>/mako/huewire");
	check_header(&r, 0, "the file starts with huewire's header line");
	HW_CHECK(memchr(render_data(&r, 0), '\0', r.file[0].len) == NULL,
		"the file holds no NUL byte");
	HW_CHECK(r.file[0].len > 0 && render_data(&r, 0)[r.file[0].len - 1] == '\n',
		"the file ends with a newline");
	check_action(&r, 0);
	HW_CHECK(!r.open, "no file left open");
}

/* what was in out before stays first: mako only adds after it */
static void	appends(const t_schemes *s)
{
	t_target_in			in;
	t_render			r;
	const char *const	argv[1] = {"true"};

	in = tt_in(s, "/c");
	r = render_init(g_buf, sizeof(g_buf));
	render_file_begin(&r, "/before");
	render_file_end(&r);
	render_action(&r, 1, argv);
	tt_not_built(mako_render(&in, &r));
	HW_CHECK(r.err == ERR_OK, "appends: ERR_OK");
	HW_CHECK(r.nfiles == 2 && r.nactions == 2, "appends: one more of each");
	if (r.nfiles != 2 || r.nactions != 2)
		return ;
	HW_CHECK(strcmp(render_path(&r, 0), "/before") == 0
		&& strcmp(render_path(&r, 1), "/c/mako/huewire") == 0,
		"appends: the earlier file stays first");
	HW_CHECK(strcmp(render_arg(&r, 0, 0), "true") == 0,
		"appends: the earlier action stays first");
	check_action(&r, 1);
}

int	main(void)
{
	static t_schemes	single;
	static t_schemes	pair;

	tt_single(&single, TT_DARK);
	tt_pair(&pair);
	one(&single, TT_CONFIG, SIDE_SINGLE, "single");
	one(&single, "/x/y z", SIDE_LIGHT, "single, pair_side light");
	one(&pair, TT_CONFIG, SIDE_SINGLE, "pair, pair_side 0 (dark)");
	one(&pair, TT_CONFIG, SIDE_DARK, "pair, dark");
	one(&pair, "/other/cfg", SIDE_LIGHT, "pair, light");
	appends(&single);
	appends(&pair);
	return (hw_done());
}
