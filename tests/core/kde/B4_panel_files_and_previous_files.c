/* B4: kde_panel_shadow false: one svgz file per non-NULL panel, at
** <dir[BASE_DATA]>/plasma/desktoptheme/<slot>/<d>/panel-background.svgz,
** its bytes exactly; true: none. Then the files that keep what was shown:
** kde-previous-scheme (the scheme, when it is neither "" nor a slot) and
** kde-previous-style (the style or "default", when it is not a slot).
** core/kde/CONTRACT.md */
#include "kde_test.h"

static char	g_buf[TT_BUF];

/* bytes with NULs and high bytes, a different set for each panel */
static const char	g_panel0[] = "\x1f\x8b\x08\0\0\0\0\0svg0";
static const char	g_panel1[] = "\x1f\x8b\0\xff\0 opaque";
static const char	g_panel2[] = "\0";
static const char	g_panel3[] = "solid\r\n\0\x80";
static const char	*g_dirs[KDE_PANELS] = {
	"widgets", "opaque/widgets", "translucent/widgets", "solid/widgets"};

static void	set_panels(t_kde_in *k, const bool *have)
{
	const char	*data[KDE_PANELS] = {g_panel0, g_panel1, g_panel2, g_panel3};
	size_t		len[KDE_PANELS] = {sizeof(g_panel0), sizeof(g_panel1),
		sizeof(g_panel2), sizeof(g_panel3)};

	for (int i = 0; i < KDE_PANELS; i++)
	{
		k->panel[i] = have[i] ? data[i] : NULL;
		k->panel_len[i] = have[i] ? len[i] : 0;
	}
}

static t_render	run(const t_kde_in *k, bool shadow)
{
	static t_schemes	s;
	t_config			cfg;
	t_target_in			in;
	t_render			r;

	tt_pair(&s);
	cfg = tt_cfg(shadow);
	in = tt_in(&s, k, &cfg);
	r = render_init(g_buf, sizeof(g_buf));
	tt_not_built(kde_render(&in, &r));
	HW_CHECK(r.err == ERR_OK, "ERR_OK");
	return (r);
}

static void	file_is(const t_render *r, uint32_t i, const char *path,
	const char *data, size_t len)
{
	HW_CHECK(i < r->nfiles && strcmp(render_path(r, i), path) == 0, path);
	HW_CHECK(i < r->nfiles && r->file[i].len == len
		&& memcmp(render_data(r, i), data, len) == 0, "the file's bytes");
}

static void	panels(void)
{
	static const bool	all[KDE_PANELS] = {true, true, true, true};
	static const bool	some[KDE_PANELS] = {true, false, true, false};
	t_kde_in			k;
	t_render			r;
	char				path[PATH_MAX_LEN];
	const char			*data[KDE_PANELS] = {g_panel0, g_panel1, g_panel2,
		g_panel3};
	size_t				len[KDE_PANELS] = {sizeof(g_panel0), sizeof(g_panel1),
		sizeof(g_panel2), sizeof(g_panel3)};

	k = tt_kde("HuewireA", "HuewireA", KDE_SLOT_A);
	set_panels(&k, all);
	r = run(&k, true);
	HW_CHECK(r.nfiles == 4, "shadow kept: no panel file, panels set");
	r = run(&k, false);
	HW_CHECK(r.nfiles == 8, "no shadow, four panels: four more files");
	for (uint32_t i = 0; i < KDE_PANELS; i++)
	{
		snprintf(path, sizeof(path), TT_DATA
			"/plasma/desktoptheme/HuewireA/%s/panel-background.svgz", g_dirs[i]);
		file_is(&r, 4 + i, path, data[i], len[i]);
	}
	set_panels(&k, some);
	r = run(&k, false);
	HW_CHECK(r.nfiles == 6, "two panels not installed: two files");
	snprintf(path, sizeof(path), TT_DATA
		"/plasma/desktoptheme/HuewireA/%s/panel-background.svgz", g_dirs[2]);
	file_is(&r, 5, path, g_panel2, sizeof(g_panel2));
	k.slot = KDE_SLOT_B;
	r = run(&k, false);
	HW_CHECK(r.nfiles == 6 && strstr(render_path(&r, 4), "/HuewireB/widgets/")
		!= NULL, "slot B: its own folder");
}

static void	previous(const char *scheme, const char *style, const char *want_s,
	const char *want_y)
{
	static const bool	none[KDE_PANELS] = {false, false, false, false};
	t_kde_in			k;
	t_render			r;
	uint32_t			n;

	k = tt_kde(scheme, style, KDE_SLOT_A);
	set_panels(&k, none);
	r = run(&k, true);
	n = 4;
	if (want_s)
	{
		file_is(&r, n++, TT_CACHE "/huewire/kde-previous-scheme", want_s,
			strlen(want_s));
	}
	if (want_y)
	{
		file_is(&r, n++, TT_CACHE "/huewire/kde-previous-style", want_y,
			strlen(want_y));
	}
	HW_CHECK(r.nfiles == n, "no other file");
}

int	main(void)
{
	panels();
	previous("Breeze", "Breeze", "Breeze\n", "Breeze\n");
	previous("BreezeDark", "", "BreezeDark\n", "default\n");
	previous("HuewireB", "", NULL, "default\n");
	previous("", "", NULL, "default\n");
	previous("", "HuewireA", NULL, NULL);
	previous("HuewireA", "HuewireB", NULL, NULL);
	previous("Breeze", "HuewireA", "Breeze\n", NULL);
	return (hw_done());
}
