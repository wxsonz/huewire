/* B4: when out is too small: ERR_NO_SPACE returned and in out->err,
** and no file is left open (both functions). core/spicetify/CONTRACT.md */
#include "spicetify_test.h"

static char		g_buf[TT_BUF];

static size_t	need_render(const t_target_in *in)
{
	t_render	r;

	r = render_init(g_buf, sizeof(g_buf));
	tt_not_built(spicetify_render(in, &r));
	HW_CHECK(r.err == ERR_OK, "render: a big buffer gives ERR_OK");
	return (r.text.len);
}

static void	every_cap_render(const t_target_in *in, const char *what)
{
	t_render	r;
	t_err		err;
	size_t		n;
	int			bad;

	n = need_render(in);
	HW_CHECK(n > 0, what);
	bad = 0;
	for (size_t cap = 0; cap < n; cap++)
	{
		r = render_init(g_buf, cap);
		err = spicetify_render(in, &r);
		if (err != ERR_NO_SPACE || r.err != ERR_NO_SPACE || r.open)
		{
			if (++bad <= 5)
				fprintf(stderr, "%s: cap %zu of %zu: err %d, out->err %d, "
					"open %d\n", what, cap, n, err, r.err, r.open);
		}
	}
	HW_CHECK(bad == 0, what);
}

static void	files_full(const t_target_in *in, uint32_t room, const char *what)
{
	t_render	r;
	t_err		err;

	r = render_init(g_buf, sizeof(g_buf));
	while (r.nfiles < RENDER_FILES_MAX - room)
	{
		render_file_begin(&r, "/f");
		render_file_end(&r);
	}
	err = spicetify_render(in, &r);
	HW_CHECK(err == ERR_NO_SPACE && r.err == ERR_NO_SPACE, what);
	HW_CHECK(!r.open, "files full: no file left open");
}

static void	actions_full(const t_target_in *in, uint32_t room, const char *what)
{
	t_render			r;
	t_err				err;
	const char *const	argv[1] = {"true"};

	r = render_init(g_buf, sizeof(g_buf));
	while (r.nactions < RENDER_ACTIONS_MAX - room)
		render_action(&r, 1, argv);
	err = spicetify_render(in, &r);
	HW_CHECK(err == ERR_NO_SPACE && r.err == ERR_NO_SPACE, what);
	HW_CHECK(!r.open, "actions full: no file left open");
}

static void	already_full_render(const t_target_in *in)
{
	t_render	r;
	char		tiny[1];

	r = render_init(tiny, sizeof(tiny));
	render_file_begin(&r, "/too-long-for-one-byte");
	render_file_end(&r);
	HW_CHECK(r.err == ERR_NO_SPACE, "setup: out already full");
	HW_CHECK(spicetify_render(in, &r) == ERR_NO_SPACE, "already full render");
	HW_CHECK(!r.open, "already full render: no file left open");
}

static size_t	need_live_js(const t_target_in *in)
{
	t_text	t;

	t = text_init(g_buf, sizeof(g_buf));
	tt_not_built(spicetify_live_js(in, &t));
	HW_CHECK(!t.full && t.len > 0, "live_js: big buffer fits");
	return (t.len);
}

static void	every_cap_live_js(const t_target_in *in, const char *what)
{
	t_text	t;
	t_err	err;
	size_t	n;
	int		bad;

	n = need_live_js(in);
	bad = 0;
	for (size_t cap = 1; cap <= n; cap++)
	{
		t = text_init(g_buf, cap);
		err = spicetify_live_js(in, &t);
		if (err != ERR_NO_SPACE || !t.full)
			bad++;
	}
	HW_CHECK(bad == 0, what);
	/* exact capacity fits */
	t = text_init(g_buf, n + 1);
	err = spicetify_live_js(in, &t);
	HW_CHECK(err == ERR_OK && !t.full && t.len == n, "live_js exact cap fits");
}

static void	already_full_live_js(const t_target_in *in)
{
	t_text	t;
	char	tiny[8];

	t = text_init(tiny, sizeof(tiny));
	text_put(&t, "0123456789");
	HW_CHECK(t.full, "setup: live_js out full");
	HW_CHECK(spicetify_live_js(in, &t) == ERR_NO_SPACE,
		"already full live_js: ERR_NO_SPACE");
}

int	main(void)
{
	t_schemes	one;
	t_schemes	two;
	t_target_in	in1;
	t_target_in	in2;

	tt_single(&one, TT_DARK);
	tt_pair(&two);
	in1 = tt_in(&one, TT_CONFIG, NULL);
	in2 = tt_in(&two, TT_CONFIG, NULL);
	/* render checks */
	every_cap_render(&in1, "render single: every buffer too small");
	every_cap_render(&in2, "render pair: every buffer too small");
	files_full(&in1, 0, "render: 0 file slots left");
	files_full(&in1, 1, "render: 1 file slot left (needs 2)");
	actions_full(&in1, 0, "render: 0 action slots left");
	actions_full(&in1, 1, "render: 1 action slot left (needs 2)");
	already_full_render(&in1);
	/* live_js checks */
	every_cap_live_js(&in1, "live_js single: every cap too small");
	every_cap_live_js(&in2, "live_js pair: every cap too small");
	already_full_live_js(&in1);
	return (hw_done());
}
