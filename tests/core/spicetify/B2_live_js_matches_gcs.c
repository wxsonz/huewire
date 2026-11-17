/* B2: spicetify_live_js equals gcs_ref.py spicetify-js (without its
** newline) for every theme and accent, and for 100 pairs on each side.
** The single themes read spicetify-js-all's cached files, one call per
** accent; the pairs call spicetify-js, in at most NWORKERS children.
** core/spicetify/CONTRACT.md */
#include "pairs.h"

#define NWORKERS 4

/* our live_js for s and side equals gcs (glen bytes, ending in a newline) */
static int	check_text(const t_schemes *s, t_side side, const char *gcs,
	size_t glen, const char *what)
{
	static char	buf[TT_BUF];
	t_target_in	in;
	t_text		t;
	t_err		err;
	int			ok;

	in = tt_in(s, TT_CONFIG, NULL);
	in.pair_side = side;
	t = text_init(buf, sizeof(buf));
	err = spicetify_live_js(&in, &t);
	tt_not_built(err);
	if (err != ERR_OK || t.full)
	{
		fprintf(stderr, "%s: err %d, full %d\n", what, err, t.full);
		return (0);
	}
	ok = (glen == t.len + 1 && memcmp(gcs, t.data, t.len) == 0
			&& gcs[t.len] == '\n');
	if (!ok)
		fprintf(stderr, "%s: differs from gcs (ours %zu bytes, gcs %zu)\n",
			what, t.len, glen);
	return (ok);
}

/* check_text against gcs_ref.py args' stdout */
static int	check_match(const t_schemes *s, t_side side, const char *args,
	const char *what)
{
	char	*gcs;
	size_t	glen;
	int		ok;

	gcs = tt_gcs_all(args, &glen);
	ok = check_text(s, side, gcs, glen, what);
	free(gcs);
	return (ok);
}

/* every theme for accent a, against spicetify-js-all's cached files */
static int	accent_singles(t_accent a, int n_themes)
{
	t_schemes	s;
	char		args[64];
	char		dir[PATH_MAX_LEN];
	char		path[PATH_MAX_LEN + NAME_MAX_LEN];
	char		what[2 * NAME_MAX_LEN + 32];
	char		*gcs;
	size_t		glen;
	int			ok;

	snprintf(args, sizeof(args), "spicetify-js-all %s", g_tt_accents[a]);
	tt_gcs_ref(args, dir, sizeof(dir));
	ok = 1;
	for (int i = 0; i < n_themes && ok; i++)
	{
		snprintf(path, sizeof(path), "%.4000s/%.255s", dir, g_names[i]);
		snprintf(what, sizeof(what), "%.16s/%.255s", g_tt_accents[a],
			g_names[i]);
		gcs = tt_read(path, &glen);
		memset(&s, 0, sizeof(s));
		s.count = 1;
		s.side[0] = SIDE_SINGLE;
		if (gcs == NULL || !tt_scheme(g_names[i], a, &s.scheme[0]))
			ok = 0;
		else
			ok = check_text(&s, SIDE_SINGLE, gcs, glen, what);
		if (ok)
		{
			snprintf(what, sizeof(what), "%.16s/%.255s (pair_side light)",
				g_tt_accents[a], g_names[i]);
			ok = check_text(&s, SIDE_LIGHT, gcs, glen, what);
		}
		free(gcs);
	}
	return (ok);
}

static int	worker_pairs(int w, int n_workers, int n_themes)
{
	t_schemes	s;
	char		args[4 * PATH_MAX_LEN];
	char		what[4 * NAME_MAX_LEN + 64];
	char		pair[3 * NAME_MAX_LEN];
	char		qp[4 * NAME_MAX_LEN + 16];
	char		ql[2 * NAME_MAX_LEN + 16];
	int			k;

	for (k = 0; k < NPAIRS; k++)
	{
		const char	*light;
		const char	*dark;
		t_accent	a;
		int			idx_dark;
		int			idx_light;

		idx_dark = k * 2;
		idx_light = k * 2 + 1;
		if (idx_dark % n_workers != w && idx_light % n_workers != w)
			continue ;
		a = (t_accent)(k % ACCENT_COUNT);
		pr_pick(k, n_themes, &light, &dark);
		memset(&s, 0, sizeof(s));
		s.count = 2;
		s.side[0] = SIDE_LIGHT;
		s.side[1] = SIDE_DARK;
		if (!tt_scheme(light, a, &s.scheme[0])
			|| !tt_scheme(dark, a, &s.scheme[1]))
			return (0);
		if (idx_dark % n_workers == w)
		{
			snprintf(pair, sizeof(pair), "light:%s,dark:%s", light, dark);
			tt_quote(qp, sizeof(qp), pair);
			snprintf(args, sizeof(args), "spicetify-js %s %s",
				g_tt_accents[a], qp);
			snprintf(what, sizeof(what), "%s/%s (pair_side dark)",
				g_tt_accents[a], pair);
			if (!check_match(&s, SIDE_DARK, args, what))
				return (0);
			snprintf(what, sizeof(what), "%s/%s (pair_side 0 is dark)",
				g_tt_accents[a], pair);
			if (!check_match(&s, SIDE_SINGLE, args, what))
				return (0);
		}
		if (idx_light % n_workers == w)
		{
			tt_quote(ql, sizeof(ql), light);
			snprintf(args, sizeof(args), "spicetify-js %s %s",
				g_tt_accents[a], ql);
			snprintf(what, sizeof(what), "%s/light:%s,dark:%s (pair_side light)",
				g_tt_accents[a], light, dark);
			if (!check_match(&s, SIDE_LIGHT, args, what))
				return (0);
		}
	}
	return (1);
}

int	main(void)
{
	pid_t	pids[NWORKERS];
	int		n_themes;
	int		bad;

	tt_need_gcs();
	hw_session_begin();
	n_themes = pr_load_names();
	HW_CHECK(n_themes >= 2, "at least two themes in $HW_THEMES");
	if (n_themes < 2)
		return (hw_done());
	bad = 0;
	for (int a = 0; a < ACCENT_COUNT; a++)
		bad += !accent_singles((t_accent)a, n_themes);
	HW_CHECK(bad == 0, "every theme and accent matches gcs");
	printf("running pair checks across %d parallel workers...\n", NWORKERS);
	for (int w = 0; w < NWORKERS; w++)
	{
		pids[w] = fork();
		if (pids[w] < 0)
		{
			perror("fork");
			exit(1);
		}
		if (pids[w] == 0)
			_exit(worker_pairs(w, NWORKERS, n_themes) ? 0 : 1);
	}
	bad = 0;
	for (int w = 0; w < NWORKERS; w++)
	{
		int	status;

		waitpid(pids[w], &status, 0);
		if (!WIFEXITED(status) || WEXITSTATUS(status) != 0)
			bad++;
	}
	HW_CHECK(bad == 0, "pairs match gcs");
	printf("%d workers finished, %d reported errors\n", NWORKERS, bad);
	return (hw_done());
}
