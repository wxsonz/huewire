/* B5: when out is too small (its buffer, its file slots or its action
** slots): ERR_NO_SPACE returned and in out->err, no file left open. A
** NULL schemes, kde, cfg or needed dir[], a count other than 1 or 2, a
** slot other than A or B, a path over PATH_MAX_LEN: ERR_BAD_INPUT, and
** out unchanged (struct and buffer). core/kde/CONTRACT.md */
#include "kde_test.h"

static char		g_buf[TT_BUF];
static char		g_was_buf[4096];
static char		g_small[4096];
static t_render	g_was;
static char		g_long[2 * PATH_MAX_LEN + 1];
static const char	g_panel[] = "\x1f\x8b\0svg";

/* every file kde writes: panels set, nothing of ours shown yet */
static t_kde_in	full_kde(void)
{
	t_kde_in	k;

	k = tt_kde("Breeze", "Breeze", KDE_SLOT_A);
	for (int i = 0; i < KDE_PANELS; i++)
	{
		k.panel[i] = g_panel;
		k.panel_len[i] = sizeof(g_panel);
	}
	return (k);
}

/* the text a full render takes */
static size_t	need(const t_target_in *in, uint32_t nfiles)
{
	t_render	r;

	r = render_init(g_buf, sizeof(g_buf));
	tt_not_built(kde_render(in, &r));
	HW_CHECK(r.err == ERR_OK && r.nfiles == nfiles, "a big buffer: ERR_OK");
	HW_CHECK(r.nactions == 2, "both actions from Breeze");
	return (r.text.len);
}

static void	every_cap(const t_target_in *in, uint32_t nfiles, const char *what)
{
	t_render	r;
	t_err		err;
	size_t		n;
	int			bad;

	n = need(in, nfiles);
	bad = 0;
	for (size_t cap = 0; cap < n; cap++)
	{
		r = render_init(g_buf, cap);
		err = kde_render(in, &r);
		if (err != ERR_NO_SPACE || r.err != ERR_NO_SPACE || r.open)
		{
			if (++bad <= 5)
				fprintf(stderr, "%s: cap %zu of %zu: err %d, out->err %d, "
					"open %d\n", what, cap, n, err, r.err, r.open);
		}
	}
	HW_CHECK(bad == 0, what);
}

/* out already holds so many files that kde's don't fit */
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
	err = kde_render(in, &r);
	HW_CHECK(err == ERR_NO_SPACE && r.err == ERR_NO_SPACE, what);
	HW_CHECK(!r.open, "files full: no file left open");
	HW_CHECK(r.nfiles <= RENDER_FILES_MAX, "files full: no 33rd file");
}

/* room for the files but only `room` actions: the second doesn't fit */
static void	actions_full(const t_target_in *in, uint32_t room,
	const char *what)
{
	t_render			r;
	t_err				err;
	const char *const	argv[1] = {"true"};

	r = render_init(g_buf, sizeof(g_buf));
	while (r.nactions < RENDER_ACTIONS_MAX - room)
		render_action(&r, 1, argv);
	err = kde_render(in, &r);
	HW_CHECK(err == ERR_NO_SPACE && r.err == ERR_NO_SPACE, what);
	HW_CHECK(!r.open, "actions full: no file left open");
}

/* out already full when kde starts: stays ERR_NO_SPACE */
static void	already_full(const t_target_in *in)
{
	t_render	r;
	char		tiny[1];

	r = render_init(tiny, sizeof(tiny));
	render_file_begin(&r, "/too-long-for-one-byte");
	render_file_end(&r);
	HW_CHECK(r.err == ERR_NO_SPACE, "setup: out already full");
	HW_CHECK(kde_render(in, &r) == ERR_NO_SPACE, "already full: ERR_NO_SPACE");
	HW_CHECK(!r.open, "already full: no file left open");
}

static void	bad(const t_target_in *in, const char *what)
{
	t_render	r;
	t_err		err;

	memset(g_small, 'x', sizeof(g_small));
	r = render_init(g_small, sizeof(g_small));
	render_file_begin(&r, "/earlier");
	render_file_end(&r);
	memcpy(&g_was, &r, sizeof(r));
	memcpy(g_was_buf, g_small, sizeof(g_small));
	err = kde_render(in, &r);
	tt_not_built(err);
	HW_CHECK(err == ERR_BAD_INPUT, what);
	HW_CHECK(memcmp(&g_was, &r, sizeof(r)) == 0, "out unchanged");
	HW_CHECK(memcmp(g_was_buf, g_small, sizeof(g_small)) == 0,
		"out's buffer unchanged");
}

static void	good(const t_target_in *in, const char *what)
{
	t_render	r;

	r = render_init(g_buf, sizeof(g_buf));
	HW_CHECK(kde_render(in, &r) == ERR_OK, what);
}

/* a directory of n bytes: "/" then 'a's */
static const char	*long_dir(size_t n)
{
	memset(g_long, 'a', n);
	g_long[0] = '/';
	g_long[n] = '\0';
	return (g_long);
}

static void	no_space(void)
{
	t_schemes	two;
	t_kde_in	k;
	t_config	shadow;
	t_config	bare;
	t_target_in	in;

	tt_pair(&two);
	k = full_kde();
	shadow = tt_cfg(true);
	bare = tt_cfg(false);
	in = tt_in(&two, &k, &shadow);
	every_cap(&in, 6, "shadows kept: every buffer too small");
	files_full(&in, 5, "shadows kept: no file slot left");
	actions_full(&in, 1, "shadows kept: one action slot left of two");
	actions_full(&in, 0, "shadows kept: no action slot left");
	already_full(&in);
	in = tt_in(&two, &k, &bare);
	every_cap(&in, 10, "panels: every buffer too small");
	files_full(&in, 9, "panels: no file slot left");
	in.pair_side = SIDE_LIGHT;
	every_cap(&in, 10, "panels, light side: every buffer too small");
}

static void	bad_inputs(void)
{
	static t_schemes	s;
	t_kde_in			k;
	t_config			cfg;
	t_target_in			in;
	uint32_t			counts[] = {0, 3, 4, 255, UINT32_MAX};
	uint32_t			slots[] = {2, 3, 255, UINT32_MAX};

	tt_pair(&s);
	k = full_kde();
	cfg = tt_cfg(true);
	in = tt_in(NULL, &k, &cfg);
	bad(&in, "NULL schemes: ERR_BAD_INPUT");
	in = tt_in(&s, NULL, &cfg);
	bad(&in, "NULL kde: ERR_BAD_INPUT");
	in = tt_in(&s, &k, NULL);
	bad(&in, "NULL cfg: ERR_BAD_INPUT");
	in = tt_in(&s, &k, &cfg);
	in.dir[BASE_DATA] = NULL;
	bad(&in, "NULL dir[BASE_DATA]: ERR_BAD_INPUT");
	in = tt_in(&s, &k, &cfg);
	in.dir[BASE_CACHE] = NULL;
	bad(&in, "NULL dir[BASE_CACHE], a previous file to write: ERR_BAD_INPUT");
	for (size_t i = 0; i < sizeof(counts) / sizeof(counts[0]); i++)
	{
		s.count = counts[i];
		in = tt_in(&s, &k, &cfg);
		bad(&in, "count not 1 or 2: ERR_BAD_INPUT");
	}
	s.count = 2;
	for (size_t i = 0; i < sizeof(slots) / sizeof(slots[0]); i++)
	{
		k.slot = slots[i];
		in = tt_in(&s, &k, &cfg);
		bad(&in, "slot not A or B: ERR_BAD_INPUT");
	}
}

/* the paths: the longest panel path is the one to set the bound */
static void	long_paths(void)
{
	static const char	panel_tail[] = "/plasma/desktoptheme/HuewireA/"
		"translucent/widgets/panel-background.svgz";
	static const char	cache_tail[] = "/huewire/kde-previous-scheme";
	static t_schemes	s;
	t_kde_in			k;
	t_config			shadow;
	t_config			bare;
	t_target_in			in;
	size_t				fit;

	tt_pair(&s);
	k = full_kde();
	shadow = tt_cfg(true);
	bare = tt_cfg(false);
	/* the data dir that makes the longest panel path PATH_MAX_LEN - 1 */
	fit = PATH_MAX_LEN - 1 - strlen(panel_tail);
	in = tt_in(&s, &k, &bare);
	in.dir[BASE_DATA] = long_dir(fit);
	good(&in, "longest panel path of PATH_MAX_LEN - 1: ERR_OK");
	in.dir[BASE_DATA] = long_dir(fit + 1);
	bad(&in, "longest panel path of PATH_MAX_LEN: ERR_BAD_INPUT");
	in.pair_side = SIDE_LIGHT;
	bad(&in, "too long, light side: ERR_BAD_INPUT");
	in = tt_in(&s, &k, &shadow);
	in.dir[BASE_DATA] = long_dir(fit + 1);
	good(&in, "same dir, panels not written: ERR_OK");
	in.dir[BASE_DATA] = long_dir(2 * PATH_MAX_LEN);
	bad(&in, "dir[BASE_DATA] twice PATH_MAX_LEN: ERR_BAD_INPUT");
	in = tt_in(&s, &k, &shadow);
	in.dir[BASE_CACHE] = long_dir(PATH_MAX_LEN - 1 - strlen(cache_tail));
	good(&in, "previous-scheme path of PATH_MAX_LEN - 1: ERR_OK");
	in.dir[BASE_CACHE] = long_dir(PATH_MAX_LEN - strlen(cache_tail));
	bad(&in, "previous-scheme path of PATH_MAX_LEN: ERR_BAD_INPUT");
	/* the cache dir is not needed when nothing goes there */
	k = tt_kde("HuewireA", "HuewireA", KDE_SLOT_A);
	in = tt_in(&s, &k, &shadow);
	in.dir[BASE_CACHE] = NULL;
	good(&in, "nothing to remember, NULL dir[BASE_CACHE]: ERR_OK");
	in.dir[BASE_CACHE] = long_dir(2 * PATH_MAX_LEN);
	good(&in, "nothing to remember, a long dir[BASE_CACHE]: ERR_OK");
}

int	main(void)
{
	no_space();
	bad_inputs();
	long_paths();
	return (hw_done());
}
