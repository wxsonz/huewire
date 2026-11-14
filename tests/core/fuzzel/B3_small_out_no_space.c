/* B3: when out is too small (its buffer, or no file slot left):
** ERR_NO_SPACE returned and in out->err, and no file left open. Full
** action slots are not too small: fuzzel adds no action.
** core/fuzzel/CONTRACT.md */
#include "fuzzel_test.h"

static char		g_buf[TT_BUF];

/* the text a full render takes */
static size_t	need(const t_target_in *in)
{
	t_render	r;

	r = render_init(g_buf, sizeof(g_buf));
	tt_not_built(fuzzel_render(in, &r));
	HW_CHECK(r.err == ERR_OK, "a big buffer: ERR_OK");
	return (r.text.len);
}

static void	every_cap(const t_target_in *in, const char *what)
{
	t_render	r;
	t_err		err;
	size_t		n;
	int			bad;

	n = need(in);
	HW_CHECK(n > 0, what);
	bad = 0;
	for (size_t cap = 0; cap < n; cap++)
	{
		r = render_init(g_buf, cap);
		err = fuzzel_render(in, &r);
		if (err != ERR_NO_SPACE || r.err != ERR_NO_SPACE || r.open)
		{
			if (++bad <= 5)
				fprintf(stderr, "%s: cap %zu of %zu: err %d, out->err %d, "
					"open %d\n", what, cap, n, err, r.err, r.open);
		}
	}
	HW_CHECK(bad == 0, what);
	/* one more byte than it needs (the NUL) is enough */
	r = render_init(g_buf, n + 1);
	HW_CHECK(fuzzel_render(in, &r) == ERR_OK && r.err == ERR_OK,
		"just enough buffer: ERR_OK");
}

/* out already holds so many files that fuzzel's doesn't fit */
static void	files_full(const t_target_in *in, uint32_t room, t_err want,
	const char *what)
{
	t_render	r;
	t_err		err;

	r = render_init(g_buf, sizeof(g_buf));
	while (r.nfiles < RENDER_FILES_MAX - room)
	{
		render_file_begin(&r, "/f");
		render_file_end(&r);
	}
	err = fuzzel_render(in, &r);
	tt_not_built(err);
	HW_CHECK(err == want && r.err == want, what);
	HW_CHECK(!r.open, "files: no file left open");
	HW_CHECK(r.nfiles <= RENDER_FILES_MAX, "files: no 33rd file");
}

/* every action slot taken: fuzzel needs none, so it still renders */
static void	actions_full(const t_target_in *in, const char *what)
{
	t_render			r;
	t_err				err;
	const char *const	argv[1] = {"true"};

	r = render_init(g_buf, sizeof(g_buf));
	while (r.nactions < RENDER_ACTIONS_MAX)
		render_action(&r, 1, argv);
	err = fuzzel_render(in, &r);
	tt_not_built(err);
	HW_CHECK(err == ERR_OK && r.err == ERR_OK, what);
	HW_CHECK(r.nfiles == 1 && r.nactions == RENDER_ACTIONS_MAX,
		"actions full: the one file, no more actions");
	HW_CHECK(!r.open, "actions full: no file left open");
}

/* out already full when fuzzel starts: stays ERR_NO_SPACE */
static void	already_full(const t_target_in *in)
{
	t_render	r;
	char		tiny[1];

	r = render_init(tiny, sizeof(tiny));
	render_file_begin(&r, "/too-long-for-one-byte");
	render_file_end(&r);
	HW_CHECK(r.err == ERR_NO_SPACE, "setup: out already full");
	HW_CHECK(fuzzel_render(in, &r) == ERR_NO_SPACE,
		"already full: ERR_NO_SPACE");
	HW_CHECK(r.err == ERR_NO_SPACE, "already full: out->err ERR_NO_SPACE");
	HW_CHECK(!r.open, "already full: no file left open");
}

int	main(void)
{
	t_schemes	one;
	t_schemes	two;
	t_target_in	in1;
	t_target_in	in2;

	tt_single(&one, TT_DARK);
	tt_pair(&two);
	in1 = tt_in(&one, TT_CONFIG);
	in2 = tt_in(&two, TT_CONFIG);
	every_cap(&in1, "single: every buffer too small");
	every_cap(&in2, "pair (dark): every buffer too small");
	in2.pair_side = SIDE_LIGHT;
	every_cap(&in2, "pair (light): every buffer too small");
	in2.pair_side = SIDE_DARK;
	files_full(&in1, 0, ERR_NO_SPACE, "single: no file slot left");
	files_full(&in2, 0, ERR_NO_SPACE, "pair: no file slot left");
	files_full(&in1, 1, ERR_OK, "single: one file slot left is enough");
	files_full(&in2, 1, ERR_OK, "pair: one file slot left is enough");
	actions_full(&in1, "single: no action slot left, still ERR_OK");
	actions_full(&in2, "pair: no action slot left, still ERR_OK");
	already_full(&in1);
	return (hw_done());
}
