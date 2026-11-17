/* tests/core/spicetify/pairs.h: theme pairs for core/spicetify tests.
** core/spicetify/CONTRACT.md */
#ifndef PAIRS_H
# define PAIRS_H

# include "spicetify_test.h"
# include <dirent.h>

# define NPAIRS 120
# define MAXTHEMES 4096

static char	g_names[MAXTHEMES][NAME_MAX_LEN];

static int	pr_cmp(const void *a, const void *b)
{
	return (strcmp((const char *)a, (const char *)b));
}

/* the theme names gcs can pair, sorted; their count */
static inline int	pr_load_names(void)
{
	DIR				*d;
	struct dirent	*e;
	int				n;

	d = opendir(tt_env("HW_THEMES", "/usr/share/ghostty/themes"));
	if (d == NULL)
		return (0);
	n = 0;
	while ((e = readdir(d)) != NULL && n < MAXTHEMES)
	{
		if (e->d_name[0] == '.' || strpbrk(e->d_name, ",:"))
			continue ;
		snprintf(g_names[n++], NAME_MAX_LEN, "%s", e->d_name);
	}
	closedir(d);
	qsort(g_names, (size_t)n, sizeof(g_names[0]), pr_cmp);
	return (n);
}

/* pair k of n names; pair 0 is one theme on both sides */
static inline void	pr_pick(int k, int n, const char **light,
	const char **dark)
{
	*light = g_names[(size_t)k * (size_t)n / NPAIRS];
	*dark = g_names[((size_t)k * (size_t)n / NPAIRS + (size_t)n / 2
			+ (size_t)k) % (size_t)n];
	if (k == 0)
		*dark = *light;
}

/* our render of the pair with that pair_side into r */
static inline int	pr_render(const char *light, const char *dark,
	t_accent a, t_side side, t_render *r, char *buf, size_t cap,
	const char *what)
{
	static t_schemes	s;
	t_target_in			in;
	t_err				err;

	memset(&s, 0, sizeof(s));
	s.count = 2;
	s.side[0] = SIDE_LIGHT;
	s.side[1] = SIDE_DARK;
	if (!tt_scheme(light, a, &s.scheme[0])
		|| !tt_scheme(dark, a, &s.scheme[1]))
		return (0);
	in = tt_in(&s, TT_CONFIG, NULL);
	in.pair_side = side;
	*r = render_init(buf, cap);
	err = spicetify_render(&in, r);
	tt_not_built(err);
	if (err != ERR_OK || r->nfiles != 2)
	{
		fprintf(stderr, "%s: err %d, %u files, want ERR_OK and 2\n",
			what, err, r->nfiles);
		return (0);
	}
	if (strcmp(render_path(r, 0),
			TT_CONFIG "/spicetify/Themes/huewire/color.ini") != 0)
	{
		fprintf(stderr, "%s: path 0 %s\n", what, render_path(r, 0));
		return (0);
	}
	if (strcmp(render_path(r, 1),
			TT_CONFIG "/spicetify/Themes/huewire/user.css") != 0)
	{
		fprintf(stderr, "%s: path 1 %s\n", what, render_path(r, 1));
		return (0);
	}
	return (1);
}

/* runs gcs_ref.py render spicetify <a> TT_HOME <outdir> <theme> */
static inline void	pr_gcs(t_accent a, const char *outdir, const char *theme)
{
	char	args[4 * PATH_MAX_LEN];
	char	qt[2 * NAME_MAX_LEN + 16];
	char	qd[2 * PATH_MAX_LEN];

	tt_quote(qt, sizeof(qt), theme);
	tt_quote(qd, sizeof(qd), outdir);
	snprintf(args, sizeof(args), "render spicetify %s '%s' %s %s",
		g_tt_accents[a], TT_HOME, qd, qt);
	tt_gcs_ref(args, NULL, 0);
}

#endif
