/* B1: at least 100 pairs (light:A,dark:B), every accent among them: the
** four files equal gcs's render (gcs_ref.py render yazi), with gcs's names
** read as ours. core/yazi/CONTRACT.md */
#include "yazi_test.h"

#define PAIRS 120

static char			g_buf[YT_BUF];
static t_scheme		g_light;
static t_scheme		g_dark;
static t_schemes	g_s;

static void	check_pair(const char *themes, const char *light,
		const char *dark, t_accent accent)
{
	char		what[1024];
	char		spec[1024];
	char		outdir[PATH_MAX_LEN];
	char		line[PATH_MAX_LEN + 16];
	const char	*args[7];
	t_config	cfg;
	t_target_in	in;
	t_render	out;
	t_err		err;
	int			st;

	snprintf(what, sizeof(what), "light:%s,dark:%s, %s", light, dark,
		g_yt_accents[accent]);
	snprintf(spec, sizeof(spec), "light:%s,dark:%s", light, dark);
	snprintf(outdir, sizeof(outdir), "%s/ref", getenv("HOME"));
	snprintf(line, sizeof(line), "rm -rf '%s'", outdir);
	if (system(line) != 0)
		HW_CHECK(0, "clearing the reference folder");
	args[0] = "render";
	args[1] = "yazi";
	args[2] = g_yt_accents[accent];
	args[3] = YT_HOME;
	args[4] = outdir;
	args[5] = spec;
	args[6] = NULL;
	st = yt_gcs_ref(args, line, sizeof(line));
	if (st != 0)
	{
		fprintf(stderr, "%s: gcs_ref.py render yazi exited %d\n", what, st);
		HW_CHECK(0, "gcs's reference for yazi");
		return ;
	}
	if (!yt_theme_scheme(themes, light, accent, &g_light)
		|| !yt_theme_scheme(themes, dark, accent, &g_dark))
	{
		HW_CHECK(0, "could not build the schemes (core/theme, core/scheme)");
		return ;
	}
	yt_pair(&g_s, &g_light, &g_dark);
	memset(&cfg, 0, sizeof(cfg));
	cfg.accent = accent;
	in = yt_in(&g_s, &cfg);
	out = render_init(g_buf, sizeof(g_buf));
	err = yazi_render(&in, &out);
	if (err != ERR_OK)
	{
		fprintf(stderr, "%s: yazi_render returned %d\n", what, (int)err);
		HW_CHECK(0, "yazi_render returns ERR_OK");
		return ;
	}
	HW_CHECK(out.nfiles == 4, "a pair: four files");
	yt_check_file(&out, 0, "huewire-light", "ghostty-light", "flavor.toml",
		outdir, what);
	yt_check_file(&out, 1, "huewire-light", "ghostty-light", "tmtheme.xml",
		outdir, what);
	yt_check_file(&out, 2, "huewire-dark", "ghostty-dark", "flavor.toml",
		outdir, what);
	yt_check_file(&out, 3, "huewire-dark", "ghostty-dark", "tmtheme.xml",
		outdir, what);
}

int	main(void)
{
	const char	*themes;
	char		**names;
	size_t		n;
	size_t		i;

	yt_need_gcs();
	themes = getenv("HW_THEMES") ? getenv("HW_THEMES")
		: "/usr/share/ghostty/themes";
	n = yt_themes(themes, &names);
	if (n < 2)
		hw_skip("fewer than two themes in HW_THEMES");
	hw_session_begin();
	/* spread over the list; light and dark never the same theme */
	for (i = 0; i < PAIRS && g_hw_failed < 20; i++)
		check_pair(themes, names[(i * 37) % n],
			names[(i * 37 + 1 + (i * 11) % (n - 1)) % n],
			(t_accent)(i % ACCENT_COUNT));
	for (i = 0; i < n; i++)
		free(names[i]);
	free(names);
	return (hw_done());
}
