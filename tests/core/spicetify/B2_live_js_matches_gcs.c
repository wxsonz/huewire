/* B2: spicetify_live_js equals gcs_ref.py spicetify-js (without its
** newline) for every theme and accent, and for 100 pairs on each side.
** core/spicetify/CONTRACT.md */
#include "pairs.h"

static int	check_match(const t_schemes *s, t_side side, const char *args,
	char *buf, size_t cap, const char *what)
{
	t_target_in	in;
	t_text		t;
	t_err		err;
	char		*gcs;
	size_t		glen;
	int			ok;

	in = tt_in(s, TT_CONFIG, NULL);
	in.pair_side = side;
	t = text_init(buf, cap);
	err = spicetify_live_js(&in, &t);
	tt_not_built(err);
	if (err != ERR_OK || t.full)
	{
		fprintf(stderr, "%s: err %d, full %d\n", what, err, t.full);
		return (0);
	}
	gcs = tt_gcs_all(args, &glen);
	ok = (glen == t.len + 1 && memcmp(gcs, t.data, t.len) == 0
			&& gcs[t.len] == '\n');
	if (!ok)
		fprintf(stderr, "%s: differs from gcs (ours %zu bytes, gcs %zu)\n",
			what, t.len, glen);
	free(gcs);
	return (ok);
}

static int	worker_single(int w, int n_workers, int n_themes, char *buf,
	size_t cap)
{
	t_schemes	s;
	char		args[4 * PATH_MAX_LEN];
	char		what[2 * NAME_MAX_LEN + 32];
	char		qt[2 * NAME_MAX_LEN + 16];
	int			n_single;
	int			idx;

	n_single = n_themes * ACCENT_COUNT;
	for (idx = 0; idx < n_single; idx++)
	{
		int			theme_idx;
		t_accent	a;
		const char	*theme;

		if (idx % n_workers != w)
			continue ;
		theme_idx = idx % n_themes;
		a = (t_accent)(idx / n_themes);
		theme = g_names[theme_idx];
		memset(&s, 0, sizeof(s));
		s.count = 1;
		s.side[0] = SIDE_SINGLE;
		if (!tt_scheme(theme, a, &s.scheme[0]))
			return (0);
		tt_quote(qt, sizeof(qt), theme);
		snprintf(args, sizeof(args), "spicetify-js %s %s", g_tt_accents[a], qt);
		snprintf(what, sizeof(what), "%s/%s", g_tt_accents[a], theme);
		if (!check_match(&s, SIDE_SINGLE, args, buf, cap, what))
			return (0);
		snprintf(what, sizeof(what), "%s/%s (pair_side light)",
			g_tt_accents[a], theme);
		if (!check_match(&s, SIDE_LIGHT, args, buf, cap, what))
			return (0);
	}
	return (1);
}

static int	worker_pairs(int w, int n_workers, int n_themes, char *buf,
	size_t cap)
{
	t_schemes	s;
	char		args[4 * PATH_MAX_LEN];
	char		what[4 * NAME_MAX_LEN + 64];
	char		pair[3 * NAME_MAX_LEN];
	char		qp[4 * NAME_MAX_LEN + 16];
	char		ql[2 * NAME_MAX_LEN + 16];
	int			n_single;
	int			k;

	n_single = n_themes * ACCENT_COUNT;
	for (k = 0; k < NPAIRS; k++)
	{
		const char	*light;
		const char	*dark;
		t_accent	a;
		int			idx_dark;
		int			idx_light;

		idx_dark = n_single + k * 2;
		idx_light = n_single + k * 2 + 1;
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
			if (!check_match(&s, SIDE_DARK, args, buf, cap, what))
				return (0);
			snprintf(what, sizeof(what), "%s/%s (pair_side 0 is dark)",
				g_tt_accents[a], pair);
			if (!check_match(&s, SIDE_SINGLE, args, buf, cap, what))
				return (0);
		}
		if (idx_light % n_workers == w)
		{
			tt_quote(ql, sizeof(ql), light);
			snprintf(args, sizeof(args), "spicetify-js %s %s",
				g_tt_accents[a], ql);
			snprintf(what, sizeof(what), "%s/light:%s,dark:%s (pair_side light)",
				g_tt_accents[a], light, dark);
			if (!check_match(&s, SIDE_LIGHT, args, buf, cap, what))
				return (0);
		}
	}
	return (1);
}

static int	run_worker(int w, int n_workers, int n_themes)
{
	char	buf[TT_BUF];

	if (!worker_single(w, n_workers, n_themes, buf, sizeof(buf)))
		return (0);
	if (!worker_pairs(w, n_workers, n_themes, buf, sizeof(buf)))
		return (0);
	return (1);
}

int	main(void)
{
	pid_t	pids[32];
	long	nproc;
	int		n_workers;
	int		n_themes;
	int		bad;

	tt_need_gcs();
	hw_session_begin();
	n_themes = pr_load_names();
	HW_CHECK(n_themes >= 2, "at least two themes in $HW_THEMES");
	if (n_themes < 2)
		return (hw_done());
	nproc = sysconf(_SC_NPROCESSORS_ONLN);
	if (nproc < 1)
		nproc = 4;
	if (nproc > 32)
		nproc = 32;
	n_workers = (int)nproc;
	printf("running live_js checks across %d parallel workers...\n", n_workers);
	for (int w = 0; w < n_workers; w++)
	{
		pid_t	pid;

		pid = fork();
		if (pid < 0)
		{
			perror("fork");
			exit(1);
		}
		if (pid == 0)
		{
			int	ok;

			ok = run_worker(w, n_workers, n_themes);
			_exit(ok ? 0 : 1);
		}
		pids[w] = pid;
	}
	bad = 0;
	for (int w = 0; w < n_workers; w++)
	{
		int	status;

		waitpid(pids[w], &status, 0);
		if (!WIFEXITED(status) || WEXITSTATUS(status) != 0)
			bad++;
	}
	HW_CHECK(bad == 0, "every theme and accent, and pairs, match gcs");
	printf("%d workers finished, %d reported errors\n", n_workers, bad);
	return (hw_done());
}
