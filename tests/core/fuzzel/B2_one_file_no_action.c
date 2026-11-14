/* B2: exactly one file, <dir[BASE_CONFIG]>/fuzzel/huewire.ini, starting
** with huewire's header line, and no action: for one scheme and for a
** pair (either side); what was in out before stays as it was.
** core/fuzzel/CONTRACT.md */
#include "fuzzel_test.h"

static char		g_buf[TT_BUF];
static char		g_buf2[TT_BUF];

static void	check_one(const t_target_in *in, const char *what)
{
	t_render	r;
	t_err		err;
	char		want[PATH_MAX_LEN + 32];
	const char	*d;
	size_t		h;

	r = render_init(g_buf, sizeof(g_buf));
	err = fuzzel_render(in, &r);
	tt_not_built(err);
	if (err != ERR_OK || r.err != ERR_OK || r.nfiles != 1 || r.nactions != 0)
	{
		fprintf(stderr, "%s: err %d, out->err %d, %u files, %u actions; "
			"want ERR_OK, 1 file, 0 actions\n", what, err, r.err, r.nfiles,
			r.nactions);
		HW_CHECK(0, what);
		return ;
	}
	snprintf(want, sizeof(want), "%s" TT_FILE, in->dir[BASE_CONFIG]);
	if (strcmp(render_path(&r, 0), want) != 0)
	{
		fprintf(stderr, "%s: path %s, want %s\n", what, render_path(&r, 0),
			want);
		HW_CHECK(0, what);
	}
	d = render_data(&r, 0);
	h = strlen(TT_HEADER "\n");
	HW_CHECK(d != NULL && r.file[0].len > h
		&& memcmp(d, TT_HEADER "\n", h) == 0,
		"the file starts with huewire's header line, and has more");
	HW_CHECK(d != NULL && r.file[0].len > 0 && d[r.file[0].len - 1] == '\n',
		"the file ends with a newline");
	HW_CHECK(d != NULL && memchr(d, '\0', r.file[0].len) == NULL,
		"the file holds no NUL byte");
	HW_CHECK(!r.open, "no file left open");
	HW_CHECK(render_path(&r, 1) == NULL, "no second file");
	HW_CHECK(render_arg(&r, 0, 0) == NULL, "no action");
}

/* a single scheme ignores pair_side: the same bytes whatever it is */
static void	single_ignores_side(const t_schemes *s)
{
	t_target_in	in;
	t_render	a;
	t_render	b;

	in = tt_in(s, TT_CONFIG);
	a = render_init(g_buf, sizeof(g_buf));
	tt_not_built(fuzzel_render(&in, &a));
	in.pair_side = SIDE_LIGHT;
	b = render_init(g_buf2, sizeof(g_buf2));
	tt_not_built(fuzzel_render(&in, &b));
	HW_CHECK(a.nfiles == 1 && b.nfiles == 1
		&& a.file[0].len == b.file[0].len
		&& memcmp(render_data(&a, 0), render_data(&b, 0), a.file[0].len) == 0,
		"single: pair_side SIDE_LIGHT renders the same bytes as dark");
}

/* the two sides of a pair are different files: each side is used */
static void	pair_sides_differ(const t_schemes *s)
{
	t_target_in	in;
	t_render	a;
	t_render	b;

	in = tt_in(s, TT_CONFIG);
	a = render_init(g_buf, sizeof(g_buf));
	tt_not_built(fuzzel_render(&in, &a));
	in.pair_side = SIDE_LIGHT;
	b = render_init(g_buf2, sizeof(g_buf2));
	tt_not_built(fuzzel_render(&in, &b));
	HW_CHECK(a.nfiles == 1 && b.nfiles == 1
		&& (a.file[0].len != b.file[0].len
			|| memcmp(render_data(&a, 0), render_data(&b, 0),
				a.file[0].len) != 0),
		"pair: SIDE_LIGHT and dark render different text");
}

/* what was in out before stays first: fuzzel only adds one file after it */
static void	appends(const t_schemes *s)
{
	t_target_in			in;
	t_render			r;
	const char *const	argv[2] = {"true", "x"};

	in = tt_in(s, "/c");
	r = render_init(g_buf, sizeof(g_buf));
	render_file_begin(&r, "/before");
	render_file_end(&r);
	render_action(&r, 2, argv);
	tt_not_built(fuzzel_render(&in, &r));
	HW_CHECK(r.err == ERR_OK, "appends: ERR_OK");
	HW_CHECK(r.nfiles == 2, "appends: one more file");
	HW_CHECK(r.nactions == 1, "appends: no more actions");
	if (r.nfiles != 2 || r.nactions != 1)
		return ;
	HW_CHECK(strcmp(render_path(&r, 0), "/before") == 0
		&& r.file[0].len == 0
		&& strcmp(render_path(&r, 1), "/c" TT_FILE) == 0,
		"appends: the earlier file stays first, unchanged");
	HW_CHECK(r.action[0].argc == 2 && strcmp(render_arg(&r, 0, 0), "true") == 0
		&& strcmp(render_arg(&r, 0, 1), "x") == 0,
		"appends: the earlier action stays, unchanged");
}

int	main(void)
{
	t_schemes	one;
	t_schemes	two;
	t_target_in	in;

	tt_single(&one, TT_DARK);
	tt_pair(&two);
	in = tt_in(&one, TT_CONFIG);
	check_one(&in, "single");
	in = tt_in(&one, "/x/y z");
	check_one(&in, "single, a config dir with a space");
	in.pair_side = SIDE_LIGHT;
	check_one(&in, "single, pair_side SIDE_LIGHT");
	in = tt_in(&two, TT_CONFIG);
	check_one(&in, "pair, pair_side 0");
	in.pair_side = SIDE_DARK;
	check_one(&in, "pair, SIDE_DARK");
	in.pair_side = SIDE_LIGHT;
	check_one(&in, "pair, SIDE_LIGHT");
	in = tt_in(&two, "/other/cfg");
	check_one(&in, "pair, another config dir");
	single_ignores_side(&one);
	pair_sides_differ(&two);
	appends(&one);
	appends(&two);
	return (hw_done());
}
